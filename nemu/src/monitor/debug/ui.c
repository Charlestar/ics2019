#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "nemu.h"
#include <stdio.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

void cpu_exec(uint64_t);
void isa_reg_display(void);
uint32_t expr(char *e, bool *success);
/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
	static char *line_read = NULL;

	if (line_read) {
		free(line_read);
		line_read = NULL;
	}

	line_read = readline("(nemu) ");

	if (line_read && *line_read) {
		add_history(line_read);
	}

	return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_q(char *args) {
  return -1;
}

static int cmd_help(char *args);

static int cmd_si(char *args);

static int cmd_info(char *args);

static int cmd_x(char *args);

static int cmd_p(char *args);
static struct {
  char *name;
  char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display informations about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "Go to next few instructions(source line), diving into function",cmd_si },
  { "info", "Print the value of the register(-r) or watchpoint(-w)", cmd_info },
  { "x", "Print the 4 Byte value in RAM started at 'EXPR'", cmd_x },
  { "p", "Compute the value of the expression", cmd_p },
  /* TODO: Add more commands */

};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");					//使用空格把字符串分割开
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_si(char *args) {
	char *s_num = strtok(NULL, " ");
	unsigned int num=0;

	if (s_num==NULL) num=1;
	else {
		while (*s_num!='\0'){
			if(*s_num>='0'&&*s_num<='9'){
				num=10*num+(*s_num-'0');//maybe this will cause overflow
				s_num++;
			}
			else{
				printf("Unknow command '%s'\n", s_num);
				return 0;
			}
		}
	}

	cpu_exec(num);
	return 0;
}

static int cmd_info(char *args){
	char *arg=strtok(NULL, " ");
	switch(*arg){
		case 'w': ;break;
		case 'r': isa_reg_display(); break;
		default: printf("Unknow command '%s'\n", arg);
	}
	return 0;
}

static int cmd_x(char *args){
	char *s_num = strtok(NULL, " ");
	unsigned int num=0;
	char *s_expr= strtok(NULL, " ");
	unsigned int expr=0;
	//i have to change the expr latter
//we must input a number, otherwise there will be wrong
	sscanf(s_num,"%d",&num);
	sscanf(s_expr,"%x",&expr);

	short cline=0;					//用来进行换行，每行输出4个字，行首为此处地址
	printf("0x%08x:\t",expr);
	for(int i=0;i<num;i++){
		if (cline==4){
			cline=0;
			printf("\n0x%08x:\t",expr);
		}
		int content=paddr_read(expr,4);
		printf("0x%08x\t",content);
		cline++;
		expr+=4;
	}
	printf("\n");
	return 0;
}

static int cmd_p(char *args){
	uint32_t value;
	bool success=true,*suc;
	suc=&success;
	char *expression=strtok(NULL, " ");
	value=expr(expression,suc);
	if(success==true) printf("%u",value);
	else printf("WRONG EXPRESSION");
	return 0;
}

void ui_mainloop(int is_batch_mode) {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef HAS_IOE
    extern void sdl_clear_event_queue(void);
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}
