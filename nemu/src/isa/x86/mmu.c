#include "nemu.h"
#include "isa/mmu.h"

paddr_t page_translate(vaddr_t addr, bool is_write) {
  uint32_t pdir_addr = (cpu.cr3.PDBR << 12) + (PDX(addr) * sizeof(PDE));
  PDE pdir;
  pdir.val = paddr_read(pdir_addr, sizeof(PDE));
  if (!pdir.present)
    assert(pdir.present == 1);
  uint32_t pte_addr = PDE_ADDR(pdir.val) + PTX(addr) * sizeof(PTE);
  PTE pte;
  pte.val = paddr_read(pte_addr, sizeof(PTE));
  if (!pte.present)
    assert(pte.present == 1);
  uint32_t inpage_off = OFF(addr);
  return PTE_ADDR(pte.val) + inpage_off;
}

uint32_t isa_vaddr_read(vaddr_t addr, int len) {
  if (cpu.cr0.PG == 0){
    return paddr_read(addr, len);
  }
  else {
    if (CROSS_PGBOUND(addr, len)) {
      uint32_t llen = (0xfff + 1) - (addr & 0xfff);
      uint32_t hlen = len - llen;
      paddr_t lpa = page_translate(addr, false);
      paddr_t hpa = page_translate(addr + llen, false);
      return paddr_read(lpa, llen) + (paddr_read(hpa, hlen) << (llen * 8));
    }
    else {
      paddr_t paddr = page_translate(addr, false);
      return paddr_read(paddr, len);
    }
  }
}

void isa_vaddr_write(vaddr_t addr, uint32_t data, int len) {
  if (cpu.cr0.PG == 0) {
    paddr_write(addr, data, len);
  }
  else {
    if (CROSS_PGBOUND(addr, len)) {
      uint32_t llen = (0xfff + 1) - (addr & 0xfff);
      uint32_t hlen = len - llen;
      paddr_t lpa = page_translate(addr, true);
      paddr_t hpa = page_translate(addr + llen, true);
      paddr_write(lpa, data & (0xffffffff >> (32 - 8 * llen)), llen);
      paddr_write(hpa, data >> (8 * llen), hlen);
    }
    else{
      paddr_t paddr = page_translate(addr, true);
      paddr_write(paddr, data, len);
    }
  }
}
