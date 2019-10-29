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
  return 0;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  return 0;
}

#endif
