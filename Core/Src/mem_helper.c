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

/*-----------------------------------------------------------*/

void *sdrammemcpy(void *dest, const void *src, size_t size)
{
  uint8_t *dest_ptr = dest;
  uint8_t *src_ptr = (uint8_t *)src;
  uint32_t dest_addr = (uint32_t)&dest_ptr;

  if ((dest_addr % 4) == 0)
  {
    memcpy(dest_ptr, src_ptr, size);
  }
  else
  {
    while (size > 0)
    {
      *dest_ptr = *src_ptr;
      dest_ptr ++;
      src_ptr ++;
      size --;
      dest_addr = (uint32_t)&dest_ptr;

      if ((dest_addr % 4) == 0)
      {
        memcpy(dest_ptr, src_ptr, size);
        break;
      }
    }
  }

  return dest;
}
