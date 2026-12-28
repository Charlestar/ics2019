#ifndef __COMMON_H__
#define __COMMON_H__

// #define DEBUG
// #define DIFF_TEST

#if _SHARE
// do not enable these features while building a reference design
#undef DIFF_TEST
#undef DEBUG
#endif

/* You will define this macro in PA2 */
#define HAS_IOE

#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>

typedef uint32_t rtlreg_t;

typedef uint32_t paddr_t;//物理地址
typedef uint32_t vaddr_t;//虚拟地址

typedef uint16_t ioaddr_t;

#include "debug.h"
#include "macro.h"

#endif
