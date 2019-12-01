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
  // printf("%d\n%d\n%d\n", elf.e_phnum, elf.e_phentsize, elf.e_phoff);
  size_t phoff = elf.e_phoff;
  for (int i = 0; i < elf.e_phnum; i++){
    Elf_Phdr ph;
    ramdisk_read(&ph, phoff, elf.e_phentsize);// (elf.e_phoff + (i * elf.e_phentsize)), elf.e_phentsize);
    if (ph.p_type == PT_LOAD){
      size_t zero = 0;
      memcpy(&ph.p_vaddr, &zero, ph.p_memsz);
      ramdisk_read(&ph.p_vaddr, ph.p_offset, ph.p_filesz);
      // printf("%s", "f**k");
    }
    phoff += elf.e_phentsize;
  }
  return 0;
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
