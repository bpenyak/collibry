#include <string.h>
#include "mem_helper.h"
#include "FreeRTOS.h"
#include "task.h"

void *pvPortCalloc(size_t count, size_t size)
{
	void *p;

	/* allocate 'count' objects of size 'size' */
	p = pvPortMalloc(count * size);
	if (p) {
		/* zero the memory */
		memset(p, 0, count * size);
	}
	return p;
}

/*-----------------------------------------------------------*/

void *pvPortRealloc(void *mem, size_t newsize)
{
	void *p;
	p = pvPortMalloc(newsize);

	if (p) {
		/* Copy the contents of the old region */
		if (mem != NULL) {
			memcpy(p, mem, newsize);
			vPortFree(mem);
		}
	}

	return p;
}
