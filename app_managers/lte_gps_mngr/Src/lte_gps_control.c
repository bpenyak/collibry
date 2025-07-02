#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "drs.h"
#include "lte_gps_control.h"
#include "FreeRTOS.h"
#include "common_types.h"
#include "cmsis_os.h"
#include "lte_gps_communication.h"
#include "print_logs.h"
#include "semphr.h"
#include "lwip.h"
#include "stream_buffer.h"
#include "logs.h"
#include "qspi_mngr.h"
#include "flash_common.h"
#include "network_mngr.h"
#include "queue.h"
#include "aws_mqtt_mngr.h"
#include "wdg_mngr.h"

#define AT_RETRY_COUNT                          5
#define AT_RETRY_DELAY                          2000
#define PPP_STATE_DELAY                         5000
#define ERROR_STATE_DELAY                       2000
#define INITIAL_INTERNET_CONNECT_DELAY          20
#define INTERNET_CONNECT_EXTRA_DELAY            200
#define INTERNET_CONNECT_RETRY_DELAY            2000
#define MODEM_STATE_MACHINE_DELAY               100
#define PPP_CONNECT_DISCONNECT_DELAY            100
#define PPP_REINITIALIZE_DELAY                  300
#define INTERNET_RECONNECT_RETRY_COUNT          5
#define AT_SWITCH_POST_DELAY                    50
#define MODEM_UART_REINITALIZATION_DELAY        1000

#define RETRY_TIMES                             10
#define RETRY_TIMEAUT_MS_WAIT                   3000

#define DELETE_SMS_PERIOD_MIN                   (30) //period which calculate tikcs for wait delete sms from internal memory

#define SMS_QUEUE_LENGTH                        10

#define LTE_GPS_MODEM                           "LGMM"

#define MODEM_TASK_STACK_SIZE                   (1024 * 12)
#define MODEM_TASK_PRIORITY                     (osPriority_t) osPriorityRealtime
#define MODEM_TASK_NAME                         "modemTask"

static uint8_t internet_number[TM_INTERNET_NUMBER_LEN] = {'\0'};
static uint8_t apn_address[TM_APN_ADDRESS_LEN] = {'\0'};
static uint8_t sim_code[LTE_MODULE_SIM_LENGHT] = {'\0'};
static uint8_t modem_imei[LTE_MODULE_IMEI_LEN] = {'\0'};

uint32_t gps_freq = GPS_STOP_SEND_DATARECORD_DELAY_MS;

extern bool g_flag_protect_switch_mode;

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
  bool gsm_network_connected;
  bool internet_connected;
  bool mqtt_connection_failure;
  uint8_t at_state_error_counter;
  gps_session_status_t gps_session;
  bool sms_available;
  modem_mode_t modem_mode;
  modem_error_t error_code;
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

static gps_parse_data_t gps_data = {0};
static uint8_t m_reconnect_retry_count = 0;

static bool send_response_at_cmd(char * send_at_cmd, char * resp_data, uint16_t * resp_data_size, const char * resp_terminator, uint32_t timeout);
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
static bool state_reconnect_internet(modem_status_t * status_handle);
static modem_state_t state_error(modem_status_t * status_handle);

static bool establish_ppp_connection(modem_status_t * status_handle);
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
static bool lte_module_get_imei(uint8_t *imei, uint16_t max_len);

static bool check_internet_handler(modem_status_t *modem_status_handle);
static bool ppp_handler(modem_status_t *modem_status_handle);
static bool at_handler(modem_status_t *modem_status_handle);
static bool state_check_GPS(modem_status_t * status_handle);
static bool lte_module_check_attached_to_network(void);
static RV_t set_gps_data_to_datarecord(gps_parse_data_t data);
static RV_t update_rtc_from_gps(gps_parse_data_t data);
static bool lte_module_change_boudrate(uint32_t boudrate);
static bool lte_module_enable_hw_fc(bool enable);
static bool lte_module_attach_to_network(void);
static bool lte_module_end_call_internet(void);
static bool lte_module_internet_is_registered(void);
static void modem_task(void *argument);
static RV_t flash_get_internet_number(uint8_t  *data);
static bool lte_module_delete_all_sms(void);

static bool lte_module_send_sms(char* phone_number, char* text_message );
bool read_sms_from_queue(lte_gps_sms_item *sms_item);
bool init_sms_buffer(void);
static QueueHandle_t g_sms_queue;

static modem_status_t modem_status_handle = {0};

bool isNumeric(const char* s)
{
    while(*s){
        if(*s < '0' || *s > '9')
            return false;
        ++s;
    }
    return true;
}

