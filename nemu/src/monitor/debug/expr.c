#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>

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
  {"[0-9]+", NUM},		// num_10
  {"(0x|0X)([0-9]|[a-f]|[A-F])+", NUM_16},	// num_16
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
static Token tokens[65536] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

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

				Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
						i, rules[i].regex, position, substr_len, substr_len, substr_start);
				position += substr_len;

				/* TODO: Now a new token is recognized with rules[i]. Add codes
				 * to record the token in the array `tokens'. For certain types
				 * of tokens, some extra actions should be performed.
				 */

				Token temp;
				switch (rules[i].token_type) {
				case '(': temp.type='('; break;
				case ')': temp.type=')'; break;
				case NUM: temp.type=NUM;
						  strcpy(temp.str,substr_start);
						  break;
				case NUM_16: temp.type=NUM_16;
							strcpy(temp.str,substr_start);
							break;
				case REG: temp.type=REG;
						  strcpy(temp.str,substr_start);
						  break;
				case '*': temp.type='*'; break;
				case '/': temp.type='/'; break;
				case '+': temp.type='+'; break;
				case '-': temp.type='-'; break;
				default: continue;
				}
				tokens[nr_token]=temp;
				nr_token++;//最后t值等于匹配的token数目，在使用数组时t-1为最后一个token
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

static bool legal_expr=true;//默认是正确的表达式

bool check_parentheses(int p,int q){
	bool flag=true;
	if(tokens[p].type!='('||tokens[q].type!=')')
		flag=false;
	int pnum=0,i;//the number of parenthes, when meet a '(', pnum++, a ')' pnum--
	for (i=p;i<=q;i++){
		if(tokens[i].type=='(') pnum++;
		else if(tokens[i].type==')') pnum--;
		if(pnum<0) flag=false;
	}
	if (pnum!=0){
		flag=false;
		legal_expr=false;
	}
	return flag;
}

//////////this need to be changed////////
int find_main(int p,int q){
	int op=p,i=0,rank=0;
	for(i=p;i<=q;i++){
		if(tokens[i].type=='(') rank++;
		else if(tokens[i].type==')') rank--;
		else if(tokens[i].type==NUM) ;
		else{
			if(rank==0){
				if(tokens[i].type=='+'||tokens[i].type=='-') op=i;
				else{
					if(op==0) op=i;
					else{
						if(tokens[op].type=='*'||tokens[op].type=='/') op=i;
					}
				}
			}
			else ;
		}
	}
	return op;
}

//////////////need to do more about the bad expression//////////////////
uint32_t eval(int p,int q){
	if(p>q||legal_expr==false) return 0;//bad expression
	else if(p==q){
		uint32_t val;
		sscanf(tokens[p].str,"%d",&val);
		return val;
	}
	else if (check_parentheses(p,q)==true){
		if (legal_expr) return eval(p+1,q-1);
		else return 0;//bad expression
	}
	else{
		int op;
		op=find_main(p,q);
		uint32_t val1=eval(p,op-1),val2=eval(op+1,q);
		switch(tokens[op].type){
			case '+': return val1+val2; break;
			case '-': return val1-val2; break;
			case '*': return val1*val2; break;
			case '/': if(val2!=0) return val1/val2;
					  else{
						 legal_expr=false;
						 return 0;
					  }
					  break;
			default: legal_expr=false; return 0; break; //assert(0);
		}
	}
}

uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
	int j=0;
	for(j=0;j<nr_token;j++){
	printf("%d\n",tokens[nr_token].type);	
	}
  /* TODO: Insert codes to evaluate the expression. */
	legal_expr=true;
	uint32_t val;
	val=eval(0,nr_token-1);//如果读入的表达式没有关键字，就会出错
	if(legal_expr==true){
		*success=true;
		return val; 
	}
	else{
		*success=false;
		return 0;
	}
}
