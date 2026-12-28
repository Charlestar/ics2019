#include "nemu.h"
#include "monitor/diff-test.h"

bool isa_difftest_checkregs(CPU_state *ref_r, vaddr_t pc) {
  (void)pc;
  bool match = true;
  for (int i = 0; i < 8; i++) {
    if (ref_r->gpr[i]._32 != cpu.gpr[i]._32) {
      printf("%s: ref=0x%08x\tdut=0x%08x\n", reg_name(i, 4), ref_r->gpr[i]._32, cpu.gpr[i]._32);
      match = false;
    }
  }
  if (ref_r->pc != cpu.pc) {
    printf("eip: ref=0x%08x\tdut=0x%08x\n", ref_r->pc, cpu.pc);
    match = false;
  }
  if (!match) printf("\n");
  return match;
}

void isa_difftest_attach(void) {
  ref_difftest_memcpy_from_dut(0, guest_to_host(0), 0x7c00);
  size_t len = PMEM_SIZE - 0x100000;
  ref_difftest_memcpy_from_dut(0x100000, guest_to_host(0x100000), len);

  // Pack 6-byte IDTR descriptor (2-byte limit + 4-byte base) without struct padding
  uint8_t idtr_buf[6];
  memcpy(idtr_buf, &cpu.idtr.limit, 2);
  memcpy(idtr_buf + 2, &cpu.idtr.base, 4);
  ref_difftest_memcpy_from_dut(0x7e00, idtr_buf, sizeof(idtr_buf));

  // lidt 0x7e00
  uint8_t inst[] = {0x0f, 0x01, 0x1d, 0x00, 0x7e, 0x00, 0x00};
  ref_difftest_memcpy_from_dut(0x7e40, inst, sizeof(inst));

  CPU_state temp = cpu;
  temp.pc = 0x7e40;
  ref_difftest_setregs(&temp);
  ref_difftest_exec(1);
  ref_difftest_setregs(&cpu);
}
