#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>
#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "nemu.h"



int init_monitor(int, char *[]);
void ui_mainloop(int);

int main(int argc, char *argv[]) {


  /* Initialize the monitor. */
  int is_batch_mode = init_monitor(argc, argv);

  /* Receive commands from user. */
  ui_mainloop(is_batch_mode);

/**********************************************
	system("/home/zzc/ics2019/nemu/tools/gen-expr/gen-expr 100 > /home/zzc/ics2019/nemu/tools/gen-expr/input");
	FILE *fp;
	fp = fopen("/home/zzc/ics2019/nemu/tools/gen-expr/input", "r");
	assert(fp != NULL);

	uint32_t result=0, my_result=0;
	int Wrong_num=0;
	while( fp ){
		
		char buf[65536];
		bool success;
		if( !fgets(buf, 65536, fp) ) break;
		char *s_re,*EXPR;
		s_re = strtok(buf," ");
		EXPR = strtok(NULL,"\n");

		sscanf(s_re, "%u", &result);
		my_result = expr(EXPR, &success);
		if(success == true){
			if(my_result==result) printf("RIGHT\n");
			else {
				printf("WRONG ANS, EXPR=%s, result=%u, my_result=%u\n", EXPR, result, my_result);
				Wrong_num++;
			}
		}
		else
			printf("WRONG EXPR: %s\n", EXPR);

	}
	printf("Wrong num is %d\n",Wrong_num);
	fclose(fp);
********************************/
  return 0;
}
