#include "cpu/exec.h"

extern void raise_intr(uint32_t NO, vaddr_t ret_addr);

make_EHelper(lidt) {
  s0 = vaddr_read(id_dest->addr, 2) & 0xffff;
  cpu.idtr.limit = s0;
  s1 = vaddr_read(id_dest->addr + 2, 4);
  if (id_dest->width == 2){
    rtl_andi(&s1, &s1, 0x00ffffff);
  }
  cpu.idtr.base = s1;

  print_asm_template1(lidt);
}

make_EHelper(mov_r2cr) {
  switch(id_dest->reg) {
    case 0: rtl_lr(&cpu.cr0.val, id_src->reg, 4); break;
    case 3: rtl_lr(&cpu.cr3.val, id_src->reg, 4); break;
    default: panic("Wrong Control Register!!\n"); break;
  }

  print_asm("movl %%%s,%%cr%d", reg_name(id_src->reg, 4), id_dest->reg);
}

make_EHelper(mov_cr2r) {
  switch (id_src->reg) {
    case 0: rtl_sr(id_dest->reg, &cpu.cr0.val, 4); break;
    case 3: rtl_sr(id_dest->reg, &cpu.cr3.val, 4); break;
    default: panic("Wrong Control Register: cr%d", id_src->reg); break;
  }

  print_asm("movl %%cr%d,%%%s", id_src->reg, reg_name(id_dest->reg, 4));

  difftest_skip_ref();
}

make_EHelper(int) {
  raise_intr(id_dest->val, decinfo.seq_pc);

  print_asm("int %s", id_dest->str);

  difftest_skip_dut(1, 2);
}

make_EHelper(int3) {
  raise_intr(3, decinfo.seq_pc);

  print_asm("int3");

  difftest_skip_dut(1, 2);
}

make_EHelper(iret) {
  rtl_pop(&decinfo.jmp_pc);
  rtl_pop(&cpu.cs);
  rtl_pop(&cpu.eflags.val);
  rtl_j(decinfo.jmp_pc);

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
  switch (id_src->width) {
    case 1: pio_write_b(id_dest->val, id_src->val); break;
    case 2: pio_write_w(id_dest->val, id_src->val); break;
    case 4: pio_write_l(id_dest->val, id_src->val); break;
    default: assert(0);
  }

  print_asm_template2(out);
}
