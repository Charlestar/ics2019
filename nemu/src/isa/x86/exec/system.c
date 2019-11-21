#include "cpu/exec.h"

extern void raise_intr(uint32_t NO, vaddr_t ret_addr);

make_EHelper(lidt) {
  s0 = vaddr_read(id_dest->addr, 2) & 0xffff;
  cpu.idtr.limit = s0;
  s1 = vaddr_read(id_dest->addr + 2, 2) & 0xffff;
  if (id_dest->width == 2){
    s1 += (vaddr_read(id_dest->addr + 4, 1) << 16);
  }
  else{
    s1 += (vaddr_read(id_dest->addr + 4, 2) << 16);
  }
  
  cpu.idtr.base = s1;

  print_asm_template1(lidt);
}

make_EHelper(mov_r2cr) {
  TODO();

  print_asm("movl %%%s,%%cr%d", reg_name(id_src->reg, 4), id_dest->reg);
}

make_EHelper(mov_cr2r) {
  TODO();

  print_asm("movl %%cr%d,%%%s", id_src->reg, reg_name(id_dest->reg, 4));

  difftest_skip_ref();
}

make_EHelper(int) {
  raise_intr(id_dest->val, cpu.pc);

  print_asm("int %s", id_dest->str);

  difftest_skip_dut(1, 2);
}

make_EHelper(iret) {
  rtl_pop(&cpu.pc);
  rtl_pop(&cpu.cs);
  rtl_pop(&cpu.eflags.val);
  rtl_j(cpu.pc);

  print_asm("iret");
}

uint32_t pio_read_l(ioaddr_t);
uint32_t pio_read_w(ioaddr_t);
uint32_t pio_read_b(ioaddr_t);
void pio_write_l(ioaddr_t, uint32_t);
void pio_write_w(ioaddr_t, uint32_t);
void pio_write_b(ioaddr_t, uint32_t);

make_EHelper(in) {
  switch(id_dest->width){
    case 1: s0 = pio_read_b(id_src->val); break;
    case 2: s0 = pio_read_w(id_src->val); break;
    case 4: s0 = pio_read_l(id_src->val); break;
    default: assert(0);
  }
  operand_write(id_dest, &s0);

  print_asm_template2(in);
}

make_EHelper(out) {
  switch(id_src->width){
    case 1: pio_write_b(id_dest->val, reg_b(R_AL)); break;
    case 2: pio_write_w(id_dest->val, reg_w(R_AX)); break;
    case 4: pio_write_l(id_dest->val, reg_l(R_EAX)); break;
    default: assert(0);
  }

  print_asm_template2(out);
}
