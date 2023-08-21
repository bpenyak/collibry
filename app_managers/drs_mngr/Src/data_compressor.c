#include <stdio.h>
#include "data_compressor.h"
#include "uzlib.h"
#include "lz4.h"  
#include "miniz.h"
#include "logs.h"



typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint;

#define CMPR_MODULE    "CMPR"

RV_t miniz_compres(char *source_str, char *compressing_str, uint32_t *cmp_size)
{
  int cmp_status;
  uLong src_len = (uLong)strlen(source_str);
  uLong cmp_len = compressBound(src_len);
  uLong uncomp_len = src_len;
  uint total_succeeded = 0;

  do
  {
    if ((!source_str) || (!compressing_str))
    {
      return RV_FAILURE;
    }

    // Compress the string.
    cmp_status = compress(compressing_str, &cmp_len, (const unsigned char *)source_str, src_len);
    if (cmp_status != Z_OK)
    {
      DBG_CRT(CMPR_MODULE, "compress failed!\n");
      return RV_FAILURE;
    }

    DBG_CRT(CMPR_MODULE,"MINIZ Compressed from %u to %u bytes\n", (mz_uint32)src_len, (mz_uint32)cmp_len);
    *cmp_size = cmp_len;

    memset(source_str, 0, src_len);
    // // Decompress.
    // cmp_status = uncompress(source_str, &uncomp_len, compressing_str, cmp_len);

    // if (cmp_status != Z_OK)
    // {
    //   DBG_CRT(CMPR_MODULE,"Data uncompressed fail.\n");
    //   return RV_FAILURE;
    // }
    // if (uncomp_len != src_len)
    // {
    //   DBG_CRT(CMPR_MODULE,"Data uncompressed fail. Lenght is different\n");
    //   return RV_FAILURE;
    // }

    // DBG_CRT(CMPR_MODULE,"MINIZ Decompressed from %u to %u bytes\n", (mz_uint32)cmp_len, (mz_uint32)uncomp_len);

  } while (0);

  DBG_CRT(CMPR_MODULE,"Data compressed succefuly.\n");
  return RV_SUCCESS;
}

RV_t miniz_decompres(char *source_str, uint32_t data_len, char *compressing_str, uint32_t cmp_len)
{
  int cmp_status;
  uLong uncomp_len = data_len;

  do
  {
    if ((!source_str) || (!compressing_str))
    {
      return RV_FAILURE;
    }

    cmp_status = uncompress(source_str, &uncomp_len, compressing_str, cmp_len);

    if (cmp_status != Z_OK)
    {
      DBG_CRT(CMPR_MODULE,"Data decompressed fail.\n");
      return RV_FAILURE;
    }

  } while (0);

  DBG_CRT(CMPR_MODULE,"MINIZ Data decompressed succefuly. From %d to %d\n",cmp_len,  uncomp_len);
  return RV_SUCCESS;
}

RV_t lz4_compression(char *source_str, char *compressing_str, uint32_t *cmp_size)
{
  RV_t status = RV_SUCCESS;
  const int src_size = (int)(strlen(source_str) + 1);
  // LZ4 provides a function that will tell you the maximum size of compressed output based on input data via LZ4_compressBound().
  const int max_dst_size = LZ4_compressBound(src_size);
  int compressed_data_size = 0;

  do
  {
    if ((!compressing_str) || (!source_str))
    {
      break;
    }
    compressed_data_size = LZ4_compress_default(source_str, compressing_str, src_size, max_dst_size);
    // Check return_value to determine what happened.
    if (compressed_data_size <= 0)
    {
      DBG_LOG(CMPR_MODULE,"A 0 or negative result from LZ4_compress_default() indicates a failure trying to compress the data. ");
      break;
    }
    if (compressed_data_size > 0)
      *cmp_size = compressed_data_size;
      DBG_CRT(CMPR_MODULE," LZ4 Compressed succesful from %d to %d\n", src_size, compressed_data_size);
      status = RV_SUCCESS;

  } while (0);
   return status;
}

RV_t lz4_decompression(char *source_str, uint32_t data_len, char *compressing_str, uint32_t cmp_len)
{
  RV_t status = RV_SUCCESS;
  int decompressed_size = 0;

  do
  {
    if ((!compressing_str) || (!source_str))
    {
      break;
    }

  decompressed_size = LZ4_decompress_safe(compressing_str, source_str, cmp_len, data_len);

  if (decompressed_size <= 0)
  {
    DBG_LOG(CMPR_MODULE,"Decompression failed.");
    break;
  }
    status = RV_SUCCESS;
    DBG_CRT(CMPR_MODULE,"LZ4 decompressed data succesfuly, from %d to %d size",cmp_len,  decompressed_size);
  } while (0);

  return status;
}
