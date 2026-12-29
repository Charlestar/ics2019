#include "klib.h"

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  if (s == NULL) {
    return 0;
  }
  size_t num = 0;
  while (s[num] != '\0') {
    num++;
  }
  return num;
}

char *strcpy(char *dst, const char *src) {
  size_t i;
  for (i = 0; src[i] != '\0'; i++) {
    dst[i] = src[i];
  }
  dst[i] = '\0';
  return dst;
}

char *strncpy(char *dst, const char *src, size_t n) {
  size_t i;
  for (i = 0; i < n && src[i] != '\0'; i++) {
    dst[i] = src[i];
  }
  for (; i < n; i++) {
    dst[i] = '\0';
  }
  return dst;
}

char *strcat(char *dst, const char *src) {
  if (dst == NULL) return NULL;
  if (src == NULL) return dst;
  size_t dst_len = strlen(dst);
  size_t i;
  for (i = 0; src[i] != '\0'; i++) {
    dst[dst_len + i] = src[i];
  }
  dst[dst_len + i] = '\0';
  return dst;
}

int strcmp(const char *s1, const char *s2) {
  const unsigned char *p1 = (const unsigned char *)s1;
  const unsigned char *p2 = (const unsigned char *)s2;
  while (*p1 == *p2) {
    if (*p1 == '\0') return 0;
    p1++;
    p2++;
  }
  return (*p1 > *p2) ? 1 : -1;
}

int strncmp(const char *s1, const char *s2, size_t n) {
  const unsigned char *p1 = (const unsigned char *)s1;
  const unsigned char *p2 = (const unsigned char *)s2;
  for (size_t i = 0; i < n; i++) {
    if (p1[i] != p2[i]) {
      return (p1[i] > p2[i]) ? 1 : -1;
    }
    if (p1[i] == '\0') {
      return 0;
    }
  }
  return 0;
}

void *memset(void *v, int c, size_t n) {
  unsigned char *p = (unsigned char *)v;
  for (size_t i = 0; i < n; i++) {
    p[i] = (unsigned char)c;
  }
  return v;
}

void *memcpy(void *out, const void *in, size_t n) {
  unsigned char *c_out = (unsigned char *)out;
  const unsigned char *c_in = (const unsigned char *)in;
  for (size_t i = 0; i < n; i++) {
    c_out[i] = c_in[i];
  }
  return out;
}

void *memmove(void *dst, const void *src, size_t n) {
  unsigned char *d = (unsigned char *)dst;
  const unsigned char *s = (const unsigned char *)src;
  if (d < s) {
    for (size_t i = 0; i < n; i++) {
      d[i] = s[i];
    }
  } else if (d > s) {
    for (size_t i = n; i > 0; i--) {
      d[i - 1] = s[i - 1];
    }
  }
  return dst;
}

int memcmp(const void *s1, const void *s2, size_t n) {
  const unsigned char *p1 = (const unsigned char *)s1;
  const unsigned char *p2 = (const unsigned char *)s2;
  for (size_t i = 0; i < n; i++) {
    if (p1[i] != p2[i]) {
      return (p1[i] > p2[i]) ? 1 : -1;
    }
  }
  return 0;
}

#endif
