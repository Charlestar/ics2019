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

static uintptr_t loader(PCB *pcb, const char *filename) {
  int fd = fs_open(filename, 0, 0);
  Elf_Ehdr elf;
  fs_read(fd, (void *)&elf, sizeof(elf));
  Elf_Phdr phtable[elf.e_phnum];
  fs_lseek(fd, elf.e_phoff, SEEK_SET);
  fs_read(fd, (void *)phtable, sizeof(phtable));
  for (int i = 0; i < elf.e_phnum; i++){
    Elf_Phdr ph = phtable[i];
    if (ph.p_type == PT_LOAD) {
      fs_lseek(fd, ph.p_offset, SEEK_SET);
      /*
      fs_read(fd, (void *)ph.p_vaddr, ph.p_filesz);
      size_t len = ph.p_memsz - ph.p_filesz;
      if (len != 0)
        memset((void *)(ph.p_vaddr + ph.p_filesz), 0, len);
      */
      size_t length = 0;
      void *va = (void *)ph.p_vaddr;
      void *pa = NULL;
      while (length + PGSIZE < ph.p_filesz) {
        pa = new_page(1);
        _map(&pcb->as, va + length, pa, 0x1);
        fs_read(fd, pa, PGSIZE);
        length += PGSIZE;
      }
      
      pa = new_page(1);
      _map(&(pcb->as), va + length, pa, 0x1);
      fs_read(fd, pa, ph.p_filesz - length);
      length += PGSIZE;

      int len = ph.p_memsz - ph.p_filesz;
      if (len > 0) {
        if (ph.p_memsz <= length){
          memset((void *)(pa + (ph.p_filesz - (length - PGSIZE))), 0, len);
        }
        else {
          memset((void *)(pa + ph.p_filesz - (length - PGSIZE)), 0, length - ph.p_filesz);
          while (length + PGSIZE < ph.p_memsz) {
            pa = new_page(1);
            _map(&pcb->as, (void *)(ph.p_vaddr + length), pa, 0x1);
            memset(pa, 0, PGSIZE);
            length += PGSIZE;
          }
          pa = new_page(1);
          _map(&pcb->as, (void *)(ph.p_vaddr + length), pa, 0x1);
          memset(pa, 0, ph.p_memsz - length);
          length += PGSIZE;
        }
      }
      if (ph.p_vaddr + length > pcb->max_brk){
        pcb->max_brk = ph.p_vaddr + length;
      }
    }
  }
  fs_close(fd);
  return elf.e_entry;
  /*
  int fd = fs_open(filename, 0, 0);
  Elf_Ehdr elf;
  fs_read(fd, &elf, sizeof(elf));
  Elf_Phdr phtable[elf.e_phnum];
  fs_lseek(fd, elf.e_phoff, SEEK_SET);
  fs_read(fd, phtable, sizeof(phtable));
  for (int i = 0; i < elf.e_phnum; i++){
    Elf_Phdr ph = phtable[i];
    if (ph.p_type == PT_LOAD) {
      fs_lseek(fd, ph.p_offset, SEEK_SET);
      fs_read(fd, (void *)ph.p_vaddr, ph.p_filesz);
      size_t len = ph.p_memsz - ph.p_filesz;
      if (len != 0)
        memset((void *)(ph.p_vaddr + ph.p_filesz), 0, len);
    }
  }
  fs_close(fd);
  return elf.e_entry;
  */
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %x", entry);
  ((void(*)())entry) ();
}

void context_kload(PCB *pcb, void *entry) {
  _protect(&pcb->as);
  _Area stack;
  stack.start = pcb->stack;
  stack.end = stack.start + sizeof(pcb->stack);

  pcb->cp = _kcontext(stack, entry, NULL);
}

void context_uload(PCB *pcb, const char *filename) {
  _protect(&pcb->as);// 创建地址空间
  uintptr_t entry = loader(pcb, filename);

  _Area stack;
  stack.start = pcb->stack;
  stack.end = stack.start + sizeof(pcb->stack);

  pcb->cp = _ucontext(&pcb->as, stack, stack, (void *)entry, NULL);
}
