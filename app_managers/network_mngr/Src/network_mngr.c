/*******************************************************************************
 * Includes
 ******************************************************************************/
#include <aws_mqtt_mngr.h>

#include "stdio.h"
#include "stdlib.h"
#include "stdbool.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "print_logs.h"
#include "string.h"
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
//#include "ssl_client.h"

#include "network_mngr.h"

#define REQUEST_POST_DELAY                  100
#define REGULAR_MODE_TASK_DELAY             100

#define SIZE_IP_ADDR			                  16

#define SERVER_IP_LINK  TM_WEBSERVER_IP_LINK
#define SERVER_IP       TM_WEBSERVER_IP
#define SERVER_PORT     TM_WEBSERVER_PORT

static ip_addr_t g_dns_addr;
SemaphoreHandle_t network_lte_sem;
static bool g_server_found = false;

#define NETWORK_TASK_STACK_SIZE  (1024 * 5)
#define NETWORK_TASK_PRIORITY    (osPriority_t) osPriorityBelowNormal
#define NETWORK_TASK_NAME        "network_task"

#define NETWORK_MODULE           "NETW"

osThreadId_t network_task_handle;
// Definitions for Task
const osThreadAttr_t network_task_attributes = {
  .name = NETWORK_TASK_NAME,
  .stack_size = NETWORK_TASK_STACK_SIZE,
  .priority = NETWORK_TASK_PRIORITY,
};

static void network_manager(void);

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
      DBG_LOG(NETWORK_MODULE,"Numeric or cached, returned in resolved \r\n");
      break;
    case ERR_INPROGRESS:
      DBG_WRN(NETWORK_MODULE,"Need to ask, will return data via callback \r\n");
      break;
    default:
      DBG_ERR(NETWORK_MODULE,"Bad arguments in function call \r\n");
      break;
  }
}

#define MQTT_TEST 1
#define DATA_SIZE 70000

//static char test_data_send[DATA_SIZE] = {0};

static void network_task(void *param)
{
    char ip_addr[SIZE_IP_ADDR] = {'\0'};
#if (0 == NETWORK_TEST_MODE)
    char *data_dump_buf;
#endif // NETWORK_TEST_MODE

    DBG_LOG(NETWORK_MODULE, "Network task started!");

    static char test_data_send[DATA_SIZE] = {0};

    memset(test_data_send, 0x32, sizeof(test_data_send));

    for(;;)
    {
        if (true == g_server_found)
        {
            // do network stuff only in case if we discovered webserver IP via DNS
#if MQTT_MODE
    #if MQTT_TEST
        	if(!lwip_ppp_task_is_suspend()){

              if (network_work_permission_get_state())
              {
                network_work_permission_take();

                if(get_ip_addr(ip_addr))
                {

                	static TickType_t start_time = 0;
                	static TickType_t in_progres_time = 0;

                	if(start_time == 0)
                	{
                		start_time = xTaskGetTickCount();
                	}
                	in_progres_time = xTaskGetTickCount();

                	if(in_progres_time > (start_time + 10000))
                	{
                		start_time = 0;

                		//test_periodic_send_data();
                		mqtt_send_data(MQTT_EXAMPLE_PUBLISH_TOPIC, strlen(MQTT_EXAMPLE_PUBLISH_TOPIC),
                				test_data_send, sizeof(test_data_send));
                		//aws_iot_demo_main();
                    	//network_manager();
                	}
                	mqtt_loop();

                    osDelay(REQUEST_POST_DELAY);
                }

                network_work_permission_release();
              }
        	}
    #else

        	if(!lwip_ppp_task_is_suspend()){
        		DBG_WRN(NETWORK_MODULE, "network_work_permission_take");
				if (network_work_permission_take())
				{
					if (DRS_DATA_DUMP_READY == drs_get_data_dump_state())
					{
						drs_set_data_dump_state(DRS_DATA_DUMP_SENDING);

						if (get_ip_addr(ip_addr))
						{
							data_dump_buf = drs_get_data_dump_str_buffer();

							//test_periodic_send_data();
							mqtt_send_data(MQTT_EXAMPLE_PUBLISH_TOPIC, strlen(MQTT_EXAMPLE_PUBLISH_TOPIC),
										   data_dump_buf, strlen(data_dump_buf));

							DBG_LOG(NETWORK_MODULE, "SEND DATA FROM NETWORK MANAGER !!!");

							//osDelay(REQUEST_POST_DELAY);
							DBG_LOG(NETWORK_MODULE, "Data dump sending complete");
						}
						else
						{
							DBG_ERR(NETWORK_MODULE, "Can not get webserver IP address");
						}

						drs_set_data_dump_state(DRS_DATA_DUMP_SENT);
					}

					mqtt_loop();

					osDelay(REQUEST_POST_DELAY);

					DBG_WRN(NETWORK_MODULE, "network_work_permission_release");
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
                        data_dump_buf = drs_get_data_dump_str_buffer();

                        http_post_send_data_dump(ip_addr, data_dump_buf);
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
  //network_lte_sem = xSemaphoreCreateRecursiveMutex();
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
    //if (xSemaphoreTakeRecursive( network_lte_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE)
    if (xSemaphoreTake( network_lte_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE)
    //if (xSemaphoreTake( network_lte_sem, ( TickType_t ) 1000 ) == pdTRUE)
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
    //xSemaphoreGiveRecursive( network_lte_sem );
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

//bool mqtt_disconnecting(void);

//bool mqtt_get_message(void);


static void network_manager(void)
{
	bool ret_val = true;

	ret_val = mqtt_is_init();

	if(ret_val == false)
	{
		DBG_LOG(NETWORK_MODULE,"MQTT Init \r\n");
        ret_val = mqtt_init();

    	if(ret_val == false)
    	{
    		DBG_ERR(NETWORK_MODULE,"MQTT Init Failed ! \r\n");
    	}
	}

	ret_val = mqtt_is_wait_to_connect();

	if(ret_val == false)
	{
		ret_val = mqtt_is_connected();

		if(ret_val == false)
		{
			DBG_LOG(NETWORK_MODULE,"MQTT Connecting... \r\n");
			ret_val = mqtt_connect();

			if(ret_val == false)
			{
				DBG_ERR(NETWORK_MODULE,"MQTT Connect Failed ! \r\n");
			}
			else
			{
				static char topic_data1[] = "device_test_1/example/topic1";

				subscribe_to_topic( topic_data1, strlen(topic_data1));
				return;
			}
		}
	}
	else
	{
		return;
	}

	static char topic_data[] = "device_test_1/example/topic";
	static char test_data[] = "{ data test }";

	ret_val = mqtt_publish_message(topic_data, strlen(topic_data), test_data, strlen(test_data));

	if(ret_val == true)
	{
		DBG_LOG(NETWORK_MODULE,"SEND TEST DATA ! \r\n");
	}
	else
	{
		DBG_ERR(NETWORK_MODULE,"SEND TEST DATA Failed ! \r\n");
	}

}

//static bool network_is_connected(void)
//{
//
//return true;
//}
//
//static bool network_connect(void)
//{
//
//return true;
//}
//
//static bool network_disconnect(void)
//{
//
//return true;
//}
//
//static bool network_get_message(void)
//{
//
//return true;
//}
//
//static bool network_send_message(void)
//{
//
//return true;
//}


