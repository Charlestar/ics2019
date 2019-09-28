#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

static int num=0;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = &wp_pool[i + 1];
  }
  wp_pool[NR_WP - 1].next = NULL;

  head = &wp_pool[0];
  free_ = &wp_pool[1];
  head->next = NULL;
}

int new_wp(char *EXPR){
	bool success;
	uint32_t val = expr(EXPR, &success);
	if (!success) assert(0);
	if (free_ == NULL) assert(0);
	num++;

	WP* end = head;
	while(end->next != NULL) { end = end->next;}
	end->next = free_;
	free_ = free_->next;
	end = end->next;
	end->NO = num;
	end->e = EXPR;
	end->value = val;
	end->next = NULL;
	return num;
}

void free_wp(int n){
	WP* temp = head;
	while((temp->next->NO != n) && (temp->next !=NULL)) { temp = temp->next; }
	if (temp->next == NULL) assert(0);
	WP* del = temp->next;
	temp->next = del->next;
	del->next = free_;
	free_ = del;
}

void wp_display(){
	WP* temp = head->next;
	while(temp != NULL){
		printf("%-8d\t %-8s\t %-8s\t\n",temp->NO, "Watchpoint", temp->e);
		temp = temp->next;
	}
}

		
/* TODO: Implement the functionality of watchpoint */


