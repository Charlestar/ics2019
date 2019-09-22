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

  FILE *fp;
  fp = fopen("/home/zzc/ics2019/nemu/tools/gen-expr/input", "r");
  assert(fp != NULL);

  char buf[65536],EXPR[65536];
  uint32_t result,my_result;
  while(!feof(fp)){
	  bool success=true,*suc=&success;
	  fscanf(fp,"%[^\n]",buf);
	  printf("%s",buf);
	  printf("%s",buf);
	  sscanf(buf,"%u%[^\n]",&result,EXPR);
	  my_result=expr(EXPR,suc);
	  if(success==true){
		 if(my_result==result) printf("right\n");
		 else printf("WRONG ANS, EXPR=%s, result=%u, my_result=%u\n", EXPR, result, my_result);
	  }
	  else
		  printf("WRONG EXPR: %s\n", EXPR);
  }
  fclose(fp);



  /* Initialize the monitor. */
  int is_batch_mode = init_monitor(argc, argv);

  /* Receive commands from user. */
  ui_mainloop(is_batch_mode);


  return 0;
}
