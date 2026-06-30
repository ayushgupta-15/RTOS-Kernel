#include <stdio.h>
#include "os_list.h"

// Helper struct to mimic an intrusive node container
typedef struct {
    int id;
    os_list_node_t node;
} item_t;

int main(void) {
    int errors = 0;
    os_list_t list;

    printf("--------------------------------\n");
    printf("RTOS Linked List Tests\n");
    printf("--------------------------------\n\n");

    // Test 1: Init
    os_list_init(&list);
    if (os_list_size(&list) == 0 && list.head == NULL && list.tail == NULL && os_list_is_empty(&list)) {
        printf("PASS: Init\n\n");
    } else {
        printf("FAIL: Init\n\n");
        errors++;
    }

    item_t items[1000]; // Pre-allocate items to avoid malloc
    for (int i = 0; i < 1000; i++) {
        items[i].id = i + 1; // 1, 2, 3 ...
    }

    // Test 2: Push Front
    os_list_init(&list);
    os_list_push_front(&list, &items[0].node); // 1
    os_list_push_front(&list, &items[1].node); // 2
    os_list_push_front(&list, &items[2].node); // 3
    
    os_list_node_t *curr = list.head;
    if (curr == &items[2].node && curr->next == &items[1].node && curr->next->next == &items[0].node && list.size == 3) {
        printf("PASS: Push Front\n\n");
    } else {
        printf("FAIL: Push Front\n\n");
        errors++;
    }

    // Test 3: Push Back
    os_list_init(&list);
    os_list_push_back(&list, &items[0].node); // 1
    os_list_push_back(&list, &items[1].node); // 2
    os_list_push_back(&list, &items[2].node); // 3
    
    curr = list.head;
    if (curr == &items[0].node && curr->next == &items[1].node && curr->next->next == &items[2].node && list.size == 3) {
        printf("PASS: Push Back\n\n");
    } else {
        printf("FAIL: Push Back\n\n");
        errors++;
    }

    // Test 4: Pop Front
    os_list_init(&list);
    os_list_push_back(&list, &items[0].node);
    os_list_push_back(&list, &items[1].node);
    os_list_push_back(&list, &items[2].node);
    os_list_node_t *p1 = os_list_pop_front(&list);
    os_list_node_t *p2 = os_list_pop_front(&list);
    os_list_node_t *p3 = os_list_pop_front(&list);
    
    if (p1 == &items[0].node && p2 == &items[1].node && p3 == &items[2].node && os_list_size(&list) == 0) {
        printf("PASS: Pop Front\n\n");
    } else {
        printf("FAIL: Pop Front\n\n");
        errors++;
    }

    // Test 5: Pop Back
    os_list_init(&list);
    os_list_push_back(&list, &items[0].node);
    os_list_push_back(&list, &items[1].node);
    os_list_push_back(&list, &items[2].node);
    p1 = os_list_pop_back(&list);
    p2 = os_list_pop_back(&list);
    p3 = os_list_pop_back(&list);
    
    if (p1 == &items[2].node && p2 == &items[1].node && p3 == &items[0].node && os_list_size(&list) == 0) {
        printf("PASS: Pop Back\n\n");
    } else {
        printf("FAIL: Pop Back\n\n");
        errors++;
    }

    // Test 6: Remove Middle
    os_list_init(&list);
    os_list_push_back(&list, &items[0].node);
    os_list_push_back(&list, &items[1].node);
    os_list_push_back(&list, &items[2].node);
    os_list_remove(&list, &items[1].node); // Remove 2
    if (list.size == 2 && list.head == &items[0].node && list.tail == &items[2].node &&
        list.head->next == &items[2].node && list.tail->prev == &items[0].node) {
        printf("PASS: Remove Middle\n\n");
    } else {
        printf("FAIL: Remove Middle\n\n");
        errors++;
    }

    // Test 7: Remove Head
    os_list_init(&list);
    os_list_push_back(&list, &items[0].node);
    os_list_push_back(&list, &items[1].node);
    os_list_push_back(&list, &items[2].node);
    os_list_remove(&list, &items[0].node);
    if (list.size == 2 && list.head == &items[1].node && list.head->prev == NULL) {
        printf("PASS: Remove Head\n\n");
    } else {
        printf("FAIL: Remove Head\n\n");
        errors++;
    }

    // Test 8: Remove Tail
    os_list_init(&list);
    os_list_push_back(&list, &items[0].node);
    os_list_push_back(&list, &items[1].node);
    os_list_push_back(&list, &items[2].node);
    os_list_remove(&list, &items[2].node);
    if (list.size == 2 && list.tail == &items[1].node && list.tail->next == NULL) {
        printf("PASS: Remove Tail\n\n");
    } else {
        printf("FAIL: Remove Tail\n\n");
        errors++;
    }

    // Test 9: Empty List
    os_list_init(&list);
    if (os_list_pop_front(&list) == NULL && os_list_pop_back(&list) == NULL && list.size == 0) {
        printf("PASS: Empty List\n\n");
    } else {
        printf("FAIL: Empty List\n\n");
        errors++;
    }

    // Test 10: Stress Test (1000 Nodes)
    os_list_init(&list);
    for (int i = 0; i < 1000; i++) {
        os_list_push_back(&list, &items[i].node);
    }
    int stress_errors = 0;
    if (os_list_size(&list) != 1000) stress_errors++;
    for (int i = 0; i < 1000; i++) {
        os_list_node_t *popped = os_list_pop_front(&list);
        if (popped != &items[i].node) stress_errors++;
    }
    if (os_list_size(&list) != 0 || list.head != NULL || list.tail != NULL) stress_errors++;

    if (stress_errors == 0) {
        printf("PASS: Stress Test (1000 Nodes)\n");
    } else {
        printf("FAIL: Stress Test (1000 Nodes)\n");
        errors++;
    }

    printf("\n--------------------------------\n");
    if (errors == 0) {
        printf("ALL TESTS PASSED\n");
    } else {
        printf("SOME TESTS FAILED: %d errors\n", errors);
    }
    printf("--------------------------------\n");

    return errors;
}
