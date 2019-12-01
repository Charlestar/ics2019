#include "proc.h"
#include <elf.h>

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
  Elf_Ehdr elf;
  ramdisk_read(&elf, 0, sizeof(elf));
  Elf_Phdr phtable[elf.e_phnum];
  ramdisk_read(&phtable, elf.e_phoff, sizeof(phtable));
  for (int i = 0; i < elf.e_phnum; i++){
    if (phtable[i].p_type == PT_LOAD) {
      ramdisk_read((void *)phtable[i].p_vaddr, phtable[i].p_offset, phtable[i].p_filesz);
      size_t len = phtable[i].p_memsz - phtable[i].p_filesz;
      if (len != 0)
        memset((void *)(phtable[i].p_vaddr + phtable[i].p_filesz), 0, len);
    }
    /*

    Elf_Phdr ph;
    ramdisk_read(&ph, (elf.e_phoff + (i * elf.e_phentsize)), elf.e_phentsize);
    if (ph.p_type == PT_LOAD){
      memset((void*)ph.p_vaddr, 0, ph.p_memsz);
      ramdisk_read((void*)ph.p_vaddr, ph.p_offset, ph.p_filesz);
    }
    */
  }
  return elf.e_entry;
}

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
