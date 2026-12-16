#include "shell.hpp"
#include "terminal.hpp"
#include "keyboard.hpp"
#include "timer.hpp"
#include "rtc.hpp"
#include "memory.hpp"
#include "cpu.hpp"
#include "lib.hpp"
#include "snake.hpp"

// ------------------------------------------------------------------ helpers

static const int MAX_LINE = 64;
static const int HISTORY_SIZE = 16;

static char* history[HISTORY_SIZE];
static int historyCount = 0;

static void Prompt()
{
    Terminal::PrintColored("nikhil", LIGHT_GREEN);
    Terminal::PrintColored("@os", LIGHT_GREY);
    Terminal::PrintColored(":~$ ", LIGHT_BLUE);
}

static void Remember(const char* line)
{
    if (!line[0]) return;
    if (historyCount && strcmp(history[(historyCount - 1) % HISTORY_SIZE], line) == 0)
        return;  // don't store the same command twice in a row
    int slot = historyCount % HISTORY_SIZE;
    if (historyCount >= HISTORY_SIZE)
        delete[] history[slot];
    history[slot] = new char[strlen(line) + 1];
    strcpy(history[slot], line);
    historyCount++;
}

// Split "cmd rest of line" into the command and a pointer to its arguments.
static char* SplitCommand(char* line)
{
    while (*line && *line != ' ') line++;
    if (*line)
    {
        *line++ = 0;
        while (*line == ' ') line++;
    }
    return line;
}

static void TwoDigits(uint32_t v)
{
    if (v < 10) Terminal::PutChar('0');
    Terminal::PrintDec(v);
}

static void PrintSize(uint32_t bytes)
{
    if (bytes >= 1024 * 1024) { Terminal::PrintDec(bytes / 1024 / 1024); Terminal::Print(" MB"); }
    else if (bytes >= 1024) { Terminal::PrintDec(bytes / 1024); Terminal::Print(" KB"); }
    else { Terminal::PrintDec(bytes); Terminal::Print(" bytes"); }
}

// ------------------------------------------------------- calculator parser
//
// A small recursive descent parser for integer maths:
//   expr   = term (('+' | '-') term)*
//   term   = factor (('*' | '/' | '%') factor)*
//   factor = number | '-' factor | '(' expr ')'

static const char* calcPos;
static bool calcError;
static const char* calcMessage;

static void SkipSpaces() { while (*calcPos == ' ') calcPos++; }
static int32_t ParseExpr();

static int32_t ParseFactor()
{
    SkipSpaces();
    if (*calcPos == '-') { calcPos++; return -ParseFactor(); }
    if (*calcPos == '(')
    {
        calcPos++;
        int32_t v = ParseExpr();
        SkipSpaces();
        if (*calcPos != ')') { calcError = true; calcMessage = "missing )"; return 0; }
        calcPos++;
        return v;
    }
    if (!isdigit(*calcPos)) { calcError = true; calcMessage = "expected a number"; return 0; }
    int32_t v = 0;
    while (isdigit(*calcPos)) v = v * 10 + (*calcPos++ - '0');
    return v;
}

static int32_t ParseTerm()
{
    int32_t v = ParseFactor();
    while (!calcError)
    {
        SkipSpaces();
        char op = *calcPos;
        if (op != '*' && op != '/' && op != '%') break;
        calcPos++;
        int32_t rhs = ParseFactor();
        if (op == '*') v *= rhs;
        else if (rhs == 0) { calcError = true; calcMessage = "division by zero"; }
        else if (op == '/') v /= rhs;
        else v %= rhs;
    }
    return v;
}

static int32_t ParseExpr()
{
    int32_t v = ParseTerm();
    while (!calcError)
    {
        SkipSpaces();
        char op = *calcPos;
        if (op != '+' && op != '-') break;
        calcPos++;
        int32_t rhs = ParseTerm();
        v = (op == '+') ? v + rhs : v - rhs;
    }
    return v;
}

// ---------------------------------------------------------------- commands

typedef void (*CommandFn)(char* args);

struct Command
{
    const char* name;
    const char* usage;
    const char* help;
    CommandFn run;
};

static void CmdHelp(char*);

static void CmdClear(char*) { Terminal::Clear(); }

static void CmdEcho(char* args)
{
    Terminal::Print(args);
    Terminal::PutChar('\n');
}

static void CmdAbout(char*)
{
    Terminal::PrintColored("os_from_scratch", YELLOW);
    Terminal::Print(" by Nikhil Khanal\n");
    Terminal::Print("A 32-bit x86 kernel in C++ and assembly. No libraries, no libc.\n");
    Terminal::Print("GRUB (or the v86 emulator) loads it through multiboot, then it sets up\n");
    Terminal::Print("its own segments, interrupts, timer, keyboard driver and heap.\n");
}

