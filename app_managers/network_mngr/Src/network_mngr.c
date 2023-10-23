/*******************************************************************************
 * Includes
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "aws_mqtt_mngr.h"
#include "network_mngr.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "print_logs.h"
#include "cmsis_os2.h"
#include "semphr.h"
#include "http_client.h"
#include "dns.h"
#include "api.h"
#include "lwip_http.h"
#include "logs.h"
#include "lwip/sockets.h"
#include "drs.h"
#include "aws_mqtt_mngr.h"
#include "lwip.h"
#include "remote_logs.h"

#define REQUEST_POST_DELAY                  100
#define REGULAR_MODE_TASK_DELAY             100

#define SIZE_IP_ADDR			            16

#define SERVER_IP_LINK  TM_WEBSERVER_IP_LINK
#define SERVER_IP       TM_WEBSERVER_IP
#define SERVER_PORT     TM_WEBSERVER_PORT

#define TELEMETRY_RETRY_COUNT_MAX			5

#if ENABLE_REMOTE_LOGS
#define DEBUG_LOGS_DUMP_TIMEOUT_TICKS       (30 * configTICK_RATE_HZ)
#endif

static ip_addr_t g_ping_addr;
static bool g_ping_state = false;

static ip_addr_t g_dns_addr;

SemaphoreHandle_t network_lte_sem;
static bool g_server_found = false;

#define NETWORK_TASK_STACK_SIZE  (1024 * 12)
#define NETWORK_TASK_PRIORITY    (osPriority_t) osPriorityNormal
#define NETWORK_TASK_NAME        "network_task"

#define NETWORK_MODULE           "NETW"

osThreadId_t network_task_handle;
// Definitions for Task
const osThreadAttr_t network_task_attributes = {
  .name = NETWORK_TASK_NAME,
  .stack_size = NETWORK_TASK_STACK_SIZE,
  .priority = NETWORK_TASK_PRIORITY,
};

static bool check_ping_ip(ip_addr_t *ip_addr);

bool get_ping_state(void)
{
  return g_ping_state;
}

void network_suspend(void)
{
  vTaskSuspend(network_task_handle);
}

void network_resume(void)
{
  vTaskResume(network_task_handle);
}

void ip_found(const char *name, const ip_addr_t *ipaddr, void *callback_arg)
{
  g_dns_addr = *ipaddr;
  g_server_found = true;
}

void ping_cb(const char *name, const ip_addr_t *ipaddr, void *callback_arg)
{
  g_ping_addr = *ipaddr;
  g_ping_state = check_ping_ip(&g_ping_addr);
}

static bool check_ping_ip(ip_addr_t *ip_addr)
{
  bool status = false;
  char ip_addr_str[SIZE_IP_ADDR] = {'\0'}; 
  
  if((ip_addr == NULL) || (ip_addr->addr == 0))
  {
  	status = false;
  }
  memcpy(ip_addr_str, ip4addr_ntoa((const ip_addr_t *)ip_addr), strlen(ip4addr_ntoa(ip_addr)));

  if (strlen(ip_addr_str) > 0)
  {
    status = true;
  }
  else
  {
    status = false;
  }
  
  return status;
}

bool get_ip_addr(char * ip_addr)
{
  if((ip_addr == NULL) || (g_dns_addr.addr == 0))
  {
  	return false;
  }
  memcpy(ip_addr, ip4addr_ntoa((const ip_addr_t *)&g_dns_addr), strlen(ip4addr_ntoa(&g_dns_addr)));
  return true;
}

void init_dns(void)
{
  dns_init();
  dns_tmr();
}

void get_ip_to_connect(const char *site)
{
  if(site == NULL)
  {
  	return;
  }
  
  ip_addr_t resolved;
  
  switch(dns_gethostbyname(site, &resolved, ip_found, NULL))
  {
    case ERR_OK:
      DBG_LOG(NETWORK_MODULE,"Numeric or cached, returned in resolved");
      break;
    case ERR_INPROGRESS:
      DBG_WRN(NETWORK_MODULE,"Need to ask, will return data via callback");
      break;
    default:
      DBG_ERR(NETWORK_MODULE,"Bad arguments in function call");
      break;
  }
}

void ping_internet(const char *site)
{
  if (site == NULL)
  {
  	return;
  }
  
  ip_addr_t resolved;
  
  switch (dns_gethostbyname(site, &resolved, ping_cb, NULL))
  {
    case ERR_OK:
      DBG_LOG(NETWORK_MODULE,"Numeric or cached, returned in resolved");
      g_ping_state = check_ping_ip(&resolved);
      break;
    case ERR_INPROGRESS:
      DBG_WRN(NETWORK_MODULE,"Need to ask, will return data via callback");
      break;
    default:
      DBG_ERR(NETWORK_MODULE,"Bad arguments in function call");
      break;
  }
}

static void network_task(void *param)
{
    char ip_addr[SIZE_IP_ADDR] = {'\0'};
    uint32_t ticks = 0;
#if (0 == NETWORK_TEST_MODE)
    drs_data_dump_state_t drs_dump_state; 
    uint8_t *data_dump_buf;
    uint32_t data_dump_str_len = 0;
    static uint64_t epoch_time = 0;

    bool telemetry_failed = false;
    uint8_t telemetry_retry_count = 0;

#if ENABLE_REMOTE_LOGS
    uint32_t remote_logs_dump_last_ticks = 0;
    char *remote_logs_dump_str;
    int remote_logs_dump_str_len = 0;
#endif

#endif // NETWORK_TEST_MODE

    DBG_LOG(NETWORK_MODULE, "Network task started!");

    for(;;)
    {
        ticks = xTaskGetTickCount();

        if (true == g_server_found)
        {
            // do network stuff only in case if we discovered webserver IP via DNS
#if MQTT_MODE
    #if MQTT_TEST
        if(!lwip_ppp_task_is_suspend())
        {
#if NETWORK_DEBUG_LOGS
            DBG_WRN(NETWORK_MODULE, "network_work_permission_take");
#endif
            if (network_work_permission_take())
            {
                
                // if (RTC_GetEpochTime() > (NETWORK_MNGR_PING_WAIT_SEC + epoch_time))
                // {
                //   epoch_time = RTC_GetEpochTime();
                //   ping_internet(PPP_PING_ENDPOINT);
                // }
                  
                if (get_ip_addr(ip_addr))
                {
                    static TickType_t start_time = 0;
                    static TickType_t in_progres_time = 0;

                    if(start_time == 0)
                    {
                      start_time = xTaskGetTickCount();
                    }
                    in_progres_time = xTaskGetTickCount();

                    if(in_progres_time > (start_time + 20000))
                    {
                      start_time = 0;

                      test_periodic_send_data();
                    }

                    osDelay(REQUEST_POST_DELAY);
                }
                else
                {
                    DBG_ERR(NETWORK_MODULE, "Can not get webserver IP address");
                }

                mqtt_loop();

                osDelay(REQUEST_POST_DELAY);
#if NETWORK_DEBUG_LOGS
                DBG_WRN(NETWORK_MODULE, "network_work_permission_release");
#endif
                network_work_permission_release();
            }
        }
        // Workaround to avoid DRS buffer overflow
        if (DRS_DATA_DUMP_READY == drs_get_data_dump_state())
        {
            drs_set_data_dump_state(DRS_DATA_DUMP_SENT);
        }
#else
        if(!lwip_ppp_task_is_suspend())
        {
#if NETWORK_DEBUG_LOGS
            DBG_WRN(NETWORK_MODULE, "network_work_permission_take");
#endif
            if (network_work_permission_take())
            {
                // TODO: find a solution later
                // if (RTC_GetEpochTime() > (NETWORK_MNGR_PING_WAIT_SEC + epoch_time))
                // {
                //   epoch_time = RTC_GetEpochTime();
                //   ping_internet(PPP_PING_ENDPOINT);
                // }
                
                drs_dump_state = drs_get_data_dump_state();
                if ((DRS_DATA_DUMP_READY == drs_dump_state) || (DRS_DATA_DUMP_SENDING == drs_dump_state))
                {
                    if (DRS_DATA_DUMP_SENDING != drs_dump_state)
                    {
                        drs_set_data_dump_state(DRS_DATA_DUMP_SENDING);
                    }

                    if (g_server_found)
                    {

                    	dump_buf_status_t *dump_buf_status = NULL;

                    	drs_get_dump_buf_status(&dump_buf_status);

                        if (dump_buf_status->segments_of_dump > DRS_SEGMENT_DEFAULT)
                        {
							data_dump_buf = (uint8_t*)dump_buf_status->addr_each_segment[(dump_buf_status->target_segment - DRS_SEGMENT_DEFAULT)];
							data_dump_str_len = (uint32_t)((uint8_t*)dump_buf_status->addr_each_segment[(dump_buf_status->target_segment)] - data_dump_buf);
                        }
                        else
                        {
                        	drs_get_data_dump_str_buffer(&data_dump_buf, &data_dump_str_len);
                        }

                        if (true == mqtt_send_data(aws_get_mqtt_telemetry_data_topic_ptr(), strlen(aws_get_mqtt_telemetry_data_topic_ptr()), (char *)data_dump_buf, data_dump_str_len))
                        {
                            DBG_LOG(NETWORK_MODULE, "Telemetry dump sending complete");

                            if(dump_buf_status->target_segment == dump_buf_status->segments_of_dump)
                            {
                            	dump_buf_status->target_segment = DRS_SEGMENT_DEFAULT;
								drs_set_data_dump_state(DRS_DATA_DUMP_SENT);

								telemetry_failed = false;
								telemetry_retry_count = 0;
                            }
                            else
                            {
                            	dump_buf_status->target_segment++;
                            }
                        }
                        else
                        {
                            DBG_ERR(NETWORK_MODULE, "Failed when sending data dump over MQTT");
                            telemetry_failed = true;
                            telemetry_retry_count++;

                            if (telemetry_retry_count >= TELEMETRY_RETRY_COUNT_MAX)
                            {
                                DBG_ERR(NETWORK_MODULE, "Failed to send dump buffer for %d times. Will try next time...", TELEMETRY_RETRY_COUNT_MAX);

                                drs_set_data_dump_state(DRS_DATA_DUMP_FAILED);

                                telemetry_failed = false;
                                telemetry_retry_count = 0;
                            }
                        }
                    }
                    else
                    {
                        DBG_ERR(NETWORK_MODULE, "Can not get webserver IP address");
                    }
                }

#if ENABLE_REMOTE_LOGS
                if (ticks < remote_logs_dump_last_ticks)
                {
                    remote_logs_dump_last_ticks = 0;
                }
                if (ticks >= (remote_logs_dump_last_ticks + DEBUG_LOGS_DUMP_TIMEOUT_TICKS))
                {
                    remote_logs_dump_last_ticks = ticks;

                    remote_logs_prepare_data(&remote_logs_dump_str, &remote_logs_dump_str_len);
                    if (remote_logs_dump_str_len > 0)
                    {
                        if (false == mqtt_send_data(aws_get_mqtt_debug_logs_topic_ptr(), strlen(aws_get_mqtt_debug_logs_topic_ptr()), remote_logs_dump_str, remote_logs_dump_str_len))
                        {
                            DBG_ERR(NETWORK_MODULE, "Debug logs sending failure");
                        }
                    }
                }
#endif

                mqtt_loop();

                osDelay(REQUEST_POST_DELAY);
#if NETWORK_DEBUG_LOGS
                DBG_WRN(NETWORK_MODULE, "network_work_permission_release");
#endif
                network_work_permission_release();
            }
        }
    #endif	//MQTT_TEST
#endif

#ifdef NETWORK_TEST_MODE
#if NETWORK_TEST_MODE
            if (network_work_permission_get_state())
            {
                network_work_permission_take();
                            
                if(get_ip_addr(ip_addr))
                {

                    http_post_request_sockets(ip_addr);

                    DBG_LOG(NETWORK_MODULE, "TEST NETWORK MANAGER !!!");

                    osDelay(REQUEST_POST_DELAY);
                }

                network_work_permission_release();
            }

            // dummy code to prevent DRS buffer from overflow
            if (DRS_DATA_DUMP_READY == drs_get_data_dump_state())
            {
                drs_set_data_dump_state(DRS_DATA_DUMP_SENDING);
                drs_set_data_dump_state(DRS_DATA_DUMP_SENT);
            }
#else
            if (DRS_DATA_DUMP_READY == drs_get_data_dump_state())
            {
                if (network_work_permission_take())
                {
                    drs_set_data_dump_state(DRS_DATA_DUMP_SENDING);

                    if (get_ip_addr(ip_addr))
                    {
                        drs_get_data_dump_str_buffer(&data_dump_buf, &data_dump_str_len);

                        http_post_send_data_dump(ip_addr, data_dump_buf, data_dump_str_len);
                        DBG_LOG(NETWORK_MODULE, "TEST NETWORK MANAGER !!!");

                        osDelay(REQUEST_POST_DELAY);
                        DBG_LOG(NETWORK_MODULE, "Data dump sending complete");
                    }
                    else
                    {
                        DBG_ERR(NETWORK_MODULE, "Can not get webserver IP address");
                    }

                    drs_set_data_dump_state(DRS_DATA_DUMP_SENT);

                    network_work_permission_release();
                }
            }
#endif // NETWORK_TEST_MODE
#endif
        }
        osDelay(REGULAR_MODE_TASK_DELAY);
    }
}

void network_init(void)
{
   //create LTE task
  network_task_handle = osThreadNew(network_task, NULL, &network_task_attributes);
  if (network_task_handle == NULL)
  {
	  for(;;)
    {
      // error
    }
  }

  init_dns();
#if MQTT_MODE
  get_ip_to_connect(AWS_IOT_ENDPOINT); //get IP from AWS IoT Core broker
#else
  get_ip_to_connect(SERVER_IP_LINK);
#endif
}

void network_task_suspend(void)
{
    TaskStatus_t task_details;
    if (NULL != network_task_handle)
    {
        vTaskGetInfo(network_task_handle, &task_details, pdTRUE, eInvalid);
        if (eRunning == task_details.eCurrentState)
        {
            vTaskSuspend(network_task_handle);
        }
    }
}

void network_task_resume(void)
{
    TaskStatus_t task_details;
    if (NULL != network_task_handle)
    {
        vTaskGetInfo(network_task_handle, &task_details, pdTRUE, eInvalid);
        if (eSuspended == task_details.eCurrentState)
        {
            vTaskResume(network_task_handle);
        }
    }
}

bool network_work_permission_init(void)
{
  bool status = false;

  network_lte_sem = xSemaphoreCreateMutex();
  if( network_lte_sem != NULL ) 
  {
    status = true;
  }
  return status;
}

bool network_work_permission_take(void)
{ 
  bool status = false;
  if (NULL != network_lte_sem)
  {
    if (xSemaphoreTake( network_lte_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE)
    {
      status = true;
    }
    else
    {
      status = false;
    }
  }
  return status;
}

void network_work_permission_release(void)
{
  if (NULL != network_lte_sem)
  {
	  xSemaphoreGive( network_lte_sem );
  }
}

bool network_work_permission_get_state(void)
{
    bool status = false;
    if (NULL != network_lte_sem)
    {
        status = (bool) uxSemaphoreGetCount(network_lte_sem);
    }

    return status;
}
