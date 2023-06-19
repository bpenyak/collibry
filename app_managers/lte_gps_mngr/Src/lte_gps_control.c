#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "drs.h"
#include "lte_gps_control.h"
#include "FreeRTOS.h"
#include "common_types.h"
#include "cmsis_os.h"
#include "lte_gps_communication.h"
#include "print_logs.h"
#include "semphr.h"
#include "lwip.h"
#include "lwip_http.h"
#include "stream_buffer.h"
#include "logs.h"


/* Start/Stop GPS session for cmd CGPS */
#define SWITCH_POINT_LONG   1000000
#define SWITCH_POINT_SHORT  1000000

#define AT_RETRY_COUNT      5
#define AT_RETRY_DELAY      2000
#define PPP_STATE_DELAY     5000

static gps_parse_data_t gps_data = {0};

#define RETRY_TIMES 10
#define RETRY_TIMEAUT_MS_WAIT 3000

#define LTE_GPS_MODEM "LGMM"

typedef enum 
{
  GPS_SESSION_OFF = 0,
  GPS_SESSION_ON,

  GPS_SESSION_ERROR,
}gps_session_status_t;

typedef enum 
{
  MODEM_AT_MODE,
  MODEM_DATA_MODE,

  MODE_COUNT,
} modem_mode_t;

typedef enum 
{
  MODEM_ERROR_NONE,
  MODEM_ERROR_COMMON,

  MODEM_ERROR_COUNT,
} modem_error_t;

typedef struct gps_raw_data
{
  int32_t latitude;
  char latitudeDir;
  int32_t longitude;
  char longitudeDir;
  struct tm time;
  int32_t altitude;
  int32_t speed;
  int32_t course;
}gps_raw_data_t;

typedef struct 
{
  bool is_valid;
  bool modem_power;
  bool modem_responded;
  bool pin_code_verified;
  bool network_connected;
  bool lte_connected;
  bool internet_connected;
  uint8_t at_state_error_counter;
  gps_session_status_t gps_session;
  bool sms_available;
  modem_mode_t modem_mode;
  modem_error_t error_code;
  //probably uint32_t timestamp;
} modem_status_t;

typedef enum 
{
  STATE_INIT,
  STATE_CHECK_MODEM,
  STATE_CHECK_PIN,
  STATE_CONNECT_NETWORK,
  STATE_CONNECT_INTERNET,
  STATE_RECONNECT_INTERNET,
  STATE_CHECK_GPS,
  STATE_CHECK_SMS,
  STATE_PPP,
  STATE_AT,
  STATE_CHECK_INTERNET,
  STATE_ERROR
} modem_state_t;

static bool send_response_at_cmd (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size, const char * resp_terminator);
static gps_session_status_t get_gps_session_status(void);
static bool gps_session_control(bool status);
static bool lte_gsm_connect_to_internet(void);

static bool lte_module_switch_to_DATA_mode(void);
static bool lte_module_switch_to_AT_mode(void);
static void request_GPS_data(void);

static bool state_init(modem_status_t * status_handle);
static bool state_check_modem(modem_status_t * status_handle);
static bool state_check_PIN(modem_status_t * status_handle);
static bool state_connect_lte_network(modem_status_t * status_handle);
static bool state_connect_internet(modem_status_t * status_handle);
static bool state_check_GPS(modem_status_t * status_handle);
static bool state_check_SMS(modem_status_t * status_handle);
static bool state_error(modem_status_t * status_handle);

static void show_modem_status(modem_status_t * status_handle);

static bool lte_gps_hw_reboot(void);
static bool lte_gps_hw_enable(void);
static bool lte_gps_hw_disable(void);

static bool lte_module_echo(bool status);
static bool lte_module_respond(void);
static bool lte_module_enable_dtr();
static bool lte_module_enter_PIN_code(void);
static bool lte_module_check_network_register(uint16_t* network, uint8_t* status);
static bool lte_module_check_gprs_network_register(uint16_t* network, uint8_t* status);