static void CmdUptime(char*)
{
    uint32_t s = Timer::Seconds();
    Terminal::Print("Up for ");
    if (s >= 3600) { Terminal::PrintDec(s / 3600); Terminal::Print(" h "); }
    if (s >= 60) { Terminal::PrintDec((s / 60) % 60); Terminal::Print(" min "); }
    Terminal::PrintDec(s % 60);
    Terminal::Print(" s (");
    Terminal::PrintDec(Timer::Ticks());
    Terminal::Print(" timer ticks)\n");
}

static void CmdDate(char*)
{
    static const char* months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    DateTime t = RTC::Now();
    Terminal::Print(months[(t.month + 11) % 12]);
    Terminal::PutChar(' ');
    Terminal::PrintDec(t.day);
    Terminal::Print(", ");
    Terminal::PrintDec(t.year);
    Terminal::Print("  ");
    TwoDigits(t.hour); Terminal::PutChar(':');
    TwoDigits(t.minute); Terminal::PutChar(':');
    TwoDigits(t.second);
    Terminal::Print(" (from the CMOS clock)\n");
}

static void CmdCpu(char*)
{
    char vendor[13];
    char brand[49];
    CPU::Identify(vendor, brand);
    Terminal::Print("Vendor: ");
    Terminal::Print(vendor);
    Terminal::Print("\nModel:  ");
    Terminal::Print(brand[0] ? brand : "(not reported)");
    Terminal::PutChar('\n');
}

static void CmdMem(char* args)
{
    if (strcmp(args, "test") == 0)
    {
        // Allocate a few blocks, free some, and show the heap merging them.
        Terminal::Print("Allocating 5 blocks of 1 KB to 5 KB...\n");
        void* blocks[5];
        for (int i = 0; i < 5; i++) blocks[i] = Memory::Allocate((i + 1) * 1024);
        MemoryStats a = Memory::Stats();
        Terminal::Print("  blocks in heap: "); Terminal::PrintDec(a.blocks); Terminal::PutChar('\n');
        Terminal::Print("Freeing blocks 2, 3 and 4...\n");
        Memory::Free(blocks[1]);
        Memory::Free(blocks[2]);
        Memory::Free(blocks[3]);
        MemoryStats b = Memory::Stats();
        Terminal::Print("  blocks in heap: "); Terminal::PrintDec(b.blocks);
        Terminal::Print(" (the three freed blocks merged into one)\n");
        Memory::Free(blocks[0]);
        Memory::Free(blocks[4]);
        MemoryStats c = Memory::Stats();
        Terminal::Print("Freeing the rest. Blocks in heap: "); Terminal::PrintDec(c.blocks); Terminal::PutChar('\n');
        return;
    }
    MemoryStats s = Memory::Stats();
    Terminal::Print("Heap at "); Terminal::PrintHex(Memory::HeapStart()); Terminal::PutChar('\n');
    Terminal::Print("  total  "); PrintSize(s.total); Terminal::PutChar('\n');
    Terminal::Print("  used   "); PrintSize(s.used); Terminal::PutChar('\n');
    Terminal::Print("  free   "); PrintSize(s.free); Terminal::PutChar('\n');
    Terminal::Print("  blocks "); Terminal::PrintDec(s.blocks);
    Terminal::Print(" ("); Terminal::PrintDec(s.freeBlocks); Terminal::Print(" free)\n");
    Terminal::PrintColored("Try 'mem test' to watch blocks split and merge.\n", DARK_GREY);
}

static void CmdColor(char* args)
{
    static const char* names[] = { "black", "blue", "green", "cyan", "red", "magenta", "brown", "grey",
                                   "darkgrey", "lightblue", "lightgreen", "lightcyan", "lightred",
                                   "pink", "yellow", "white" };
    for (int i = 1; i < 16; i++)
    {
        if (strcmp(args, names[i]) == 0)
        {
            Terminal::SetColor(i, BLACK);
            Terminal::Print("Text colour set to ");
            Terminal::Print(names[i]);
            Terminal::PutChar('\n');
            return;
        }
    }
    Terminal::Print("Colours: ");
    for (int i = 1; i < 16; i++)
    {
        Terminal::PrintColored(names[i], i);
        Terminal::PutChar(' ');
    }
    Terminal::PutChar('\n');
}

