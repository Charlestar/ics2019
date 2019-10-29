#include "klib.h"
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
  /*
  va_list arg;
  va_start(arg, fmt);
  while (*fmt != '\0'){
    char ret = *fmt;
    if (ret == '%'){
      fmt++;
      switch(*fmt){
        case 's':
                char *tmp = va_arg(arg, char *);
                while (*tmp){
                    putchar(*tmp);
                    tmp++;
                }
                break;
        case 'd':
        case 'i':
                int32_t val = va_arg(arg, int32_t);
                while(val){
                  char ch = 
                }


      }
    }
  }
  */
 return 0;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  return 0;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list arg;
  int val, cnum = 0;
  char buf[32];
  char *s = NULL, *lsb = buf, *msb = buf;
  char *res = out;

  va_start(arg, fmt);
  while (*fmt != '\0'){
    if (*fmt == '%'){
      fmt++;
      switch(*fmt){
        case 's':
                s = va_arg(arg, char *);
                while (*s != '\0'){
                    *out = *s;
                    s++;
                    out++;
                    cnum++;
                }
                break;
        case 'd':
        case 'i':
                val = va_arg(arg, int);
                while(val != 0){
                  *msb = '0' + (val % 10);
                  val /= 10;
                  msb++;
                }
                while(msb != lsb){
                  *out = *msb;
                  msb--;
                  out++;
                  cnum++;
                }
                break;
        default: return -1;
      }
      fmt++;
    }
    else{
      *out = *fmt;
      out++;
      fmt++;
      cnum++;
    }
  }
  *out = '\0';
  out = res;
  va_end(arg);
  return cnum;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  return 0;
}

#endif
