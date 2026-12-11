savedcmd_ft_drv.ko := ld -r -m elf_x86_64 -z noexecstack --no-warn-rwx-segments --build-id=sha1  -T /usr/src/kernel-6.19.0-rc7/scripts/module.lds -o ft_drv.ko ft_drv.o ft_drv.mod.o .module-common.o
