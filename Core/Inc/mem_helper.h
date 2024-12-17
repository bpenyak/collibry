#ifndef _MEM_HELPER_H_
#define _MEM_HELPER_H_

#include <stdint.h>

#define container_of(ptr, type, member) ({                   \
        const typeof( ((type *)0)->member ) *__mptr = (ptr); \
        (type *)((char *)__mptr - offsetof(type,member));})

void *pvPortCalloc(size_t count, size_t size);
void *pvPortRealloc(void *mem, size_t newsize);
void *sdrammemcpy(void *dest, const void *src, size_t size);


#endif // _MEM_HELPER_H_