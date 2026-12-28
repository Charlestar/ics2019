#include <am.h>
#include <amdev.h>
#include <nemu.h>

extern int screen_width();
extern int screen_height();
extern void draw_sync();
#define min(x, y) ((x) < (y) ? (x) : (y))

size_t __am_video_read(uintptr_t reg, void *buf, size_t size) {
  switch (reg) {
    case _DEVREG_VIDEO_INFO: {
      _DEV_VIDEO_INFO_t *info = (_DEV_VIDEO_INFO_t *)buf;
      info->width = inw(SCREEN_ADDR + 2);
      info->height = inw(SCREEN_ADDR);
      return sizeof(_DEV_VIDEO_INFO_t);
    }
  }
  return 0;
}

size_t __am_video_write(uintptr_t reg, void *buf, size_t size) {
  switch (reg) {
    case _DEVREG_VIDEO_FBCTL: {
      _DEV_VIDEO_FBCTL_t *ctl = (_DEV_VIDEO_FBCTL_t *)buf;

      if (ctl->w > 0 && ctl->h > 0 && ctl->pixels != NULL) {
        int W = screen_width();
        int H = screen_height();
        uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;

        int x = ctl->x, y = ctl->y, w = ctl->w, h = ctl->h;
        uint32_t *pixels = ctl->pixels;

        if (x < W && y < H) {
          int x_start = x < 0 ? -x : 0;
          int y_start = y < 0 ? -y : 0;
          int x_end = min(w, W - x);
          int y_end = min(h, H - y);
          for (int i = y_start; i < y_end; i++) {
            int offset = (y + i) * W + x;
            for (int j = x_start; j < x_end; j++) {
              fb[offset + j] = pixels[i * w + j];
            }
          }
        }
      }

      if (ctl->sync) {
        outl(SYNC_ADDR, 0);
      }
      return size;
    }
  }
  return 0;
}

void __am_vga_init() {
  int i;
  int size = screen_width() * screen_height();
  uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  for (i = 0; i < size; i++)
    fb[i] = 0;    //black background
    // fb[i] = i;  //colorful background
  draw_sync();
}
