# OS from scratch

A small 32-bit x86 operating system written in C++ and assembly, with no standard library. It boots into its own shell with command history and tab completion, keeps time, manages a heap, and even has Snake built in.

**Try it in your browser:** https://iamnikhil7.github.io/os_from_scratch/
The page boots the real kernel inside the [v86](https://github.com/copy/v86) emulator. Click the screen and type `help`.

![The shell](screenshot.png)

## What's inside

| Part | Files | What it does |
| --- | --- | --- |
| Boot | `loader.s`, `linker.ld` | Multiboot header, sets up a 2 MB stack, runs C++ constructors, calls the kernel |
| Segments | `gdt.cpp` | Global Descriptor Table with code and data segments |
| Interrupts | `interrupts.cpp`, `interruptstubs.s` | IDT, PIC remapping, handlers for the timer, keyboard and all 20 CPU exceptions |
| Crash screen | `interrupts.cpp` | Unhandled exceptions show a red screen with the exception name instead of rebooting |
| Terminal | `terminal.cpp` | VGA text mode with 16 colours, scrolling and the hardware cursor |
| Keyboard | `keyboard.cpp` | Scan code set 1 with shift, caps lock, ctrl, arrows and F-keys, into a ring buffer |
| Timer | `timer.cpp` | PIT at 100 Hz for uptime and `Sleep()` |
| Clock | `rtc.cpp` | Date and time from the CMOS real-time clock (BCD and 12 hour aware) |
| Memory | `memory.cpp` | First-fit heap allocator with splitting and merging, plus `new` and `delete` |
| CPU | `cpu.cpp` | `cpuid` for the vendor and model, reboot through the keyboard controller |
| Status bar | `statusbar.cpp` | Top row with uptime and the time, redrawn every second from the timer interrupt |
| Shell | `shell.cpp` | Line editor, history, tab completion, built-in commands |
| Snake | `snake.cpp` | The game, drawn in text mode with code page 437 characters |
| Helpers | `lib.cpp`, `port.cpp` | String functions, and wrappers for the `in` and `out` instructions |

## Shell commands

| Command | What it does |
| --- | --- |
| `help` | List the commands |
| `about` | What this is |
| `calc <expr>` | Integer calculator with `+ - * / %` and brackets, answers in decimal, hex and binary |
| `date` | Date and time from the CMOS clock |
| `uptime` | Time since boot |
| `cpu` | Processor vendor and model |
| `mem` | Heap usage. `mem test` allocates and frees blocks so you can watch them merge |
| `color [name]` | Change the text colour |
| `history` | Commands you've typed |
| `sleep <ms>` | Wait using the timer |
| `snake` | Play Snake |
| `panic` | Divide by zero on purpose to see the crash screen |
| `reboot`, `halt` | Restart or stop the machine |
| `echo`, `clear` | The usual |

Keys: up and down go through history, Tab completes commands, Ctrl+L clears the screen, Ctrl+C cancels the line.

## Snake

![Snake running inside the OS](snake.png)

Type `snake`. Arrow keys or WASD to steer, P to pause, Q to go back to the shell. Hearts are worth 10, and every fifth one a diamond worth 50 shows up for a few seconds. The snake speeds up as it grows.

Text mode characters are about twice as tall as they are wide, so each cell of the board is two characters across. That keeps the snake moving at the same speed in every direction.

## Build and run it

You need Linux (or WSL) with a 32-bit capable compiler.

```bash
sudo apt install g++-multilib qemu-system-x86
git clone https://github.com/iamnikhil7/os_from_scratch.git
cd os_from_scratch
make run-qemu
```

A QEMU window opens at the shell prompt. Click into it and type `help`.

Other targets:

| Command | What it does |
| --- | --- |
| `make mykernel.bin` | Build the kernel only |
| `make mykernel.iso` | Build a bootable GRUB ISO (needs `grub-pc-bin` and `xorriso`) |
| `make run` | Boot the ISO in a VirtualBox VM named "My Operating System" |
| `make clean` | Remove build files |
| `./build-web.sh` | Build the browser version into `site/` |

## Things I learned the hard way

- **The compiler is smarter than your test.** `1 / zero` never faulted, because GCC turned it into a comparison (the answer can only be -1, 0 or 1). The `panic` command uses a real `div` instruction in inline assembly instead.
- **Don't do work inside interrupts.** The first keyboard driver printed straight from the interrupt handler. Now it only decodes the key into a buffer, and the shell or the game reads it when it's ready.
- **No libc means no `new`.** Before the heap existed, `new` simply didn't link. The allocator in `memory.cpp` is what makes command history possible.

## How the browser version works

`build-web.sh` compiles the kernel and puts it next to the v86 emulator and its BIOS files. `web/index.html` loads the kernel as a Multiboot image. A GitHub Actions workflow runs this on every push and publishes the result to GitHub Pages.

## Credits

The boot, GDT and interrupt setup started from the "Write your own Operating System" video series. The terminal, keyboard rewrite, timer, clock, heap, shell and Snake were built on top of that. v86 is BSD-2-Clause licensed; SeaBIOS is LGPL.

## Author

**Nikhil Khanal**
[LinkedIn](https://www.linkedin.com/in/iamnikhilkhanal7) | [GitHub](https://github.com/iamnikhil7)
