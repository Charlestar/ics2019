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
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  return 0;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list arg;
  int val, cnum = 0, i = 0;
  char buf[32];
  char *s = NULL;

  va_start(arg, fmt);
  while (*fmt != '\0'){
    if (*fmt == '%'){
      fmt++;
      switch(*fmt){
        case 's':
                s = va_arg(arg, char *);
                while (*s != '\0')
                  out[cnum++] = *s++;
                break;
        case 'd':
                val = va_arg(arg, int);
                while(val != 0){
                  buf[++i] = '0' + (val % 10);
                  val /= 10;
                }
                while(i != 0)
                  out[cnum++] = buf[i--];
                break;
        default: return -1;
      }
    }
    else
      out[cnum++] = *fmt;
    fmt++;
  }
  out[cnum] = '\0';
  va_end(arg);
  return cnum;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  return 0;
}

#endif
