#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

static int num = 0;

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
  num = 0;
}

int new_wp(char *EXPR) {
  if (EXPR == NULL || *EXPR == '\0') {
    return -1;
  }
  if (free_ == NULL) {
    printf("Watchpoint pool is full.\n");
    return -1;
  }
  bool success = true;
  uint32_t val = expr(EXPR, &success);
  if (!success) {
    return -1;
  }

  WP *node = free_;
  free_ = free_->next;

  WP *end = head;
  while (end->next != NULL) {
    end = end->next;
  }
  end->next = node;
  num++;
  node->NO = num;
  node->value = val;
  strncpy(node->e, EXPR, sizeof(node->e) - 1);
  node->e[sizeof(node->e) - 1] = '\0';
  node->next = NULL;
  return num;
}

void free_wp(int n) {
  WP *temp = head;
  while (temp->next != NULL && temp->next->NO != n) {
    temp = temp->next;
  }
  if (temp->next == NULL) {
    printf("Watchpoint %d not found.\n", n);
    return;
  }
  WP *del = temp->next;
  temp->next = del->next;
  del->next = free_;
  free_ = del;
}

void wp_display() {
  WP *temp = head->next;
  while (temp != NULL) {
    printf("%d\t %-8s\t %s\n", temp->NO, "Watchpoint", temp->e);
    temp = temp->next;
  }
}

int check_change() {
  WP *temp = head->next;
  int change_num = 0;
  while (temp != NULL) {
    bool success = true;
    uint32_t val = expr(temp->e, &success);
    if (success && temp->value != val) {
      printf("\nWatchpoint %d: %s\n\n"
          "Old value = %u (0x%08x)\n"
          "New value = %u (0x%08x)\n",
          temp->NO, temp->e,
          temp->value, temp->value,
          val, val);
      temp->value = val;
      change_num++;
    }
    temp = temp->next;
  }
  return change_num;
}

