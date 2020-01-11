#include "proc.h"

#define MAX_NR_PROC 4

extern void naive_uload(PCB *pcb, const char *filename);
extern void context_kload(PCB *pcb, void *entry);
extern void context_uload(PCB *pcb, const char *filename);

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;   // 记录当前正在运行哪一个进程
int fg_pcb = 1;

void switch_boot_pcb() {
  current = &pcb_boot;
}

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite for the %dth time!", j);
    j ++;
    _yield();
  }
}

void init_proc() {
  //context_kload(&pcb[0], (void *)hello_fun);
  //context_uload(&pcb[1], "/bin/dummy");
  
  Log("Initializing processes...");

  // load program here
  context_uload(&pcb[0], "/bin/hello");
  context_uload(&pcb[1], "/bin/pal");
  context_uload(&pcb[2], "/bin/pal");
  context_uload(&pcb[3], "/bin/pal");
  //为了初始化current指针
  switch_boot_pcb();
}

static uint32_t schedule_time = 0;

// 进程调度，返回将要调度的进程上下文
_Context* schedule(_Context *prev) {
  // save the context pointer
  current->cp = prev;
  
  // always select pcb[0] as the new process
  // current = &pcb[0];
  // current = (current == &pcb[0] ? &pcb[1] : &pcb[0]);
  if ((schedule_time & 0xfff) == 0xfff) {
    current = &pcb[0];
  }
  else {
    current = &pcb[fg_pcb];
  }
  schedule_time++;
  // then return the new context
  return current->cp;
}
