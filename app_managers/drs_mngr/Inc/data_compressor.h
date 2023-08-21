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



RV_t miniz_compres(char *source_str, char *compressing_str, uint32_t *cmp_size);
RV_t miniz_decompres(char *source_str, uint32_t data_len, char *compressing_str, uint32_t cmp_len);
RV_t lz4_compression(char *source_str, char *compressing_str, uint32_t *cmp_size);
RV_t lz4_decompression(char *source_str, uint32_t data_len, char *compressing_str, uint32_t cmp_len);


#ifdef __cplusplus
}
#endif

#endif /* __DATA_COMPRESSOR__ */
