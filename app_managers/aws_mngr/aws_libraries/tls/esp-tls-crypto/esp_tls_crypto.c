#include "tls_crypto.h"
#include "logs.h"
#include "mbedtls/sha1.h"
#include "mbedtls/base64.h"
#define _crypto_sha1 crypto_sha1_mbedtls
#define _crypto_base64_encode crypto_bas64_encode_mbedtls

#define CRYPTO_TLS  "CTLS"

static int crypto_sha1_mbedtls( const unsigned char *input,
                                    size_t ilen,
                                    unsigned char output[20])
{
  int ret = mbedtls_sha1_ret(input, ilen, output);
  if (ret != 0) {
    DBG_ERR(CRYPTO_TLS, "Error in calculating sha1 sum , Returned 0x%02X", ret);
  }
  return ret;
}

static int crypto_bas64_encode_mbedtls( unsigned char *dst, size_t dlen,
                                        size_t *olen, const unsigned char *src,
                                        size_t slen)
{
  return mbedtls_base64_encode(dst, dlen, olen, src, slen);
}

int crypto_sha1( const unsigned char *input,
                 size_t ilen,
                 unsigned char output[20])
{
  return _crypto_sha1(input, ilen, output);
}

int crypto_base64_encode(unsigned char *dst, size_t dlen, size_t *olen,
                         const unsigned char *src, size_t slen )
{
  return _crypto_base64_encode(dst, dlen, olen, src, slen);
}
