#include "common.h"
#include "syscall.h"
#include "fs.h"

uintptr_t sys_yield(void);
uintptr_t sys_write(uintptr_t a[]);

_Context* do_syscall(_Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;   // type
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;

  switch (a[0]) {
    case SYS_exit: _halt(a[1]); break;
    case SYS_yield: c->GPRx = sys_yield(); break;
    case SYS_open: c->GPRx = fs_open((char*)a[1], (int)a[2], (int)a[3]); break;
    case SYS_read: c->GPRx = fs_read((int)a[1], (void*)a[2], (size_t)a[3]); break;
    case SYS_write: c->GPRx = sys_write(a); break;
    case SYS_close: c->GPRx = fs_close((int)a[1]); break;
    case SYS_lseek: c->GPRx = fs_lseek((int)a[1], (size_t)a[2], (int)a[3]); break;
    case SYS_brk: c->GPRx = 0; break;
    default: panic("Unhandled syscall ID = %d", a[0]);
  }

  return c;
}

uintptr_t sys_yield(void){
  _yield();
  return 0;
}

uintptr_t sys_write(uintptr_t a[]){
  uintptr_t i = 0;
  if (a[1] == 1 || a[1] == 2){
    char *buf = (char *) a[2];
    for(;i < a[3]; i++){
      _putc(*buf++);
    }
  }
  return i;
}