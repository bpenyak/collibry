/***************************************/
// Includes
/***************************************/
#include "remote_logs.h"
#include "main.h"
#include "FreeRTOS.h"
#include "stream_buffer.h"

/***************************************/
// Definitions
/***************************************/
#define REMOTE_LOGS_BUFFER_LEN          4096

/***************************************/
// Local variables
/***************************************/
static StreamBufferHandle_t remote_logs_stream_buffer_handle = NULL;
static bool remote_logs_report_state = false;

/***************************************/
// Global functions
/***************************************/
RV_t remote_logs_init(void)
{
    RV_t status = RV_FAILURE;

    if (NULL == remote_logs_stream_buffer_handle)
    {
        remote_logs_stream_buffer_handle = xStreamBufferCreate(REMOTE_LOGS_BUFFER_LEN, 1);
        if (remote_logs_stream_buffer_handle)
        {
            status = RV_SUCCESS;
        }
    }

    return status;
}

void remote_logs_write_data(char *str, int len)
{
    assert_param(str != NULL);
    assert_param(len > 0);

    if ((NULL != remote_logs_stream_buffer_handle) && 
        (true == remote_logs_report_state))
    {
        // Just in case of possible calling this function from an ISR
        xStreamBufferSendFromISR(remote_logs_stream_buffer_handle, (void *) str, (size_t) len, 0);
    }
}

void remote_logs_enable(bool enable)
{
    assert_param((enable == true) || (enable == false));

    remote_logs_report_state = enable;
}   

// NOTE: size of *str buffer must be equal or more than REMOTE_LOGS_EXTRACT_BYTES_NUM
int remote_logs_extract_data(char *str)
{
    int len = 0;

    if (NULL != remote_logs_stream_buffer_handle)
    {
        len = (int)xStreamBufferReceive(remote_logs_stream_buffer_handle, (void *)str, REMOTE_LOGS_EXTRACT_BYTES_NUM, 0);   
    }

    return len;
}