static void CmdCalc(char* args)
{
    if (!args[0])
    {
        Terminal::Print("Usage: calc <expression>, for example calc (3 + 4) * 12\n");
        return;
    }
    calcPos = args;
    calcError = false;
    int32_t v = ParseExpr();
    SkipSpaces();
    if (!calcError && *calcPos) { calcError = true; calcMessage = "unexpected character"; }
    if (calcError)
    {
        Terminal::PrintColored("Error: ", LIGHT_RED);
        Terminal::Print(calcMessage);
        Terminal::PutChar('\n');
        return;
    }
    Terminal::PrintColored("= ", DARK_GREY);
    Terminal::PrintDec(v);
    char hex[12];
    Terminal::PrintColored("   hex ", DARK_GREY);
    Terminal::Print(utoa((uint32_t)v, hex, 16));
    Terminal::PrintColored("   bin ", DARK_GREY);
    char bin[34];
    Terminal::Print(utoa((uint32_t)v & 0xFFFF, bin, 2));
    Terminal::PutChar('\n');
}

static void CmdHistory(char*)
{
    int start = historyCount > HISTORY_SIZE ? historyCount - HISTORY_SIZE : 0;
    for (int i = start; i < historyCount; i++)
    {
        Terminal::PrintColored("  ", DARK_GREY);
        Terminal::PrintDec(i + 1);
        Terminal::Print("  ");
        Terminal::Print(history[i % HISTORY_SIZE]);
        Terminal::PutChar('\n');
    }
}

static void CmdSleep(char* args)
{
    bool ok;
    int32_t ms = atoi(args, &ok);
    if (!ok || ms <= 0) { Terminal::Print("Usage: sleep <milliseconds>\n"); return; }
    Terminal::Print("Sleeping...");
    Timer::Sleep(ms);
    Terminal::Print(" done.\n");
}

static void CmdReboot(char*)
{
    Terminal::Print("Rebooting...\n");
    Timer::Sleep(300);
    CPU::Reboot();
}

static void CmdHalt(char*)
{
    Terminal::PrintColored("It is now safe to close this window.\n", YELLOW);
    CPU::Halt();
}

static void CmdPanic(char*)
{
    Terminal::Print("Dividing by zero on purpose...\n");
    Timer::Sleep(500);
    // Written in assembly because the compiler is clever enough to turn
    // a C++ division by zero into something that doesn't fault.
    asm volatile("xor %%ecx, %%ecx\n\tmov $1, %%eax\n\txor %%edx, %%edx\n\tdiv %%ecx"
                 : : : "eax", "ecx", "edx");
}

static void CmdSnake(char*)
{
    int score = Snake::Play();
    Terminal::Clear();
    Terminal::Print("Thanks for playing. Score: ");
    Terminal::PrintDec(score);
    Terminal::Print("   Best this session: ");
    Terminal::PrintDec(Snake::Best());
    Terminal::PutChar('\n');
}

static const Command commands[] = {
    { "help", "", "show this list", CmdHelp },
    { "about", "", "what this is", CmdAbout },
    { "clear", "", "clear the screen (or press Ctrl+L)", CmdClear },
    { "echo", "<text>", "print some text", CmdEcho },
    { "calc", "<expr>", "integer calculator, e.g. calc (3+4)*12", CmdCalc },
    { "date", "", "date and time from the CMOS clock", CmdDate },
    { "uptime", "", "time since boot", CmdUptime },
    { "cpu", "", "processor vendor and model", CmdCpu },
    { "mem", "[test]", "heap usage, or a split and merge demo", CmdMem },
    { "color", "[name]", "change the text colour", CmdColor },
    { "history", "", "commands you've typed (up and down arrows too)", CmdHistory },
    { "sleep", "<ms>", "wait using the timer", CmdSleep },
    { "snake", "", "play Snake", CmdSnake },
    { "panic", "", "trigger a CPU exception to see the crash screen", CmdPanic },
    { "reboot", "", "restart the machine", CmdReboot },
    { "halt", "", "stop the CPU", CmdHalt },
};
static const int COMMAND_COUNT = sizeof(commands) / sizeof(commands[0]);

static void CmdHelp(char*)
{
    for (int i = 0; i < COMMAND_COUNT; i++)
    {
        Terminal::Print("  ");
        Terminal::PrintColored(commands[i].name, YELLOW);
        Terminal::PutChar(' ');
        Terminal::PrintColored(commands[i].usage, DARK_GREY);
        int pad = 18 - strlen(commands[i].name) - strlen(commands[i].usage);
        while (pad-- > 0) Terminal::PutChar(' ');
        Terminal::Print(commands[i].help);
        Terminal::PutChar('\n');
    }
    Terminal::PrintColored("Tab completes commands. Up and down go through history.\n", DARK_GREY);
}