static bool check_internet_handler(modem_status_t *modem_status_handle);
static bool ppp_handler(modem_status_t *modem_status_handle);
static bool at_handler(modem_status_t *modem_status_handle);
static bool state_check_GPS(modem_status_t * status_handle);
static bool lte_module_check_attached_to_network(void);
static RV_t set_gps_data_to_datarecord(gps_parse_data_t data);
static RV_t update_rtc_from_gps(gps_parse_data_t data);
static bool lte_module_change_boudrate(uint32_t boudrate);
static bool state_reconnect_internet (modem_status_t * status_handle);
static bool lte_module_end_call_internet(void);
static bool lte_module_internet_is_registered(void);
static void modem_task(void *argument);
static void suspend_lwip(void);
static void resume_lwip(void);


static void modem_state_machine()
{
  modem_state_t	current_state = STATE_INIT;
  modem_status_t modem_status_handle = {0};

  for (;;)
  {
    switch (current_state)
    {
      case STATE_INIT:
	    if (!state_init(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Init state failure");
          current_state = STATE_ERROR;
        }
          else
        {
          current_state = STATE_CHECK_MODEM;
        }
        break;
      case STATE_CHECK_MODEM:
        if (!state_check_modem(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Check modem state failure");
          current_state = STATE_ERROR;
        }
        else
        {
          current_state = STATE_CHECK_PIN;
        }
        break;
      case STATE_CHECK_PIN:
        if (!state_check_PIN(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Check PIN CODE state failure");
          current_state = STATE_ERROR;
        }
        else
        {
          current_state = STATE_CONNECT_NETWORK;
        }
        break;
      case STATE_CONNECT_NETWORK:
        if (!state_connect_lte_network(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Connect LTE state failure");
          current_state = STATE_ERROR;
        }
        else
        {
          current_state = STATE_CHECK_GPS;
        }
        break;
        
      case STATE_CHECK_GPS:
        if (!state_check_GPS(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Check GPS state failure");
          current_state = STATE_ERROR;
        }
        else
        {
          current_state = STATE_CONNECT_INTERNET;
        }
        break;

      case STATE_CONNECT_INTERNET:
        if (!state_connect_internet(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Connect internet state failure");
          current_state = STATE_ERROR;
        }
        else
        {
       	  vTaskDelay(100);
          current_state = STATE_AT;
        }

        break;

      case STATE_RECONNECT_INTERNET:
        if (!state_reconnect_internet(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Connect internet state failure");
          current_state = STATE_ERROR;
        }
        else
        {
       	  vTaskDelay(100);
          current_state = STATE_AT;
        }

        break;

      case STATE_PPP:
        if (!ppp_handler(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "PPP state failure");
          current_state = STATE_ERROR;
        }
        else
        {
          current_state = STATE_AT;
        }

      case STATE_AT:
        if (!at_handler(&modem_status_handle))
        {
          modem_status_handle.at_state_error_counter++;
          if (modem_status_handle.at_state_error_counter < AT_RETRY_COUNT)
          {
            DBG_WRN(LTE_GPS_MODEM, "AT state failure. Will try to enter PPP mode in %lu seconds.", AT_RETRY_DELAY / configTICK_RATE_HZ);
            vTaskDelay(AT_RETRY_DELAY);
            current_state = STATE_PPP;
          }
          else
          {
            current_state = STATE_ERROR;
          }
        }
        else
        {
          modem_status_handle.at_state_error_counter = 0;
          current_state = STATE_CHECK_INTERNET;
        }

        break;

      case STATE_CHECK_INTERNET:
        if (!check_internet_handler(&modem_status_handle))
        {
          DBG_WRN(LTE_GPS_MODEM, "Check internet state failure");
          current_state = STATE_ERROR;
        }
        else
        {
          current_state = STATE_PPP;
        }

        break;

      case STATE_ERROR:
        state_error(&modem_status_handle);
        //current_state = STATE_RECONNECT_INTERNET;
        break;

      default:
    	current_state = STATE_ERROR;
    	break;
    }
  }
}

static bool state_init(modem_status_t * status_handle)
{
  bool ret_val = false;
  if (status_handle->is_valid == false)
  {
    status_handle->is_valid = true;
    status_handle->modem_responded = false;
    status_handle->pin_code_verified = false;
    status_handle->network_connected = false;
    status_handle->internet_connected = false;
    status_handle->gps_session = GPS_SESSION_OFF;
    status_handle->sms_available = false;
    status_handle->modem_mode = MODEM_AT_MODE;
    status_handle->error_code = MODEM_ERROR_NONE;

    if (lte_gps_hw_reboot())
    {
      status_handle->modem_power = true;
      DBG_LOG(LTE_GPS_MODEM, "Module init OK!");
      ret_val = true;
    }
    else
    {
      DBG_ERR(LTE_GPS_MODEM, "Something wrong when turning on the power");
    }
  }
  else
  {
    DBG_WRN(LTE_GPS_MODEM, "Module has already been initialized");
  }
  return ret_val;
}

static bool state_check_modem (modem_status_t * status_handle)
{
  bool ret_val = false;

  if(status_handle->is_valid && status_handle->modem_power)
  {
    uint8_t check_times = 0;
    bool ret_val_echo = false;
    bool ret_val_respond = false;
    bool ret_val_dtr = false;

    while ((ret_val == false) && (check_times < RETRY_TIMES))
    {
      check_times ++;
      if (!ret_val_echo)
      {
        //Disable ECHO for fast work
        ret_val_echo = lte_module_echo(false);
      }
      if ((!ret_val_respond) && ret_val_echo)
      {
        //Disable ECHO for fast work
        ret_val_respond = lte_module_respond();
      }
      if (ret_val_echo || ret_val_respond )
      {
        check_times = 0;
      }
      else
      {
        DBG_LOG(LTE_GPS_MODEM, "Try connect to modem attempt number %d from %d"
                , check_times, RETRY_TIMES);
        osDelay(RETRY_TIMEAUT_MS_WAIT);
        continue;
      }

      ret_val_dtr = lte_module_enable_dtr();
      if (false == ret_val_dtr)
      {
        DBG_ERR(LTE_GPS_MODEM, "Can't enable DTR feature. Retry...");
        osDelay(RETRY_TIMEAUT_MS_WAIT);
        continue;
      }

      if(lte_module_change_boudrate(FAST_BOUDRATE)){
    	  DBG_LOG(LTE_GPS_MODEM, "Change BaudRate to %d", FAST_BOUDRATE);
    	  usart_change_boudrate(FAST_BOUDRATE);
      }

      DBG_LOG(LTE_GPS_MODEM,"Modem responded is true");
      status_handle->modem_responded = true;
      ret_val = true;
    }
  }
  else
  {
    DBG_ERR(LTE_GPS_MODEM,"Modem is not INIT or disable power!");
  }
  return ret_val;
}

static bool state_check_PIN(modem_status_t * status_handle)
{
  bool ret_val = false;
  if ((status_handle->is_valid && status_handle->modem_power) 
      && status_handle->modem_responded)
  {
    ret_val = lte_module_enter_PIN_code();
    status_handle->pin_code_verified = ret_val;
    if(ret_val)
    {
      DBG_LOG(LTE_GPS_MODEM,"Modem check PIN and SIM is true");
    }
  }
  return ret_val;
}

static bool state_connect_lte_network(modem_status_t * status_handle)
{
  bool ret_val = false;
  uint8_t check_times = 0;

  while ((ret_val == false) && (check_times < RETRY_TIMES))
  {
    check_times ++;
    uint16_t network = 0;
    uint8_t status = 0;

    if(lte_module_check_network_register(&network, &status) == true){
      DBG_LOG(LTE_GPS_MODEM,"Network registration <network> = %d, <status> = %d \r\n", network, status);
      check_times = 0;
      status_handle->lte_connected = true;
    }else{
      DBG_LOG(LTE_GPS_MODEM,"Try get register to networkmodem attempt number %d from %d"
              , check_times, RETRY_TIMES);
      osDelay(RETRY_TIMEAUT_MS_WAIT);
      continue;
    }
    ret_val = true;
  }
  return ret_val;
}

static bool state_connect_internet(modem_status_t * status_handle)
{
    bool ret_val = false;

    if (lte_gsm_connect_to_internet())
    {
        usart_switch_rx_buf(UART_RX_BUF_PPP);

        osDelay(20);

        MX_LWIP_Init();

        osDelay(20);

        if (get_ppp_is_connect_internet())
        {
            http_client_init();
            status_handle->internet_connected = true;
            ret_val = true;
        }
        else
        {
            // TODO: Have no internet or ppp connect.
            // Reconnect the module.
        	pppDisconnect();
            DBG_ERR(LTE_GPS_MODEM, "Connect to internet is faled !");
        }
    }
    return ret_val;
}

static bool state_reconnect_internet (modem_status_t * status_handle)
{
    bool ret_val = false;

    // TODO: verify our current mode - AT or DATA
    // for instance -> send "AT\r\n"

    // check whether we have active internet call

    lte_module_end_call_internet();

    if (!lte_module_internet_is_registered())
    {
      DBG_ERR(LTE_GPS_MODEM, "Reconnect to internet is faled!");
      status_handle->internet_connected = false;
    }
    else if (lte_gsm_connect_to_internet())
    {
        usart_switch_rx_buf(UART_RX_BUF_PPP);
        pppConnect();
        vTaskDelay(100);
        status_handle->internet_connected = true;
        ret_val = true;
        DBG_LOG(LTE_GPS_MODEM, "Reconnect success!");
    }
    return ret_val;
}


static bool check_internet_handler(modem_status_t *modem_status_handle)
{
  bool state = false;

  uint16_t network = 0;
  uint8_t status = 0;

  if (http_work_permission_take())
  {
    if (lte_module_check_gprs_network_register(&network, &status))
    {
        if (1 == status)
        {
            if (lte_module_check_attached_to_network())
            {
                state = true;
            }
        }
    }

    if ((!get_ppp_is_connect_internet()) || (!state))
    {
        modem_status_handle->internet_connected = false;
        DBG_ERR(LTE_GPS_MODEM, "Connect to internet is faled !");
    }

    osDelay(100);
    http_work_permission_release();
  }

  return state;
}

static bool ppp_handler(modem_status_t *modem_status_handle)
{
  bool status = false;

    if (http_work_permission_take()) 
    {
    	  DBG_LOG(LTE_GPS_MODEM, "Switch to AT commands ");
        if (!lte_module_switch_to_DATA_mode())
        {
          DBG_ERR(LTE_GPS_MODEM, "Not connect to internet or didn`t call to APN PPP mode ");
          status = false;
        }
        else
        {
          usart_switch_rx_buf(UART_RX_BUF_PPP);
          osDelay(100);
          resume_lwip();
          http_work_permission_release();
          status = true;
          modem_status_handle->modem_mode = MODEM_DATA_MODE;
        }
    }

    DBG_LOG(LTE_GPS_MODEM, "Wait %lu sec", PPP_STATE_DELAY / configTICK_RATE_HZ);
    osDelay(PPP_STATE_DELAY);

  return status;
}

static bool at_handler(modem_status_t *modem_status_handle)
{
  bool status = false;

    if (http_work_permission_take()) 
    {
        suspend_lwip();

        usart_switch_rx_buf(UART_RX_BUF_AT);

        if(lte_module_switch_to_AT_mode())
        {
          modem_status_handle->modem_mode = MODEM_AT_MODE;

          request_GPS_data();
          set_gps_data_to_datarecord(gps_data);
          update_rtc_from_gps(gps_data);

          state_check_SMS(modem_status_handle);
          
          osDelay(100);
          status = true;
        }
        http_work_permission_release();
    }
    return status;
}

static void request_GPS_data(void)
{
    char result[MAX_MESSAGE_LENGTH] = {0};
    uint16_t result_size = 0;
    if (send_response_at_cmd(MODULE_GET_GPSINFO_DATA TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR))
    {
        if (strstr(result, MODULE_RESPONSE_OK) != NULL)
        {
            if (RV_SUCCESS != gps_parse_cgps(result, &gps_data))
            {
                DBG_ERR(LTE_GPS_MODEM, "Failed to parse CGPSINFO data");
            }
            else
            {
                DBG_LOG(LTE_GPS_MODEM, "GPS Data -> lat %.6f, long %.6f, time %lu, alt %.1f, speed %.1f, course %.1f", gps_data.latitude,
                                                                                                                        gps_data.longtitude,
                                                                                                                        gps_data.timestamp,
                                                                                                                        gps_data.altitude,
                                                                                                                        gps_data.speed,
                                                                                                                        gps_data.course);
            }
        }
    }
}

static bool state_check_GPS(modem_status_t * status_handle)
{
  bool ret_val = false;

  if (GPS_SESSION_ON != get_gps_session_status())
  {
    DBG_LOG(LTE_GPS_MODEM, "Enabling GPS \r\n");
    status_handle->gps_session = GPS_SESSION_ON;
    gps_session_control(true);
  }
  else
  {
    DBG_LOG(LTE_GPS_MODEM, "GPS enabled \r\n");
    status_handle->gps_session = GPS_SESSION_ON;
  }
  ret_val = true;
  return ret_val;
}

static bool state_check_SMS(modem_status_t * status_handle)
{
    bool ret_val = false;
    ret_val = true;
    return ret_val;
}
static bool state_error(modem_status_t * status_handle)
{
    bool ret_val = false;
    status_handle->modem_mode = MODEM_ERROR_COMMON;
    show_modem_status(status_handle);
    osDelay(1000);
    return ret_val;
}

static void show_modem_status(modem_status_t * status_handle)
{
    DBG_LOG(LTE_GPS_MODEM,"Modem status is_valid            - <%d>", status_handle->is_valid);
    DBG_LOG(LTE_GPS_MODEM,"Modem status modem_power         - <%d>", status_handle->modem_power);
    DBG_LOG(LTE_GPS_MODEM,"Modem status modem_responded     - <%d>", status_handle->modem_responded);
    DBG_LOG(LTE_GPS_MODEM,"Modem status pin_code_verified   - <%d>", status_handle->pin_code_verified);
    DBG_LOG(LTE_GPS_MODEM,"Modem status network_connected   - <%d>", status_handle->network_connected);
    DBG_LOG(LTE_GPS_MODEM,"Modem status internet_connected  - <%d>", status_handle->internet_connected);
    DBG_LOG(LTE_GPS_MODEM,"Modem status gps_session         - <%d>", status_handle->gps_session);
    DBG_LOG(LTE_GPS_MODEM,"Modem status sms_available       - <%d>", status_handle->sms_available);
    DBG_LOG(LTE_GPS_MODEM,"Modem status modem_mode          - <%d>", status_handle->modem_mode);
    DBG_LOG(LTE_GPS_MODEM,"Modem status error_code          - <%d>", status_handle->error_code);
}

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

static void lte_gps_dtr_trig(void)
{
    vTaskDelay(1);
    HAL_GPIO_WritePin(LTE_DTR_GPIO_Port, LTE_DTR_Pin, GPIO_PIN_RESET);
    vTaskDelay(5);
    HAL_GPIO_WritePin(LTE_DTR_GPIO_Port, LTE_DTR_Pin, GPIO_PIN_SET);
}

static bool lte_gps_hw_reboot(void)
{
  bool ret_val = true;
  //Disable LTE GPS module
  lte_gps_hw_disable();

  osDelay(MODULE_HW_RESET_DELAY_MS);

  //Enable LTE GPS module
  lte_gps_hw_enable();
  return ret_val;
}

static bool lte_gps_hw_enable(void)
{
  bool ret_val = true;
  //Enable LTE GPS module
  HAL_GPIO_WritePin(LTE_GPS_Power_GPIO_Port,LTE_GPS_Power_Pin, GPIO_PIN_SET);
  return ret_val;
}

static bool lte_gps_hw_disable(void)
{ 
  bool ret_val = true;
  //DIsable LTE GPS module
  HAL_GPIO_WritePin(LTE_GPS_Power_GPIO_Port,LTE_GPS_Power_Pin, GPIO_PIN_RESET);
  return ret_val;
}



//Initializes the GPS driver. Initializes the necessary periphery and OS resources.
bool lte_gps_drv_init(void){
  bool ret_val = true;
  
  //create LTE task
  modemTaskHandle = osThreadNew(modem_task, NULL, &modemTask_attributes);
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
  lte_gps_comm_init();
  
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
  
  return ret_val;
}

static gps_session_status_t get_gps_session_status(void){

  gps_session_status_t ret_val = GPS_SESSION_ERROR;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;

  if(send_response_at_cmd(MODULE_READ_AT_CMD_CGPS TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR)){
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

static bool gps_session_control(bool status){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  char l_at_cmd[10] = {'\0'};
  
    strcpy( l_at_cmd, MODULE_WRITE_AT_CMD_CGPS);
  
  if(status){
    strcat( l_at_cmd, "1" TERMINATOR); //GPS cmd enable
  }else{
    strcat( l_at_cmd, "0" TERMINATOR); //GPS cmd dissable
  }
  
  if (send_response_at_cmd(l_at_cmd, result, &result_size, MODULE_RESP_TERMINATOR)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      ret_val	= true;
    }else{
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
    ret_val = send_response_at_cmd(MODULE_WRITE_ENABLE_ECHO TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR);
  }else{
    ret_val = send_response_at_cmd(MODULE_WRITE_DISABLE_ECHO TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR);
  }
  if (ret_val){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      ret_val	= true;
    }else{
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_change_boudrate(uint32_t boudrate){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  char l_at_cmd[20] = {'\0'};

  sprintf( l_at_cmd, MODULE_WRITE_AT_CMD_IRP TERMINATOR, (int)boudrate);

  if (send_response_at_cmd(l_at_cmd, result, &result_size, MODULE_RESP_TERMINATOR)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
      ret_val	= true;
    }else{
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_switch_to_AT_mode(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  //uint16_t result_size = 0;
  
//   do{
// 	if (send_response_at_raw(MODULE_WRITE_SWITCH_AT_MODE, result, &result_size)){
// 	  if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
// 		ret_val	= true;
// 	  }else{
// 	    //send PIN code
// 	    ret_val	= false;
// 	  }
//     }
//   }while(ret_val == false);

  // Trigger pin to exit PPP mode 
  lte_gps_dtr_trig();

  usart_recv_at(result, MODULE_RESP_TERMINATOR);

  if (strstr(result, MODULE_RESPONSE_OK) != NULL)
  {
    ret_val = true;
  }

  return ret_val;
}

static bool lte_module_switch_to_DATA_mode(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_SWITCH_DATA_MODE TERMINATOR, result, &result_size, MODULE_RESPONSE_CONNECT))
  {
    if (strstr(result, MODULE_RESPONSE_CONNECT) != NULL)
    {
      ret_val	= true;
    }
  }

  return ret_val;
}



static bool lte_module_enter_PIN_code(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  char write_cmd[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;

  memset(write_cmd,'\0', MAX_MESSAGE_LENGTH);
  if (send_response_at_cmd(MODULE_READ_AT_CMD_PIN TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR))
  {
    if ( strstr(result, MODULE_RESPONSE_STATE_READY) != NULL )
    {
      ret_val = true;
    }
    else 
    if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PIN) != NULL )
    {
      //send PIN code
    	sprintf(write_cmd, MODULE_WRITE_AT_CMD_PIN TERMINATOR, MODULE_WRITE_PIN);

    	if (send_response_at_cmd(write_cmd, result, &result_size, MODULE_RESP_TERMINATOR))
      {
        if ( strstr(result, MODULE_RESPONSE_OK) != NULL )
        {
          DBG_LOG(LTE_GPS_MODEM,"PIN CODE IS OK - %d", MODULE_WRITE_PIN);
#if UNLOK_PIN_SIM          
          memset(write_cmd,'\0', MAX_MESSAGE_LENGTH);
          sprintf(write_cmd, MODULE_WRITE_UNLOCK_PIN_CODE TERMINATOR, MODULE_WRITE_PIN);
          if (send_response_at_cmd(write_cmd, result, &result_size, MODULE_RESP_TERMINATOR))
          {
            if ( strstr(result, MODULE_RESPONSE_OK) != NULL )
            {
              DBG_LOG(LTE_GPS_MODEM,"PIN CODE UNLOK !!!");
              ret_val	= true;
            }
            else
            {
              DBG_ERR(LTE_GPS_MODEM,"PIN CODE UNLOK ERROR !!!");
            }
          }
#endif       
          ret_val	= true;   
        }
        else
        {
          DBG_ERR(LTE_GPS_MODEM,"PIN CODE IS ERROR - %d", MODULE_WRITE_PIN);
          ret_val	= false;
        }
      }
    }
    else 
    if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PUK) != NULL )
    {
    	DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PUK !!!");
    	ret_val	= false;
    }
    else 
    if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PHSIM_PIN) != NULL )
    {
      DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PHSIM PIN !!!");
      ret_val	= false;

    }
    else 
    if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PIN2) != NULL )
    {
      DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PHSIM PIN2 !!!");
      ret_val	= false;
    }
    else 
    if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PUK2) != NULL )
    {
      DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PHSIM PUK2 !!!");
      ret_val	= false;
    }
    else
    {
      DBG_ERR(LTE_GPS_MODEM, "SIM card missing !!!");
      ret_val	= false;
    }
  }
  return ret_val;
}



static bool lte_module_respond(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_TEST_AT TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR)){
    if (strstr(result, MODULE_RESPONSE_OK) != NULL ){
        ret_val	= true;
    }else{
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_enable_dtr(void)
{
    bool ret_val = false;
    char result[MAX_MESSAGE_LENGTH] = {0};
    uint16_t result_size = 0;

    if (send_response_at_cmd(MODULE_WRITE_ENABLE_DTR TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR))
    {
        if (strstr(result, MODULE_RESPONSE_OK) != NULL)
        {
            ret_val = true;
        }
    }

    return ret_val;
}

// Commented for future use
#if 0
static bool lte_module_check_signal(uint16_t* rssi, uint8_t* ber){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;

  if (send_response_at_cmd(MODULE_EXECUTION_AT_CMD_CSQ TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR)){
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
#endif

static bool lte_module_check_network_register(uint16_t* network, uint8_t* status){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_READ_AT_CMD_CREG TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR)){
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

static bool lte_module_check_gprs_network_register(uint16_t* network, uint8_t* status){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_READ_AT_CMD_CGREG TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR)){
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

static bool lte_module_check_attached_to_network(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_CHECK_ATTACH_TO_NETWORK TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR)){
    if( strstr(result, MODULE_RESPONSE_OK) != NULL ){
    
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

static bool lte_module_set_identefier(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_AT_CMD_CGTCONT TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL )
    {
      ret_val = true;
    }
  }

  return ret_val;
}

static bool lte_module_call_internet(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_ATD_CMD_APN_CONNECT TERMINATOR, result, &result_size, MODULE_RESPONSE_CONNECT))
  {
    if (strstr(result, MODULE_RESPONSE_CONNECT) != NULL )
    {
      ret_val = true;
    }
  }

  return ret_val;
}

static bool lte_module_end_call_internet(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_DISABLE_PPP_INTERNET TERMINATOR, result, &result_size, MODULE_RESPONSE_OK))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL )
    {
      ret_val = true;
    }
  }

  return ret_val;
}

