# OS from scratch

A tiny 32-bit x86 operating system kernel, written in C++ and assembly without any standard library. It boots, prints to the screen, sets up its own memory segments and interrupts, and reads the keyboard.

**Try it in your browser:** https://iamnikhil7.github.io/os_from_scratch/
The page boots the real kernel inside the [v86](https://github.com/copy/v86) emulator. Click the screen and type.

![The kernel running in the browser](screenshot.png)

## What it does

- **Boots with Multiboot.** `loader.s` sets up a stack, runs C++ constructors and calls the kernel.
- **Prints text** by writing straight to VGA text memory at `0xB8000`.
- **Global Descriptor Table** (`gdt.cpp`): defines code and data segments and loads them into the CPU.
- **Interrupts** (`interrupts.cpp`, `interruptstubs.s`): builds the Interrupt Descriptor Table and programs the PIC so hardware interrupts reach the kernel.
- **Keyboard driver** (`keyboard.cpp`): reads scan codes from port `0x60` and prints the matching characters.
- **Port I/O** (`port.cpp`): small C++ wrappers around the `in` and `out` instructions.

## Build and run it

You need Linux (or WSL) with a 32-bit capable compiler.

```bash
sudo apt install g++-multilib qemu-system-x86
git clone https://github.com/iamnikhil7/os_from_scratch.git
cd os_from_scratch
make run-qemu
```

A QEMU window opens with "Hello World!". Click into it and type.

Other targets:

| Command | What it does |
| --- | --- |
| `make mykernel.bin` | Build the kernel only |
| `make mykernel.iso` | Build a bootable GRUB ISO (needs `grub-pc-bin` and `xorriso`) |
| `make run` | Boot the ISO in a VirtualBox VM named "My Operating System" |
| `make clean` | Remove build files |
| `./build-web.sh` | Build the browser version into `site/` |

## How the browser version works

`build-web.sh` compiles the kernel and puts it next to the v86 emulator and its BIOS files. `web/index.html` loads the kernel as a Multiboot image. A GitHub Actions workflow runs this on every push and publishes the result to GitHub Pages.

## Credits

Built while following the "Write your own Operating System" video series. v86 is BSD-2-Clause licensed; SeaBIOS is LGPL.

## Author

**Nikhil Khanal**
[LinkedIn](https://www.linkedin.com/in/iamnikhilkhanal7) | [GitHub](https://github.com/iamnikhil7)
