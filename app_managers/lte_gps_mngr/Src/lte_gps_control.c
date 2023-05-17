#include "stdio.h"
#include "stdlib.h"
#include "lte_gps_control.h"
#include "FreeRTOS.h"
#include "common_types.h"
#include "cmsis_os.h"
#include "string.h"
#include "lte_gps_communication.h"
#include "print_logs.h"
#include "semphr.h"

/* Start/Stop GPS session for cmd CGPS */
typedef enum {
  GPS_SESSION_OFF = 0,
  GPS_SESSION_ON,

  GPS_SESSION_ERROR,
}gps_session_status_t;

static bool send_response_at_cmd (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size);

extern UART_HandleTypeDef huart2;
SemaphoreHandle_t xSemaphore;

osThreadId_t modemTaskHandle;
/* Definitions for Task */
const osThreadAttr_t modemTask_attributes = {
  .name = MODEM_TASK_NAME,
  .stack_size = MODEM_TASK_STACK_SIZE,
  .priority = MODEM_TASK_PRIORITY,
};


static int isDigit(char ch) {
    return ch >= '0' && ch <= '9';
}

static void parse_parameters(const char* str, int* numbers, int* count) {
    const char* p = str;
    int number = 0;
    int isNumber = 0;

    while (*p) {
        if (isDigit(*p)) {
            number = number * 10 + (*p - '0');
            isNumber = 1;
        } else if (isNumber) {
            numbers[*count] = number;
            (*count)++;
            number = 0;
            isNumber = 0;
        }
        p++;
    }
    if (isNumber) {
        numbers[*count] = number;
        (*count)++;
    }
}

static bool lte_gps_check_pincod(void){
	bool ret_val = false;

	return ret_val;
}

static bool lte_gps_reset(void){
	bool ret_val = false;

	return ret_val;
}

//Initializes the GPS driver. Initializes the necessary periphery and OS resources.
bool lte_gps_drv_init(void){
  bool ret_val = true;
  
  //create LTE task
  modemTaskHandle = osThreadNew(modemTask, NULL, &modemTask_attributes);
  if (modemTaskHandle == NULL){
    //Task not created
    return false;
  }
  //create Mutex for synchronization send receive data
  xSemaphore = xSemaphoreCreateMutex();
  if( xSemaphore == NULL ) {
    //Mutex not created
    return false;
  }
  //Init LTE GPS communication
  usart_open(&huart2);
  
  //Enable LTE GPS module
  HAL_GPIO_WritePin(LTE_GPS_Power_GPIO_Port,LTE_GPS_Power_Pin, GPIO_PIN_SET);
  
  return ret_val;
}


//Deinitializes the GPS driver. Deinitializes the necessary periphery and OS resources.
bool lte_gps_drv_deinit(void){
  bool ret_val = false;
  osStatus_t status;
  
  vSemaphoreDelete(xSemaphore);
  status = osThreadTerminate(modemTaskHandle);
  if (status != osOK) {
    // Thread was not terminated successfully
    ret_val = false;
  }
  usart_close(&huart2);
  
  return ret_val;
}

gps_session_status_t get_gps_session_status(void){

  gps_session_status_t ret_val = GPS_SESSION_ERROR;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;

  if(send_response_at_cmd(MODULE_READ_AT_CMD_CGPS, result, &result_size)){
    if( (strstr (result, MODULE_RESPONSE_OK) != NULL ) &&
    	(strstr (result, MODULE_READ_AT_CMD_CGPS) != NULL) ){

      int get_count_param = 0;
      int get_params[2] = {0};

      parse_parameters(result, get_params, &get_count_param);

      if(get_params[0] < GPS_SESSION_ERROR){
	    ret_val = get_params[0];
	  }
    }
  }
  return ret_val;
}

#warning TEST FUNCTION 
//Enable the GPS tracking feature
bool lte_gps_drv_enable_geo_track(void){
	bool ret_val = false;
	char result[MAX_MESSAGE_LENGTH] = {0};
	uint16_t result_size = 0;
	char l_at_cmd[MAX_MESSAGE_LENGTH] = {0};

	// Check AT cmd
	if(send_response_at_cmd(MODULE_TEST_AT_CMD_CGPS, result, &result_size)){
		if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
			memset(result, '\0', MAX_MESSAGE_LENGTH);
			if(send_response_at_cmd(MODULE_READ_AT_CMD_CGPS, result, &result_size)){
				if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
					memset(result, '\0', MAX_MESSAGE_LENGTH);
					strcpy( l_at_cmd, MODULE_WRITE_AT_CMD_CGPS);
					strcat( l_at_cmd, "1,1");
					if(send_response_at_cmd(l_at_cmd, result, &result_size)){
						if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
							memset(result, '\0', MAX_MESSAGE_LENGTH);
							memset(l_at_cmd, '\0', MAX_MESSAGE_LENGTH);
							strcpy( l_at_cmd, MODULE_WRITE_AT_CMD_CGPSAUTO);
							strcat( l_at_cmd, "1");
							if(send_response_at_cmd(l_at_cmd, result, &result_size)){
								if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
									printf("AT_CMD_CGPSAUTO \r\n");
								}
							}
						}
					}
				}

			}else{
				ret_val	= false;
			}

		}else{
			ret_val	= false;
		}

	}else{
		return false;
	}

	return ret_val;
}


