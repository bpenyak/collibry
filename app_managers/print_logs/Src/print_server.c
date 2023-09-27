/***************************************/
// Includes
/***************************************/
#include "print_server.h"
#include "usart.h"
#include "cmsis_os.h"
#include "stream_buffer.h"

#if USE_PRINT_SERVER
/***************************************/
// Definitions
/***************************************/
#define PRINT_SERVER_BUFFER_SIZE      512
#define PRINT_SERVER_UART_HAL_TIMEOUT 100
#define PRINT_SERVER_TASK_STACK_SIZE  (1024 * 2)
#define PRINT_SERVER_TASK_PRIORITY    (osPriority_t) (osPriorityIdle + 1)
#define PRINT_SERVER_TASK_NAME        "print_server_task"

/***************************************/
// Local variables
/***************************************/
#if (PRINT_SERVER_USE_TYPE_BUFF == 1)
static StreamBufferHandle_t print_server_stream_buffer_handle = NULL;
#endif // PRINT_SERVER_USE_TYPE_BUFF

static osThreadId_t print_server_task_handle;
// Definitions Print Server Task
static const osThreadAttr_t print_server_task_attributes = 
{
    .name = PRINT_SERVER_TASK_NAME,
    .stack_size = PRINT_SERVER_TASK_STACK_SIZE,
    .priority = PRINT_SERVER_TASK_PRIORITY,
};

/***************************************/
// Local functions
/***************************************/
/*!
* @brief Main print server task.
*/
static void print_server_task (void* param)
{
    uint16_t length = 0;
    uint8_t get_data[PRINT_SERVER_BUFFER_SIZE] = {0};
    
    for (;;)
    {
#if (PRINT_SERVER_USE_TYPE_BUFF == 1)
        if (NULL != print_server_stream_buffer_handle)
        {   
            if (xStreamBufferBytesAvailable(print_server_stream_buffer_handle))
            {
                length = xStreamBufferReceive(print_server_stream_buffer_handle, get_data, PRINT_SERVER_BUFFER_SIZE, 0);
                if (0 < length)
                {
                    HAL_UART_Transmit(&huart1, get_data, length, PRINT_SERVER_UART_HAL_TIMEOUT);
                }
            }
        }
#endif // PRINT_SERVER_USE_TYPE_BUFF
        vTaskDelay (PRINT_SERVER_TASK_DELAY_MS);
    }
}

/***************************************/
// Global functions
/***************************************/
/*!
* @brief Initialise print sever and create PrintServer task.
*
* @return PRINT_SERVER_ERROR
*         PRINT_SERVER_OK 
*/
print_server_result print_server_init ()
{
    print_server_result ret_val = PRINT_SERVER_ERROR;

    // create PrintServer task
    print_server_task_handle = osThreadNew (print_server_task, NULL, &print_server_task_attributes);
    if (NULL != print_server_task_handle)
    {
#if (PRINT_SERVER_USE_TYPE_BUFF == 1)
        // TODO: init stream buffer
        print_server_stream_buffer_handle = xStreamBufferCreate(PRINT_SERVER_BUFF_SIZE, 1);
        if (NULL != print_server_stream_buffer_handle)
        {
            ret_val = PRINT_SERVER_OK;
        }

#elif (PRINT_SERVER_USE_TYPE_BUFF == 2)
    // error: need to implement 
#elif (PRINT_SERVER_USE_TYPE_BUFF == 3)
    // error: need to implement 
#elif (PRINT_SERVER_USE_TYPE_BUFF == 4)
    // error: need to implement 
#endif //PRINT_SERVER_USE_TYPE_BUFF

    }

    return ret_val;
}

/*!
* @brief Deinit print sever and delete PrintServer task.
*
* @return PRINT_SERVER_ERROR
*         PRINT_SERVER_OK 
*/
print_server_result print_server_deinit ()
{
    print_server_result ret_val = PRINT_SERVER_ERROR;

    vTaskDelete (print_server_task_handle);

#if (PRINT_SERVER_USE_TYPE_BUFF == 1)
    vStreamBufferDelete (print_server_stream_buffer_handle);
#endif //PRINT_SERVER_USE_TYPE_BUFF

    return ret_val;
}

/*!
* @brief Write data to print sever.
*
* @param[in] ptr Pointer to data.
* @param[in] len Size data from pointer.
*
* @return PRINT_SERVER_ERROR
*         PRINT_SERVER_OK 
*/
print_server_result print_server_write_data (char* ptr, int len)
{
    print_server_result ret_val = PRINT_SERVER_ERROR;

    if (NULL != print_server_stream_buffer_handle)
    {
    	xStreamBufferSendFromISR (print_server_stream_buffer_handle, ( void * ) ptr, ( size_t ) len, 0);
    }

    return ret_val;
}

void print_server_dying_gasp(void)
{
    uint8_t get_data[PRINT_SERVER_BUFFER_SIZE] = {0};
    uint32_t length = 0;

    do
    {
        length = xStreamBufferReceive(print_server_stream_buffer_handle, get_data, PRINT_SERVER_BUFFER_SIZE, 0);
        if (0 < length)
        {
            HAL_UART_Transmit(&huart1, get_data, length, PRINT_SERVER_UART_HAL_TIMEOUT);
        }
        else
        {
            break;
        }
    } while (1);
    
    // TODO: add LED indication if needed
}

#endif  // USE_PRINT_SERVER
