#include "common.h"
#include <amdev.h>

size_t serial_write(const void *buf, size_t offset, size_t len) {
  (void)offset;
  const char *p = (const char *)buf;
  for (size_t i = 0; i < len; i++) {
    _putc(p[i]);
  }
  return len;
}

#define NAME(key) \
  [_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [_KEY_NONE] = "NONE",
  _KEYS(NAME)
};

extern int fg_pcb;
size_t events_read(void *buf, size_t offset, size_t len) {
  (void)offset;
  if (len == 0) {
    return 0;
  }
  int key = read_key();
  int written = 0;
  if (key != _KEY_NONE) {
    int code = key & 0x7fff;
    const char *name = (code >= 0 && code < 256 && keyname[code] != NULL) ? keyname[code] : "NONE";
    if ((key & 0x8000) != 0) {
      written = snprintf(buf, len, "kd %s\n", name);
      if (name[0] == 'F' && name[1] >= '1' && name[1] <= '3' && name[2] == '\0') {
        fg_pcb = name[1] - '0';
        Log("Switch to Process %d!", fg_pcb);
      }
    } else {
      written = snprintf(buf, len, "ku %s\n", name);
    }
  } else {
    written = snprintf(buf, len, "t %u\n", uptime());
  }
  if (written < 0) return 0;
  return (size_t)written < len ? (size_t)written : len - 1;
}

static char dispinfo[128] __attribute__((used)) = {};

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  size_t total = strlen(dispinfo);
  if (offset >= total) {
    return 0;
  }
  size_t remain = total - offset;
  size_t n = remain < len ? remain : len;
  memcpy(buf, dispinfo + offset, n);
  return n;
}

size_t fb_write(const void *buf, size_t offset, size_t len) {
  int W = screen_width();
  if (W <= 0 || len < 4) {
    return 0;
  }
  const uint32_t *pixels = (const uint32_t *)buf;
  size_t npixels = len / 4;
  size_t pix_off = offset / 4;
  size_t written = 0;

  while (written < npixels) {
    int y = (int)((pix_off + written) / (size_t)W);
    int x = (int)((pix_off + written) % (size_t)W);
    size_t row_rem = (size_t)(W - x);
    size_t count = npixels - written;
    if (count > row_rem) {
      count = row_rem;
    }
    draw_rect((uint32_t *)(pixels + written), x, y, (int)count, 1);
    written += count;
  }
  return len;
}

size_t fbsync_write(const void *buf, size_t offset, size_t len) {
  (void)buf;
  (void)offset;
  draw_sync();
  return len;
}

void init_device() {
  Log("Initializing devices...");
  _ioe_init();

  snprintf(dispinfo, sizeof(dispinfo), "WIDTH:%d\nHEIGHT:%d\n", screen_width(), screen_height());
}
