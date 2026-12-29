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
  fs_read(fd, &elf, sizeof(elf));
  Elf_Phdr phtable[elf.e_phnum];
  fs_lseek(fd, elf.e_phoff, SEEK_SET);
  fs_read(fd, phtable, sizeof(phtable));

  if (pcb != NULL) {
    pcb->max_brk = 0;
  }

#ifdef HAS_VME
  uintptr_t last_va_page = (uintptr_t)-1;
  uint8_t *last_pa = NULL;
#endif

  for (int i = 0; i < elf.e_phnum; i++) {
    Elf_Phdr ph = phtable[i];
    if (ph.p_type != PT_LOAD || ph.p_memsz == 0) {
      continue;
    }
    fs_lseek(fd, ph.p_offset, SEEK_SET);

#ifdef HAS_VME
    if (pcb != NULL) {
      uintptr_t va = ph.p_vaddr;
      size_t filesz_rem = ph.p_filesz;
      size_t memsz_rem = ph.p_memsz;

      while (memsz_rem > 0) {
        uintptr_t va_page = PGROUNDDOWN(va);
        size_t page_off = va & PGMASK;
        size_t chunk = PGSIZE - page_off;
        if (chunk > memsz_rem) {
          chunk = memsz_rem;
        }

        uint8_t *pa;
        if (va_page == last_va_page && last_pa != NULL) {
          pa = last_pa;
        } else {
          pa = (uint8_t *)new_page(1);
          memset(pa, 0, PGSIZE);
          _map(&pcb->as, (void *)va_page, pa, 0x1);
          last_va_page = va_page;
          last_pa = pa;
        }

        if (filesz_rem > 0) {
          size_t to_read = chunk < filesz_rem ? chunk : filesz_rem;
          fs_read(fd, pa + page_off, to_read);
          filesz_rem -= to_read;
          if (chunk > to_read) {
            memset(pa + page_off + to_read, 0, chunk - to_read);
          }
        } else {
          memset(pa + page_off, 0, chunk);
        }

        va += chunk;
        memsz_rem -= chunk;
      }

      uintptr_t seg_end = PGROUNDUP(ph.p_vaddr + ph.p_memsz);
      if (seg_end > pcb->max_brk) {
        pcb->max_brk = seg_end;
      }
      continue;
    }
#endif

    fs_read(fd, (void *)ph.p_vaddr, ph.p_filesz);
    if (ph.p_memsz > ph.p_filesz) {
      memset((void *)(ph.p_vaddr + ph.p_filesz), 0, ph.p_memsz - ph.p_filesz);
    }
  }

  fs_close(fd);
  return elf.e_entry;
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
