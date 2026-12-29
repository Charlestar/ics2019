#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>
uint32_t isa_reg_str2val(const char *s, bool *success);

enum {
  TK_NOTYPE = 256,
  TK_EQ,
  NUM,
  NUM_16,
  REG,
  TK_UNEQ,
  TK_AND,
  TK_DEREF,
  TK_NEG,
};

static struct rule {
  char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},                    // spaces
  {"\\(", '('},                         // left_bracket
  {"\\)", ')'},                         // right_bracket
  {"(0x|0X)[0-9a-fA-F]+", NUM_16},      // hexadecimal number
  {"[0-9]+", NUM},                      // decimal number
  {"\\$[a-z]{2,3}", REG},               // register
  {"\\*", '*'},                         // multiply or dereference
  {"/", '/'},                           // divide
  {"\\+", '+'},                         // plus
  {"-", '-'},                           // minus or unary negation
  {"==", TK_EQ},                        // equal
  {"!=", TK_UNEQ},                      // unequal
  {"&&", TK_AND},                       // logical and
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))
#define NR_TOKENS 4096

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < (int)NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[NR_TOKENS] __attribute__((used)) = {};
static int nr_token __attribute__((used)) = 0;

static void copy_substr(const char *src, int len, char *dest, size_t dest_size) {
  if (len < 0) len = 0;
  if ((size_t)len >= dest_size) {
    len = (int)dest_size - 1;
  }
  memcpy(dest, src, (size_t)len);
  dest[len] = '\0';
}

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < (int)NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;
        position += substr_len;

        if (rules[i].token_type == TK_NOTYPE) {
          break;
        }
        if (nr_token >= NR_TOKENS) {
          printf("Expression has too many tokens (max %d)\n", NR_TOKENS);
          return false;
        }

        Token temp;
        temp.type = rules[i].token_type;
        temp.str[0] = '\0';
        switch (rules[i].token_type) {
          case NUM:
            copy_substr(substr_start, substr_len, temp.str, sizeof(temp.str));
            break;
          case NUM_16:
            copy_substr(substr_start + 2, substr_len - 2, temp.str, sizeof(temp.str));
            break;
          case REG:
            copy_substr(substr_start + 1, substr_len - 1, temp.str, sizeof(temp.str));
            break;
          default:
            break;
        }
        tokens[nr_token++] = temp;
        break;
      }
    }

    if (i == (int)NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

static bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')') {
    return false;
  }
  int pnum = 0;
  for (int i = p + 1; i < q; i++) {
    if (tokens[i].type == '(') pnum++;
    else if (tokens[i].type == ')') pnum--;
    if (pnum < 0) return false;
  }
  return pnum == 0;
}

static int op_precedence(int type) {
  switch (type) {
    case TK_AND:  return 1;
    case TK_EQ:
    case TK_UNEQ: return 2;
    case '+':
    case '-':     return 3;
    case '*':
    case '/':     return 4;
    default:      return 0;
  }
}

static int find_main(int p, int q) {
  int op = -1;
  int min_prec = 100;
  int rank = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') {
      rank++;
    } else if (tokens[i].type == ')') {
      rank--;
    } else if (rank == 0) {
      int prec = op_precedence(tokens[i].type);
      if (prec > 0 && prec <= min_prec) {
        min_prec = prec;
        op = i;
      }
    }
  }
  return op;
}

static uint32_t eval(int p, int q, bool *success) {
  if (!*success) {
    return 0;
  }
  if (p > q) {
    *success = false;
    return 0;
  }
  if (p == q) {
    uint32_t val = 0;
    switch (tokens[p].type) {
      case NUM:
        if (sscanf(tokens[p].str, "%u", &val) != 1) {
          *success = false;
          return 0;
        }
        return val;
      case NUM_16:
        if (sscanf(tokens[p].str, "%x", &val) != 1) {
          *success = false;
          return 0;
        }
        return val;
      case REG:
        val = isa_reg_str2val(tokens[p].str, success);
        return val;
      default:
        *success = false;
        return 0;
    }
  }
  if (check_parentheses(p, q)) {
    return eval(p + 1, q - 1, success);
  }

  int op = find_main(p, q);
  if (op == -1) {
    if (tokens[p].type == TK_DEREF) {
      uint32_t addr = eval(p + 1, q, success);
      if (!*success) return 0;
      return vaddr_read(addr, 4);
    }
    if (tokens[p].type == TK_NEG) {
      uint32_t val = eval(p + 1, q, success);
      if (!*success) return 0;
      return (uint32_t)(0u - val);
    }
    *success = false;
    return 0;
  }

  uint32_t val1 = eval(p, op - 1, success);
  uint32_t val2 = eval(op + 1, q, success);
  if (!*success) return 0;

  switch (tokens[op].type) {
    case TK_EQ:   return val1 == val2;
    case TK_UNEQ: return val1 != val2;
    case TK_AND:  return val1 && val2;
    case '+':     return val1 + val2;
    case '-':     return val1 - val2;
    case '*':     return val1 * val2;
    case '/':
      if (val2 == 0) {
        *success = false;
        return 0;
      }
      return val1 / val2;
    default:
      *success = false;
      return 0;
  }
}

static bool is_unary_prev(int type) {
  return type == '(' || type == '+' || type == '-' || type == '*' ||
         type == '/' || type == TK_EQ || type == TK_UNEQ || type == TK_AND ||
         type == TK_DEREF || type == TK_NEG;
}

uint32_t expr(char *e, bool *success) {
  if (e == NULL || !make_token(e) || nr_token == 0) {
    *success = false;
    return 0;
  }

  int pnum = 0;
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == '(') {
      pnum++;
    } else if (tokens[i].type == ')') {
      pnum--;
      if (pnum < 0) {
        *success = false;
        return 0;
      }
    } else if (tokens[i].type == '*' && (i == 0 || is_unary_prev(tokens[i - 1].type))) {
      tokens[i].type = TK_DEREF;
    } else if (tokens[i].type == '-' && (i == 0 || is_unary_prev(tokens[i - 1].type))) {
      tokens[i].type = TK_NEG;
    }
  }
  if (pnum != 0) {
    *success = false;
    return 0;
  }

  *success = true;
  return eval(0, nr_token - 1, success);
}
