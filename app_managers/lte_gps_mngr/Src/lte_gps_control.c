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
#include "string.h"
#include "lwip.h"
#include "lwip_http.h"

/* Start/Stop GPS session for cmd CGPS */

#define SWITCH_POINT_LONG 1000000
#define SWITCH_POINT_SHORT 1000000

typedef enum {
  GPS_SESSION_OFF = 0,
  GPS_SESSION_ON,

  GPS_SESSION_ERROR,
}gps_session_status_t;

typedef struct gps_raw_data{
  int64_t latitude;
  char latitudeDir;
  int64_t longitude;
  char longitudeDir;
  int date;
  int64_t time;
  int64_t altitude;
  int64_t speed;
  int64_t course;
}gps_raw_data_t;

extern UART_HandleTypeDef huart2;
SemaphoreHandle_t xSemaphore;
SemaphoreHandle_t http_lte_sem;

osThreadId_t modemTaskHandle;
/* Definitions for Task */
const osThreadAttr_t modemTask_attributes = {
  .name = MODEM_TASK_NAME,
  .stack_size = MODEM_TASK_STACK_SIZE,
  .priority = MODEM_TASK_PRIORITY,
};

static bool send_response_at_raw (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size);
static bool send_response_at_cmd (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size);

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

static void lte_gps_hw_reboot(void){

  //Disable LTE GPS module
  HAL_GPIO_WritePin(LTE_GPS_Power_GPIO_Port,LTE_GPS_Power_Pin, GPIO_PIN_RESET);

  osDelay(MODULE_HW_RESET_DELAY_MS);

  //Enable LTE GPS module
  HAL_GPIO_WritePin(LTE_GPS_Power_GPIO_Port,LTE_GPS_Power_Pin, GPIO_PIN_SET);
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
#if COMMUNICATE_TYPE
  usart_open(&huart2);
#else
  lte_at_cmd_init();
#endif
  //Enable LTE GPS module
  //HAL_GPIO_WritePin(LTE_GPS_Power_GPIO_Port,LTE_GPS_Power_Pin, GPIO_PIN_RESET);
  lte_gps_hw_reboot();
  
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
    if( strstr (result, MODULE_RESPONSE_OK) != NULL ){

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

static bool get_gps_raw_data(uint8_t* raw_data, uint16_t* size_raw_data){

  if((raw_data == NULL) || (size_raw_data == NULL)){
    return false;
  }
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_EXECUTION_AT_CMD_CGPSINFO, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      memcpy(raw_data, result, result_size);
      ret_val = true;
    }
  }
  return ret_val;
}

static bool gps_session_control(bool status){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  char l_at_cmd[10] = {'\0'};
  
    strcpy( l_at_cmd, MODULE_WRITE_AT_CMD_CGPS);
  
  if(status){
    strcat( l_at_cmd, "1"); //enable
  }else{
    strcat( l_at_cmd, "0"); //dissable
  }
  
  if (send_response_at_cmd(l_at_cmd, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      ret_val	= true;
    }else{
      //send PIN code
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_echo(bool status){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if(status){
    ret_val = send_response_at_cmd(MODULE_WRITE_ENABLE_ECHO, result, &result_size);
  }else{
    ret_val = send_response_at_cmd(MODULE_WRITE_DISABLE_ECHO, result, &result_size);
  }
  if (ret_val){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      ret_val	= true;
    }else{
      //send PIN code
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_switch_to_AT_mode(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  do{
	if (send_response_at_raw(MODULE_WRITE_SWITCH_AT_MODE, result, &result_size)){
	  if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
		ret_val	= true;
	  }else{
	    //send PIN code
	    ret_val	= false;
	  }
    }
  }while(ret_val == false);
  ret_val	= true;
  return ret_val;
}

static bool lte_module_switch_to_DATA_mode(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_SWITCH_DATA_MODE, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_CONNECT) != NULL ){
      ret_val	= true;
    }else{
      ret_val	= false;
    }
  }
  return ret_val;
}



static bool lte_module_enter_PIN_code(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  char write_cmd[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;

  memset(write_cmd,'\0', MAX_MESSAGE_LENGTH);
  if (send_response_at_cmd(MODULE_TEST_AT_CMD_PIN, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_STATE_READY) != NULL ){
      ret_val	= true;
    }else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PIN) != NULL ){
      //send PIN code
    	sprintf(write_cmd, MODULE_WRITE_AT_CMD_PIN, MODULE_WRITE_PIN);

    	if (send_response_at_cmd(write_cmd, result, &result_size)){
    	    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
    	      printf("PIN CODE IS OK - %d", MODULE_WRITE_PIN);

    	      memset(write_cmd,'\0', MAX_MESSAGE_LENGTH);
    	      sprintf(write_cmd, MODULE_WRITE_UNLOCK_PIN_CODE, MODULE_WRITE_PIN);
    	      if (send_response_at_cmd(write_cmd, result, &result_size)){
    	        if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
    	        	printf("PIN CODE UNLOK !!!");
    	        }else{
    	        	printf("PIN CODE UNLOK ERROR !!!");
    	        	for(;;);
    	        }
    	      }
    	      ret_val	= true;
    	    }else{
    	      printf("PIN CODE IS ERROR - %d", MODULE_WRITE_PIN);
    	      for(;;);
    	      ret_val	= false;
    	    }
    	}
    }else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PUK) != NULL ){
      //send PIN code
    	printf("PLEASE UNLOK PUK !!!");
    	for(;;);

    }else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PHSIM_PIN) != NULL ){
      //send PIN code
      printf("PLEASE UNLOK PHSIM PIN !!!");
      for(;;);

    }else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PIN2) != NULL ){
      //send PIN code
      printf("PLEASE UNLOK PHSIM PIN2 !!!");
      for(;;);

    }else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PUK2) != NULL ){
      //send PIN code
      printf("PLEASE UNLOK PHSIM PUK2 !!!");
      for(;;);
    }else{

      ret_val	= false;
    }
  }
  return ret_val;
}



