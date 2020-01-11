#ifndef __ARCH_H__
#define __ARCH_H__

struct _Context {
  struct _AddressSpace *as;
  uintptr_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
  
  int irq;
  uintptr_t eip, cs;
  union {
		struct {
			uint32_t CF : 1;
			uint32_t non0 : 1;
			uint32_t PF : 1;
			uint32_t non1 : 1;
			uint32_t AF : 1;
			uint32_t non2 : 1;
			uint32_t ZF : 1;
			uint32_t SF : 1;
			uint32_t TF : 1;
			uint32_t IF : 1;
			uint32_t DF : 1;
			uint32_t OF : 1;
			uint32_t OLIP : 2;
			uint32_t NT : 1;
			uint32_t non3 : 1;
			uint32_t RF : 1;
			uint32_t VM : 1;
			uint32_t non4 : 14;
		};
		uint32_t val;
	} eflags;
};

#define GPR1 eax
#define GPR2 ebx
#define GPR3 ecx
#define GPR4 edx
#define GPRx eax

#endif
