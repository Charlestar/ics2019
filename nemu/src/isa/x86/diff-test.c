#include "nemu.h"
#include "monitor/diff-test.h"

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
}
