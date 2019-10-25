#ifndef __X86_RTL_H__
#define __X86_RTL_H__

#include "rtl/rtl.h"

/* RTL pseudo instructions */

static inline void rtl_lr(rtlreg_t* dest, int r, int width) {
  switch (width) {
    case 4: rtl_mv(dest, &reg_l(r)); return;
    case 1: rtl_host_lm(dest, &reg_b(r), 1); return;
    case 2: rtl_host_lm(dest, &reg_w(r), 2); return;
    default: assert(0);
  }
}

static inline void rtl_sr(int r, const rtlreg_t* src1, int width) {
  switch (width) {
    case 4: rtl_mv(&reg_l(r), src1); return;
    case 1: rtl_host_sm(&reg_b(r), src1, 1); return;
    case 2: rtl_host_sm(&reg_w(r), src1, 2); return;
    default: assert(0);
  }
}

static inline void rtl_push(const rtlreg_t* src1) {
  // esp <- esp - 4
  // M[esp] <- src1
  rtl_subi(&cpu.esp, &cpu.esp, 4);
  rtl_sm(&cpu.esp, src1, 4);
}

static inline void rtl_pop(rtlreg_t* dest) {
  // dest <- M[esp]
  // esp <- esp + 4
  rtl_lm(dest, &cpu.esp, 4);
  rtl_addi(&cpu.esp, &cpu.esp, 4);
}

static inline void rtl_is_overflow(rtlreg_t* dest,
    const rtlreg_t* res, const rtlreg_t* src1, const rtlreg_t* src2, int width) {
  rtl_shri(&t0, src1, 8*width-1);
  rtl_shri(&t1, src2, 8*width-1);
  rtl_xor(&t1, &t0, &t1);
  rtl_xori(&t1, &t1, 0x1);
  //rtl_not(&t1, &t1);
  //rtl_andi(&t1, &t1, 0x1);

  rtl_xori(&t0, &t0, (*res)>>(8*width-1));

  rtl_and(&t0, &t0, &t1);
  rtl_mv(dest, &t0);
/*
  rtl_shri(&t0, &t0, 31);
  if(t0){
    rtl_not(&t0, &t0);
    rtl_mv(dest, &t0);
    return;
  }
//t1中存储两同符号数的符号，t0中存结果符号
  rtl_shli(&t0, res, 8*(width-1));
  rtl_xor(&t0, &t0, &t1);
  rtl_shri(&t0, &t0, 31);
  if(t0){
    rtl_mv(dest, &t0);
    return;
  }
  rtl_not(&t0, &t0);
  rtl_mv(dest, &t0);
*/
}
static inline void rtl_is_sub_overflow(rtlreg_t* dest,
    const rtlreg_t* res, const rtlreg_t* src1, const rtlreg_t* src2, int width) {
  // dest <- is_overflow(src1 - src2)
  rtl_not(&t1, src2);
  if (width != 4) {
    rtl_andi(&t1, &t1, 0xffffffffu >> ((4 - width) * 8));
  }
  rtl_is_overflow(dest, res, src1, &t1, width);
}

static inline void rtl_is_sub_carry(rtlreg_t* dest,
    const rtlreg_t* res, const rtlreg_t* src1) {
  // dest <- is_carry(src1 - src2)
  t0 = (res > src1);
  rtl_mv(dest, &t0);
}

static inline void rtl_is_add_overflow(rtlreg_t* dest,
    const rtlreg_t* res, const rtlreg_t* src1, const rtlreg_t* src2, int width) {
  // dest <- is_overflow(src1 + src2)
  rtl_is_overflow(dest, res, src1, src2, width);
}

static inline void rtl_is_add_carry(rtlreg_t* dest,
    const rtlreg_t* res, const rtlreg_t* src1) {
  // dest <- is_carry(src1 + src2)
  t0 = (res < src1);
  rtl_mv(dest, &t0);
}

#define make_rtl_setget_eflags(f) \
  static inline void concat(rtl_set_, f) (const rtlreg_t* src) { \
    cpu.eflags.f = *src; \
  } \
  static inline void concat(rtl_get_, f) (rtlreg_t* dest) { \
    rtl_li(dest, cpu.eflags.f); \
  }

make_rtl_setget_eflags(CF)
make_rtl_setget_eflags(OF)
make_rtl_setget_eflags(ZF)
make_rtl_setget_eflags(SF)

static inline void rtl_update_ZF(const rtlreg_t* result, int width) {
  // eflags.ZF <- is_zero(result[width * 8 - 1 .. 0])
  if(result) t0 = 0;
  else t0 = 1;
  rtl_set_ZF(&t0);
}

static inline void rtl_update_SF(const rtlreg_t* result, int width) {
  // eflags.SF <- is_sign(result[width * 8 - 1 .. 0])
  rtl_shri(&t0, result, 8*width-1);
  rtl_set_SF(&t0);
}

static inline void rtl_update_ZFSF(const rtlreg_t* result, int width) {
  rtl_update_ZF(result, width);
  rtl_update_SF(result, width);
}

#endif