static void Run(char* line)
{
    while (*line == ' ') line++;
    if (!line[0]) return;
    char* args = SplitCommand(line);
    for (int i = 0; i < COMMAND_COUNT; i++)
    {
        if (strcmp(line, commands[i].name) == 0)
        {
            commands[i].run(args);
            return;
        }
    }
    Terminal::PrintColored(line, LIGHT_RED);
    Terminal::Print(": command not found. Type ");
    Terminal::PrintColored("help", YELLOW);
    Terminal::Print(" to see what's here.\n");
}

// -------------------------------------------------------------- line editor

static char line[MAX_LINE + 1];
static int length = 0;

static void ReplaceLine(const char* text)
{
    while (length > 0) { Terminal::Backspace(); length--; }
    for (int i = 0; text[i] && length < MAX_LINE; i++)
    {
        line[length++] = text[i];
        Terminal::PutChar(text[i]);
    }
    line[length] = 0;
}

static void Complete()
{
    line[length] = 0;
    if (length == 0) return;
    for (int i = 0; i < length; i++)
        if (line[i] == ' ') return;  // only complete the command name

    int matches = 0, last = -1;
    for (int i = 0; i < COMMAND_COUNT; i++)
        if (strncmp(commands[i].name, line, length) == 0) { matches++; last = i; }

    if (matches == 1)
    {
        ReplaceLine(commands[last].name);
        line[length++] = ' ';
        line[length] = 0;
        Terminal::PutChar(' ');
    }
    else if (matches > 1)
    {
        Terminal::PutChar('\n');
        for (int i = 0; i < COMMAND_COUNT; i++)
            if (strncmp(commands[i].name, line, length) == 0)
            {
                Terminal::PrintColored(commands[i].name, YELLOW);
                Terminal::Print("  ");
            }
        Terminal::PutChar('\n');
        Prompt();
        Terminal::Print(line);
    }
}

static void Banner()
{
    Terminal::PrintColored("               ___                                  __      __ \n", LIGHT_CYAN);
    Terminal::PrintColored("   ___  ___   / _/______  __ _    ___ ___________ _/ /_____/ / \n", LIGHT_CYAN);
    Terminal::PrintColored("  / _ \\(_-<  / _/ __/ _ \\/  ' \\  (_-</ __/ __/ _ `/ __/ __/ _ \\\n", CYAN);
    Terminal::PrintColored("  \\___/___/ /_//_/  \\___/_/_/_/ /___/\\__/_/  \\_,_/\\__/\\__/_//_/\n", CYAN);
    Terminal::PutChar('\n');
    Terminal::Print(" A tiny 32-bit kernel by Nikhil Khanal. Type ");
    Terminal::PrintColored("help", YELLOW);
    Terminal::Print(" to see the commands,\n or ");
    Terminal::PrintColored("snake", YELLOW);
    Terminal::Print(" to play a game.\n\n");
}

namespace Shell
{
    void Run()
    {
        Banner();
        Prompt();
        int browse = historyCount;

        while (1)
        {
            while (!Keyboard::HasKey())
                asm volatile("hlt");
            uint8_t key = Keyboard::GetKey();

            if (key == '\n')
            {
                Terminal::PutChar('\n');
                line[length] = 0;
                Remember(line);
                ::Run(line);
                length = 0;
                browse = historyCount;
                Prompt();
            }
            else if (key == '\b')
            {
                if (length > 0) { length--; Terminal::Backspace(); }
            }
            else if (key == '\t')
            {
                Complete();
            }
            else if (key == KEY_UP && historyCount)
            {
                int oldest = historyCount > HISTORY_SIZE ? historyCount - HISTORY_SIZE : 0;
                if (browse > oldest) browse--;
                ReplaceLine(history[browse % HISTORY_SIZE]);
            }
            else if (key == KEY_DOWN && historyCount)
            {
                if (browse < historyCount - 1) { browse++; ReplaceLine(history[browse % HISTORY_SIZE]); }
                else { browse = historyCount; ReplaceLine(""); }
            }
            else if (key == 12)  // Ctrl+L
            {
                Terminal::Clear();
                Prompt();
                line[length] = 0;
                Terminal::Print(line);
            }
            else if (key == 3)  // Ctrl+C
            {
                Terminal::PrintColored("^C\n", DARK_GREY);
                length = 0;
                Prompt();
            }
            else if (key >= 32 && key < 127 && length < MAX_LINE)
            {
                line[length++] = key;
                Terminal::PutChar(key);
            }
        }
    }
}