static bool lte_module_internet_is_registered(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_AT_CMD_CGTCONT TERMINATOR, result, &result_size, MODULE_RESPONSE_OK))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL )
    {
      ret_val = true;
    }
  }
  return ret_val;
}

static bool lte_gsm_connect_to_internet(void)
{  
  bool modem_is_work = false;
  uint8_t check_times = 0;

  while( (modem_is_work == false) && (check_times < 10))
  {
    check_times ++;
    //Set the Context Identifier = 1
    //Enable internet protocol = IP or PPP
    DBG_LOG(LTE_GPS_MODEM, "LTE module enable context identifier - ");
    if (lte_module_set_identefier() == true)
    {
        DBG_LOG(LTE_GPS_MODEM, "OK");
        check_times = 0;
    }
    else
    {
        DBG_ERR(LTE_GPS_MODEM, "ERROR");
        osDelay(2000);
        continue;
    }
    
    //Call Access Point Name
    DBG_LOG(LTE_GPS_MODEM, "LTE module call internet - ");
    if (lte_module_call_internet() == true)
    {
        DBG_LOG(LTE_GPS_MODEM, "OK");
        check_times = 0;
    }
    else
    {
        DBG_ERR(LTE_GPS_MODEM, "ERROR");
        osDelay(2000);
        continue;
    }
    modem_is_work = true;
  }
  return modem_is_work;
}

