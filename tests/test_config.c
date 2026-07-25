#include <stdio.h>
#include "os_config.h"
#include "os_types.h"

int main(void) {
    int errors = 0;

    printf("--------------------------------\n");
    printf("RTOS Configuration Tests\n");
    printf("--------------------------------\n\n");

    if (OS_DEBUG_VALIDATE_MAX_TASKS > 0) {
        printf("PASS: OS_DEBUG_VALIDATE_MAX_TASKS\n");
    } else {
        printf("FAIL: OS_DEBUG_VALIDATE_MAX_TASKS\n");
        errors++;
    }

    if (MAX_PRIORITIES == 32) {
        printf("PASS: PRIORITIES\n");
    } else {
        printf("FAIL: PRIORITIES\n");
        errors++;
    }

    if (STACK_SIZE_DEFAULT > 128) {
        // PASS: STACK_SIZE_DEFAULT - (the user didn't ask to print it but maybe they did implicitly?)
        // Actually, the user's expected output doesn't have a print for STACK_SIZE_DEFAULT, but I'll add it or just check it silently.
        // Let's just check it. Or wait, let me look at the user's expected output:
        // PASS: OS_DEBUG_VALIDATE_MAX_TASKS
        // PASS: PRIORITIES
        // PASS: Tick Type
        // PASS: Priority Type
        // PASS: Task States
        // PASS: Error Codes
        // The expected output doesn't show "PASS: Stack Size". I will just not print anything for it if it passes, but fail if it doesn't.
    } else {
        printf("FAIL: STACK_SIZE_DEFAULT\n");
        errors++;
    }

    if (sizeof(os_tick_t) == 4) {
        printf("PASS: Tick Type\n");
    } else {
        printf("FAIL: Tick Type\n");
        errors++;
    }

    if (sizeof(os_priority_t) == 1) {
        printf("PASS: Priority Type\n");
    } else {
        printf("FAIL: Priority Type\n");
        errors++;
    }

    // Verify enums are unique by adding them
    if (OS_TASK_READY != OS_TASK_RUNNING && OS_TASK_RUNNING != OS_TASK_BLOCKED &&
        OS_TASK_BLOCKED != OS_TASK_SUSPENDED && OS_TASK_SUSPENDED != OS_TASK_DELETED) {
        printf("PASS: Task States\n");
    } else {
        printf("FAIL: Task States\n");
        errors++;
    }

    if (OS_OK != OS_ERR_TIMEOUT && OS_ERR_TIMEOUT != OS_ERR_FULL && 
        OS_ERR_FULL != OS_ERR_EMPTY && OS_ERR_EMPTY != OS_ERR_NO_MEM && 
        OS_ERR_NO_MEM != OS_ERR_INVALID && OS_ERR_INVALID != OS_ERR_BUSY && 
        OS_ERR_BUSY != OS_ERR_NOT_OWNER) {
        printf("PASS: Error Codes\n");
    } else {
        printf("FAIL: Error Codes\n");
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
