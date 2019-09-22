#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>

static char buf[65536];
static int position=0;
static uint32_t choose(uint32_t n){
	return (uint32_t)(ｎ*rand()/(RAND_MAX+1.0))
}
static void gen_num(){
	uint32_t limit=0xffffffff,num;
	num=choose(limit);
	string str;
	sprintf(str,"%d",num);
	int i=0;
	for(;i<strlen(str)-1;i++){
		buf[position]=str[i];
		position++;
	}
}

static void gen_op(){
	int c_op=choose(4);
	char op;
	switch(c_op){
		case 0: op='*'; break;
		case 1: op='/'; break;
		case 2: op='+'; break;
		default: op='-'; break;
	}
	buf[position]=op;
	position++;
}

static void gen(char c){
	buf[position]=c;
	position++;
}
static inline void gen_rand_expr() {
	switch (choose(3)){
		case 0: gen_num();break;
		case 1: gen('(');gen_rand_expr();gen(')');break;
		default: gen_rand_expr; gen_rand_op; gen_rand_expr(); break;
	buf[position] = '\0';
}

static char code_buf[65536];
static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i ++) {
    gen_rand_expr();

    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
    if (ret != 0) continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    int result;
    fscanf(fp, "%d", &result);
    pclose(fp);

    printf("%u %s\n", result, buf);
  }
  return 0;
}
