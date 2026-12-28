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
void wp_display();
uint32_t expr(char *e, bool *success);
int new_wp(char *EXPR);
void free_wp(int n);
extern void difftest_detach();
extern void difftest_attach();
extern void difftest_skip_dut(int nr_ref, int nr_dut);
extern void difftest_skip_ref();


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

static int cmd_w(char *args);

static int cmd_d(char *args);

static int cmd_detach(char *args);
static int cmd_attach(char *args);

static int cmd_save(char *args);
static int cmd_load(char *args);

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
  { "w", "Set a watchpoint", cmd_w },
  { "d", "Delete a watchpoint", cmd_d},
  /* TODO: Add more commands */
  { "detach", "Quit the DiffTest mode", cmd_detach},
  { "attach", "Enter the DiffTest mode", cmd_attach},
  { "save", "Save the state of nemu to [path]", cmd_save},
  { "load", "Load the state of nemu from [path]", cmd_load},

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
  (void)args;
  char *s_num = strtok(NULL, " ");
  uint64_t num = 0;

  if (s_num == NULL) {
    num = 1;
  } else {
    char *endptr = NULL;
    if (*s_num == '-' || *s_num == '\0') {
      printf("Unknown argument '%s'\n", s_num);
      return 0;
    }
    num = strtoull(s_num, &endptr, 10);
    if (*endptr != '\0') {
      printf("Unknown argument '%s'\n", s_num);
      return 0;
    }
  }

  cpu_exec(num);
  return 0;
}

static int cmd_info(char *args) {
  (void)args;
  char *arg = strtok(NULL, " ");
  if (arg == NULL) {
    printf("Usage: info r | info w\n");
    return 0;
  }
  if (strcmp(arg, "w") == 0) {
    printf("%s\t %-8s\t %s\n", "Num", "Type", "What");
    wp_display();
  } else if (strcmp(arg, "r") == 0) {
    isa_reg_display();
  } else {
    printf("Unknown subcommand '%s'\n", arg);
  }
  return 0;
}

static int cmd_x(char *args) {
  (void)args;
  char *s_num = strtok(NULL, " ");
  if (s_num == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }
  uint32_t num = 0;
  if (sscanf(s_num, "%u", &num) != 1) {
    printf("Invalid count '%s'\n", s_num);
    return 0;
  }

  char *EXPR = strtok(NULL, "\n");
  if (EXPR == NULL) {
    printf("Usage: x N EXPR\n");
    return 0;
  }
  bool success = true;
  uint32_t addr = expr(EXPR, &success);
  if (!success) {
    printf("WRONG EXPRESSION\n");
    return 0;
  }

  for (uint32_t i = 0; i < num; i++) {
    if (i % 4 == 0) printf("0x%08x:\t", addr);
    printf("0x%08x\t", vaddr_read(addr, 4));
    if (i % 4 == 3 || i + 1 == num) printf("\n");
    addr += 4;
  }
  return 0;
}

static int cmd_p(char *args) {
  (void)args;
  char *EXPR = strtok(NULL, "\n");
  if (EXPR == NULL) {
    printf("Usage: p EXPR\n");
    return 0;
  }
  bool success = true;
  uint32_t value = expr(EXPR, &success);
  if (success) printf("%u (0x%08x)\n", value, value);
  else printf("WRONG EXPRESSION\n");
  return 0;
}

static int cmd_w(char *args) {
  (void)args;
  char *EXPR = strtok(NULL, "\n");
  if (EXPR == NULL) {
    printf("Usage: w EXPR\n");
    return 0;
  }
  int num = new_wp(EXPR);
  if (num != -1)
    printf("Watchpoint %d: %s\n", num, EXPR);
  else
    printf("Failed to set watchpoint for '%s'\n", EXPR);

  return 0;
}

static int cmd_d(char *args) {
  (void)args;
  char *s_num = strtok(NULL, " ");
  int num = 0;
  if (s_num == NULL || sscanf(s_num, "%d", &num) != 1) {
    printf("Usage: d N\n");
    return 0;
  }
  free_wp(num);
  return 0;
}

static int cmd_detach(char *args) {
  (void)args;
  difftest_detach();
  return 0;
}

static int cmd_attach(char *args) {
  (void)args;
  difftest_attach();
#ifdef DIFF_TEST
  printf("DiffTest attached!\n");
#else
  printf("Please open the DiffTest first!\n");
#endif
  return 0;
}

static int cmd_save(char *args) {
  (void)args;
  char *path = strtok(NULL, " ");
  if (path == NULL) {
    printf("Usage: save [path]\n");
    return 0;
  }
  FILE *fp = fopen(path, "wb");
  if (fp == NULL) {
    printf("Cannot open '%s' for writing.\n", path);
    return 0;
  }
  if (fwrite(&cpu, sizeof(cpu), 1, fp) != 1 ||
      fwrite(pmem, 1, PMEM_SIZE, fp) != PMEM_SIZE) {
    printf("Failed to write snapshot to '%s'.\n", path);
    fclose(fp);
    return 0;
  }
  fclose(fp);
  printf("Successfully saved state to '%s'.\n", path);
  return 0;
}

static int cmd_load(char *args) {
  (void)args;
  char *path = strtok(NULL, " ");
  if (path == NULL) {
    printf("Usage: load [path]\n");
    return 0;
  }
  FILE *fp = fopen(path, "rb");
  if (fp == NULL) {
    printf("Cannot open '%s' for reading.\n", path);
    return 0;
  }
  if (fread(&cpu, sizeof(cpu), 1, fp) != 1 ||
      fread(pmem, 1, PMEM_SIZE, fp) != PMEM_SIZE) {
    printf("Failed to read snapshot from '%s'.\n", path);
    fclose(fp);
    return 0;
  }
  fclose(fp);
  printf("Successfully loaded state from '%s'.\n", path);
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
