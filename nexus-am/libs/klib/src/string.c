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
  //assert(dst != NULL && src != NULL);
  //if(dst == NULL || src == NULL)
  //  return NULL;
  size_t i;
  for (i = 0; src[i] != '\0'; i++)
    dst[i] = src[i];
  dst[i] = '\0';

  return dst;
}

char* strncpy(char* dst, const char* src, size_t n) {
  //assert(dst != NULL && src != NULL && n >= 0);
  //if(dst == NULL || src == NULL)
  //  return NULL;
  size_t i;
  for (i = 0; i < n && src[i] != '\0'; i++)
    dst[i] = src[i];
  for (; i < n; i++)
    dst[i] = '\0';

  return dst;
}

char* strcat(char* dst, const char* src) {
  if (dst == NULL) return NULL;
  if (src == NULL) return dst;
  size_t dst_len = strlen(dst);
  size_t i;

  for (i = 0; src[i] != '\0'; i++)
    dst[dst_len + i] = src[i];
  dst[dst_len + i] = '\0';

  return dst;
}

int strcmp(const char* s1, const char* s2) {
  //assert((s1 != NULL) && (s2 != NULL));
  while (*s1 == *s2){
    if (*s1 == '\0') return 0;
    else {
      s1++;
      s2++;
    }
  }
  if (*s1 > *s2) return 1;
  else return -1;
}

int strncmp(const char* s1, const char* s2, size_t n) {
  //assert((s1 != NULL) && (s2 != NULL));
  size_t i;
  for (i = 0; i < n && s1[i] == s2[i]; i++){
    if (s1[i] == '\0') return 0;
  }
  if (i >= n) return 0;
  if (s1[i] > s2[i]) return 1;
  else return -1;
}

void* memset(void* v,int c,size_t n) {
  //assert((v != NULL) && (n >= 0));
  //if (v == NULL || n < 0) return NULL;
  char *_v = (char*)v;
  for(; n > 0; n--)
    *_v++ = c;
  return v;
}

void* memcpy(void* out, const void* in, size_t n) {
  //assert((out != NULL) && (in != NULL));
  char* c_out = (char*)out;
  char* c_in = (char*)in;
  size_t i;
  for (i = 0; i < n; i++)
    c_out[i] = c_in[i];
  return out;
}

int memcmp(const void* s1, const void* s2, size_t n){
  //assert((s1 != NULL) && (s2 != NULL));
  char* c_s1 = (char*)s1;
  char* c_s2 = (char*)s2;
  size_t i;
  for (i = 0; i < n && c_s1[i] == c_s2[i]; i++){
    if (c_s1[i] == '\0') return 0;
  }
  if (i >= n) return 0;
  if (c_s1[i] > c_s2[i]) return 1;
  else return -1;
}

#endif