#if 0
// There is no need in this function anymore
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
#endif

static void suspend_lwip(void)
{
  //http_suspend();
  //suspend_lwip_task();
}

static void resume_lwip(void)
{
  //resume_lwip_task();
  //http_resume();
}

static void modem_task(void *argument)
{
  DBG_LOG(LTE_GPS_MODEM, "Start Task MODEM LTE");

  http_work_permission_init();

  for(;;)
  {
    modem_state_machine();
    osDelay(100);
  }
}

static bool send_response_at_cmd (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size, const char * resp_terminator){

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
      
      if (usart_send((uint8_t *)send_at_cmd, strlen(send_at_cmd)) == true){

#if DBG_AT_CMD
        printf("SEND - %s \r\n", send_at_cmd);
#endif //DBG_AT_CMD
        l_resp_data_size = usart_recv_at(resp_data, resp_terminator);

        if(l_resp_data_size != 0)
        {
          *resp_data_size = l_resp_data_size;
#if DBG_AT_CMD
          printf("RECV - %s\r\n", resp_data);
#endif //DBG_AT_CMD

#if CHECK_ECHO
          if (strstr(resp_data, send_at_cmd) != NULL )
          {
#endif //CHECK_ECHO
            ret_val	= true;
#if CHECK_ECHO
          }
          else
          {
            //Answer was to unknown commands
            ret_val	= false;
          }
#endif //CHECK_ECHO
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


// static bool send_response_at_cmd (char * send_at_cmd, char * resp_data, uint16_t * resp_data_size){
  
//   bool ret_val = false;
  
//   if ((send_at_cmd == NULL )||
//      (resp_data == NULL)  ||
//      (resp_data_size == NULL)){
  
//     //Invalid value
//     return ret_val;
//   }
  
//   char l_at_cmd[MAX_MESSAGE_LENGTH] = {0};
  
//   strcpy( l_at_cmd, send_at_cmd);
//   strcat( l_at_cmd, MODULE_SIGN_AFTER_CMD);
  
//   ret_val = send_response_at_raw (l_at_cmd, resp_data, resp_data_size);
  
//   return ret_val;
// }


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


static RV_t set_gps_data_to_datarecord(gps_parse_data_t data)
{
    RV_t status =   RV_FAILURE;
    data_record_t   datarecord = {0};
    rtc_datetime_t  datetime = {0};
    uint64_t curr_time = 0;

    static uint64_t time = 0;

    get_datetime(&datetime);

    if (date_time_validator(&datetime))
    {
        curr_time = RTC_ToEpoch(&datetime.time, &datetime.date);

        if ((curr_time * 1000) >= time + GPS_SEND_DATARECORD_DELAY_MS)
        {
            time = curr_time * 1000;
            datarecord.record_type = DATA_REC_RD_TYPE_GPS;
            datarecord.timestamp = curr_time;
            memcpy(&datarecord.payload.gps, &data, sizeof(data)); 

            status = set_msg_to_queue(get_data_record_queue_hndlr(), &datarecord, CAN_CTRL_QUEUE_MSG_PRIOR, CAN_CTRL_QUEUE_MSG_TIMEOUT);
        }
    }
    return status;
}

static RV_t update_rtc_from_gps(gps_parse_data_t data)
{
  RV_t status =   RV_FAILURE;

  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  static bool rtc_update_by_reset = true;
  static bool rtc_update_by_time = true;

  if (data.timestamp > 0) // timespec data is valid
  {
    RTC_FromEpoch(data.timestamp, &time, &date);

    if ((rtc_update_by_time) 
        && (time.Hours == GPS_HOUR_UPDATE_ENABLE)
        && ((time.Minutes >= GPS_MINUTE_UPDATE_ENABLE) && (time.Minutes < GPS_MINUTE_UPDATE_DISABLE)))
    {
      rtc_update_by_time = false;
#ifdef LTE_LOG_ENABLE
      DBG_LOG(LTE_GPS_MODEM, "DATA Time update enable");
#endif
      rtc_update_datetime(&time, &date);
    }
     
    if ((!rtc_update_by_time) 
        && (time.Hours >= GPS_HOUR_UPDATE_DISABLE)
        && (time.Minutes >= GPS_MINUTE_UPDATE_DISABLE))
    {
      rtc_update_by_time = true;
#ifdef LTE_LOG_ENABLE
      DBG_LOG(LTE_GPS_MODEM, "DATA Time update disable");
#endif
    }

    if (rtc_update_by_reset)
    {
      rtc_update_by_reset = false;
#ifdef LTE_LOG_ENABLE
      DBG_LOG(LTE_GPS_MODEM, "DATA Time update after reset enable");
#endif
      rtc_update_datetime(&time, &date);
    }
    
  }
  return status;
}
