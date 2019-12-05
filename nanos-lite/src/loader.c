#include "proc.h"
#include <elf.h>
#include "fs.h"

#ifdef __ISA_AM_NATIVE__
# define Elf_Ehdr Elf64_Ehdr
# define Elf_Phdr Elf64_Phdr
#else
# define Elf_Ehdr Elf32_Ehdr
# define Elf_Phdr Elf32_Phdr
#endif

extern size_t ramdisk_read(void *buf, size_t offset, size_t len);
extern size_t ramdisk_write(const void *buf, size_t offset, size_t len);
extern size_t get_ramdisk_size();

static uintptr_t loader(PCB *pcb, const char *filename) {
  int fd = fs_open(filename, 0, 0);
  printf("fd = %d\n", fd);
  Elf_Ehdr elf;
  fs_read(fd, &elf, sizeof(elf));
  // ramdisk_read(&elf, 0, sizeof(elf));
  Elf_Phdr phtable[elf.e_phnum];
  fs_lseek(fd, elf.e_phoff, SEEK_SET);
  fs_read(fd, phtable, sizeof(phtable));
  // ramdisk_read(&phtable, elf.e_phoff, sizeof(phtable));
  for (int i = 0; i < elf.e_phnum; i++){
    Elf_Phdr ph = phtable[i];
    if (ph.p_type == PT_LOAD) {
      fs_lseek(fd, ph.p_offset, SEEK_SET);
      fs_read(fd, (void *)ph.p_vaddr, ph.p_filesz);
      // ramdisk_read((void *)ph.p_vaddr, ph.p_offset, ph.p_filesz);
      size_t len = ph.p_memsz - ph.p_filesz;
      if (len != 0)
        memset((void *)(ph.p_vaddr + ph.p_filesz), 0, len);
    }
  }
  fs_close(fd);
  return elf.e_entry;
}

/*
static uintptr_t loader(PCB *pcb, const char *filename) {
  Elf_Ehdr elf;
  ramdisk_read(&elf, 0, sizeof(elf));
  Elf_Phdr phtable[elf.e_phnum];
  ramdisk_read(&phtable, elf.e_phoff, sizeof(phtable));
  for (int i = 0; i < elf.e_phnum; i++){
    Elf_Phdr ph = phtable[i];
    if (ph.p_type == PT_LOAD) {
      ramdisk_read((void *)ph.p_vaddr, ph.p_offset, ph.p_filesz);
      size_t len = ph.p_memsz - ph.p_filesz;
      if (len != 0)
        memset((void *)(ph.p_vaddr + ph.p_filesz), 0, len);
    }
  }
  return elf.e_entry;
}
*/
void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %x", entry);
  ((void(*)())entry) ();
}

void context_kload(PCB *pcb, void *entry) {
  _Area stack;
  stack.start = pcb->stack;
  stack.end = stack.start + sizeof(pcb->stack);

  pcb->cp = _kcontext(stack, entry, NULL);
}

void context_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);

  _Area stack;
  stack.start = pcb->stack;
  stack.end = stack.start + sizeof(pcb->stack);

  pcb->cp = _ucontext(&pcb->as, stack, stack, (void *)entry, NULL);
}
