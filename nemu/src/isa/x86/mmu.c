#include "nemu.h"

typedef uint32_t PTE;
typedef uint32_t PDE;
#define PGSHFT         12      // log2(PGSIZE)
#define PTXSHFT        12      // Offset of PTX in a linear address
#define PDXSHFT        22      // Offset of PDX in a linear address
#define PDX(va)          (((uint32_t)(va) >> PDXSHFT) & 0x3ff)
#define PTX(va)          (((uint32_t)(va) >> PTXSHFT) & 0x3ff)
#define OFF(va)          ((uint32_t)(va) & 0xfff)
#define ROUNDUP(a, sz)   ((((uintptr_t)a)+(sz)-1) & ~((sz)-1))
#define ROUNDDOWN(a, sz) ((((uintptr_t)a)) & ~((sz)-1))
#define PTE_ADDR(pte)    ((uint32_t)(pte) & ~0xfff)
#define PDE_ADDR(pdir)   ((uint32_t)(pdir) & ~0xfff)
#define PGADDR(d, t, o)  ((uint32_t)((d) << PDXSHFT | (t) << PTXSHFT | (o)))

#define CROSS_PGBOUND(addr,len) ((addr&0xfff)+len-1>0xfff)
#define VALID(entry) ((entry&0x1)==0x1)

paddr_t page_translate(vaddr_t addr) {
  uint32_t pdir_addr = (cpu.cr3.PDBR << 12) + (PDX(addr) * sizeof(PDE));
  PDE pdir = paddr_read(pdir_addr, sizeof(PDE));
  if (!VALID(pdir))
    assert(0);
  uint32_t pte_addr = PDE_ADDR(pdir) + PTX(addr) * sizeof(PTE);
  PTE pte = paddr_read(pte_addr, 4);
  if (!VALID(pte))
    assert(0);
  uint32_t inpage_off = OFF(addr);
  return PTE_ADDR(pte) + inpage_off;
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
