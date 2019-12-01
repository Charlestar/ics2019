#ifndef __ARCH_H__
#define __ARCH_H__

struct _Context {
  struct _AddressSpace *as;
  uintptr_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
  // uintptr_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
  
  int irq;
  uintptr_t eip, cs, eflags;
  // uintptr_t eflags, cs, eip;
};

#define GPR1 eax
#define GPR2 ebx
#define GPR3 ecx
#define GPR4 edx
#define GPRx eax

#endif
