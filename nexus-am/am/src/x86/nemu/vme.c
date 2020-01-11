#include <am.h>
#include <x86.h>
#include <nemu.h>

#define PG_ALIGN __attribute((aligned(PGSIZE)))
#define VALID(entry) ((entry & 0x1) == 0x1)

static PDE kpdirs[NR_PDE] PG_ALIGN = {};
static PTE kptabs[(PMEM_SIZE + MMIO_SIZE) / PGSIZE] PG_ALIGN = {};
static void* (*pgalloc_usr)(size_t) = NULL;
static void (*pgfree_usr)(void*) = NULL;
static int vme_enable = 0;

static _Area segments[] = {      // Kernel memory mappings
  {.start = (void*)0,          .end = (void*)PMEM_SIZE},
  {.start = (void*)MMIO_BASE,  .end = (void*)(MMIO_BASE + MMIO_SIZE)}
};

#define NR_KSEG_MAP (sizeof(segments) / sizeof(segments[0]))

int _vme_init(void* (*pgalloc_f)(size_t), void (*pgfree_f)(void*)) {
  pgalloc_usr = pgalloc_f;
  pgfree_usr = pgfree_f;

  int i;

  // make all PDEs invalid
  for (i = 0; i < NR_PDE; i ++) {
    kpdirs[i] = 0;
  }

  PTE *ptab = kptabs;
  for (i = 0; i < NR_KSEG_MAP; i ++) {
    uint32_t pdir_idx = (uintptr_t)segments[i].start / (PGSIZE * NR_PTE);
    uint32_t pdir_idx_end = (uintptr_t)segments[i].end / (PGSIZE * NR_PTE);
    for (; pdir_idx < pdir_idx_end; pdir_idx ++) {
      // fill PDE
      kpdirs[pdir_idx] = (uintptr_t)ptab | PTE_P;

      // fill PTE
      PTE pte = PGADDR(pdir_idx, 0, 0) | PTE_P;
      PTE pte_end = PGADDR(pdir_idx + 1, 0, 0) | PTE_P;
      for (; pte < pte_end; pte += PGSIZE) {
        *ptab = pte;
        ptab ++;
      }
    }
  }

  set_cr3(kpdirs);
  set_cr0(get_cr0() | CR0_PG);
  vme_enable = 1;

  return 0;
}
// 用于创建一个默认的地址空间
int _protect(_AddressSpace *as) {
  PDE *updir = (PDE*)(pgalloc_usr(1));
  as->ptr = updir;
  // map kernel space
  for (int i = 0; i < NR_PDE; i ++) {
    updir[i] = kpdirs[i];
  }

  return 0;
}
// 用于销毁指定的地址空间
void _unprotect(_AddressSpace *as) {
}

static _AddressSpace *cur_as = NULL;
void __am_get_cur_as(_Context *c) {
  c->as = cur_as;
}

void __am_switch(_Context *c) {
  if (vme_enable) {
    set_cr3(c->as->ptr);
    cur_as = c->as;
  }
}
// 将地址空间as中虚拟地址va所在的虚拟页, 以prot的权限映射到pa所在的物理页.
// 当prot中的present位为0时, 表示让va的映射无效.
int _map(_AddressSpace *as, void *va, void *pa, int prot) {
  if(VALID(prot)) {
    PDE* pdir_table = as->ptr;
    uint32_t vaddr = (uint32_t) va;
    uint32_t pdir_index = PDX(vaddr);
    uint32_t pte_index = PTX(vaddr);
    if (!VALID(pdir_table[pdir_index])) {
      pdir_table[pdir_index] = (uint32_t)pgalloc_usr(1) | PTE_P;
    }
    PTE* pte = (PTE*)(PDE_ADDR(pdir_table[pdir_index]));
    pte[pte_index] = PTE_ADDR(pa) | PTE_P;
  }
  return 0;
}

_Context *_ucontext(_AddressSpace *as, _Area ustack, _Area kstack, void *entry, void *args) {
  ustack.end -= 32;
  for (int i = 0; i < 32; i++) {
    ((char*)ustack.end)[i] = 0;
  }

  _Context *c = (_Context *)ustack.end - 1;
  ustack.end += 32;
  
  c->as = as;
  c->cs = 8;
  c->eip = (uintptr_t)entry;
  // 设置正确中断状态, 使得将来返回到用户进程后CPU处于开中断状态
  c->eflags.IF = 1;
  return c;
}
