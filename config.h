





/*
 * config.h - configuration file for malloc lab
 */
#ifndef _CONFIG_H
#define _CONFIG_H

/* Debugging options */
#define DEBUG 0

/* Basic constants */
#ifndef WSIZE
#define WSIZE       8       /* Word and header/footer size (bytes) */
#endif
#ifndef DSIZE
#define DSIZE       16      /* Double word size (bytes) */
#endif
#define CHUNKSIZE  (1<<12)  /* Extend heap by this amount (bytes) */

#endif /* _CONFIG_H */





