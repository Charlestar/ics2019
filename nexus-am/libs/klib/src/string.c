#include "klib.h"

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  if(s == NULL) return -1;
  size_t num = 0;
  while(*s != '\0'){
    s++;
    num++;
  }
  return num;
}

char *strcpy(char* dst,const char* src) {
  size_t i;
  for (i = 0; src[i] != '\0'; i++)
    dst[i] = src[i];
  dst[i] = '\0';

  return dst;
  /*
  if(dst == NULL || src == NULL){
    return NULL;
  }
  else{
    char* res = dst;
    while(*src != '\0'){
      *dst++ = *src++;
    }
    *dst = '\0';
    return res;
  }
  */
}

char* strncpy(char* dst, const char* src, size_t n) {
  size_t i;
  for (i = 0; i < n && src[i] != '\0'; i++)
    dst[i] = src[i];
  for (; i < n; i++)
    dst[i] = '\0';

  return dst;
  /*
  if(dst == NULL || src == NULL){
    return NULL;
  }
  else{
    char* res = dst;
    size_t num = 1;
    while(*src != '\0' && num <= n){
      *dst++ = *src++;
      num++;
    }
    while(num <= n){
      *dst++ = '\0';
      num++;
    }
    return res;
  }
  */
}

char* strcat(char* dst, const char* src) {
  size_t dst_len = strlen(dst);
  size_t i;

  for (i = 0; src[i] != '\0'; i++)
    dst[dst_len + i] = src[i];
  dst[dst_len + i] = '\0';

  return dst;
  /*
  if(dst == NULL){
    return NULL;
  }
  else if(src == NULL){
    return dst;
  }
  else{
    char* res = dst;
    while(*dst != '\0'){
      dst++;
    }
    while(*src != '\0'){
      *dst++ = *src++;
    }
    *dst = '\0';
    return res;
  }
  */
}

int strcmp(const char* s1, const char* s2) {
  assert((s1 != NULL) && (s2 != NULL));
  while (*s1 == *s2){
    if (*s1 == '\0') return 0;
    s1++;
    s2++;
  }
  if (*s1 > *s2) return 1;
  else return -1;
}

int strncmp(const char* s1, const char* s2, size_t n) {
  //assert((s1 != NULL) && (s2 != NULL));
  size_t num = 1;
  while((*s1 == *s2) && (num <= n)){
    if(*s1 == '\0') return 0;
    s1++;
    s2++;
    num++;
  }
  if (num > n) return 0;
  return *(unsigned char*)s1 - *(unsigned char*)s2;
}

void* memset(void* v,int c,size_t n) {
  /*
  if (v == NULL || n < 0) return NULL;
  char* c_v = (char*)v;
  size_t num = 1;
  while(num <= n){
    _putc(*c_v);
    *c_v++ = (char)c;
    num++;
  }
  return v;
  */
  char *_v = (char*)v;
  assert (*_v != '\0');
  for(; n > 0; n--)
    *_v++ = c;
  return v;
}

void* memcpy(void* out, const void* in, size_t n) {
  //assert((out != NULL) && (in != NULL));
  char* c_out = (char*)out;
  char* c_in = (char*)in;
  size_t num = 1;
  while(num <= n){
    _putc(*c_out);
    *c_out++ = *c_in++;
    num++;
  }
  return out;
}

int memcmp(const void* s1, const void* s2, size_t n){
  //assert((s1 != NULL) && (s2 != NULL));
  char* c_s1 = (char*)s1;
  char* c_s2 = (char*)s2;
  size_t num = 1;
  while(*c_s1 == *c_s2 && num <= n){
    if(*c_s1 == '\0') return 0;
    c_s1++;
    c_s2++;
    num++;
  }
  if (num > n) return 0;
  return *(unsigned char*)c_s1 - *(unsigned char*)c_s2;
}

#endif
