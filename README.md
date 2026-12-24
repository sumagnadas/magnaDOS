# MagnaDOS
A hobby x86 operating system project, written from scratch to learn more about the fundamental. (Also because I find systems programming fun)

This project might also become the basis for my WASM based portfolio, inspired by [unkernel](https://www.unkernel.dev). 
# Current Features
- Kernel and userspace seperation with basic syscall handler
- Physical (Bitmap) and Virtual (freelist+SLAB) Memory management
- Cooperative multitasking when doing a syscall
# Features for the near future
- Preemptive scheduling
- Simple shell
- Simple GUI
# Build and Test
## Dependencies
- `make`
- `gcc`, `ld` and other related compiler stuff for `i386`/`x86`
- `qemu` for `i386`
## Commands
```bash
make launch
```

See [Repository structure](<Repository Structure.md>) for a general idea about the structure and [my notes](<https://www.github.com/sumagnadas/obsidian_vaults/tree/main/Study Notes/Operating Systems/OSDev>) for log and notes regarding my OS.