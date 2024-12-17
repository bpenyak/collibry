#ifndef __TLS_ERROR_CAPTURE_INTERNAL_H__
#define __TLS_ERROR_CAPTURE_INTERNAL_H__
/**
* Note: this is an implementation placeholder for error logger.
* This version is internal to tls component and only saves single err of last occurred error
*/

#ifdef __cplusplus
extern "C" {
#endif

#include <FreeRTOS.h>
#include <task.h>
#include <mem_helper.h>

/**
 * Macro to allocate memory via FreeRTOS API
 */
#define TLS_INT_MEM_CALLOC(count, size) pvPortCalloc(count, size)

/**
 * Macro to free memory via FreeRTOS API
 */
#define TLS_INT_MEM_FREE(ptr) vPortFree(ptr)

/**
 * Error tracker logging macro to enable mapping tracking errors internally
 * or using an external/global implementation
 */
#define TLS_INT_EVENT_TRACKER_CAPTURE(h, type, code)

/**
 * @brief Internal tracker capture error
 *
 * This implementation saves latest errors of available types
 *
 * @param[in]  h        tls error handle
 * @param[in]  err_type Specific error type
 * @param[int] code     Error code to capture
 *
 */
void tls_internal_event_tracker_capture(tls_error_handle_t h, uint32_t type, int code);

/**
 * @brief Create internal tracker storage
 *
 * @return Error tracker handle if success or NULL if allocation error
 */
tls_error_handle_t tls_internal_event_tracker_create(void);

/**
 * @brief Destroy internal tracker storage
 *
 * @param[in]  h        tls error handle
 */
 void tls_internal_event_tracker_destroy(tls_error_handle_t h);

#ifdef __cplusplus
}
#endif

#endif //__TLS_ERROR_CAPTURE_INTERNAL_H__
