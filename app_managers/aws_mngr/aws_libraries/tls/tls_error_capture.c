#include "tls.h"
#include "tls_error_capture_internal.h"

typedef struct tls_error_storage {
    struct tls_last_error parent;   /*!< standard tls last error container */
    int    sock_errno;              /*!< last socket error captured in tls */
} tls_error_storage_t;

void tls_internal_event_tracker_capture(tls_error_handle_t h, uint32_t type, int code)
{
    if (h) {
        tls_error_storage_t * storage = container_of(h, tls_error_storage_t, parent);

        if (type == TLS_ERR_TYPE) {
            storage->parent.last_error = code;
        } else if (type == TLS_ERR_TYPE_MBEDTLS) {
            storage->parent.tls_error_code = code;
        } else if (type == TLS_ERR_TYPE_MBEDTLS_CERT_FLAGS) {
            storage->parent.tls_flags = code;
        } else if (type == TLS_ERR_TYPE_SYSTEM) {
            storage->sock_errno = code;
        }
    }
}

tls_error_handle_t tls_internal_event_tracker_create(void)
{
    // Allocating internal error storage which extends the parent type
    // `tls_last_error` defined at interface level
    struct tls_error_storage* storage = TLS_INT_MEM_CALLOC(1, sizeof(struct tls_error_storage));
    return &storage->parent;
}

void tls_internal_event_tracker_destroy(tls_error_handle_t h)
{
    tls_error_storage_t * storage = container_of(h, tls_error_storage_t, parent);
    TLS_INT_MEM_FREE(storage);
}

tls_err_t tls_get_and_clear_error_type(tls_error_handle_t h, tls_error_type_t type, int *code)
{
    if (h && type < TLS_ERR_TYPE_MAX && code) {
        tls_error_storage_t * storage = container_of(h, tls_error_storage_t, parent);
        if (type == TLS_ERR_TYPE) {
            *code = storage->parent.last_error;
            storage->parent.last_error = 0;
        } else if (type == TLS_ERR_TYPE_MBEDTLS) {
            *code = storage->parent.tls_error_code;
            storage->parent.tls_error_code = 0;
        } else if (type == TLS_ERR_TYPE_MBEDTLS_CERT_FLAGS) {
            *code = storage->parent.tls_flags;
            storage->parent.tls_flags = 0;
        } else if (type == TLS_ERR_TYPE_SYSTEM) {
            *code = storage->sock_errno;
            storage->sock_errno = 0;
        } else {
            return TLS_ERR_INVALID_ARG;
        }
        return TLS_OK;
    }
    return TLS_ERR_INVALID_ARG;
}
