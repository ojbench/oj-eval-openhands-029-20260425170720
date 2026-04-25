





/*
 * test.c - Simple test program for malloc lab
 */
#include <stdio.h>
#include "mm.h"

int main()
{
    /* Initialize the malloc package */
    if (mm_init() < 0) {
        printf("Initialization failed\n");
        return 1;
    }

    /* Test malloc and free */
    int *p1 = (int *)malloc(10 * sizeof(int));
    if (p1 == NULL) {
        printf("malloc failed\n");
        return 1;
    }

    /* Initialize the allocated memory */
    for (int i = 0; i < 10; i++) {
        p1[i] = i;
    }

    /* Print the values */
    printf("Values: ");
    for (int i = 0; i < 10; i++) {
        printf("%d ", p1[i]);
    }
    printf("\n");

    /* Test free */
    free(p1);

    /* Test realloc */
    int *p2 = (int *)realloc(NULL, 5 * sizeof(int));
    if (p2 == NULL) {
        printf("realloc failed\n");
        return 1;
    }

    /* Initialize the reallocated memory */
    for (int i = 0; i < 5; i++) {
        p2[i] = i * 2;
    }

    /* Print the values */
    printf("Reallocated values: ");
    for (int i = 0; i < 5; i++) {
        printf("%d ", p2[i]);
    }
    printf("\n");

    /* Test calloc */
    int *p3 = (int *)calloc(3, sizeof(int));
    if (p3 == NULL) {
        printf("calloc failed\n");
        return 1;
    }

    /* Print the values (should be zero) */
    printf("Calloc values: ");
    for (int i = 0; i < 3; i++) {
        printf("%d ", p3[i]);
    }
    printf("\n");

    /* Free the remaining memory */
    free(p2);
    free(p3);

    printf("All tests passed!\n");
    return 0;
}





