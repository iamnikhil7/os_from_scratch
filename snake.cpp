#include "snake.hpp"
#include "terminal.hpp"
#include "keyboard.hpp"
#include "timer.hpp"
#include "rtc.hpp"
#include "statusbar.hpp"

static const int COLS = 38;                  // board width in cells
static const int ROWS = 21;                  // board height in cells
static const int LEFT = 2;                   // screen column of the board
static const int TOP = 3;                    // screen row of the board
static const int MAX = COLS * ROWS;

static const uint8_t FIELD = BLACK << 4;
static const uint8_t BORDER = DARK_GREY | (BLACK << 4);
static const uint8_t HEAD = YELLOW | (GREEN << 4);
static const uint8_t BODY = LIGHT_GREEN | (GREEN << 4);
static const uint8_t FOOD = LIGHT_RED | (BLACK << 4);
static const uint8_t BONUS = YELLOW | (BLACK << 4);
static const uint8_t HUD = WHITE | (BLACK << 4);
static const uint8_t HUD_DIM = DARK_GREY | (BLACK << 4);

// Code page 437 characters the VGA font has built in.
static const char BLOCK = (char)0xDB;
static const char HEART = (char)0x03;
static const char DIAMOND = (char)0x04;
static const char FACE = (char)0x02;

static int bodyX[MAX];
static int bodyY[MAX];
static int headIndex;
static int length;
static int dirX, dirY;
static int foodX, foodY;
static int bonusX, bonusY, bonusTicks;
static int score;
static int best = 0;
static int eaten;
static uint32_t seed;

static uint32_t Random()
{
    // Linear congruential generator, seeded from the clock.
    seed = seed * 1103515245 + 12345;
    return (seed >> 16) & 0x7FFF;
}

static void DrawCell(int x, int y, char c, uint8_t color)
{
    int sx = LEFT + x * 2;
    int sy = TOP + y;
    if (c == BLOCK)
    {
        Terminal::WriteAt(sx, sy, BLOCK, color);
        Terminal::WriteAt(sx + 1, sy, BLOCK, color);
    }
    else
    {
        Terminal::WriteAt(sx, sy, c, color);
        Terminal::WriteAt(sx + 1, sy, ' ', color);
    }
}

static bool OnSnake(int x, int y)
{
    for (int i = 0; i < length; i++)
    {
        int idx = (headIndex - i + MAX) % MAX;
        if (bodyX[idx] == x && bodyY[idx] == y) return true;
    }
    return false;
}

static void PlaceFood(int* x, int* y)
{
    do
    {
        *x = Random() % COLS;
        *y = Random() % ROWS;
    } while (OnSnake(*x, *y) || (*x == foodX && *y == foodY && x != &foodX));
}

static void PrintNumberAt(int x, int y, int n, uint8_t color)
{
    char buf[12];
    int i = 0;
    do { buf[i++] = '0' + n % 10; n /= 10; } while (n);
    for (int j = 0; j < i; j++)
        Terminal::WriteAt(x + j, y, buf[i - 1 - j], color);
    Terminal::WriteAt(x + i, y, ' ', color);
}

static void DrawHud()
{
    Terminal::WriteStringAt(LEFT, 1, "SNAKE", YELLOW | (BLACK << 4));
    Terminal::WriteStringAt(LEFT + 8, 1, "Score", HUD_DIM);
    PrintNumberAt(LEFT + 14, 1, score, HUD);
    Terminal::WriteStringAt(LEFT + 21, 1, "Best", HUD_DIM);
    PrintNumberAt(LEFT + 26, 1, best, HUD);
    Terminal::WriteStringAt(LEFT + 33, 1, "Length", HUD_DIM);
    PrintNumberAt(LEFT + 40, 1, length, HUD);
    Terminal::WriteStringAt(LEFT + 50, 1, "Arrows/WASD  P pause  Q quit", HUD_DIM);
}

