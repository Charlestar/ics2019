#include <am.h>
#include <amdev.h>
#include <nemu.h>

extern int screen_width();
extern int screen_height();
extern void draw_sync();
#define min(x, y) x < y? x : y

size_t __am_video_read(uintptr_t reg, void *buf, size_t size) {
  switch (reg) {
    case _DEVREG_VIDEO_INFO: {
      _DEV_VIDEO_INFO_t *info = (_DEV_VIDEO_INFO_t *)buf;
      info->width = inw(SCREEN_ADDR);
      info->height = inw(SCREEN_ADDR+2);
      return sizeof(_DEV_VIDEO_INFO_t);
    }
  }
  return 0;
}

size_t __am_video_write(uintptr_t reg, void *buf, size_t size) {
  switch (reg) {
    case _DEVREG_VIDEO_FBCTL: {
      _DEV_VIDEO_FBCTL_t *ctl = (_DEV_VIDEO_FBCTL_t *)buf;
      
      int W = inw(SCREEN_ADDR);
      int H = inw(SCREEN_ADDR + 2);
      uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;

      int x = ctl->x, y = ctl->y, w = ctl->w, h = ctl->h;
      //int w = min(ctl->w, W - x);// h = min(ctl->h, H);
      //int x = 0, y = 0, w = 400, h = 300;
      uint32_t *pixels = ctl->pixels;
      // uint32_t *fb = &FB_ADDR;
      int cp = min(w, W - x);
      for (int i = 0; i < h && y + i < H; i ++){
        int offset = (y + i) * W + x;
        for (int j = 0; j < cp; j ++){
          fb[offset + j] = pixels[j];
          //outl((FB_ADDR + offset + j), pixels[j]);
          //pixels[j] = inl(FB_ADDR + offset + j) >> 8;
        }
        pixels += w;
      }
      /*
      int cp_bytes = sizeof(uint32_t) * min(w, W - x);
      for (int j = 0; j < h && y + j < H; j ++) {
        for (int t = 0; t < cp_bytes; t++){
          int offset = (y + j) * W + x;
          *pixels = inl(FB_ADDR + offset + t);
        }
        //  outl(FB_ADDR + (y + j) * W + x + t], pixels[t]);
        //memcpy(fb[(y + j) * W + x], pixels, cp_bytes);
        pixels += w;
      }
      */
/*
int x = ctl->x, y = ctl->y, w = ctl->w, h = ctl->h;
      uint32_t *pixels = ctl->pixels;
      int cp_bytes = sizeof(uint32_t) * min(w, W - x);
      for (int j = 0; j < h && y + j < H; j ++) {
        memcpy(&fb[(y + j) * W + x], pixels, cp_bytes);
        pixels += w;
      }
*/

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
  for (i = 0; i < size; i++) fb[i] = i;
  draw_sync();
}
