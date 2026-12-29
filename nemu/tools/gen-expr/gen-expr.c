#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>

#define MAXnum 0xffffff
#define BUF_SIZE 65536

static char buf[BUF_SIZE];
static size_t position = 0;

static char tempbuf[BUF_SIZE];
static size_t gen_pos = 0;
static int overflow = 0;

static uint32_t choose(uint32_t n) {
  return (uint32_t)rand() % n;
}

static void gen(char c) {
  if (position + 1 >= BUF_SIZE || gen_pos + 1 >= BUF_SIZE) {
    overflow = 1;
    return;
  }
  buf[position++] = c;
  tempbuf[gen_pos++] = c;
}

static void gen_num() {
  uint32_t num = choose(MAXnum);
  char str[20];
  snprintf(str, sizeof(str), "%u", num);
  for (size_t i = 0; str[i] != '\0'; i++) {
    gen(str[i]);
  }
}

static void gen_rand_op() {
  char op;
  switch (choose(4)) {
    case 0: op = '*'; break;
    case 1: op = '/'; break;
    case 2: op = '+'; break;
    default: op = '-'; break;
  }
  gen(op);
}

static void gen_rand_space() {
  uint32_t end = choose(5);
  for (uint32_t i = 0; i < end; i++) {
    gen(' ');
  }
}

static inline void gen_rand_expr() {
  const char tag[] = "(unsigned)";
  size_t tag_len = sizeof(tag) - 1;
  if (gen_pos + tag_len >= BUF_SIZE) {
    overflow = 1;
    return;
  }
  memcpy(tempbuf + gen_pos, tag, tag_len);
  gen_pos += tag_len;

  if (position < 10 && !overflow) {
    switch (choose(2)) {
      case 0:
        gen('(');
        gen_rand_space();
        gen_rand_expr();
        gen_rand_space();
        gen(')');
        break;
      default:
        gen_rand_expr();
        gen_rand_space();
        gen_rand_op();
        gen_rand_space();
        gen_rand_expr();
        break;
    }
  } else {
    gen_num();
  }
}

static char code_buf[BUF_SIZE + 256];
static const char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

int main(int argc, char *argv[]) {
  unsigned int seed = (unsigned int)time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  for (int i = 0; i < loop; i++) {
    position = 0;
    gen_pos = 0;
    overflow = 0;
    gen_rand_expr();
    if (overflow) continue;

    buf[position] = '\0';
    tempbuf[gen_pos] = '\0';

    snprintf(code_buf, sizeof(code_buf), code_format, tempbuf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc -Werror=div-by-zero /tmp/.code.c -o /tmp/.expr 2>/dev/null");
    if (ret != 0) continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    uint32_t result = 0;
    int scanned = fscanf(fp, "%u", &result);
    int status = pclose(fp);
    if (scanned != 1 || status != 0) continue;

    printf("%u %s\n", result, buf);
  }
  return 0;
}
