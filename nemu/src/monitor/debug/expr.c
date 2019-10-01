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

  /* TODO: Add more token types */

};
//'*'==42; '+'==43; '-'==45; '/'==47

static struct rule {
  char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

	/* the reason why use "\\+" is that the "\" should be transferred meaning in C language,
	 * so the regex can receive "\+"
	 */
  {" +", TK_NOTYPE},    // spaces
  {"\\(", '('},			// left_bracket
  {"\\)", ')'},			// right_bracket
  {"(0x|0X)([0-9]|[a-f]|[A-F])+", NUM_16},	// num_16
  {"[0-9]+", NUM},		// num_10
  {"\\$[a-z]{2,3}", REG},// reg
  {"\\*", '*'},			// multiply OR TK_DEREF
  {"/", '/'},			// divide
  {"\\+", '+'},         // plus
  {"-", '-'},			// minus
  {"==", TK_EQ},		// equal
  {"!=", TK_UNEQ},		// unequal
  {"&&", TK_AND},		// and

};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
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
///tokens[32]
static Token tokens[200] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

void copy(char* sour, int len, char *dest){
	int i,j=0;
	for (i = 0; i < len; i++){
		if(*(sour + i) != ' '){
			*(dest + j) = *(sour + i);
			j++;
		}
	}
	*(dest + j) = '\0';
}

static bool make_token(char *e) {
	int position = 0;
	int i;
	regmatch_t pmatch;

	nr_token = 0;

	while (e[position] != '\0') {
		/* Try all rules one by one. */
		for (i = 0; i < NR_REGEX; i ++) {
			if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
				char *substr_start = e + position;
				int substr_len = pmatch.rm_eo;

				/***********************************************************************
				Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
						i, rules[i].regex, position, substr_len, substr_len, substr_start);
						***********************************************************/
				position += substr_len;

				/* TODO: Now a new token is recognized with rules[i]. Add codes
				 * to record the token in the array `tokens'. For certain types
				 * of tokens, some extra actions should be performed.
				 */

				Token temp;
				temp.type = -1;				//unknown type
				switch (rules[i].token_type) {
				case '(': temp.type = '('; break;
				case ')': temp.type = ')'; break;
				case NUM: temp.type = NUM;
						  if(substr_len > 31) substr_len = 31;
						  copy(substr_start, substr_len, temp.str);
						  break;
			/*********try to jump off the '0x' and '$' So the start and the len should be changed********/
				case NUM_16: temp.type = NUM_16;
							if(substr_len > 31) substr_len = 31;
							copy(substr_start+2, substr_len-2, temp.str);
							break;
				case REG: temp.type = REG;
						  if(substr_len > 31) substr_len = 31;
					 	  copy(substr_start+1, substr_len-1, temp.str);
						  break;
				case '*': temp.type = '*'; break;
				case '/': temp.type = '/'; break;
				case '+': temp.type = '+'; break;
				case '-': temp.type = '-'; break;
				case TK_EQ: temp.type = TK_EQ; break;
				case TK_UNEQ: temp.type = TK_UNEQ; break;
				case TK_AND: temp.type = TK_AND; break;
				default:  ; 
				}
				if(temp.type != -1){
					tokens[nr_token] = temp;
					nr_token++;
				}
				/*最后t值等于匹配的token数目，在使用数组时t-1为最后一个token*/
				break;
			}
		}

		if (i == NR_REGEX) {
			printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
			return false;
		}
	}

	return true;
}


bool check_parentheses(int p,int q){
	if(tokens[p].type!='(' || tokens[q].type!=')') return false;
	int pnum = 0, i;		//the number of parenthes, when meet a '(', pnum++, a ')' pnum--
	for (i = p+1; i < q; i++){
		if (tokens[i].type == '(') pnum++;
		else if (tokens[i].type == ')') pnum--;
		if (pnum < 0) return false;
	}
	return true;
}

//////////this need to be changed////////
int find_main(int p,int q){
	int op = 0, i = 0, rank = 0;
	for(i = p; i <= q; i++){
		if(tokens[i].type == '(') rank++;
		else if(tokens[i].type == ')') rank--;
		if (rank == 0){
			switch(tokens[i].type){
				case TK_EQ:
				case TK_UNEQ:
				case TK_AND: op = i;
							 break;
				case '+':
				case '-': if (op == 0 || tokens[op].type == '+'
								      || tokens[op].type == '-'
									  || tokens[op].type == '*'
									  || tokens[op].type == '/' )
							 op = i;
						  break;
				case '*':
				case '/': if (op == 0 || tokens[op].type == '*'
									  || tokens[op].type == '/' )
							  op = i;
						  break;
				default: ;
			}
		}
	}
	return op;
}

//////////////need to do more about the bad expression//////////////////
uint32_t eval(int p,int q){
	if(p>q) { return 0;}	//bad expression
	else if(p==q){
		uint32_t val;
		bool success = true;
		switch (tokens[p].type){
			case NUM: sscanf(tokens[p].str, "%u", &val); break;
			case NUM_16: sscanf(tokens[p].str, "%x", &val); break;
			case REG: val = isa_reg_str2val(tokens[p].str, &success);
					  break; 
			default: assert(0);
		}
		if (!success) assert(0);
		return val;
	}
	else if (check_parentheses(p,q) == true) { return eval(p+1, q-1); }
	else if (tokens[p].type == TK_DEREF){
		uint32_t addr = eval(p+1, q);
		return paddr_read(addr, 4);
	}
	else{
		int op;
		op = find_main(p,q);
		uint32_t val1 = eval(p, op-1), val2 = eval(op+1, q);
		switch(tokens[op].type){
			case TK_EQ: return val1 == val2; break;
			case TK_UNEQ: return val1 != val2; break;
			case TK_AND: return val1 && val2; break;
			case '+': return val1 + val2; break;
			case '-': return val1 - val2; break;
			case '*': return val1 * val2; break;
			case '/': if(val2!=0) return val1/val2;
					  else return 0;
					  break;
			default: assert(0);
		}
	}
}
#define bef_tok(t) tokens[i-1].type == 't'
uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
  /* TODO: Insert codes to evaluate the expression. */

	bool legal_expr = true;
	int pnum=0, i;
	for(i = 0; i < nr_token; i++){
		if(tokens[i].type == '(') { pnum++; }
		else if(tokens[i].type == ')') { pnum--; }
		if (pnum < 0) { legal_expr = false; }

		if (tokens[i].type == '*' && (i==0 || bef_tok(+) || bef_tok(-)
										   || bef_tok(*) || bef_tok(/) )) 
			{ tokens[i].type = TK_DEREF; }
	}
	if (pnum != 0) { legal_expr = false; }

	if (legal_expr == false) {
		*success = false;
		return 0;
	}
	

	uint32_t val;
	val=eval(0, nr_token-1);//如果读入的表达式没有关键字，就会出错
	*success = true;
	return val; 
}
