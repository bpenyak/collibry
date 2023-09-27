#ifndef PRINT_SERVER_H_
#define PRINT_SERVER_H_


#define USE_PRINT_SERVER	1

#if USE_PRINT_SERVER

/***************************************/
// Print Server Config
/***************************************/
#define PRINT_SERVER_USE_TYPE_BUFF     1 // 1 - Stream Buffer by FreeRtos
                                         // 2 - queue by FreeRtos
                                         // 3 - global buffer
                                         // 4 - Message buffers by FreeRtos

#define PRINT_SERVER_TASK_DELAY_MS     1   //Delay in ms
#define PRINT_SERVER_BUFF_SIZE         5000 //


typedef enum
{
	PRINT_SERVER_ERROR = 0,
	PRINT_SERVER_OK,

	PRINT_SERVER_ERR_VALUE,
} print_server_result;

print_server_result print_server_init();

print_server_result print_server_deinit();

print_server_result print_server_write_data(char* ptr, int len);

void print_server_dying_gasp(void);

#endif // USE_PRINT_SERVER

#endif // PRINT_SERVER_H_
