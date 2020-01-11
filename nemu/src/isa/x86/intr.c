#include "rtl/rtl.h"
#define IRQ_TIMER 32          // for x86

void raise_intr(uint32_t NO, vaddr_t ret_addr) {
  /* TODO: Trigger an interrupt/exception with ``NO''.
   * That is, use ``NO'' to index the IDT.
   */
  rtl_push(&cpu.eflags.val);
  rtl_push(&cpu.cs);
  rtl_push(&ret_addr);
  cpu.eflags.IF = 0;
  uint32_t p = cpu.idtr.base + NO * 8;
  rtl_j(vaddr_read(p, 2) + (vaddr_read(p + 6, 2) << 16));
}

bool isa_query_intr(void) {
  if (cpu.eflags.IF && cpu.INTR) {
    cpu.INTR = false;
    raise_intr(IRQ_TIMER, cpu.pc);
    return true;
  }
  return false;
}
