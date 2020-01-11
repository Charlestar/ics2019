#include "nemu.h"
#include "isa/mmu.h"

paddr_t page_translate(vaddr_t addr) {
  uint32_t pdir_addr = (cpu.cr3.PDBR << 12) + (PDX(addr) * sizeof(PDE));
  printf("%x\n",cpu.cr3.PDBR);
  PDE pdir;
  pdir.val = paddr_read(pdir_addr, sizeof(PDE));
  if (!pdir.present)
    assert(0);
  uint32_t pte_addr = PDE_ADDR(pdir.val) + PTX(addr) * sizeof(PTE);
  PTE pte;
  pte.val = paddr_read(pte_addr, 4);
  if (!pte.present)
    assert(0);
  uint32_t inpage_off = OFF(addr);
  return PTE_ADDR(pte.val) + inpage_off;
}

uint32_t isa_vaddr_read(vaddr_t addr, int len) {
  if (cpu.cr0.PG == 0)
    return paddr_read(addr, len);
  if (CROSS_PGBOUND(addr, len)) {
    assert(0);
  }
  else {
    paddr_t paddr = page_translate(addr);
    return paddr_read(paddr, len);
  }
}

void isa_vaddr_write(vaddr_t addr, uint32_t data, int len) {
  if (cpu.cr0.PG == 0)
    return paddr_write(addr, data, len);
  if (CROSS_PGBOUND(addr, len)) {
    assert(0);
  }
  else {
    paddr_t paddr = page_translate(addr);
    paddr_write(paddr, data, len);
  }
}
