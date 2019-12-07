#include "nemu.h"
#include "monitor/diff-test.h"

extern void difftest_memcpy_from_dut(paddr_t dest, void *src, size_t n);
extern bool gdb_memcpy_to_qemu(uint32_t, void *, int);

bool isa_difftest_checkregs(CPU_state *ref_r, vaddr_t pc) {
  int i;
  bool FLAG = true;
  for(i = 0; i < 8; i++){
    if(ref_r->gpr[i]._32 != cpu.gpr[i]._32){
      printf("%s: ref_r:%x\tcpu:%x\n",reg_name(i, 4), ref_r->gpr[i]._32, cpu.gpr[i]._32);
      FLAG = false;
    }
  }
  if(!FLAG) printf("\n");
  return FLAG;
}

void isa_difftest_attach(void) {
  ref_difftest_memcpy_from_dut(0, guest_to_host(0), 0x7c00);
  int len = PMEM_SIZE - 0x100000;
  ref_difftest_memcpy_from_dut(0x100000, guest_to_host(0x100000), len);
}
