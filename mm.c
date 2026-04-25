


/* mm.c - Simple malloc package based on explicit free list */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>

#include "mm.h"
#include "memlib.h"

/* Basic constants and macros */
#define WSIZE       8       /* Word and header/footer size (bytes) */
#define DSIZE       16      /* Double word size (bytes) */
#define CHUNKSIZE  (1<<12)  /* Extend heap by this amount (bytes) */

#define MAX(x, y) ((x) > (y)? (x) : (y))

/* Pack a size and allocated bit into a word */
#define PACK(size, alloc)  ((size) | (alloc))

/* Read and write a word at address p */
#define GET(p)       (*(unsigned long *)(p))
#define PUT(p, val)  (*(unsigned long *)(p) = (unsigned long)(val))

/* Read the size and allocated fields from address p */
#define GET_SIZE(p)  (GET(p) & ~0x7)
#define GET_ALLOC(p) (GET(p) & 0x1)

/* Given block ptr bp, compute address of its header and footer */
#define HDRP(bp)       ((char *)(bp) - WSIZE)
#define FTRP(bp)       ((char *)(bp) + GET_SIZE(HDRP(bp)) - DSIZE)

/* Given block ptr bp, compute address of next and previous blocks */
#define NEXT_BLKP(bp)  ((char *)(bp) + GET_SIZE(((char *)(bp) - WSIZE)))
#define PREV_BLKP(bp)  ((char *)(bp) - GET_SIZE(((char *)(bp) - DSIZE)))

/* Given block ptr bp, compute address of next and previous free blocks */
#define NEXT_FREEP(bp) (*(void **)(bp))
#define PREV_FREEP(bp) (*(void **)(bp + WSIZE))

/* Global variables */
static char *heap_listp = 0;  /* Pointer to first block */
static char *free_listp = 0;  /* Pointer to first free block */

/* Function prototypes for internal helper routines */
static void *extend_heap(size_t words);
static void *coalesce(void *bp);
static void *find_fit(size_t asize);
static void place(void *bp, size_t asize);
static void insert_free_block(void *bp);
static void remove_free_block(void *bp);

/*
 * mm_init - Initialize the malloc package.
 * Returns 0 if successful, -1 otherwise.
 */
int mm_init(void)
{
    /* Initialize the memory system */
    mem_init();

    /* Create the initial empty heap */
    if ((heap_listp = mem_sbrk(4*WSIZE)) == (void *)-1)
        return -1;
    PUT(heap_listp, 0);                          /* Alignment padding */
    PUT(heap_listp + (1*WSIZE), PACK(DSIZE, 1)); /* Prologue header */
    PUT(heap_listp + (2*WSIZE), PACK(DSIZE, 1)); /* Prologue footer */
    PUT(heap_listp + (3*WSIZE), PACK(0, 1));     /* Epilogue header */
    heap_listp += (2*WSIZE);

    /* Initialize the free list */
    free_listp = NULL;

    /* Extend the empty heap with a free block of CHUNKSIZE bytes */
    if (extend_heap(CHUNKSIZE/WSIZE) == NULL)
        return -1;
    return 0;
}

/*
 * malloc - Allocate a block with at least size bytes of payload
 * Returns the address of the allocated block if successful, NULL otherwise.
 */
void *malloc(size_t size)
{
    size_t asize;      /* Adjusted block size */
    size_t extendsize; /* Amount to extend heap if no fit */
    char *bp;

    /* Ignore spurious requests */
    if (size == 0)
        return NULL;

    /* Adjust block size to include overhead and alignment reqs. */
    if (size <= DSIZE)
        asize = 2*DSIZE;
    else
        asize = DSIZE * ((size + (DSIZE) + (DSIZE-1)) / DSIZE);

    /* Search the free list for a fit */
    if ((bp = find_fit(asize)) != NULL) {
        place(bp, asize);
        return bp;
    }

    /* No fit found. Get more memory and place the block */
    extendsize = MAX(asize, CHUNKSIZE);
    if ((bp = extend_heap(extendsize/WSIZE)) == NULL)
        return NULL;
    place(bp, asize);
    return bp;
}

/*
 * free - Free a block
 */