static bool lte_module_respond(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_TEST_AT, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
        ret_val	= true;
    }else{
      //send PIN code
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_check_signal(uint16_t* rssi, uint8_t* ber){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_EXECUTION_AT_CMD_CSQ, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      
      int get_count_param = 0;
      int get_params[2] = {0};
      
      parse_parameters(result, get_params, &get_count_param);
      if(get_count_param == 2){
        *rssi = get_params[0];
        *ber = get_params[1];
        ret_val = true;
      }
    }
  }
  return ret_val;
}

static bool lte_module_check_network_register(uint16_t* network, uint8_t* status){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_READ_AT_CMD_CREG, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
    
      int get_count_param = 0;
      int get_params[2] = {0};
    
      parse_parameters(result, get_params, &get_count_param);
      if(get_count_param == 2){
        *network = get_params[0];
        *status = get_params[1];
        ret_val = true;
      }
    }
  }
  return ret_val;
}

static bool lte_module_set_identefair(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_AT_CMD_CGTCONT, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      ret_val	= true;
    }
  }
  return ret_val;
}

static bool lte_module_call_internet(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_ATD_CMD_APN_CONNECT, result, &result_size)){
    if( strstr(result, MODULE_RESPONSE_CONNECT) != NULL ){
      ret_val	= true;
    }
  }
  return ret_val;
}

static bool lte_gsm_connect_to_internet(void){
  
  bool modem_is_work = false;
  uint8_t check_times = 0;

  while( (modem_is_work == false) && (check_times < 10)){
	  check_times ++;
  //Set the Context Identifier = 1
  //Enable internet protocol = IP or PPP
  printf("LTE module enable context identifier - ");
  if(lte_module_set_identefair() == true){
    printf("OK \r\n");
    check_times = 0;
    //switch state
  }else{
    printf("ERROR \r\n");
    osDelay(10000);
    continue;
  }
  
  //Call Access Point Name
  printf("LTE module call internet - ");
  if(lte_module_call_internet() == true){
    printf("OK \r\n");
    check_times = 0;
    //switch state
  }else{
    printf("ERROR \r\n");
    osDelay(10000);
    continue;
  }
  modem_is_work = true;
  }
  return modem_is_work;
}

static bool lte_gsm_is_work(void){
  
  bool modem_is_work = false;
  uint8_t check_times = 0;
  
  while( (modem_is_work == false) && (check_times < 10)){
  
  check_times ++;
  //Disable Echo mode (ATE1)
#if !CHECK_ECHO
  printf("LTE disable ECHO - ");
  if(lte_module_echo(false) == true){
    printf("OK \r\n");
    check_times = 0;
    //switch state
    //continue;
  }else{
    printf("ERROR \r\n");
    osDelay(10000);
    continue;
  }
#endif //!CHECK_ECHO
  
  // Check connect to device (AT command)
  printf("LTE module respond - ");
  if(lte_module_respond() == true){
    printf("OK \r\n");
    check_times = 0;
    //switch state
    //continue;
  }else{
    printf("ERROR \r\n");
    osDelay(10000);
    continue;
  }
  
    // Check SIM card (AT command)
  uint16_t rssi = 0;
  uint8_t ber = 0;
  printf("LTE module received signal indication ");
  if(lte_module_check_signal(&rssi, &ber) == true){
    printf(" <rssi> = %d, <ber> = %d \r\n", rssi, ber);

    if(rssi < 1){
    	continue;
    }

    check_times = 0;
    //switch state
    //continue;
  }else{
    printf("ERROR \r\n");
    osDelay(10000);
    continue;
  }
  
  // Check signal level (AT command)
  uint16_t network = 0;
  uint8_t status = 0;
  printf("LTE module received network register ");
  if(lte_module_check_network_register(&network, &status) == true){
    printf(" <network> = %d, <status> = %d \r\n", network, status);
    check_times = 0;
    //switch state
    //continue;
  }else{
    printf("ERROR \r\n");
    osDelay(10000);
    continue;
  }
  modem_is_work = true;
  }

  modem_is_work = lte_module_enter_PIN_code();

  return modem_is_work;
}

