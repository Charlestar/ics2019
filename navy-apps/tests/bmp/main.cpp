#include <assert.h>
#include <stdlib.h>
#include <ndl.h>
#include <bits/stdc++.h>

int main() {
  NDL_Bitmap *bmp = (NDL_Bitmap*)malloc(sizeof(NDL_Bitmap));
  int t = NDL_LoadBitmap(bmp, "/share/pictures/projectn.bmp");
  printf("d", t);
  assert(bmp->pixels);
  NDL_OpenDisplay(bmp->w, bmp->h);
  NDL_DrawRect(bmp->pixels, 0, 0, bmp->w, bmp->h);
  NDL_Render();
  NDL_CloseDisplay();
  while (1);
  return 0;
}
