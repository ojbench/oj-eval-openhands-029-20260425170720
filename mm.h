

/* mm.h - Header file for malloc package */
#ifndef _MM_H
#define _MM_H

/* Function prototypes */
int mm_init(void);
void *malloc(size_t size);
void free(void *ptr);
void *realloc(void *ptr, size_t size);
void *calloc(size_t nmemb, size_t size);
void mm_checkheap(void);

#endif /* _MM_H */

