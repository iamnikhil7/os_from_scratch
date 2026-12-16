GPPPARAMS = -m32 -fno-pie -fno-stack-protector -ffreestanding -fno-use-cxa-atexit -nostdlib -fno-builtin -fno-rtti -fno-exceptions -fno-leading-underscore -fno-threadsafe-statics -Wno-write-strings -O0

ASPARAMS = --32

ldparams = -melf_i386 --no-warn-rwx-segments

objects = loader.o interruptstubs.o kernel.o gdt.o port.o interrupts.o keyboard.o lib.o terminal.o timer.o rtc.o memory.o cpu.o statusbar.o shell.o snake.o

%.o: %.cpp
	g++ $(GPPPARAMS) -o $@ -c $<

%.o: %.s
	as $(ASPARAMS) -o $@ $<

mykernel.bin: linker.ld $(objects)
	ld $(ldparams) -T $< -o $@ $(objects)

mykernel.iso: mykernel.bin
	rm -rf iso
	mkdir iso
	mkdir iso/boot
	mkdir iso/boot/grub
	cp $< iso/boot/
	echo 'set timeout=0'                    > iso/boot/grub/grub.cfg
	echo 'set default=0'                     >> iso/boot/grub/grub.cfg
	echo ''                                  >> iso/boot/grub/grub.cfg
	echo 'menuentry "My Operating System" {' >> iso/boot/grub/grub.cfg
	echo '  multiboot /boot/mykernel.bin'    >> iso/boot/grub/grub.cfg
	echo '  boot'                            >> iso/boot/grub/grub.cfg
	echo '}'                                 >> iso/boot/grub/grub.cfg
	grub-mkrescue --output=$@ iso
	rm -rf iso

run: mykernel.iso
	(killall VirtualBox && sleep 1) || true
	(VirtualBox --startvm "My Operating System" --debug&)
	sleep 1
	clear

run-qemu: mykernel.bin
	qemu-system-i386 -kernel mykernel.bin

clean:
	rm -f *.o *.bin *.iso
	rm -rf site
	rm -f *.bin
	rm -f *.o