#include <am.h>
#include <nemu.h>

extern char _heap_start;
extern char _heap_end;
int main(const char *args);
//
//指示堆的起始和末尾
_Area _heap = {
  .start = &_heap_start,
  .end = &_heap_end,
};
//输出一个字符
void _putc(char ch) {
  outb(SERIAL_PORT, ch);
}
//结束程序运行
void _halt(int code) {
  nemu_trap(code);

  // should not reach here
  while (1);
}
//初始化
void _trm_init() {
	extern const char _start;
	const char *mainargs = (const char *)((uintptr_t)&_start - 0x100000);
	int ret = main(mainargs);
	_halt(ret);
}
