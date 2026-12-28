#include "cpu/exec.h"
#include "cc.h"

make_EHelper(test) {
  rtl_and(&s0, &id_dest->val, &id_src->val);
  rtl_update_ZFSF(&s0, id_dest->width);

  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(test);
}

make_EHelper(and) {
  rtl_and(&s0, &id_dest->val, &id_src->val);
  operand_write(id_dest, &s0);

  rtl_update_ZFSF(&s0, id_dest->width);
  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(and);
}

make_EHelper(xor) {
  rtl_xor(&s0, &id_dest->val, &id_src->val);
  operand_write(id_dest, &s0);

  rtl_update_ZFSF(&s0, id_dest->width);
  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(xor);
}

make_EHelper(or) {
  rtl_or(&s0, &id_dest->val, &id_src->val);
  operand_write(id_dest, &s0);
  
  rtl_update_ZFSF(&s0, id_dest->width);
  rtl_xor(&s0, &s0, &s0);
  rtl_set_CF(&s0);
  rtl_set_OF(&s0);

  print_asm_template2(or);
}

make_EHelper(sar) {
  rtlreg_t count = id_src->val & 0x1fu;
  if (count != 0) {
    rtl_sext(&s1, &id_dest->val, id_dest->width);
    rtl_sar(&s0, &s1, &count);
    operand_write(id_dest, &s0);
    rtl_update_ZFSF(&s0, id_dest->width);
    rtlreg_t cf = (s1 >> (count - 1)) & 1u;
    rtl_set_CF(&cf);
    if (count == 1) {
      rtlreg_t zero = 0;
      rtl_set_OF(&zero);
    }
  }

  print_asm_template2(sar);
}

make_EHelper(shl) {
  rtlreg_t count = id_src->val & 0x1fu;
  if (count != 0) {
    rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
    rtlreg_t src = id_dest->val & mask;
    rtl_shl(&s0, &src, &count);
    rtl_and(&s0, &s0, &mask);
    operand_write(id_dest, &s0);
    rtl_update_ZFSF(&s0, id_dest->width);
    uint32_t bits = id_dest->width * 8;
    if (count <= bits) {
      rtlreg_t cf = (src >> (bits - count)) & 1u;
      rtl_set_CF(&cf);
      if (count == 1) {
        rtlreg_t msb;
        rtl_msb(&msb, &s0, id_dest->width);
        msb ^= cf;
        rtl_set_OF(&msb);
      }
    }
  }

  print_asm_template2(shl);
}

make_EHelper(shr) {
  rtlreg_t count = id_src->val & 0x1fu;
  if (count != 0) {
    rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
    rtlreg_t src = id_dest->val & mask;
    rtl_shr(&s0, &src, &count);
    operand_write(id_dest, &s0);
    rtl_update_ZFSF(&s0, id_dest->width);
    rtlreg_t cf = (src >> (count - 1)) & 1u;
    rtl_set_CF(&cf);
    if (count == 1) {
      rtlreg_t msb;
      rtl_msb(&msb, &src, id_dest->width);
      rtl_set_OF(&msb);
    }
  }

  print_asm_template2(shr);
}

make_EHelper(shld) {
  uint32_t count = id_src->val & 0x1fu;
  uint32_t bits = id_dest->width * 8;
  if (count != 0) {
    rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
    rtlreg_t dst = id_dest->val & mask;
    rtlreg_t src2 = id_src2->val & mask;
    if (count < bits) {
      s0 = ((dst << count) | (src2 >> (bits - count))) & mask;
      rtlreg_t cf = (dst >> (bits - count)) & 1u;
      rtl_set_CF(&cf);
    } else if (count == bits) {
      s0 = src2;
      rtlreg_t cf = dst & 1u;
      rtl_set_CF(&cf);
    } else {
      // 16-bit operand with count in [17, 31]
      s0 = ((src2 << (count - bits)) | (dst >> (2 * bits - count))) & mask;
    }
    operand_write(id_dest, &s0);
    rtl_update_ZFSF(&s0, id_dest->width);
  }

  print_asm_template3(shld);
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

make_EHelper(ror) {
  uint32_t bits = id_dest->width * 8;
  uint32_t raw_cnt = id_src->val & 0x1fu;
  if (raw_cnt != 0) {
    uint32_t count = raw_cnt % bits;
    rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
    rtlreg_t val = id_dest->val & mask;
    if (count != 0) {
      val = ((val >> count) | (val << (bits - count))) & mask;
    }
    operand_write(id_dest, &val);

    rtl_msb(&s0, &val, id_dest->width);
    rtl_set_CF(&s0);
    if (raw_cnt == 1) {
      s1 = (val >> (bits - 2)) & 1u;
      s1 ^= s0;
      rtl_set_OF(&s1);
    }
  }

  print_asm_template2(ror);
}

make_EHelper(rol) {
  uint32_t bits = id_dest->width * 8;
  uint32_t raw_cnt = id_src->val & 0x1fu;
  if (raw_cnt != 0) {
    uint32_t count = raw_cnt % bits;
    rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
    rtlreg_t val = id_dest->val & mask;
    if (count != 0) {
      val = ((val << count) | (val >> (bits - count))) & mask;
    }
    operand_write(id_dest, &val);

    s0 = val & 1u;
    rtl_set_CF(&s0);
    if (raw_cnt == 1) {
      rtl_msb(&s1, &val, id_dest->width);
      s1 ^= s0;
      rtl_set_OF(&s1);
    }
  }

  print_asm_template2(rol);
}

make_EHelper(rcr) {
  uint32_t bits = id_dest->width * 8;
  uint32_t raw_cnt = id_src->val & 0x1fu;
  uint32_t count = (id_dest->width == 4) ? raw_cnt : (raw_cnt % (bits + 1));
  if (count != 0) {
    rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
    rtlreg_t val = id_dest->val & mask;
    for (; count > 0; count--) {
      rtl_get_CF(&s0);
      s1 = val & 1u;
      rtl_set_CF(&s1);
      val = (val >> 1) | (s0 << (bits - 1));
    }
    operand_write(id_dest, &val);

    if (raw_cnt == 1) {
      rtl_msb(&s0, &val, id_dest->width);
      s1 = (val >> (bits - 2)) & 1u;
      s0 ^= s1;
      rtl_set_OF(&s0);
    }
  }

  print_asm_template2(rcr);
}

make_EHelper(rcl) {
  uint32_t bits = id_dest->width * 8;
  uint32_t raw_cnt = id_src->val & 0x1fu;
  uint32_t count = (id_dest->width == 4) ? raw_cnt : (raw_cnt % (bits + 1));
  if (count != 0) {
    rtlreg_t mask = 0xffffffffu >> ((4 - id_dest->width) * 8);
    rtlreg_t val = id_dest->val & mask;
    for (; count > 0; count--) {
      rtl_get_CF(&s0);
      rtl_msb(&s1, &val, id_dest->width);
      rtl_set_CF(&s1);
      val = ((val << 1) | s0) & mask;
    }
    operand_write(id_dest, &val);

    if (raw_cnt == 1) {
      rtl_get_CF(&s1);
      rtl_msb(&s0, &val, id_dest->width);
      s0 ^= s1;
      rtl_set_OF(&s0);
    }
  }

  print_asm_template2(rcl);
}