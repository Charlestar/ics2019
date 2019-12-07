#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32
void copy(char* sour, int len, char *dest);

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
	bool success = true;
	if (free_ == NULL) assert(0);
	free_->value = expr(EXPR, &success);
	if (success) {
		num++;
		WP* end = head;
		while(end->next != NULL) { end = end->next; }
		end->next = free_;
		free_ = free_->next;
		end = end->next;
		end->NO = num;
		copy(EXPR, strlen(EXPR), end->e);
		end->next = NULL;
		return num;
	}
	else {
		return -1;
	}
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
		printf("%d\t %-8s\t %-8s\t\n",temp->NO, "Watchpoint", temp->e);
		temp = temp->next;
	}
}

		
/* TODO: Implement the functionality of watchpoint */
int check_change(){
	WP* temp = head->next;
	int change_num = 0;
	while(temp != NULL){
		bool success;
		uint32_t val = expr(temp->e, &success);
		if(temp->value != val){
			printf("\nWatchpoint %d: %s\n\n"
					"Old value = %u\n"
					"New value = %u\n",
					temp->NO, temp->e,
					temp->value,
					val);
			temp->value = val;
			change_num++;
		}
		temp = temp->next;
	}
	return change_num;
}

