#include "rtl/rtl.h"
#define IRQ_TIMER 32          // for x86

void raise_intr(uint32_t NO, vaddr_t ret_addr) {
  /* Trigger an interrupt/exception with ``NO''.
   * That is, use ``NO'' to index the IDT.
   */
  Assert(cpu.idtr.limit == 0 || NO * 8 + 7 <= cpu.idtr.limit,
      "IDT index %u exceeds limit 0x%x", NO, cpu.idtr.limit);
  rtl_push(&cpu.eflags.val);
  cpu.eflags.IF = 0;
  rtl_push(&cpu.cs);
  rtl_push(&ret_addr);
  uint32_t p = cpu.idtr.base + NO * 8;
  uint32_t lo = vaddr_read(p, 2);
  uint32_t hi = vaddr_read(p + 6, 2);
  rtl_j(lo | (hi << 16));
}

bool isa_query_intr(void) {
  if (cpu.eflags.IF && cpu.INTR) {
    cpu.INTR = false;
    raise_intr(IRQ_TIMER, cpu.pc);
    return true;
  }
  return false;
}