void modemTask(void *argument)
{
  printf("Start Task MODEM LTE \r\n");

  uint8_t at_recv[MAX_MESSAGE_LENGTH] = {0};
  uint16_t at_recv_length = 0;

  http_lte_sem = xSemaphoreCreateMutex();
  if( http_lte_sem == NULL ) {
    //Mutex not created
    printf("MUTEX - ERROR");
  }


//Check LTE modem
  lte_gsm_is_work();
  
  if(GPS_SESSION_ON != get_gps_session_status()){
  printf("Enabling GPS \r\n");
  gps_session_control(true);
  }else{
  printf ("GPS enabled \r\n");
  }
  
//Get gps raw data
  get_gps_raw_data(at_recv, &at_recv_length);
  printf("GPS raw data - %s", at_recv);

#if CONNECT_TO_INTERNET
//connect to internet
//if all ok connect to internet and switch to PPP mode
  if (lte_gsm_connect_to_internet()){
  
    usart_open(&huart2);
    
    osDelay(10);
    
    MX_LWIP_Init();
    
    osDelay(10);
    
    http_client_init();
  }

#endif
  
  for(;;)
  {

  if (http_lte_sem != NULL ) {
	        //semaphore enable

	 if( xSemaphoreTake( http_lte_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE ) {

	 HAL_UART_AbortReceive(&huart2);
	 HAL_UART_DMAPause(&huart2);
	 HAL_UART_DMAStop(&huart2);
	 HAL_UART_DeInit(&huart2);

	 suspend_lwip_task();

	  MX_USART2_UART_Init();

	  TickType_t start = xTaskGetTickCount();

	  if(lte_module_switch_to_AT_mode()){
	  //if(send_at_command(MODULE_WRITE_SWITCH_AT_MODE, 3) == HAL_OK){
	  //if(HAL_UART_Transmit(&huart2, (uint8_t*)MODULE_WRITE_SWITCH_AT_MODE, 3, 1000) == HAL_OK){

		get_gps_raw_data(at_recv, &at_recv_length);
		printf("GPS raw data - %s", at_recv);

	  lte_module_switch_to_DATA_mode();
	  // send_at_command(MODULE_WRITE_SWITCH_DATA_MODE"\r\n", 6);
	  //HAL_UART_Transmit(&huart2, (uint8_t*)MODULE_WRITE_SWITCH_DATA_MODE, 6, 1000);
	  }

	  osDelay(10);

	  TickType_t end = xTaskGetTickCount();

	  resume_lwip_task();


	  TickType_t executionTime = end - start;

	  int executionTimeMs = executionTime * portTICK_PERIOD_MS;

	  printf("Time in ms - %d\r\n", executionTimeMs);
  
       xSemaphoreGive( http_lte_sem );
	 }
  }

  printf(" Wait 5sec. \r\n");
    osDelay(5000);
  }
  /* USER CODE END StartDefaultTask */
}

static bool send_response_at_raw (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size){

  bool ret_val = false;

  if ((send_at_cmd == NULL )||
     (resp_data == NULL)  ||
     (resp_data_size == NULL)){

    //Invalid value
    return ret_val;
  }

  uint16_t l_resp_data_size = 0;
  
  if (xSemaphore != NULL ) {
  //semaphore enable
    if( xSemaphoreTake( xSemaphore, ( TickType_t ) 100 ) == pdTRUE ) {
      
      if (send_at_command(send_at_cmd, strlen(send_at_cmd)) == HAL_OK){

#if DBG_AT_CMD
        printf("SEND - %s \r\n", send_at_cmd);
#endif //DBG_AT_CMD
        if (get_at_answer(resp_data, &l_resp_data_size) == HAL_OK){
          if(l_resp_data_size != 0){
            *resp_data_size = l_resp_data_size;
#if DBG_AT_CMD
        printf("RECV - %s\r\n", resp_data);
#endif //DBG_AT_CMD

#if CHECK_ECHO
        if( strstr(resp_data, send_at_cmd) != NULL ){
#endif //CHECK_ECHO
        ret_val	= true;
#if CHECK_ECHO
        }else{
        //Answer was to unknown commands
        ret_val	= false;
        }
#endif //CHECK_ECHO
          }
        }
      }
      xSemaphoreGive( xSemaphore );
    }
  } else {
    //AT commands is busy
    ret_val	= false;
  }
  
  return ret_val;
}


static bool send_response_at_cmd (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size){
  
  bool ret_val = false;
  
  if ((send_at_cmd == NULL )||
     (resp_data == NULL)  ||
     (resp_data_size == NULL)){
  
    //Invalid value
    return ret_val;
  }
  
  char l_at_cmd[MAX_MESSAGE_LENGTH] = {0};
  
  strcpy( l_at_cmd, send_at_cmd);
  strcat( l_at_cmd, MODULE_SIGN_AFTER_CMD);
  
  ret_val = send_response_at_raw (l_at_cmd, resp_data, resp_data_size);
  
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

