#include "klib.h"
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

typedef void (*emit_fn)(void *ctx, char ch);

typedef struct {
  char *out;
  size_t limit;
  size_t count;
} BufCtx;

static void emit_buf(void *ctx, char ch) {
  BufCtx *b = (BufCtx *)ctx;
  if (b->limit > 0 && b->count + 1 < b->limit) {
    b->out[b->count] = ch;
  }
  b->count++;
}

static void emit_putc(void *ctx, char ch) {
  size_t *count = (size_t *)ctx;
  _putc(ch);
  (*count)++;
}

static void emit_repeat(emit_fn emit, void *ctx, char ch, int n) {
  for (int i = 0; i < n; i++) {
    emit(ctx, ch);
  }
}

static void emit_str_len(emit_fn emit, void *ctx, const char *s, int len) {
  for (int i = 0; i < len; i++) {
    emit(ctx, s[i]);
  }
}

static void format_uint(emit_fn emit, void *ctx, unsigned long val, int base,
                        int uppercase, int minwidth, int zero_pad,
                        int left_align, const char *prefix) {
  const char *digits = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
  char buf[32];
  int len = 0;

  if (val == 0) {
    buf[len++] = '0';
  } else {
    while (val != 0) {
      buf[len++] = digits[val % (unsigned long)base];
      val /= (unsigned long)base;
    }
  }

  int prefix_len = prefix ? (int)strlen(prefix) : 0;
  int pad = minwidth - (len + prefix_len);
  if (pad < 0) pad = 0;

  if (!left_align && !zero_pad) {
    emit_repeat(emit, ctx, ' ', pad);
  }
  if (prefix_len > 0) {
    emit_str_len(emit, ctx, prefix, prefix_len);
  }
  if (!left_align && zero_pad) {
    emit_repeat(emit, ctx, '0', pad);
  }
  while (len > 0) {
    emit(ctx, buf[--len]);
  }
  if (left_align) {
    emit_repeat(emit, ctx, ' ', pad);
  }
}

static void format_core(emit_fn emit, void *ctx, const char *fmt, va_list ap) {
  while (*fmt != '\0') {
    if (*fmt != '%') {
      emit(ctx, *fmt++);
      continue;
    }
    fmt++; // skip '%'

    // Parse flags
    int left_align = 0;
    int zero_pad = 0;
    int alt_form = 0;
    while (*fmt == '-' || *fmt == '0' || *fmt == '#' || *fmt == ' ') {
      if (*fmt == '-') left_align = 1;
      else if (*fmt == '0') zero_pad = 1;
      else if (*fmt == '#') alt_form = 1;
      fmt++;
    }
    if (left_align) zero_pad = 0;

    // Parse width
    int minwidth = 0;
    while (*fmt >= '0' && *fmt <= '9') {
      minwidth = minwidth * 10 + (*fmt - '0');
      fmt++;
    }

    // Parse optional length modifier
    int is_long = 0;
    if (*fmt == 'l' || *fmt == 'z') {
      is_long = 1;
      fmt++;
      if (*fmt == 'l') fmt++;
    }

    if (*fmt == '\0') break;

    switch (*fmt) {
      case '%':
        emit(ctx, '%');
        break;
      case 'c': {
        char ch = (char)va_arg(ap, int);
        int pad = minwidth > 1 ? minwidth - 1 : 0;
        if (!left_align) emit_repeat(emit, ctx, ' ', pad);
        emit(ctx, ch);
        if (left_align) emit_repeat(emit, ctx, ' ', pad);
        break;
      }
      case 's': {
        const char *s = va_arg(ap, const char *);
        if (s == NULL) s = "(null)";
        int slen = (int)strlen(s);
        int pad = minwidth > slen ? minwidth - slen : 0;
        if (!left_align) emit_repeat(emit, ctx, ' ', pad);
        emit_str_len(emit, ctx, s, slen);
        if (left_align) emit_repeat(emit, ctx, ' ', pad);
        break;
      }
      case 'd':
      case 'i': {
        long sval = is_long ? va_arg(ap, long) : (long)va_arg(ap, int);
        unsigned long uval;
        const char *sign = NULL;
        if (sval < 0) {
          sign = "-";
          uval = (unsigned long)(-(sval + 1)) + 1ul;
        } else {
          uval = (unsigned long)sval;
        }
        format_uint(emit, ctx, uval, 10, 0, minwidth, zero_pad, left_align, sign);
        break;
      }
      case 'u': {
        unsigned long uval = is_long ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned int);
        format_uint(emit, ctx, uval, 10, 0, minwidth, zero_pad, left_align, NULL);
        break;
      }
      case 'o': {
        unsigned long uval = is_long ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned int);
        const char *pfx = (alt_form && uval != 0) ? "0" : NULL;
        format_uint(emit, ctx, uval, 8, 0, minwidth, zero_pad, left_align, pfx);
        break;
      }
      case 'x':
      case 'X': {
        int upper = (*fmt == 'X');
        unsigned long uval = is_long ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned int);
        const char *pfx = (alt_form && uval != 0) ? (upper ? "0X" : "0x") : NULL;
        format_uint(emit, ctx, uval, 16, upper, minwidth, zero_pad, left_align, pfx);
        break;
      }
      case 'p': {
        uintptr_t pval = (uintptr_t)va_arg(ap, void *);
        int pwidth = (int)(sizeof(uintptr_t) * 2) + 2;
        if (minwidth > pwidth) pwidth = minwidth;
        format_uint(emit, ctx, (unsigned long)pval, 16, 0, pwidth, 1, left_align, "0x");
        break;
      }
      default:
        emit(ctx, '%');
        emit(ctx, *fmt);
        break;
    }
    fmt++;
  }
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  BufCtx ctx = { .out = out, .limit = n, .count = 0 };
  format_core(emit_buf, &ctx, fmt, ap);
  if (n > 0) {
    size_t term = ctx.count < n - 1 ? ctx.count : n - 1;
    out[term] = '\0';
  }
  return (int)ctx.count;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  return vsnprintf(out, (size_t)-1, fmt, ap);
}

int printf(const char *fmt, ...) {
  va_list ap;
  size_t count = 0;
  va_start(ap, fmt);
  format_core(emit_putc, &count, fmt, ap);
  va_end(ap);
  return (int)count;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int ret = vsprintf(out, fmt, ap);
  va_end(ap);
  return ret;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int ret = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return ret;
}

#endif
