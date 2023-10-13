
#ifndef _TLS_ERRORS_H_
#define _TLS_ERRORS_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef int tls_err_t;

/* Definitions for error constants. */
#define TLS_OK          0       /*!< tls_err_t value indicating success (no error) */
#define TLS_FAIL        -1      /*!< Generic tls_err_t code indicating failure */

#define TLS_ERR_NO_MEM              0x101   /*!< Out of memory */
#define TLS_ERR_INVALID_ARG         0x102   /*!< Invalid argument */
#define TLS_ERR_INVALID_STATE       0x103   /*!< Invalid state */
#define TLS_ERR_INVALID_SIZE        0x104   /*!< Invalid size */
#define TLS_ERR_NOT_FOUND           0x105   /*!< Requested resource not found */
#define TLS_ERR_NOT_SUPPORTED       0x106   /*!< Operation or feature not supported */
#define TLS_ERR_TIMEOUT             0x107   /*!< Operation timed out */
#define TLS_ERR_INVALID_RESPONSE    0x108   /*!< Received response was invalid */
#define TLS_ERR_INVALID_CRC         0x109   /*!< CRC or checksum was invalid */
#define TLS_ERR_INVALID_VERSION     0x10A   /*!< Version was invalid */
#define TLS_ERR_INVALID_MAC         0x10B   /*!< MAC address was invalid */
#define TLS_ERR_NOT_FINISHED        0x10C   /*!< Operation has not fully completed */

#define TLS_ERR_WIFI_BASE           0x3000  /*!< Starting number of WiFi error codes */
#define TLS_ERR_MESH_BASE           0x4000  /*!< Starting number of MESH error codes */
#define TLS_ERR_FLASH_BASE          0x6000  /*!< Starting number of flash error codes */
#define TLS_ERR_HW_CRYPTO_BASE      0xc000  /*!< Starting number of HW cryptography module error codes */
#define TLS_ERR_MEMPROT_BASE        0xd000  /*!< Starting number of Memory Protection API error codes */


#define TLS_ERR_BASE           0x8000             /*!< Starting number of TLS error codes */

/* generic tls error codes */
#define TLS_ERR_CANNOT_RESOLVE_HOSTNAME           (TLS_ERR_BASE + 0x01)  /*!< Error if hostname couldn't be resolved upon tls connection */
#define TLS_ERR_CANNOT_CREATE_SOCKET              (TLS_ERR_BASE + 0x02)  /*!< Failed to create socket */
#define TLS_ERR_UNSUPPORTED_PROTOCOL_FAMILY       (TLS_ERR_BASE + 0x03)  /*!< Unsupported protocol family */
#define TLS_ERR_FAILED_CONNECT_TO_HOST            (TLS_ERR_BASE + 0x04)  /*!< Failed to connect to host */
#define TLS_ERR_SOCKET_SETOPT_FAILED              (TLS_ERR_BASE + 0x05)  /*!< failed to set/get socket option */
#define TLS_ERR_CONNECTION_TIMEOUT                (TLS_ERR_BASE + 0x06)  /*!< new connection in tls_low_level_conn connection timeouted */
#define TLS_ERR_SE_FAILED                         (TLS_ERR_BASE + 0x07)  /*< tls use Secure Element returned failed */
#define TLS_ERR_TCP_CLOSED_FIN                    (TLS_ERR_BASE + 0x08)  /*< tls's TPC transport connection has benn closed (in a clean way) */

/* mbedtls specific error codes */
#define TLS_ERR_MBEDTLS_CERT_PARTLY_OK                    (TLS_ERR_BASE + 0x10)  /*!< mbedtls parse certificates was partly successful */
#define TLS_ERR_MBEDTLS_CTR_DRBG_SEED_FAILED              (TLS_ERR_BASE + 0x11)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_SSL_SET_HOSTNAME_FAILED           (TLS_ERR_BASE + 0x12)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_SSL_CONFIG_DEFAULTS_FAILED        (TLS_ERR_BASE + 0x13)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_SSL_CONF_ALPN_PROTOCOLS_FAILED    (TLS_ERR_BASE + 0x14)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_X509_CRT_PARSE_FAILED             (TLS_ERR_BASE + 0x15)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_SSL_CONF_OWN_CERT_FAILED          (TLS_ERR_BASE + 0x16)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_SSL_SETUP_FAILED                  (TLS_ERR_BASE + 0x17)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_SSL_WRITE_FAILED                  (TLS_ERR_BASE + 0x18)  /*!< mbedtls api returned error */
#define TLS_ERR_MBEDTLS_PK_PARSE_KEY_FAILED               (TLS_ERR_BASE + 0x19)  /*!< mbedtls api returned failed  */
#define TLS_ERR_MBEDTLS_SSL_HANDSHAKE_FAILED              (TLS_ERR_BASE + 0x1A)  /*!< mbedtls api returned failed  */
#define TLS_ERR_MBEDTLS_SSL_CONF_PSK_FAILED               (TLS_ERR_BASE + 0x1B)  /*!< mbedtls api returned failed  */
#define TLS_ERR_MBEDTLS_SSL_TICKET_SETUP_FAILED           (TLS_ERR_BASE + 0x1C)  /*!< mbedtls api returned failed  */

/**
* Definition of errors reported from IO API (potentially non-blocking) in case of error:
* - tls_conn_read()
* - tls_conn_write()
*/
#ifdef CONFIG_TLS_USING_MBEDTLS
#define TLS_ERR_SSL_WANT_READ                          MBEDTLS_ERR_SSL_WANT_READ
#define TLS_ERR_SSL_WANT_WRITE                         MBEDTLS_ERR_SSL_WANT_WRITE
#define TLS_ERR_SSL_TIMEOUT                            MBEDTLS_ERR_SSL_TIMEOUT
#endif /*CONFIG_TLS_USING_MBEDTLS */

/**
* Definition of different types/sources of error codes reported
* from different components
*/
typedef enum {
    TLS_ERR_TYPE_UNKNOWN = 0,
    TLS_ERR_TYPE_SYSTEM,                /*!< System error -- errno */
    TLS_ERR_TYPE_MBEDTLS,               /*!< Error code from mbedTLS library */
    TLS_ERR_TYPE_MBEDTLS_CERT_FLAGS,    /*!< Certificate flags defined in mbedTLS */
    TLS_ERR_TYPE,                       /*!< TLS error type -- tls_err_t  */
    TLS_ERR_TYPE_MAX,                   /*!< Last err type -- invalid entry */
} tls_error_type_t;

typedef struct tls_last_error* tls_error_handle_t;

/**
*  @brief Error structure containing relevant errors in case tls error occurred
*/
typedef struct tls_last_error {
    int       last_error;           /*!< error code (based on TLS_ERR_TLS_BASE) of the last occurred error */
    int       tls_error_code;       /*!< tls error code from last tls failed api */
    int       tls_flags;            /*!< last certification verification flags */
} tls_last_error_t;

#ifdef __cplusplus
}
#endif

#endif //_TLS_ERRORS_H_
