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
#define REMOTE_LOGS_BUFFER_LEN          (1024 * 10)

/***************************************/
// Local variables
/***************************************/
static StreamBufferHandle_t remote_logs_stream_buffer_handle = NULL;
static bool remote_logs_report_state = false;
__attribute__((section("sdram_block"))) static char debug_logs_dump_buffer[REMOTE_LOGS_EXTRACT_BYTES_NUM] = { 0 };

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

    if (enable == 0)
    {
        xStreamBufferReset();
    }
    remote_logs_report_state = enable;
}   

// NOTE: size of *str buffer must be equal or more than REMOTE_LOGS_EXTRACT_BYTES_NUM
int remote_logs_extract_data(char *str)
{
    assert_param(str != NULL);

    int len = 0;

    if (NULL != remote_logs_stream_buffer_handle)
    {
        len = (int)xStreamBufferReceive(remote_logs_stream_buffer_handle, (void *)str, REMOTE_LOGS_EXTRACT_BYTES_NUM, 0);   
    }

    return len;
}

/*void drs_get_data_dump_str_buffer(uint8_t **dump_buf, uint32_t *dump_str_len)
{
    assert_param(dump_buf != NULL);
    assert_param(dump_str_len != NULL);

    *dump_buf = drs_status.dump_buf;
    *dump_str_len = drs_status.dump_str_len;
}*/

void remote_logs_prepare_data(char **str, int *len)
{
    assert_param(str != NULL);
    assert_param(len != NULL);

    *len = remote_logs_extract_data(debug_logs_dump_buffer);
    *str = debug_logs_dump_buffer;
}