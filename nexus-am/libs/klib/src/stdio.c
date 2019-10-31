#include "klib.h"
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
  va_list arg;
  char buf[65536];//may be overflow
  va_start(arg, fmt);

  int cnum = vsprintf(buf, fmt, arg);
  for (int i = 0; buf[i] != '\0'; i++)
    _putc(buf[i]);
  
  va_end(arg);
  return cnum;
}
//符号需要在外面进行处理，这里只传递进绝对值
char* num2str(int val, int base, char* out, int* cnum){
  char buf[32];
  int i = 0;
  while (val != 0){
    buf[++i] = '0' + (val % base);
    val /= base;
  }
  while (i != 0)
    out[(*cnum)++] = buf[i--];
  return out;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  int val, cnum = 0; //i = 0;
  //char num_buf[32];
  char *s = NULL;

  while (*fmt != '\0'){
    switch(*fmt){
      case '%':{
        fmt++;
        switch(*fmt){
          case 's':{
            s = va_arg(ap, char*);
            while (*s != '\0')
              out[cnum++] = *s++;
            break;
          }
          case 'i':
          case 'd':{
            /*
            val = va_arg(ap, int);
            while (val != 0){
              num_buf[++i] = '0' + (val % 10);
              val /= 10;
            }
            while (i != 0)
              out[cnum++] = num_buf[i--];
            break;
            */
            val = va_arg(ap, int);
            num2str(val, 10, out, &cnum);
            break;
          }
          default: out[cnum++] = *fmt;
        }
        break;
      }
      default: out[cnum++] = *fmt;
    }
    fmt++;
  }
  out[cnum] = '\0';
  va_end(ap);
  return cnum;
}
//我应该在哪va_end()?
int sprintf(char *out, const char *fmt, ...) {
  va_list arg;
  va_start(arg, fmt);
  int cnum = 0;
  cnum = vsprintf(out, fmt, arg);
  va_end(arg);
  return cnum;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  return 0;
}

#endif
