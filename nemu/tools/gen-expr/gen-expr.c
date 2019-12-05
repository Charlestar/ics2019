#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>

#define MAXnum 0xffffff

// static char buf[65536];
static char buf[32];
static int position=0;

//static char tempbuf[65536];
static char tempbuf[32];
static int gen_pos=0;

static uint32_t choose(uint32_t n){
	return rand()%n;
}

static void gen(char c){
	buf[position]=c;
	position++;

	tempbuf[gen_pos]=c;
	gen_pos++;
}

static void gen_num(){
	uint32_t limit=MAXnum, num;
	num=choose(limit);
	char str[20];
	memset(str,'\0',sizeof(str));
	sprintf(str,"%u",num);
	int i;
	for(i=0; str[i] != '\0'; i++){
		gen(str[i]);
	}
}


static void gen_rand_op(){
	char op;
	switch(choose(4)){
		case 0: op='*'; break;
		case 1: op='/'; break;
		case 2: op='+'; break;
		default: op='-'; break;
	}
	gen(op);
}

static void gen_rand_space(){
	int i, end = choose(5);
	for(i = 0; i < end; i++){
		gen(' ');
	}
}

static inline void gen_rand_expr() {
	char tag[]="(unsigned)";
	int i;
	for(i = 0; i < strlen(tag); i++){
		tempbuf[gen_pos]=tag[i];
		gen_pos++;
	}

	if(position < 10){
		switch(choose(2)){
			case 0: gen('(');
					gen_rand_space();
					gen_rand_expr();
					gen_rand_space();
					gen(')');
					break;
			default: gen_rand_expr();
					 gen_rand_space();
					 gen_rand_op();
					 gen_rand_space();
					 gen_rand_expr();
					 break;
		}
	}
	else gen_num();
}
//static char code_buf[65536];
static char code_buf[32];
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
		////////////////
		position=0;
		gen_pos=0;
		gen_rand_expr();

		buf[position]='\0';
		tempbuf[gen_pos]='\0';

		sprintf(code_buf, code_format, tempbuf);

		FILE *fp = fopen("/tmp/.code.c", "w");
		assert(fp != NULL);
		fputs(code_buf, fp);
		fclose(fp);

		int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
		if (ret != 0) continue;

		fp = popen("/tmp/.expr", "r");
		assert(fp != NULL);

		uint32_t result;
		fscanf(fp, "%u", &result);
		pclose(fp);

		printf("%u %s\n", result, buf);
	}
	return 0;
}