void modemTask(void *argument)
{

  printf("Start Task MODEM LTE \r\n");

  uint8_t recv[MAX_MESSAGE_LENGTH] = {0};
  uint16_t recv_length = 0;

  //lte_gps_drv_enable_geo_track();

  printf ("result = %d \r\n",get_gps_session_status());

  for(;;)
  {
    recv_length = usart_recv(recv, MAX_MESSAGE_LENGTH-1);
    if (recv_length)
    {
      recv[recv_length] = 0;
      printf("RECV OTHER DATA - %s\r\n", recv);
    }
    osDelay(100);
  }
  /* USER CODE END StartDefaultTask */
}


static bool send_response_at_cmd (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size){

  bool ret_val = false;
  
  if ((send_at_cmd == NULL )||
     (resp_data == NULL)  ||
     (resp_data_size == NULL)){
    
    //Invalid value
    return ret_val;
  }
  
  uint16_t l_resp_data_size = 0;
  uint8_t attempts_get_resp = 0;
  char l_at_cmd[MAX_MESSAGE_LENGTH] = {0};
  
  if (xSemaphore != NULL ) {
  //semaphore enable
    if( xSemaphoreTake( xSemaphore, ( TickType_t ) 10 ) == pdTRUE ) {
      strcpy( l_at_cmd, send_at_cmd);
      strcat( l_at_cmd, MODULE_SIGN_AFTER_CMD);
      
      if (usart_send((uint8_t*)l_at_cmd, strlen(l_at_cmd))){
      
        printf("SEND - %s \r\n", l_at_cmd);
        
        do{
          osDelay(1000);
          l_resp_data_size = usart_recv((uint8_t*)resp_data, MAX_MESSAGE_LENGTH-1);
        
          //if try more than "NUMBER_OF_ATTEMPTS_WAIT_RESPONCE" times
          attempts_get_resp ++;
        
        } while((!l_resp_data_size) && (NUMBER_OF_ATTEMPTS_WAIT_RESPONCE != attempts_get_resp));
        
        if(l_resp_data_size != 0){
  	      *resp_data_size = l_resp_data_size;
  	      printf("RECV - %s\r\n", resp_data);
        
  	      if( strstr(resp_data, send_at_cmd) != NULL ){
  	        ret_val	= true;
  	      }else{
  	        //Answer was to unknown commands
  	        ret_val	= false;
  	      }
        }
      
      } else {
      	ret_val	= false;
      }
      xSemaphoreGive( xSemaphore );
    }
  } else {
  	//AT commands is busy
  	ret_val	= false;
  }
  
  return ret_val;
}


//Processes the raw data and saves the result into it’s own internal buffer
bool lte_gps_drv_proc_raw_data(void){
	bool ret_val = false;

	return ret_val;
}

//Get latest geoposition catched by driver
bool lte_gps_drv_get_geoposition(void){
	bool ret_val = false;

	return ret_val;
}

//Get latest UTC date and time catched by driver
bool lte_gps_drv_get_date_time(void){
	bool ret_val = false;

	return ret_val;
}

/*Connect to remote webserver. Open TCP connection and keep it till server will
  initiate disconnect or till lte_drv_disconnect function call
*/

#warning FUNCTIONS IN PROGRESS
static int lte_gps_parse_CSQ_response(char *response) {
    int rssi = 0;
    char *token;
    token = strtok(response, MODULE_TOKEN_BETWEEN_VALUE);
    while (token != NULL) {
        if (strcmp(token, "+CSQ") == 0) {
            token = strtok(NULL, MODULE_TOKEN_BETWEEN_VALUE);
            rssi = atoi(token);
            break;
        }
        token = strtok(NULL, MODULE_TOKEN_BETWEEN_VALUE);
    }
    return rssi;
}

bool lte_gps_drv_connect(void){
	bool ret_val = false;
	char result[MAX_MESSAGE_LENGTH] = {0};
	uint16_t result_size = 0;

	// Check AT cmd
	if(send_response_at_cmd(MODULE_READ_AT_CMD_PIN, result, &result_size)){
		if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
		    ret_val	= true;
		}else{
			//send PIN code
			ret_val	= false;
		}

	}else{
		return false;
	}

	memset(result, '\0', MAX_MESSAGE_LENGTH);

	if(send_response_at_cmd(MODULE_EXECUTION_AT_CMD_CSQ, result, &result_size)){
		if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
			char response[] = MODULE_DEFAULT_VALUE_CMD_CSQ;
			if(MODULE_EXECUTION_CMD_CSQ_ERROR == lte_gps_parse_CSQ_response(response)){
				//have no signal
				return false;
			}

			ret_val	= true;
		}else{
			//send PIN code
			ret_val	= false;
		}

	}else{
		return false;
	}

	return ret_val;
}

//Disconnects from remote webserver
bool lte_gps_drv_disconnect(void){
	bool ret_val = false;

	return ret_val;
}

//Send raw char[] data to the recently opened TCP socket
bool lte_gps_drv_send(void){
	bool ret_val = false;

	return ret_val;
}

//Get state of a driver
bool lte_gps_drv_get_state(void){
	bool ret_val = false;

	return ret_val;
}




