#include "cpu/exec.h"

make_EHelper(add) {
  // s0 = dest + src
  rtl_add(&s0, &id_dest->val, &id_src->val);

  operand_write(id_dest, &s0);

  if (id_dest->width != 4) {
    rtl_andi(&s0, &s0, 0xffffffffu >> ((4 - id_dest->width) * 8));
  }

  rtl_update_ZFSF(&s0, id_dest->width);

  // update CF
  rtl_is_add_carry(&s1, &s0, &id_dest->val);
  rtl_set_CF(&s1);

  // update OF
  rtl_is_add_overflow(&s1, &s0, &id_dest->val, &id_src->val, id_dest->width);
  rtl_set_OF(&s1);

  print_asm_template2(add);
}

make_EHelper(sub) {
  // s0 = dest - src
  rtl_sub(&s0, &id_dest->val, &id_src->val);

  operand_write(id_dest, &s0);

  if (id_dest->width != 4) {
    rtl_andi(&s0, &s0, 0xffffffffu >> ((4 - id_dest->width) * 8));
  }

  rtl_update_ZFSF(&s0, id_dest->width);

  // update CF
  rtl_is_sub_carry(&s1, &s0, &id_dest->val);
  rtl_set_CF(&s1);

  // update OF
  rtl_is_sub_overflow(&s1, &s0, &id_dest->val, &id_src->val, id_dest->width);
  rtl_set_OF(&s1);
  
  print_asm_template2(sub);
}

make_EHelper(cmp) {
  rtl_sub(&s0, &id_dest->val, &id_src->val);
  
  if (id_dest->width != 4) {
    rtl_andi(&s0, &s0, 0xffffffffu >> ((4 - id_dest->width) * 8));
  }

  rtl_update_ZFSF(&s0, id_dest->width);

  // update CF
  rtl_is_sub_carry(&s1, &s0, &id_dest->val);
  rtl_set_CF(&s1);

  // update OF
  rtl_is_sub_overflow(&s1, &s0, &id_dest->val, &id_src->val, id_dest->width);
  rtl_set_OF(&s1);

  print_asm_template2(cmp);
}

make_EHelper(inc) {
  ///i'm not sure wether i need to store in s0 or id_dest->val
  rtl_addi(&s0, &id_dest->val, 0x1);
  operand_write(id_dest, &s0);

  rtl_update_ZFSF(&s0, id_dest->width);

  // update OF
  s1 = 0x1;
  rtl_is_add_overflow(&s1, &s0, &id_dest->val, &s1, id_dest->width);
  rtl_set_OF(&s1);

  print_asm_template1(inc);
}

make_EHelper(dec) {
  rtl_subi(&s0, &id_dest->val, 0x1);
  operand_write(id_dest, &s0);

  rtl_update_ZFSF(&s0, id_dest->width);

  // update OF
  s1 = 0x1;
  rtl_is_sub_overflow(&s1, &s0, &id_dest->val, &s1, id_dest->width);
  rtl_set_OF(&s1);

  print_asm_template1(dec);
}

make_EHelper(neg) {
  rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
  rtlreg_t src = id_dest->val & mask;
  rtl_setrelopi(RELOP_NE, &s0, &src, 0x0);
  rtl_set_CF(&s0);

  rtlreg_t zero = 0;
  rtl_sub(&s1, &zero, &src);
  rtl_and(&s1, &s1, &mask);
  operand_write(id_dest, &s1);

  rtl_update_ZFSF(&s1, id_dest->width);

  rtl_is_sub_overflow(&s0, &s1, &zero, &src, id_dest->width);
  rtl_set_OF(&s0);

  print_asm_template1(neg);
}

make_EHelper(adc) {
  rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
  rtlreg_t cf;
  rtl_get_CF(&cf);

  // s0 = (dest + src) & mask
  rtl_add(&s0, &id_dest->val, &id_src->val);
  rtl_and(&s0, &s0, &mask);
  // s1 = (s0 + CF) & mask
  rtl_add(&s1, &s0, &cf);
  rtl_and(&s1, &s1, &mask);

  operand_write(id_dest, &s1);

  rtl_update_ZFSF(&s1, id_dest->width);

  // update OF using final result s1 before modifying flags
  rtl_is_add_overflow(&t0, &s1, &id_dest->val, &id_src->val, id_dest->width);
  rtl_set_OF(&t0);

  // update CF
  rtl_is_add_carry(&t0, &s0, &id_dest->val);
  rtl_is_add_carry(&t1, &s1, &s0);
  rtl_or(&t0, &t0, &t1);
  rtl_set_CF(&t0);

  print_asm_template2(adc);
}

make_EHelper(sbb) {
  rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
  rtlreg_t cf;
  rtl_get_CF(&cf);

  // s0 = (dest - src) & mask
  rtl_sub(&s0, &id_dest->val, &id_src->val);
  rtl_and(&s0, &s0, &mask);
  // s1 = (s0 - CF) & mask
  rtl_sub(&s1, &s0, &cf);
  rtl_and(&s1, &s1, &mask);

  operand_write(id_dest, &s1);

  rtl_update_ZFSF(&s1, id_dest->width);

  // update OF using final result s1 before modifying flags
  rtl_is_sub_overflow(&t0, &s1, &id_dest->val, &id_src->val, id_dest->width);
  rtl_set_OF(&t0);

  // update CF
  rtl_is_sub_carry(&t0, &s0, &id_dest->val);
  rtl_is_sub_carry(&t1, &s1, &s0);
  rtl_or(&t0, &t0, &t1);
  rtl_set_CF(&t0);

  print_asm_template2(sbb);
}

