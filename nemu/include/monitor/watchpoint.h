#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
  int NO;
  char e[128];
  uint32_t value;
  struct watchpoint *next;
} WP;

#endif
