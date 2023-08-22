/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DATA_COMPRESSOR__
#define __DATA_COMPRESSOR__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "main.h"
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include "logs.h"
#include <string.h>  
#include <stdlib.h>  
#include "lz4.h"    
#include "logs.h"

#define DATA_COMPRESSING_USE_COMPRESSION  1
#define DATA_COMPRESSING_FOR_SIZE 1

#ifndef DATA_COMPRESSING_FOR_SIZE
  #define DATA_COMPRESSING_FOR_SPEED
#endif

#define DATA_COMPRESSOR_LOG_ENABLE          1
#define DATA_COMPRESSOR_MINIZ_DCMPRS_CHECK  1

RV_t  data_compresing(char *source_str, char *compressing_str, uint32_t *cmp_size);

#ifdef __cplusplus
}
#endif

#endif /* __DATA_COMPRESSOR__ */