static void modem_state_machine(void)
{
  static modem_state_t  current_state = STATE_INIT;

  switch (current_state)
  {
    case STATE_INIT:
      if (!state_init(&modem_status_handle))
      {
        DBG_WRN(LTE_GPS_MODEM, "Initialize state failure");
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
        DBG_ERR(LTE_GPS_MODEM, "Check SIM state failure");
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
        // this delay is needed to give PPP task enough time to process it's internal stuff
        osDelay(INTERNET_CONNECT_EXTRA_DELAY);
        current_state = STATE_AT;
      }
      break;

    case STATE_RECONNECT_INTERNET:
      if (!state_reconnect_internet(&modem_status_handle))
      {
        DBG_WRN(LTE_GPS_MODEM, "Reconnect internet state failure");
        current_state = STATE_ERROR;
      }
      else
      {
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
      break;

    case STATE_AT:
      if (g_flag_protect_switch_mode == true)
      {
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
      current_state = state_error(&modem_status_handle);
      break;

    default:
      current_state = STATE_ERROR;
      break;
  }
}

static bool state_init(modem_status_t * status_handle)
{
  bool ret_val = false;
  static bool network_mngr_initial_setup = false;

  if (status_handle->is_valid == false)
  {
    status_handle->is_valid = true;
    status_handle->modem_responded = false;
    status_handle->pin_code_verified = false;
    status_handle->gsm_network_connected = false;
    status_handle->internet_connected = false;
    status_handle->gps_session = GPS_SESSION_OFF;
    status_handle->sms_available = false;
    status_handle->modem_mode = MODEM_AT_MODE;
    status_handle->error_code = MODEM_ERROR_NONE;
    aws_mqtt_set_internet_status(false);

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

  if (false == network_mngr_initial_setup)
  {
    network_init();
    network_mngr_initial_setup = true;
  }
  
  return ret_val;
}

static bool state_check_modem (modem_status_t * status_handle)
{
  bool ret_val = false;

  if (status_handle->is_valid && status_handle->modem_power)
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

      if (false == lte_module_enable_hw_fc(true))
      {
        DBG_ERR(LTE_GPS_MODEM, "HWFC enable failure");
      }

      if (lte_module_change_boudrate(FAST_BOUDRATE))
      {
        DBG_LOG(LTE_GPS_MODEM, "Change BaudRate to %d", FAST_BOUDRATE);
        usart_change_boudrate(FAST_BOUDRATE);
      }

      osDelay(MODEM_UART_REINITALIZATION_DELAY);

      if (false == lte_module_respond())
      {
        DBG_ERR(LTE_GPS_MODEM, "Comm failure");
      }

      if (false == lte_module_get_imei(modem_imei, LTE_MODULE_IMEI_LEN))
      {
        DBG_ERR(LTE_GPS_MODEM, "Can't get module IMEI - %s", modem_imei);
      }

      lte_module_attach_to_network();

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

    if (lte_module_check_network_register(&network, &status) == true)
    {
      DBG_LOG(LTE_GPS_MODEM, "Network registration <network> = %d, <status> = %d", network, status);
      check_times = 0;
    }
    else
    {
      DBG_LOG(LTE_GPS_MODEM, "Try get register to networkmodem attempt number %d from %d", check_times, RETRY_TIMES);
      osDelay(RETRY_TIMEAUT_MS_WAIT);
      continue;
    }
    ret_val = true;
  }

  return ret_val;
}

static bool state_connect_internet(modem_status_t * status_handle)
{
  static bool lwip_initial_setup = false;
  bool ret_val = false;

  lte_gsm_connect_to_internet();
  
  usart_switch_rx_buf(UART_RX_BUF_PPP);

  osDelay(INITIAL_INTERNET_CONNECT_DELAY);

  if (false == lwip_initial_setup)
  {
    // initialize LwIP stack...
    MX_LWIP_Init();
    lwip_initial_setup = true;
  }
  else
  {
    // initialize PPP only...
    pppConnect();
  }

  osDelay(INITIAL_INTERNET_CONNECT_DELAY);

  if (get_ppp_is_connect_internet())
  {
    status_handle->internet_connected = true;
    ret_val = true;

    aws_mqtt_set_internet_status(true);
  }
  else
  {
    DBG_ERR(LTE_GPS_MODEM, "Connect to Internet is failed!");
  }

  // workaround to fix possible work permission lock during reconnect
  // TODO: Vadym please investigate
  if (false == network_work_permission_get_state())
  {
    DBG_WRN(LTE_GPS_MODEM, "network_work_permission_release in state connect internet");
    network_work_permission_release();
  }

  return ret_val;
}

static bool state_reconnect_internet(modem_status_t * status_handle)
{
  bool ret_val = false;

  if (lwip_tcp_task_is_suspend())
  {
    lwip_tcp_task_resume();
  }
  do
  {
    DBG_LOG(LTE_GPS_MODEM, "Trying to re-establish PPP connection with modem");
    if (false == establish_ppp_connection(status_handle))
    {
      DBG_ERR(LTE_GPS_MODEM, "Failed. Will try next iteration...");
      break;
    }
    
    DBG_LOG(LTE_GPS_MODEM, "Success. Performing PPP interface re-initialization...");

    // end PPP session. remove task, clear all internal flags
    pppDisconnect();
    // after pppDisconnect modem will automatically go into the AT mode, so there is no need to switch it manually

    osDelay(PPP_REINITIALIZE_DELAY);

    usart_switch_rx_buf(UART_RX_BUF_AT);
    
    // end call internet to be sure that we have no active PPP connection at the modem side
    // we don't care if this functions fails. just need to be sure that there is no active call
    lte_module_end_call_internet();

    if (false == lte_module_internet_is_registered())
    {
      DBG_ERR(LTE_GPS_MODEM, "Reconnect to Internet is failed!");
      status_handle->internet_connected = false;

      aws_mqtt_set_internet_status(false);
    }
    else if (lte_gsm_connect_to_internet())
    {
      usart_switch_rx_buf(UART_RX_BUF_PPP);
      pppConnect();
      osDelay(PPP_CONNECT_DISCONNECT_DELAY);

      status_handle->internet_connected = true;
      ret_val = true;

      aws_mqtt_set_internet_status(true);

      if (false == network_work_permission_get_state())
      {
        DBG_WRN(LTE_GPS_MODEM, "network_work_permission_release");
        network_work_permission_release();
      }

      DBG_LOG(LTE_GPS_MODEM, "Reconnect success!");

      // clear reconnect counter if needed
      if (m_reconnect_retry_count > 0)
      {
        m_reconnect_retry_count = 0;
      }
    }
  } while (0);

  return ret_val;
}

static bool check_internet_handler(modem_status_t *modem_status_handle)
{
  bool state = false;
  uint16_t network = 0;
  uint8_t status = 0;

#if LTE_GPS_CHECK_GPRS_NETWORK
  if (lte_module_check_gprs_network_register(&network, &status))
  {
    if (1 == status)
    {
      if (lte_module_check_attached_to_network())
      {
        state = true;
      }
      else
      {
        DBG_WRN(LTE_GPS_MODEM, "Check attach failed");
      }
    }
  }
  else
  {
    DBG_WRN(LTE_GPS_MODEM, "Check GPRS network failed");
  }
#else
  state = true;
#endif

  if ((!get_ppp_is_connect_internet()) || (!state))
  {
    modem_status_handle->internet_connected = false;
    DBG_ERR(LTE_GPS_MODEM, "Connect to internet is failed !");

    aws_mqtt_set_internet_status(false);
  }

  // Check MQTT connection failure flag. Request reconnect if needed
  if (true == modem_status_handle->mqtt_connection_failure)
  {
    modem_status_handle->mqtt_connection_failure = false;
    modem_status_handle->internet_connected = false;

    aws_mqtt_set_internet_status(false);

    state = false;
  }

  return state;
}

static bool ppp_handler(modem_status_t *modem_status_handle)
{
  bool status = false;

#if NETWORK_DEBUG_LOGS
  DBG_WRN(LTE_GPS_MODEM, "network_work_permission_release");
#endif
  network_work_permission_release();

  if (!lte_module_switch_to_DATA_mode())
  {
#if NETWORK_DEBUG_LOGS     
    DBG_WRN(LTE_GPS_MODEM, "network_work_permission_take");
#endif
    network_work_permission_take();
    DBG_ERR(LTE_GPS_MODEM, "Not connect to internet or didn`t call to APN PPP mode");
    modem_status_handle->internet_connected = false;

    aws_mqtt_set_internet_status(false);
  }
  else
  {
#if NETWORK_DEBUG_LOGS
    DBG_WRN(LTE_GPS_MODEM, "Switch buff to DATA");
#endif
    usart_switch_rx_buf(UART_RX_BUF_PPP);
    osDelay(PPP_CONNECT_DISCONNECT_DELAY);
    
    status = true;
    lwip_tcp_task_resume();
    lwip_ppp_work_permission_release();

    modem_status_handle->modem_mode = MODEM_DATA_MODE;

    DBG_LOG(LTE_GPS_MODEM, "Wait %lu sec", PPP_STATE_DELAY / configTICK_RATE_HZ);
    osDelay(PPP_STATE_DELAY);
  }

  return status;
}

static bool at_handler(modem_status_t *modem_status_handle)
{
  TickType_t ticks = 0;
  bool status = false;
  
  static TickType_t delete_sms_last_ticks = 0;

#if NETWORK_DEBUG_LOGS
  DBG_WRN(LTE_GPS_MODEM, "network_work_permission_take");
#endif

  network_work_permission_take();

  lwip_tcp_task_suspend();

  vTaskDelay(AT_SWITCH_POST_DELAY);

#if NETWORK_DEBUG_LOGS
  DBG_WRN(LTE_GPS_MODEM, "Switch buff to AT");
#endif
  usart_switch_rx_buf(UART_RX_BUF_AT);

  if(lte_module_switch_to_AT_mode())
  {
    modem_status_handle->modem_mode = MODEM_AT_MODE;

    request_GPS_data();
    set_gps_data_to_datarecord(gps_data);
    update_rtc_from_gps(gps_data);

    state_check_SMS(modem_status_handle);

    // calculate ticks for delete sms
    ticks = xTaskGetTickCount();

    if (delete_sms_last_ticks > ticks)
    {
      delete_sms_last_ticks = 0;
    }

    // wait some time for delete sms
    if (ticks > (delete_sms_last_ticks + pdMS_TO_TICKS(DELETE_SMS_PERIOD_MIN * (60 * 1000))))
    {
      delete_sms_last_ticks = ticks;

      if (false == lte_module_delete_all_sms())
      {
        DBG_ERR(LTE_GPS_MODEM, "Delete all sms messages is FAIL !");
      }
    }

    status = true;
  }
  else
  {
    DBG_WRN(LTE_GPS_MODEM, "AT dit not get answer !!!");
  }

  return status;
}

static bool establish_ppp_connection(modem_status_t * status_handle)
{
  // the main purpose of this function is to re-establish PPP connection.
  // this is done due to LTE module internal buffer overflow and possible loose/freezing UART connection
  // to do this, we entering AT mode, verifying it and then entering DATA mode again

  bool status = false;
  char resp_result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t resp_result_size = 0;

  // switch Rx buffer to AT 
  usart_switch_rx_buf(UART_RX_BUF_AT);

  // don't care about the result. just need to trigger DTR pin and do some delay
  lte_module_switch_to_AT_mode();

  if (send_response_at_cmd(MODULE_TEST_AT TERMINATOR, resp_result, &resp_result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    // we successfully entered AT mode. can switch back to PPP
    if (false == lte_module_switch_to_DATA_mode())
    {
      DBG_ERR(LTE_GPS_MODEM, "Failure when switching to AT mode");
    }
    else
    {
      usart_switch_rx_buf(UART_RX_BUF_PPP);
      status_handle->modem_mode = MODEM_DATA_MODE;
      status = true;
    }
  }

  return status;
}

static void request_GPS_data(void)
{
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_GET_GPSINFO_DATA TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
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
    DBG_LOG(LTE_GPS_MODEM, "Enabling GPS");
    status_handle->gps_session = GPS_SESSION_ON;
    gps_session_control(true);
  }
  else
  {
    DBG_LOG(LTE_GPS_MODEM, "GPS enabled");
    status_handle->gps_session = GPS_SESSION_ON;
  }
  ret_val = true;

  return ret_val;
}

static bool state_check_SMS(modem_status_t * status_handle)
{
  lte_gps_sms_item sms_item;

  if(read_sms_from_queue(&sms_item))
  {
    lte_module_send_sms((char*)&sms_item.phone_number, (char*)&sms_item.data_message);
  }

  bool ret_val = false;
  ret_val = true;
  return ret_val;
}

static modem_state_t state_error(modem_status_t * status_handle)
{
  modem_state_t next_state = STATE_ERROR;

  if ((false == status_handle->internet_connected))
  {
    m_reconnect_retry_count++;
    if (m_reconnect_retry_count >= INTERNET_RECONNECT_RETRY_COUNT)
    {
      m_reconnect_retry_count = 0;

      pppDisconnect();
      
      // reboot modem to do a full reinitialization
      lte_gps_hw_reboot();

      // go back to default UART baudrate
      usart_change_boudrate(DEFAULT_BOUDRATE);

      next_state = STATE_CHECK_MODEM;
    }
    else
    {
      next_state = STATE_RECONNECT_INTERNET;
    }
  }

  DBG_ERR(LTE_GPS_MODEM, "STATE_ERROR...");
  if (STATE_RECONNECT_INTERNET == next_state)
  {
    DBG_LOG(LTE_GPS_MODEM, "Next state -> STATE_RECONNECT_INTERNET");
  }

  show_modem_status(status_handle);
  
  osDelay(ERROR_STATE_DELAY);

  return next_state;
}

static void show_modem_status(modem_status_t * status_handle)
{
  DBG_LOG(LTE_GPS_MODEM,"Modem status is_valid              - <%d>", status_handle->is_valid);
  DBG_LOG(LTE_GPS_MODEM,"Modem status modem_power           - <%d>", status_handle->modem_power);
  DBG_LOG(LTE_GPS_MODEM,"Modem status modem_responded       - <%d>", status_handle->modem_responded);
  DBG_LOG(LTE_GPS_MODEM,"Modem status pin_code_verified     - <%d>", status_handle->pin_code_verified);
  DBG_LOG(LTE_GPS_MODEM,"Modem status gsm_network_connected - <%d>", status_handle->gsm_network_connected);
  DBG_LOG(LTE_GPS_MODEM,"Modem status internet_connected    - <%d>", status_handle->internet_connected);
  DBG_LOG(LTE_GPS_MODEM,"Modem status gps_session           - <%d>", status_handle->gps_session);
  DBG_LOG(LTE_GPS_MODEM,"Modem status sms_available         - <%d>", status_handle->sms_available);
  DBG_LOG(LTE_GPS_MODEM,"Modem status modem_mode            - <%d>", status_handle->modem_mode);
  DBG_LOG(LTE_GPS_MODEM,"Modem status error_code            - <%d>", status_handle->error_code);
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

static int isDigit(char ch)
{
  return ch >= '0' && ch <= '9';
}

static void parse_parameters(const char* str, int* numbers, int* count)
{
  const char* p = str;
  int number = 0;
  int isNumber = 0;

  while (*p)
  {
    if (isDigit(*p))
    {
        number = number * 10 + (*p - '0');
        isNumber = 1;
    }
    else if (isNumber)
    {
        numbers[*count] = number;
        (*count)++;
        number = 0;
        isNumber = 0;
    }
      p++;
  }
  if (isNumber)
  {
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
bool lte_gps_drv_init(void)
{
  bool ret_val = true;
  
  //create LTE task
  modemTaskHandle = osThreadNew(modem_task, NULL, &modemTask_attributes);
  if (modemTaskHandle == NULL)
  {
    //Task not created
    return false;
  }
  //create Mutex for synchronization send receive data
  xSemaphore = xSemaphoreCreateMutex();
  if (xSemaphore == NULL)
  {
    //Mutex not created
    return false;
  }
  //Init LTE GPS communication
  lte_gps_comm_init();
  
  return ret_val;
}

bool lte_gps_drv_deinit(void)
{
  bool ret_val = false;
  osStatus_t status;
  
  vSemaphoreDelete(xSemaphore);
  status = osThreadTerminate(modemTaskHandle);
  if (status != osOK)
  {
    // Thread was not terminated successfully
    ret_val = false;
  }
  
  return ret_val;
}

static gps_session_status_t get_gps_session_status(void){

  gps_session_status_t ret_val = GPS_SESSION_ERROR;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;

  if (send_response_at_cmd(MODULE_READ_AT_CMD_CGPS TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL)
    {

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

static bool gps_session_control(bool status)
{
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
  
  if (send_response_at_cmd(l_at_cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL)
    {
      ret_val	= true;
    }
    else
    {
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
    ret_val = send_response_at_cmd(MODULE_WRITE_ENABLE_ECHO TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT);
  }else{
    ret_val = send_response_at_cmd(MODULE_WRITE_DISABLE_ECHO TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT);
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

static bool lte_module_change_boudrate(uint32_t boudrate)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  char l_at_cmd[20] = {'\0'};

  sprintf(l_at_cmd, MODULE_WRITE_AT_CMD_IRP TERMINATOR, (int)boudrate);

  if (send_response_at_cmd(l_at_cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL)
    {
      ret_val	= true;
    }
    else
    {
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_enable_hw_fc(bool enable)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  char l_at_cmd[20] = {'\0'};

  int val = 0;
  if (enable)
  {
    val = 2; // Don't know why, but according to SIM7600 AT Command Manual 2 is equal to RTS/CTS enable
  }

  sprintf(l_at_cmd, MODULE_WRITE_AT_CMD_IFC TERMINATOR, val, val);

  if (send_response_at_cmd(l_at_cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL)
    {
      ret_val	= true;
    }
    else
    {
      ret_val	= false;
    }
  }
  return ret_val;
}

static bool lte_module_attach_to_network(void)
{
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;

  if (send_response_at_cmd(MODULE_WRITE_AT_CMD_CGATT_ENABLE TERMINATOR, result, &result_size, MODULE_RESPONSE_OK, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    return true;
  }
  else
  {
    DBG_ERR(LTE_GPS_MODEM, "Can't attach to network, result - %s", result);
    return false;
  }
}

static bool lte_module_switch_to_AT_mode(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};

  // Trigger pin to exit PPP mode
  lte_gps_dtr_trig();

  usart_recv_at(result, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT);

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
  
  if (send_response_at_cmd(MODULE_WRITE_SWITCH_DATA_MODE TERMINATOR, result, &result_size, MODULE_RESPONSE_CONNECT, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    ret_val = true;
  }
  else
  {
	  DBG_ERR(LTE_GPS_MODEM, "answer from MODULE_WRITE_SWITCH_DATA_MODE - %s", result);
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
  if (send_response_at_cmd(MODULE_READ_AT_CMD_PIN TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    if ( strstr(result, MODULE_RESPONSE_STATE_READY) != NULL )
    {
      ret_val = true;
    }
    else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PIN) != NULL )
    {
      //send PIN code
      sprintf(write_cmd, MODULE_WRITE_AT_CMD_PIN TERMINATOR, sim_code);

      if (send_response_at_cmd(write_cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
      {
        if ( strstr(result, MODULE_RESPONSE_OK) != NULL )
        {
          DBG_LOG(LTE_GPS_MODEM, "PIN CODE IS OK - %s", sim_code);
#if UNLOK_PIN_SIM          
          memset(write_cmd,'\0', MAX_MESSAGE_LENGTH);
          sprintf(write_cmd, MODULE_WRITE_UNLOCK_PIN_CODE TERMINATOR, sim_code);
          if (send_response_at_cmd(write_cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
          {
            if (strstr(result, MODULE_RESPONSE_OK) != NULL )
            {
              DBG_LOG(LTE_GPS_MODEM,"PIN CODE UNLOK !!!");
              ret_val = true;
            }
            else
            {
              DBG_ERR(LTE_GPS_MODEM,"PIN CODE UNLOK ERROR !!!");
            }
          }
#endif       
          ret_val = true;   
        }
        else
        {
          DBG_ERR(LTE_GPS_MODEM, "PIN CODE IS ERROR - %s", sim_code);
          ret_val = false;
        }
      }
    }
    else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PUK) != NULL )
    {
    	DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PUK !!!");
    	ret_val	= false;
    }
    else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PHSIM_PIN) != NULL )
    {
      DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PHSIM PIN !!!");
      ret_val = false;

    }
    else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PIN2) != NULL )
    {
      DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PHSIM PIN2 !!!");
      ret_val = false;
    }
    else if (strstr(result, MODULE_RESPONSE_STATE_WAIT_PUK2) != NULL )
    {
      DBG_WRN(LTE_GPS_MODEM,"PLEASE UNLOK PHSIM PUK2 !!!");
      ret_val = false;
    }
    else
    {
      DBG_ERR(LTE_GPS_MODEM, "SIM card missing !!!");
      ret_val = false;
    }
  }
  else if ( strstr(result, LTE_MODULE_SIM_NOT_AVAILABLE) != NULL )
  {
    DBG_ERR(LTE_GPS_MODEM, "SIM card is not available !!!");
  }

  return ret_val;
}

static bool lte_module_respond(void){
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_TEST_AT TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT)){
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

    if (send_response_at_cmd(MODULE_WRITE_ENABLE_DTR TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
    {
        if (strstr(result, MODULE_RESPONSE_OK) != NULL)
        {
            ret_val = true;
        }
    }

    return ret_val;
}

static bool lte_module_get_imei(uint8_t *imei, uint16_t max_len)
{
    assert_param(imei != NULL);
    assert_param(max_len > 0);

    bool ret_val = false;
    char result[MAX_MESSAGE_LENGTH] = {0};
    uint16_t result_size = 0;

    if (send_response_at_cmd(MODULE_READ_SERIAL_NUMBER TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
    {
        // we know that first two symbols are separators, so make result + 2
        char *imei_token = strtok(result + 2, "\r");
        if (imei_token != NULL)
        {
            snprintf((char *)imei, max_len, "%s", imei_token);
            ret_val = true;
        }
    }
    return ret_val;
}

bool get_sms_queue_handle(QueueHandle_t **sms_queue)
{
  if(g_sms_queue != NULL)
  {
    *sms_queue = &g_sms_queue;
    return true;
  }
  return false;
}

bool init_sms_buffer(void)
{
  g_sms_queue = xQueueCreate(SMS_QUEUE_LENGTH, sizeof(lte_gps_sms_item));

  if (g_sms_queue == NULL) {
    DBG_ERR(LTE_GPS_MODEM, "xQueueCreate() cannot init !");
  }
}

bool send_sms_to_queue(lte_gps_sms_item *sms_item)
{
  if (g_sms_queue == NULL)
  {
    return false;
  }

  if (xQueueSend(g_sms_queue, sms_item, portMAX_DELAY) != pdPASS) {
    DBG_ERR(LTE_GPS_MODEM, "xQueueSend() cannot send data !");
    return false;
  }
  return true;
}

bool read_sms_from_queue(lte_gps_sms_item *sms_item)
{
  if (g_sms_queue == NULL)
  {
    return false;
  }

  uint16_t msg_wait = uxQueueMessagesWaiting(g_sms_queue);

  if (msg_wait > 0) {
    if (xQueueReceive(g_sms_queue, sms_item, portMAX_DELAY) != pdPASS) {
	  DBG_ERR(LTE_GPS_MODEM, "xQueueReceive() cannot get data !");
	  return false;
    }
  } else {
	return false;
  }
}

bool is_valid_phone_number(const char* phone_number) {

  bool ret_val = false;

  assert_param(phone_number != NULL);

  int i = 0;
  int c_phone_number = strlen(phone_number);

  if (c_phone_number < MIN_NUMBER_SIMBOLS ||
      c_phone_number > MAX_NUMBER_SIMBOLS)
  {
    return false;
  }

  if (phone_number[0] == '\0')
  {
	  return false;
  }

  for (i = 0; phone_number[i] != '\0'; i++)
  {
    if ((i == 0 && phone_number[i] != '+') || (i != 0 && (phone_number[i] < '0' || phone_number[i] > '9')))
    {
      return false;
    }
  }

  return true;
}

static bool lte_module_send_sms(char* phone_number, char* text_message )
{
	bool ret_val = false;
	char result[MAX_MESSAGE_LENGTH] = {0};
	char cmd[MAX_MESSAGE_LENGTH] = {0};

	assert_param(phone_number != NULL);
	assert_param(text_message != NULL);

	memset(result,'\0', MAX_MESSAGE_LENGTH);
	memset(cmd,'\0', MAX_MESSAGE_LENGTH);

	ret_val = is_valid_phone_number(phone_number);

    if(ret_val == true)
    {
	  ret_val	= false;

	  if (!(strlen(text_message) > LTE_MODULE_MAX_SMS_LENGTH)) {
	      uint16_t result_size = 0;
          sprintf(cmd, MODULE_WRITE_AT_CMD_CMG TERMINATOR, 1);

	      if (send_response_at_cmd(cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
	      {
              memset(result,'\0', MAX_MESSAGE_LENGTH);
              memset(cmd,'\0', MAX_MESSAGE_LENGTH);
              sprintf(cmd, MODULE_WRITE_AT_CMD_CMGS TERMINATOR, phone_number);

              if (send_response_at_cmd(cmd, result, &result_size, MODULE_WAIT_FOR_WRITE_MSG, UART_AT_RX_DEFAULT_TIMEOUT))
              {
                  memset(result,'\0', MAX_MESSAGE_LENGTH);
                  memset(cmd,'\0', MAX_MESSAGE_LENGTH);
                  sprintf(cmd, "%s" TERMINATOR, text_message);

                  if (send_response_at_cmd(cmd, result, &result_size, MODULE_WAIT_FOR_WRITE_MSG, UART_AT_RX_DEFAULT_TIMEOUT))
                  {
                      memset(result,'\0', MAX_MESSAGE_LENGTH);
                      memset(cmd,'\0', MAX_MESSAGE_LENGTH);
                      cmd[0] = MODULE_WRITE_END_TXT_MSG;
                      sprintf(cmd+1, TERMINATOR);

                     if (!send_response_at_cmd(cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
                     {
                         ret_val = false;
                         DBG_ERR(LTE_GPS_MODEM, "Send message to \"%s\" is error !", phone_number);
                     }
                     else
                     {
            	         ret_val = true;
            	         DBG_VRB(LTE_GPS_MODEM, "Send message to \"%s\" is OK !", phone_number);
                     }
                  }
                  else
                  {
                      DBG_ERR(LTE_GPS_MODEM, "Write text message \"%s\" is error !", text_message);
                  }
              }
              else
              {
                  DBG_ERR(LTE_GPS_MODEM, "Send phone number \"%s\" is error !", phone_number);
              }
          }
	      else
	      {
              DBG_ERR(LTE_GPS_MODEM, "Enable text mode is error !");
	      }
	      memset(result,'\0', MAX_MESSAGE_LENGTH);
          memset(cmd,'\0', MAX_MESSAGE_LENGTH);
          sprintf(cmd, MODULE_WRITE_AT_CMD_CMG TERMINATOR, 0);
          if (!send_response_at_cmd(cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
          {
    	     DBG_ERR(LTE_GPS_MODEM, "Disable text mode is error !");
             ret_val = false;
          }
       }
       else
       {
           DBG_ERR(LTE_GPS_MODEM, "Message text is too long \"size = %d\" !", strlen(text_message));
       }
    }
    else
    {
        DBG_ERR(LTE_GPS_MODEM, "Phone number is not valid - %s", result);
    }

  return ret_val;
}

static bool lte_module_delete_all_sms(void)
{
    bool ret_val = false;
    char result[MAX_MESSAGE_LENGTH] = {0};
    uint16_t result_size = 0;

    if (send_response_at_cmd(MODULE_WRITE_DELETE_ALL_SMS TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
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

  if (send_response_at_cmd(MODULE_EXECUTION_AT_CMD_CSQ TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT)){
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
  
  if (send_response_at_cmd(MODULE_READ_AT_CMD_CREG TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT)){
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
  
  if (send_response_at_cmd(MODULE_READ_AT_CMD_CGREG TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT * 5))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL )
    {
      int get_count_param = 0;
      int get_params[2] = {0};
    
      parse_parameters(result, get_params, &get_count_param);
      if(get_count_param == 2)
      {
        *network = get_params[0];
        *status = get_params[1];
        ret_val = true;
      }
      else
      {
        DBG_WRN(LTE_GPS_MODEM, "Incorrect gprs network params");
      }
    }
    else
    {
      DBG_WRN(LTE_GPS_MODEM, "No strstr on gprs network reg");
    }
  }
  else
  {
	  DBG_WRN(LTE_GPS_MODEM, "Timeout on gprs network reg check");
  }
  return ret_val;
}

static bool lte_module_check_attached_to_network(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = {0};
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_CHECK_ATTACH_TO_NETWORK TERMINATOR, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT * 5))
  {
    if (strstr(result, MODULE_RESPONSE_OK) != NULL)
    {
        int get_count_param = 0;
        int get_params[2] = {0};

        parse_parameters(result, get_params, &get_count_param);

        if(get_params[0] < GPS_SESSION_ERROR)
        {
            ret_val = get_params[0];
        }
        else
        {
        	DBG_WRN(LTE_GPS_MODEM, "Incorrect params in check attached to network");
        }
    }
    else
    {
    	DBG_WRN(LTE_GPS_MODEM, "No strstr in check attached to network");
    }
  }
  else
  {
	  DBG_WRN(LTE_GPS_MODEM, "Timeout occurred when requesting check attached to network");
  }

  return ret_val;
}

static bool lte_module_set_identefier(void)
{
  bool ret_val = false;
  char result[MAX_MESSAGE_LENGTH] = { 0 };
  uint16_t result_size = 0;
  char l_at_cmd[200] = { 0 };
  
  sprintf(l_at_cmd, MODULE_WRITE_AT_CMD_CGTCONT TERMINATOR, apn_address);

  if (send_response_at_cmd(l_at_cmd, result, &result_size, MODULE_RESP_TERMINATOR, UART_AT_RX_DEFAULT_TIMEOUT))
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
  char result[MAX_MESSAGE_LENGTH] = { 0 };
  uint16_t result_size = 0;
  char l_at_cmd[30] = { 0 };

  sprintf(l_at_cmd, MODULE_WRITE_ATD_CMD_APN_CONNECT "%s" TERMINATOR, internet_number);

  if (send_response_at_cmd(l_at_cmd, result, &result_size, MODULE_RESPONSE_CONNECT, UART_AT_RX_DEFAULT_TIMEOUT))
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
  char result[MAX_MESSAGE_LENGTH] = { 0 };
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_WRITE_DISABLE_PPP_INTERNET TERMINATOR, result, &result_size, MODULE_RESPONSE_OK, UART_AT_RX_DEFAULT_TIMEOUT))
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
  char result[MAX_MESSAGE_LENGTH] = { 0 };
  uint16_t result_size = 0;
  
  if (send_response_at_cmd(MODULE_READ_REGISTERED_IN_NETWORK TERMINATOR, result, &result_size, MODULE_RESPONSE_OK, UART_AT_RX_DEFAULT_TIMEOUT))
  {
    // TODO: check actual response payload
    if (strstr(result, "+CGDCONT") != NULL)
    {
      ret_val = true;
    }
  }
  return ret_val;
}

static bool lte_gsm_connect_to_internet(void)
{  
    bool status = false;
    uint8_t check_times = 0;

    while ((status == false) && (check_times < 10))
    {
        check_times++;
        
        //Set the Context Identifier = 1
        //Enable internet protocol = IP or PPP
        DBG_LOG(LTE_GPS_MODEM, "LTE module enable context identifier...");
        if (lte_module_set_identefier() == true)
        {
            DBG_LOG(LTE_GPS_MODEM, "OK");
        }
        else
        {
            DBG_ERR(LTE_GPS_MODEM, "ERROR");
            osDelay(INTERNET_CONNECT_RETRY_DELAY);
            continue;
        }

        //Call Access Point Name
        DBG_LOG(LTE_GPS_MODEM, "LTE module call internet...");
        if (lte_module_call_internet() == true)
        {
            DBG_LOG(LTE_GPS_MODEM, "OK");
        }
        else
        {
            DBG_ERR(LTE_GPS_MODEM, "ERROR");
            osDelay(INTERNET_CONNECT_RETRY_DELAY);
            continue;
        }
        status = true;
    }

    return status;
}

// There is no need in this function anymore
// Commented for possible future use
#if 0
static bool lte_gsm_is_work(void)
{  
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

static void modem_task(void *argument)
{
  DBG_LOG(LTE_GPS_MODEM, "Start Task MODEM LTE");

  network_work_permission_init();

  init_sms_buffer();

  for(;;)
  {
    modem_state_machine();

    wdg_feed(WDG_SYS_TASK_LTE_GPS);

    osDelay(MODEM_STATE_MACHINE_DELAY);
  }
}

static bool send_response_at_cmd(char * send_at_cmd, char * resp_data, uint16_t * resp_data_size, const char * resp_terminator, uint32_t timeout)
{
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
        l_resp_data_size = usart_recv_at(resp_data, resp_terminator, timeout);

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
      else
      {
    	  DBG_ERR(LTE_GPS_MODEM, "UART send AT is false, try send again");
      }
      xSemaphoreGive( xSemaphore );
    }
  } else {
    //AT commands is busy
    ret_val	= false;
  }
  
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

    if (((curr_time * 1000) >= time + gps_freq)
        && (gps_freq != GPS_STOP_SEND_DATARECORD_DELAY_MS))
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
#if LTE_LOG_ENABLE
      DBG_LOG(LTE_GPS_MODEM, "DATA Time update enable");
#endif
      rtc_update_datetime(&time, &date);
    }
     
    if ((!rtc_update_by_time) 
        && (time.Hours >= GPS_HOUR_UPDATE_DISABLE)
        && (time.Minutes >= GPS_MINUTE_UPDATE_DISABLE))
    {
      rtc_update_by_time = true;
#if LTE_LOG_ENABLE
      DBG_LOG(LTE_GPS_MODEM, "DATA Time update disable");
#endif
    }

    if (rtc_update_by_reset)
    {
      rtc_update_by_reset = false;
#if LTE_LOG_ENABLE
      DBG_LOG(LTE_GPS_MODEM, "DATA Time update after reset enable");
#endif
      rtc_update_datetime(&time, &date);
    }
  }
  
  return status;
}

RV_t sim_code_validator(char *data)
{
  RV_t status = RV_FAILURE;
  
  if (isNumeric(data)
      && (LTE_MODULE_SIM_LENGHT == strlen(data)))
  {
    status = RV_SUCCESS;
  } 
  
  return status;
}

static RV_t flash_get_sim_code(uint8_t  *data)
{
  RV_t status = RV_FAILURE;
  
  status = qspi_mngr_get_data(data, FLASH_ADDR_SIM, LTE_MODULE_SIM_LENGHT);
  
  return status;
}

void get_sim_code(uint8_t  *data)
{
  memcpy(data, sim_code, LTE_MODULE_SIM_LENGHT);
}

RV_t set_sim_code(uint8_t  *data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t sim_data = {0};
  uint8_t sim[LTE_MODULE_SIM_LENGHT] = {'\0'};

  if (RV_SUCCESS == sim_code_validator(data))
  {
    memcpy(sim, data, strlen(data));
    sim_data.len = sizeof(sim);
    sim_data.data = sim;
    sim_data.address = FLASH_ADDR_SIM;

    status = qspi_mngr_set_data(&sim_data);
    memcpy(sim_code, sim, LTE_MODULE_SIM_LENGHT);  
  }

  return status;
}

RV_t init_sim_code(void)
{
  RV_t status = RV_FAILURE;
  uint8_t temp_sim_code[LTE_MODULE_SIM_LENGHT] = {'\0'};
  uint16_t sim_number = 0;
  bool number_not_digit = false;

  status = flash_get_sim_code(temp_sim_code);
  
  if (RV_SUCCESS == status)
  {
    for (size_t i = 0; i < strlen(temp_sim_code); i++)
    {
      if (0 == isDigit(temp_sim_code[i]))
      {
        number_not_digit = true;
        break;
      }
    }
    if (!number_not_digit)
    {
      memcpy(sim_code, temp_sim_code, LTE_MODULE_SIM_LENGHT); 
    }
    else
    {
      memcpy(sim_code, MODULE_WRITE_PIN, LTE_MODULE_SIM_LENGHT); 
    }
  }

  return status;
}

////////////////////////////////////////

RV_t gps_freq_validator(uint32_t freq)
{
  RV_t status = RV_FAILURE;
  
  if (((freq >= GPS_MIN_SEND_DATARECORD_DELAY_MS) && (freq <= GPS_MAX_SEND_DATARECORD_DELAY_MS))
    && (!(freq % GPS_MIN_SEND_DATARECORD_DELAY_MS)))
  {
    status = RV_SUCCESS;
  }
  else if (GPS_STOP_SEND_DATARECORD_DELAY_MS == freq)
  {
    status = RV_SUCCESS;
  }
  
  return status;
}

RV_t init_gps_freq(void)
{
  RV_t status = RV_FAILURE;
  uint32_t data = 0;

  status = qspi_mngr_get_data((uint8_t *)&data, FLASH_ADDR_GPS_FREQ, sizeof(data));

  if (RV_SUCCESS != gps_freq_validator(data))
  {
    gps_freq = GPS_STOP_SEND_DATARECORD_DELAY_MS;
  }
  else
  {
	  gps_freq = data;
  }

  return status;
}

RV_t set_gps_freq(uint32_t gps_freq_data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};
  uint32_t freq = gps_freq_data;

  if (RV_SUCCESS == gps_freq_validator(gps_freq_data))
  {
    data.len = sizeof(gps_freq);
    data.data = (uint8_t *)&freq;
    data.address = FLASH_ADDR_GPS_FREQ;

    status = qspi_mngr_set_data(&data);
    gps_freq = freq;
  }
  return status;
}

void get_gps_freq(uint32_t  *gps_freq_data)
{
  *gps_freq_data = gps_freq;
}

////////////////////////////////////////////////////////////////

RV_t internet_number_validator(uint8_t len, char *int_num)
{
  RV_t status = RV_FAILURE;

  for (size_t i = 0; i < len; i++)
  {
    if (*int_num == '\0')
    {
      break;
    }
    if((*int_num >= '0') && (*int_num <= '9'))
    {
      status = RV_SUCCESS;
    }
    else if(*int_num == LTE_INTERNET_NUMBER_CHECK_PART_1)
    {
      status = RV_SUCCESS;
    }
    else if (*int_num == LTE_INTERNET_NUMBER_CHECK_PART_2)
    {
      status = RV_SUCCESS;
    }
    else
    {
      status = RV_FAILURE;
      break;
    }
    ++int_num;
  }

  return status;
}


static RV_t flash_get_internet_number(uint8_t  *data)
{
  RV_t status = RV_FAILURE;
  status = qspi_mngr_get_data(data, FLASH_ADDR_INTERNET_NUMBER, TM_INTERNET_NUMBER_LEN);
  DBG_LOG(LTE_GPS_MODEM, "internet number %s", data);
  return status;
}

void get_internet_number(uint8_t  *data)
{
  memcpy(data, internet_number, TM_INTERNET_NUMBER_LEN);
}

RV_t set_internet_number(uint8_t *data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t number_data = {0};
  uint8_t temp_data[TM_INTERNET_NUMBER_LEN] = { 0 };

  if (RV_SUCCESS == internet_number_validator(strlen(data), (char *)data))
  {
    memcpy(temp_data, data, strlen(data));
    number_data.len = sizeof(temp_data);
    number_data.data = temp_data;
    number_data.address = FLASH_ADDR_INTERNET_NUMBER;

    status = qspi_mngr_set_data(&number_data);
    memcpy(internet_number, temp_data, TM_INTERNET_NUMBER_LEN);  
  }
  return status;
}

RV_t init_internet_number(void)
{
  RV_t status = RV_FAILURE;
  uint8_t temp_internet_num[TM_INTERNET_NUMBER_LEN] = {"\0"};

  status = flash_get_internet_number(temp_internet_num);

  if (RV_SUCCESS == internet_number_validator(TM_INTERNET_NUMBER_LEN, temp_internet_num))
  {
    memcpy(internet_number, temp_internet_num, TM_INTERNET_NUMBER_LEN);
  }
  else
  {
    memcpy(internet_number, TM_CALL_INTERNET_NUMBER_DEF, TM_INTERNET_NUMBER_LEN);
  }

  return status;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////

RV_t apn_address_validator(uint8_t len, char *apn_data)
{
  RV_t status = RV_FAILURE;
  uint16_t apn_sumbols = 0;
  bool is_not_symbol = false;

  for (size_t i = 0; i < strlen(apn_data); i++)
  {
    if (0 == isalnum(apn_data[i]))
    {
      if('.' != apn_data[i])
      {
        is_not_symbol = true;
        break;
      }
    }
    
  }
  if (!is_not_symbol)
  {
    status = RV_SUCCESS;
  }
  
  return status; 
}

static RV_t flash_get_apn_address(uint8_t  *data)
{
  RV_t status = RV_FAILURE;
  status = qspi_mngr_get_data(data, FLASH_ADDR_APN_ADDRESS, TM_APN_ADDRESS_LEN);
  return status;
}

void get_apn_address(uint8_t  *data)
{
  memcpy(data, apn_address, TM_APN_ADDRESS_LEN);
}

RV_t set_apn_address(uint8_t *data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t address_data = {0};
  uint8_t apn_data[TM_APN_ADDRESS_LEN] = {'\n'};

  if (RV_SUCCESS == apn_address_validator(strlen(data), (char *)data))
  {
    memcpy(apn_data, data, strlen(data));
    address_data.len = sizeof(apn_data);
    address_data.data = apn_data;
    address_data.address = FLASH_ADDR_APN_ADDRESS;
    status = qspi_mngr_set_data(&address_data);
    memcpy(apn_address, apn_data, TM_APN_ADDRESS_LEN);  
  }

  return status;
}

RV_t init_apn_address(void)
{
  RV_t status = RV_FAILURE;
  uint8_t temp_apn[TM_APN_ADDRESS_LEN] = {'\0'};

  status = flash_get_apn_address(temp_apn);
  if (RV_SUCCESS == apn_address_validator(TM_APN_ADDRESS_LEN, temp_apn))
  {
    memcpy(apn_address, temp_apn, strlen(temp_apn));
  }
  else
  {
    memcpy(apn_address, TM_LTE_APN_ADDRESS_DEF, strlen(TM_LTE_APN_ADDRESS_DEF));
  }

  return status;
}

uint8_t *lte_gps_ctrl_get_imei(void)
{
  return modem_imei;
}

void lte_gps_register_mqtt_failure(void)
{
  modem_status_handle.mqtt_connection_failure = true;
}
