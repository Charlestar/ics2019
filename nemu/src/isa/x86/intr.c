#include "rtl/rtl.h"

void raise_intr(uint32_t NO, vaddr_t ret_addr) {
  /* TODO: Trigger an interrupt/exception with ``NO''.
   * That is, use ``NO'' to index the IDT.
   */
  rtl_push(&cpu.eflags.val);
  rtl_push(&cpu.cs);
  rtl_push(&ret_addr);
  uint32_t p = cpu.idtr.base + NO * 8;
  rtl_j(vaddr_read(p, 2) + (vaddr_read(p + 6, 2) << 16));
}

bool isa_query_intr(void) {
  return false;
}