void free(void *bp)
{
    if (bp == NULL)
        return;

    size_t size = GET_SIZE(HDRP(bp));

    PUT(HDRP(bp), PACK(size, 0));
    PUT(FTRP(bp), PACK(size, 0));
    coalesce(bp);
}

/*
 * realloc - Change the size of an allocated block
 * Returns the address of the reallocated block if successful, NULL otherwise.
 */
void *realloc(void *ptr, size_t size)
{
    void *oldptr = ptr;
    void *newptr;
    size_t copySize;

    if (size == 0) {
        free(ptr);
        return NULL;
    }

    if (ptr == NULL)
        return malloc(size);

    newptr = malloc(size);
    if (newptr == NULL)
        return NULL;

    /* Copy the old data */
    copySize = GET_SIZE(HDRP(oldptr));
    if (size < copySize)
        copySize = size;
    memcpy(newptr, oldptr, copySize);

    /* Free the old block */
    free(oldptr);
    return newptr;
}

/*
 * calloc - Allocate a block of memory for an array of nmemb elements of size bytes each
 * The allocated memory is set to zero.
 * Returns the address of the allocated block if successful, NULL otherwise.
 */
void *calloc(size_t nmemb, size_t size)
{
    void *ptr;
    size_t total_size = nmemb * size;

    ptr = malloc(total_size);
    if (ptr != NULL)
        memset(ptr, 0, total_size);
    return ptr;
}

/*
 * mm_checkheap - Check the heap for consistency
 * This function is called to check the heap for consistency.
 * It checks various invariants of the heap structure.
 */
void mm_checkheap(void)
{
    char *bp = heap_listp;

    /* Check prologue header */
    if (GET_SIZE(HDRP(heap_listp)) != DSIZE || !GET_ALLOC(HDRP(heap_listp)))
        printf("Bad prologue header\n");

    /* Check each block in the heap */
    for (bp = heap_listp; GET_SIZE(HDRP(bp)) > 0; bp = NEXT_BLKP(bp)) {
        /* Check header/footer consistency */
        if (GET_SIZE(HDRP(bp)) != GET_SIZE(FTRP(bp)))
            printf("Header/Footer mismatch\n");

        /* Check block alignment */
        if ((size_t)bp % DSIZE)
            printf("Block not aligned\n");

        /* Check if allocated blocks are in the free list */
        if (!GET_ALLOC(HDRP(bp))) {
            /* This is a free block, check if it's in the free list */
            char *free_bp = free_listp;
            int found = 0;
            while (free_bp != NULL) {
                if (free_bp == bp) {
                    found = 1;
                    break;
                }
                free_bp = NEXT_FREEP(free_bp);
            }
            if (!found)
                printf("Free block not in free list\n");
        }
    }

    /* Check epilogue header */
    if (GET_SIZE(HDRP(bp)) != 0 || !GET_ALLOC(HDRP(bp)))
        printf("Bad epilogue header\n");

    /* Check free list consistency */
    char *prev = NULL;
    char *curr = free_listp;
    while (curr != NULL) {
        /* Check if block is actually free */
        if (GET_ALLOC(HDRP(curr)))
            printf("Allocated block in free list\n");

        /* Check if pointers are consistent */
        if (PREV_FREEP(curr) != prev)
            printf("Free list pointers inconsistent\n");

        prev = curr;
        curr = NEXT_FREEP(curr);
    }
}

/* 
 * extend_heap - Extend heap with free block and return its block pointer
 */
static void *extend_heap(size_t words)
{
    char *bp;
    size_t size;

    /* Allocate an even number of words to maintain alignment */
    size = (words % 2) ? (words+1) * WSIZE : words * WSIZE;
    if ((long)(bp = mem_sbrk(size)) == -1)
        return NULL;

    /* Initialize free block header/footer and the epilogue header */
    PUT(HDRP(bp), PACK(size, 0));         /* Free block header */
    PUT(FTRP(bp), PACK(size, 0));         /* Free block footer */
    PUT(HDRP(NEXT_BLKP(bp)), PACK(0, 1)); /* New epilogue header */

    /* Insert the new free block into the free list */
    insert_free_block(bp);

    /* Coalesce if the previous block was free */
    return coalesce(bp);
}

