#include "cpu/exec.h"
#include "cc.h"

make_EHelper(test) {
  rtl_and(&s0, &id_dest->val, &id_src->val);

  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(test);
}

make_EHelper(and) {
  rtl_and(&s0, &id_dest->val, &id_src->val);
  operand_write(id_dest, &s0);

  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(and);
}

make_EHelper(xor) {
  rtl_xor(&s0, &id_dest->val, &id_src->val);
  operand_write(id_dest, &s0);

  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(xor);
}

make_EHelper(or) {
  rtl_or(&s0, &id_dest->val, &id_src->val);
  operand_write(id_dest, &s0);
  
  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(or);
}

make_EHelper(sar) {
  rtl_li(&s0, id_src->val);
  rtl_li(&s1, id_dest->val);
  assert(s0 >= 0);
  while (s0 != 0){
    rtl_sari(&s1, &s1, 1);
    rtl_subi(&s0, &s0, 1);
  }
  operand_write(id_dest, &s1);
  // unnecessary to update CF and OF in NEMU

  print_asm_template2(sar);
}

make_EHelper(shl) {
  rtl_li(&s0, id_src->val);
  rtl_li(&s1, id_dest->val);
  assert(s0 >= 0);
  while (s0 != 0){
    rtl_shli(&s1, &s1, 1);
    rtl_subi(&s0, &s0, 1);
  }
  operand_write(id_dest, &s1);
  // unnecessary to update CF and OF in NEMU

  print_asm_template2(shl);
}

make_EHelper(shr) {
  rtl_li(&s0, id_src->val);
  rtl_li(&s1, id_dest->val);
  assert(s0 >= 0);
  while (s0 != 0){
    rtl_shri(&s1, &s1, 1);
    rtl_subi(&s0, &s0, 1);
  }
  operand_write(id_dest, &s1);
  // unnecessary to update CF and OF in NEMU

  print_asm_template2(shr);
}

make_EHelper(setcc) {
  uint32_t cc = decinfo.opcode & 0xf;

  rtl_setcc(&s0, cc);
  operand_write(id_dest, &s0);

  print_asm("set%s %s", get_cc_name(cc), id_dest->str);
}

make_EHelper(not) {
  rtl_not(&s0, &id_dest->val);
  operand_write(id_dest, &s0);

  print_asm_template1(not);
}
