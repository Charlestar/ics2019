#include "klib.h"
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
  char buf[100];
  char* out = buf;
  int res;
  res = sprintf(out, fmt);
  int i;
  for (i = 0; out[i] != '\0'; i++)
    _putc(out[i]);
 return res;
 /*
 va_list arg;
  char buf[100];//may be overflow
  char* out = buf;

  va_start(arg, fmt);
  int cnum = vsprintf(out, fmt, arg);
  int i;
  for (i = 0; out[i] != '\0'; i++)
    _putc(out[i]);
  va_end(arg);
  return cnum;
  */
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  int val, cnum = 0, i = 0;
  char num_buf[32];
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
            val = va_arg(ap, int);
            while (val != 0){
              num_buf[++i] = '0' + (val % 10);
              val /= 10;
            }
            while (i != 0)
              out[cnum++] = num_buf[i--];
            break;
          }
          default: return -1;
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
