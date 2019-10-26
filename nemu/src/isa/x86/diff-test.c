#include "nemu.h"
#include "monitor/diff-test.h"

bool isa_difftest_checkregs(CPU_state *ref_r, vaddr_t pc) {
  int i;
  for(i = 0; i < 8; i++){
    if((*ref_r).gpr[i]._16 != cpu.gpr[i]._16)
      return false;
  }
  return true;
}

void isa_difftest_attach(void) {
}