static void DrawBoard()
{
    for (int y = 1; y < Terminal::HEIGHT; y++)
        Terminal::FillRow(y, FIELD);

    // Double-line box drawing characters around the board.
    int left = LEFT - 1, right = LEFT + COLS * 2, top = TOP - 1, bottom = TOP + ROWS;
    for (int x = left; x <= right; x++)
    {
        Terminal::WriteAt(x, top, (char)0xCD, BORDER);
        Terminal::WriteAt(x, bottom, (char)0xCD, BORDER);
    }
    for (int y = top; y <= bottom; y++)
    {
        Terminal::WriteAt(left, y, (char)0xBA, BORDER);
        Terminal::WriteAt(right, y, (char)0xBA, BORDER);
    }
    Terminal::WriteAt(left, top, (char)0xC9, BORDER);
    Terminal::WriteAt(right, top, (char)0xBB, BORDER);
    Terminal::WriteAt(left, bottom, (char)0xC8, BORDER);
    Terminal::WriteAt(right, bottom, (char)0xBC, BORDER);
    DrawHud();
}

static void Message(const char* line1, const char* line2)
{
    int y = TOP + ROWS / 2 - 1;
    int w = 40;
    int x = LEFT + COLS - w / 2;
    uint8_t box = WHITE | (BLUE << 4);
    for (int dy = -1; dy <= 2; dy++)
        for (int dx = 0; dx < w; dx++)
            Terminal::WriteAt(x + dx, y + dy, ' ', box);
    Terminal::WriteStringAt(x + (w - 16) / 2, y, "", box);
    int l1 = 0; while (line1[l1]) l1++;
    int l2 = 0; while (line2[l2]) l2++;
    Terminal::WriteStringAt(x + (w - l1) / 2, y, line1, box);
    Terminal::WriteStringAt(x + (w - l2) / 2, y + 1, line2, LIGHT_CYAN | (BLUE << 4));
}

static void Reset()
{
    length = 4;
    headIndex = length - 1;
    for (int i = 0; i < length; i++)
    {
        bodyX[i] = 6 + i;
        bodyY[i] = ROWS / 2;
    }
    dirX = 1;
    dirY = 0;
    score = 0;
    eaten = 0;
    bonusTicks = 0;
    foodX = foodY = -1;
    PlaceFood(&foodX, &foodY);
}

// Returns false when the snake crashes.
static bool Step(int* growBy)
{
    int hx = bodyX[headIndex] + dirX;
    int hy = bodyY[headIndex] + dirY;

    if (hx < 0 || hy < 0 || hx >= COLS || hy >= ROWS)
        return false;

    // The tail is about to move, so it's fine to move into it.
    int tail = (headIndex - length + 1 + MAX) % MAX;
    for (int i = 0; i < length; i++)
    {
        int idx = (headIndex - i + MAX) % MAX;
        if (idx == tail && *growBy == 0) continue;
        if (bodyX[idx] == hx && bodyY[idx] == hy) return false;
    }

    // Old head becomes body.
    DrawCell(bodyX[headIndex], bodyY[headIndex], BLOCK, BODY);

    if (*growBy > 0)
    {
        length++;
        (*growBy)--;
    }
    else
    {
        DrawCell(bodyX[tail], bodyY[tail], ' ', FIELD);
    }

    headIndex = (headIndex + 1) % MAX;
    bodyX[headIndex] = hx;
    bodyY[headIndex] = hy;
    DrawCell(hx, hy, FACE, HEAD);
    return true;
}

static int Speed()
{
    // Milliseconds per move: starts at 130 and gets quicker as you eat.
    int ms = 130 - eaten * 3;
    return ms < 55 ? 55 : ms;
}

