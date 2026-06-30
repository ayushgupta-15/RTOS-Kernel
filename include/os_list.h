#ifndef OS_LIST_H
#define OS_LIST_H

#include <stdint.h>
#include <stdbool.h>

typedef struct os_list_node
{
    struct os_list_node *next;
    struct os_list_node *prev;
} os_list_node_t;

typedef struct
{
    os_list_node_t *head;
    os_list_node_t *tail;
    uint32_t size;
} os_list_t;

void os_list_init(os_list_t *list);
bool os_list_is_empty(const os_list_t *list);
uint32_t os_list_size(const os_list_t *list);
void os_list_push_front(os_list_t *list, os_list_node_t *node);
void os_list_push_back(os_list_t *list, os_list_node_t *node);
os_list_node_t *os_list_pop_front(os_list_t *list);
os_list_node_t *os_list_pop_back(os_list_t *list);
void os_list_remove(os_list_t *list, os_list_node_t *node);

#endif // OS_LIST_H