/*
 * coalesce - Boundary tag coalescing. Return ptr to coalesced block
 */
static void *coalesce(void *bp)
{
    size_t prev_alloc = GET_ALLOC(FTRP(PREV_BLKP(bp)));
    size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));
    size_t size = GET_SIZE(HDRP(bp));

    if (prev_alloc && next_alloc) {            /* Case 1 */
        /* Do nothing */
    }

    else if (prev_alloc && !next_alloc) {      /* Case 2 */
        /* Remove the next block from the free list */
        remove_free_block(NEXT_BLKP(bp));
        size += GET_SIZE(HDRP(NEXT_BLKP(bp)));
        PUT(HDRP(bp), PACK(size, 0));
        PUT(FTRP(bp), PACK(size, 0));
    }

    else if (!prev_alloc && next_alloc) {      /* Case 3 */
        /* Remove the previous block from the free list */
        remove_free_block(PREV_BLKP(bp));
        size += GET_SIZE(HDRP(PREV_BLKP(bp)));
        PUT(FTRP(bp), PACK(size, 0));
        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
        bp = PREV_BLKP(bp);
    }

    else {                                     /* Case 4 */
        /* Remove both previous and next blocks from the free list */
        remove_free_block(PREV_BLKP(bp));
        remove_free_block(NEXT_BLKP(bp));
        size += GET_SIZE(HDRP(PREV_BLKP(bp))) +
                GET_SIZE(FTRP(NEXT_BLKP(bp)));
        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
        PUT(FTRP(NEXT_BLKP(bp)), PACK(size, 0));
        bp = PREV_BLKP(bp);
    }

    /* Insert the coalesced block into the free list */
    insert_free_block(bp);
    return bp;
}

/* 
 * find_fit - Find a fit for a block with asize bytes 
 */
static void *find_fit(size_t asize)
{
    /* First fit search */
    void *bp;
    for (bp = free_listp; bp != NULL; bp = NEXT_FREEP(bp)) {
        if (GET_SIZE(HDRP(bp)) >= asize)
            return bp;
    }
    return NULL; /* No fit */
}

/* 
 * place - Place block of asize bytes at start of free block bp 
 *         and split if remainder would be at least minimum block size
 */
static void place(void *bp, size_t asize)
{
    size_t csize = GET_SIZE(HDRP(bp));

    /* Remove the block from the free list */
    remove_free_block(bp);

    if ((csize - asize) >= (2*DSIZE)) {
        /* Split the block */
        PUT(HDRP(bp), PACK(asize, 1));
        PUT(FTRP(bp), PACK(asize, 1));
        bp = NEXT_BLKP(bp);
        PUT(HDRP(bp), PACK(csize-asize, 0));
        PUT(FTRP(bp), PACK(csize-asize, 0));
        /* Insert the new free block into the free list */
        insert_free_block(bp);
    }
    else {
        /* Don't split the block */
        PUT(HDRP(bp), PACK(csize, 1));
        PUT(FTRP(bp), PACK(csize, 1));
    }
}

/* 
 * insert_free_block - Insert a free block into the explicit free list
 *                     using LIFO (Last In, First Out) policy
 */
static void insert_free_block(void *bp)
{
    /* Set the next and previous pointers of the new block */
    NEXT_FREEP(bp) = free_listp;
    PREV_FREEP(bp) = NULL;

    /* Update the previous pointer of the current first block */
    if (free_listp != NULL)
        PREV_FREEP(free_listp) = bp;

    /* Update the free list head to point to the new block */
    free_listp = bp;
}

/* 
 * remove_free_block - Remove a free block from the explicit free list
 */
static void remove_free_block(void *bp)
{
    /* Update the next pointer of the previous block */
    if (PREV_FREEP(bp) == NULL)
        free_listp = NEXT_FREEP(bp);
    else
        NEXT_FREEP(PREV_FREEP(bp)) = NEXT_FREEP(bp);

    /* Update the previous pointer of the next block */
    if (NEXT_FREEP(bp) != NULL)
        PREV_FREEP(NEXT_FREEP(bp)) = PREV_FREEP(bp);
}