static bool RunGame()
{
    Reset();
    DrawBoard();
    for (int i = 0; i < length; i++)
    {
        int idx = (headIndex - i + MAX) % MAX;
        DrawCell(bodyX[idx], bodyY[idx], i == 0 ? FACE : BLOCK, i == 0 ? HEAD : BODY);
    }
    DrawCell(foodX, foodY, HEART, FOOD);
    Message("Ready?", "Press any arrow key to start");
    Keyboard::Flush();
    while (!Keyboard::HasKey()) asm volatile("hlt");
    uint8_t first = Keyboard::GetKey();
    if (first == 'q' || first == KEY_ESC) return false;
    DrawBoard();
    for (int i = 0; i < length; i++)
    {
        int idx = (headIndex - i + MAX) % MAX;
        DrawCell(bodyX[idx], bodyY[idx], i == 0 ? FACE : BLOCK, i == 0 ? HEAD : BODY);
    }
    DrawCell(foodX, foodY, HEART, FOOD);

    int grow = 0;
    bool paused = false;
    // Only one turn is applied per move, the rest wait, so two quick
    // presses can't fold the snake back on itself.
    int queuedX[3], queuedY[3], queued = 0;

    while (1)
    {
        uint32_t next = Timer::Ticks() + Speed() * TICKS_PER_SECOND / 1000;

        while (Timer::Ticks() < next || paused)
        {
            while (Keyboard::HasKey())
            {
                uint8_t k = Keyboard::GetKey();
                int nx = 0, ny = 0;
                if (k == KEY_UP || k == 'w') ny = -1;
                else if (k == KEY_DOWN || k == 's') ny = 1;
                else if (k == KEY_LEFT || k == 'a') nx = -1;
                else if (k == KEY_RIGHT || k == 'd') nx = 1;
                else if (k == 'p' || k == ' ')
                {
                    paused = !paused;
                    if (paused) Message("Paused", "P to keep going");
                    else
                    {
                        DrawBoard();
                        for (int i = 0; i < length; i++)
                        {
                            int idx = (headIndex - i + MAX) % MAX;
                            DrawCell(bodyX[idx], bodyY[idx], i == 0 ? FACE : BLOCK, i == 0 ? HEAD : BODY);
                        }
                        DrawCell(foodX, foodY, HEART, FOOD);
                        if (bonusTicks) DrawCell(bonusX, bonusY, DIAMOND, BONUS);
                    }
                }
                else if (k == 'q' || k == KEY_ESC) return false;

                if ((nx || ny) && !paused && queued < 3)
                {
                    int lx = queued ? queuedX[queued - 1] : dirX;
                    int ly = queued ? queuedY[queued - 1] : dirY;
                    if (nx != -lx || ny != -ly)
                    {
                        if (nx != lx || ny != ly)
                        {
                            queuedX[queued] = nx;
                            queuedY[queued] = ny;
                            queued++;
                        }
                    }
                }
            }
            asm volatile("hlt");
        }

        if (queued)
        {
            dirX = queuedX[0];
            dirY = queuedY[0];
            for (int i = 1; i < queued; i++) { queuedX[i - 1] = queuedX[i]; queuedY[i - 1] = queuedY[i]; }
            queued--;
        }

        if (!Step(&grow))
            break;

        int hx = bodyX[headIndex], hy = bodyY[headIndex];
        if (hx == foodX && hy == foodY)
        {
            score += 10;
            eaten++;
            grow += 3;
            PlaceFood(&foodX, &foodY);
            DrawCell(foodX, foodY, HEART, FOOD);
            // Every fifth apple, a diamond worth 50 shows up for a short while.
            if (eaten % 5 == 0 && !bonusTicks)
            {
                PlaceFood(&bonusX, &bonusY);
                bonusTicks = 60;
                DrawCell(bonusX, bonusY, DIAMOND, BONUS);
            }
        }
        if (bonusTicks)
        {
            if (hx == bonusX && hy == bonusY)
            {
                score += 50;
                grow += 5;
                bonusTicks = 0;
            }
            else if (--bonusTicks == 0)
                DrawCell(bonusX, bonusY, ' ', FIELD);
            else if (bonusTicks < 15)  // blink before it disappears
                DrawCell(bonusX, bonusY, (bonusTicks & 1) ? DIAMOND : ' ', BONUS);
        }
        if (score > best) best = score;
        DrawHud();
    }

    // Crash: flash the snake red, then show the score.
    for (int flash = 0; flash < 4; flash++)
    {
        for (int i = 0; i < length; i++)
        {
            int idx = (headIndex - i + MAX) % MAX;
            DrawCell(bodyX[idx], bodyY[idx], BLOCK, (flash & 1) ? BODY : (LIGHT_RED | (RED << 4)));
        }
        Timer::Sleep(120);
    }
    Message("Game over!", "Enter to play again, Q to quit");
    Keyboard::Flush();
    while (1)
    {
        while (!Keyboard::HasKey()) asm volatile("hlt");
        uint8_t k = Keyboard::GetKey();
        if (k == '\n' || k == ' ') return true;
        if (k == 'q' || k == KEY_ESC) return false;
    }
}

namespace Snake
{
    int Play()
    {
        DateTime now = RTC::Now();
        seed = Timer::Ticks() * 7919 + now.second * 31 + now.minute;
        Terminal::SetCursorVisible(false);
        StatusBar::SetTitle("os_from_scratch  >  snake");
        while (RunGame()) {}
        Terminal::SetCursorVisible(true);
        StatusBar::SetTitle("os_from_scratch");
        return score;
    }

    int Best() { return best; }
}
