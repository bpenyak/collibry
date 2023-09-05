#ifndef _MEM_HELPER_H_
#define _MEM_HELPER_H_

#include <stdint.h>

void *pvPortCalloc(size_t count, size_t size);
void *pvPortRealloc(void *mem, size_t newsize);

#endif // _MEM_HELPER_H_