make_EHelper(mul) {
  rtl_lr(&s0, R_EAX, id_dest->width);
  rtl_mul_lo(&s1, &id_dest->val, &s0);

  switch (id_dest->width) {
    case 1:
      rtl_sr(R_AX, &s1, 2);
      break;
    case 2:
      rtl_sr(R_AX, &s1, 2);
      rtl_shri(&s1, &s1, 16);
      rtl_sr(R_DX, &s1, 2);
      break;
    case 4:
      rtl_mul_hi(&s0, &id_dest->val, &s0);
      rtl_sr(R_EDX, &s0, 4);
      rtl_sr(R_EAX, &s1, 4);
      break;
    default: assert(0);
  }

  print_asm_template1(mul);
}

// imul with one operand
make_EHelper(imul1) {
  rtl_lr(&s0, R_EAX, id_dest->width);
  rtl_sext(&s0, &s0, id_dest->width);
  rtlreg_t src;
  rtl_sext(&src, &id_dest->val, id_dest->width);
  rtl_imul_lo(&s1, &src, &s0);

  switch (id_dest->width) {
    case 1:
      rtl_sr(R_AX, &s1, 2);
      break;
    case 2:
      rtl_sr(R_AX, &s1, 2);
      rtl_shri(&s1, &s1, 16);
      rtl_sr(R_DX, &s1, 2);
      break;
    case 4:
      rtl_imul_hi(&s0, &src, &s0);
      rtl_sr(R_EDX, &s0, 4);
      rtl_sr(R_EAX, &s1, 4);
      break;
    default: assert(0);
  }

  print_asm_template1(imul);
}

// imul with two operands
make_EHelper(imul2) {
  rtl_sext(&s0, &id_src->val, id_src->width);
  rtl_sext(&s1, &id_dest->val, id_dest->width);

  rtl_imul_lo(&s0, &s1, &s0);
  operand_write(id_dest, &s0);

  print_asm_template2(imul);
}

// imul with three operands
make_EHelper(imul3) {
  rtl_sext(&s0, &id_src->val, id_src->width);
  rtl_sext(&s1, &id_src2->val, id_src2->width);

  rtl_imul_lo(&s0, &s1, &s0);
  operand_write(id_dest, &s0);

  print_asm_template3(imul);
}

make_EHelper(div) {
  switch (id_dest->width) {
    case 1:
      rtl_lr(&s0, R_AX, 2);
      rtl_div_q(&s1, &s0, &id_dest->val);
      rtl_sr(R_AL, &s1, 1);
      rtl_div_r(&s1, &s0, &id_dest->val);
      rtl_sr(R_AH, &s1, 1);
      break;
    case 2:
      rtl_lr(&s0, R_AX, 2);
      rtl_lr(&s1, R_DX, 2);
      rtl_shli(&s1, &s1, 16);
      rtl_or(&s0, &s0, &s1);
      rtl_div_q(&s1, &s0, &id_dest->val);
      rtl_sr(R_AX, &s1, 2);
      rtl_div_r(&s1, &s0, &id_dest->val);
      rtl_sr(R_DX, &s1, 2);
      break;
    case 4:
      rtl_lr(&s0, R_EAX, 4);
      rtl_lr(&s1, R_EDX, 4);
      rtl_div64_q(&cpu.eax, &s1, &s0, &id_dest->val);
      rtl_div64_r(&cpu.edx, &s1, &s0, &id_dest->val);
      break;
    default: assert(0);
  }

  print_asm_template1(div);
}

make_EHelper(idiv) {
  switch (id_dest->width) {
    case 1: {
      rtlreg_t divisor;
      rtl_lr(&s0, R_AX, 2);
      rtl_sext(&s0, &s0, 2);
      rtl_sext(&divisor, &id_dest->val, 1);
      rtl_idiv_q(&s1, &s0, &divisor);
      rtl_sr(R_AL, &s1, 1);
      rtl_idiv_r(&s1, &s0, &divisor);
      rtl_sr(R_AH, &s1, 1);
      break;
    }
    case 2: {
      rtlreg_t divisor;
      rtl_lr(&s0, R_AX, 2);
      rtl_lr(&s1, R_DX, 2);
      rtl_shli(&s1, &s1, 16);
      rtl_or(&s0, &s0, &s1);
      rtl_sext(&divisor, &id_dest->val, 2);
      rtl_idiv_q(&s1, &s0, &divisor);
      rtl_sr(R_AX, &s1, 2);
      rtl_idiv_r(&s1, &s0, &divisor);
      rtl_sr(R_DX, &s1, 2);
      break;
    }
    case 4:
      rtl_lr(&s0, R_EAX, 4);
      rtl_lr(&s1, R_EDX, 4);
      rtl_idiv64_q(&cpu.eax, &s1, &s0, &id_dest->val);
      rtl_idiv64_r(&cpu.edx, &s1, &s0, &id_dest->val);
      break;
    default: assert(0);
  }

  print_asm_template1(idiv);
}
