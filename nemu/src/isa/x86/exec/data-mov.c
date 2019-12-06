#include "cpu/exec.h"

make_EHelper(mov) {
  operand_write(id_dest, &id_src->val);
  print_asm_template2(mov);
}

make_EHelper(push) {
  rtl_push(&id_dest->val);
  //operand_write(id_dest, &id_dest->val);
  
  print_asm_template1(push);
}

make_EHelper(pop) {
  rtl_pop(&s0);
  operand_write(id_dest, &s0);

  print_asm_template1(pop);
}

make_EHelper(pusha) {
  rtl_lr(&s0, R_ESP, 4);//id_dest->width?
  rtl_push(&cpu.eax);
  rtl_push(&cpu.ecx);
  rtl_push(&cpu.edx);
  rtl_push(&cpu.ebx);
  rtl_push(&s0);
  rtl_push(&cpu.ebp);
  rtl_push(&cpu.esi);
  rtl_push(&cpu.edi);

  print_asm("pusha");
}

make_EHelper(popa) {
  rtl_pop(&cpu.edi);
  rtl_pop(&cpu.esi);
  rtl_pop(&cpu.ebp);
  rtl_pop(&s0);
  rtl_pop(&cpu.ebx);
  rtl_pop(&cpu.edx);
  rtl_pop(&cpu.ecx);
  rtl_pop(&cpu.eax);

  print_asm("popa");
}

make_EHelper(leave) {
  rtl_lr(&cpu.esp, R_EBP, 4);
  rtl_pop(&cpu.ebp);

  print_asm("leave");
}
//cwd & cdq
make_EHelper(cltd) {
  if (decinfo.isa.is_operand_size_16) {
    rtl_lr(&s0, R_AX, 2);
    rtl_sext(&s0, &s0, 2);
    rtl_sari(&s0, &s0, 16);
    rtl_sr(R_DX, &s0, 2);
  }
  else {
    rtl_lr(&s0, R_EAX, 4);
    rtl_sari(&s0, &s0, 31);
    rtl_sr(R_EDX, &s0, 4);
  }

  print_asm(decinfo.isa.is_operand_size_16 ? "cwtd" : "cltd");///I changed the cout information from cwtl to cwtd
}
//cbw & cwde
make_EHelper(cwtl) {
  if (decinfo.isa.is_operand_size_16) {
    rtl_lr(&s0, R_AL, 1);
    rtl_sext(&s0, &s0, 1);
    rtl_andi(&s0, &s0, 0x0000ffff);
    rtl_sr(R_AX, &s0, 2);
  }
  else {
    rtl_lr(&s0, R_AX, 2);
    rtl_sext(&s0, &s0, 2);
    rtl_sr(R_EAX, &s0, 4);
  }

  print_asm(decinfo.isa.is_operand_size_16 ? "cbtw" : "cwtl");
}

make_EHelper(movsx) {
  id_dest->width = decinfo.isa.is_operand_size_16 ? 2 : 4;
  rtl_sext(&s0, &id_src->val, id_src->width);
  operand_write(id_dest, &s0);
  print_asm_template2(movsx);
}

make_EHelper(movzx) {
  id_dest->width = decinfo.isa.is_operand_size_16 ? 2 : 4;
  operand_write(id_dest, &id_src->val);
  print_asm_template2(movzx);
}

make_EHelper(lea) {
  operand_write(id_dest, &id_src->addr);
  print_asm_template2(lea);
}

make_EHelper(movs) {
  rtl_lr(&s0, R_ESI, 2);
  rtl_lr(&s1, R_EDI, 2);
  rtl_lm(&s0, &s0, id_dest->width);
  rtl_sm(&s1, &s0, id_dest->width);
  cpu.esi += id_dest->width;
  cpu.edi += id_dest->width;

  print_asm_template1(movs);
}

make_EHelper(movsb) {
  s0 = cpu.esi;
  s1 = cpu.edi;
  s0 = vaddr_read(s0, 1);
  vaddr_write(s1, s0, 1);
  /*
  rtl_lr(&s0, R_ESI, 4);
  rtl_lr(&s1, R_EDI, 4);
  rtl_lm(&s0, &s0, 1);
  rtl_sm(&s1, &s0, 1);
  */
  cpu.esi += 1;
  cpu.edi += 1;
  print_asm_template1(movsb);
}

make_EHelper(movswd) {
  int width = decinfo.isa.is_operand_size_16 ? 2 : 4;
  rtl_lr(&s0, R_ESI, 4);
  rtl_lr(&s1, R_EDI, 4);
  rtl_lm(&s0, &s0, width);
  rtl_sm(&s1, &s0, width);
  cpu.esi += width;
  cpu.edi += width;
  print_asm_template1(movswd);
}