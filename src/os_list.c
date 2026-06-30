#include "os_list.h"
#include <stddef.h>

void os_list_init(os_list_t *list) {
    if (list != NULL) {
        list->head = NULL;
        list->tail = NULL;
        list->size = 0;
    }
}

bool os_list_is_empty(const os_list_t *list) {
    return (list == NULL || list->size == 0);
}

uint32_t os_list_size(const os_list_t *list) {
    return (list == NULL) ? 0 : list->size;
}

void os_list_push_front(os_list_t *list, os_list_node_t *node) {
    if (list == NULL || node == NULL) return;

    node->next = list->head;
    node->prev = NULL;

    if (list->head != NULL) {
        list->head->prev = node;
    } else {
        list->tail = node;
    }

    list->head = node;
    list->size++;
}

void os_list_push_back(os_list_t *list, os_list_node_t *node) {
    if (list == NULL || node == NULL) return;

    node->next = NULL;
    node->prev = list->tail;

    if (list->tail != NULL) {
        list->tail->next = node;
    } else {
        list->head = node;
    }

    list->tail = node;
    list->size++;
}

os_list_node_t *os_list_pop_front(os_list_t *list) {
    if (list == NULL || list->head == NULL) return NULL;

    os_list_node_t *node = list->head;
    list->head = node->next;

    if (list->head != NULL) {
        list->head->prev = NULL;
    } else {
        list->tail = NULL;
    }

    node->next = NULL;
    node->prev = NULL;
    list->size--;

    return node;
}

os_list_node_t *os_list_pop_back(os_list_t *list) {
    if (list == NULL || list->tail == NULL) return NULL;

    os_list_node_t *node = list->tail;
    list->tail = node->prev;

    if (list->tail != NULL) {
        list->tail->next = NULL;
    } else {
        list->head = NULL;
    }

    node->next = NULL;
    node->prev = NULL;
    list->size--;

    return node;
}

void os_list_remove(os_list_t *list, os_list_node_t *node) {
    if (list == NULL || node == NULL || list->size == 0) return;
    if (node->prev == NULL && list->head != node) return;

    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        list->head = node->next;
    }

    if (node->next != NULL) {
        node->next->prev = node->prev;
    } else {
        list->tail = node->prev;
    }

    node->next = NULL;
    node->prev = NULL;
    list->size--;
}
