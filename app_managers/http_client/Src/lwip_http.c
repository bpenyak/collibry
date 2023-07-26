/*******************************************************************************
 * Includes
 ******************************************************************************/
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
#include "device_cfg.h"
#include "ssl_client.h"

//#include "app_main.h"


#define SEND_DATA_TEST                      1024 * 2
#define DELAY_TEST                          1000
#define REQUEST_POST_DELAY                  200
#define REGULAR_MODE_TASK_DELAY             100
#define REGULAR_MODE_POST_REQUEST_BUF_SIZE  4096
#define REQUEST_HEADER_MAX_SIZE             512
#define SIZE_IP_ADDR			            15

#define SERVER_IP_LINK  TM_WEBSERVER_IP_LINK
#define SERVER_IP       TM_WEBSERVER_IP
#define SERVER_PORT     TM_WEBSERVER_PORT

httpc_connection_t http_settings;
httpc_state_t *connection;
static ip_addr_t dns_addr;
SemaphoreHandle_t http_lte_sem;
static bool m_server_found = false;

#define HTTP_TASK_STACK_SIZE  (1024 * 5)
#define HTTP_TASK_PRIORITY    (osPriority_t) osPriorityBelowNormal
#define HTTP_TASK_NAME        "httpTask"

#define HTTP_MODULE           "HTTP"

osThreadId_t httpTaskHandle;
// Definitions for Task
const osThreadAttr_t httpTask_attributes = {
  .name = HTTP_TASK_NAME,
  .stack_size = HTTP_TASK_STACK_SIZE,
  .priority = HTTP_TASK_PRIORITY,
};

void http_suspend(void)
{
  vTaskSuspend(httpTaskHandle);
}

void http_resume(void)
{
  vTaskResume(httpTaskHandle);
}

void serverFound(const char *name, const ip_addr_t *ipaddr, void *callback_arg)
{
  dns_addr = *ipaddr;
  m_server_found = true;
}

bool get_ip_addr(char * ip_addr)
{
  if((ip_addr == NULL) || (dns_addr.addr == 0))
  {
  	return false;
  }
  memcpy(ip_addr, ip4addr_ntoa((const ip_addr_t *)&dns_addr), strlen(ip4addr_ntoa(&dns_addr)));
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
  
  switch(dns_gethostbyname(site, &resolved, serverFound, NULL))
  {
    case ERR_OK:
      printf("numeric or cached, returned in resolved \r\n");
      break;
    case ERR_INPROGRESS:
      printf("need to ask, will return data via callback \r\n");
      break;
    default:
      printf("bad arguments in function call \r\n");
      break;
  }
}

#if HTTP_TEST_MODE

static char data[SEND_DATA_TEST + 500] = { 0 };
static char request[SEND_DATA_TEST + 500];

static void http_post_request_sockets(char * ip_addr)
{
	if(ip_addr == NULL){
		perror("Socket POST IP ADDR error");
		return;
	}
    int sockfd;
    struct sockaddr_in server_addr;
    int bytes_sent, bytes_received;
    char response[1000];
    char temp_str[20] = {0};
    static int send_counter = 0;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        perror("Socket error");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(ip_addr);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Connect error");
        close(sockfd);
        return;
    }

    memset(data, 'F', SEND_DATA_TEST);

	data[0] = '{';
	data[1] = '\"';

    // create device ID
    snprintf(temp_str, 20, "ID - %d |  ", TM_DEVICE_ID);
    memcpy(&data[2], temp_str, strlen(temp_str));

    // create packed send counter
    snprintf(temp_str, 20, "counter - %d ", send_counter);
    memcpy(&data[12], temp_str, strlen(temp_str));

	data[SEND_DATA_TEST - 2] = '\"';
	data[SEND_DATA_TEST - 1] = '}';

	const char *request_ = "POST /data_dump HTTP/1.1\r\nHost: colibri1.uat.link\r\n"
						"Content-Type: text/html; charset=utf-8\r\n"
						"Content-Length: %d\r\n\r\n%s";
	snprintf(request, sizeof(request), request_, strlen(data), data);

    bytes_sent = send(sockfd, request, strlen(request), 0);
    if (bytes_sent < 0) {
        perror("Send error");
        close(sockfd);
        return;
    }

    memset(response, 0, sizeof(response));
    bytes_received = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_received < 0)
    {
        perror("Receive error");
    }
    else
    {
        printf("Response:\n%s \r\n", response);
    }

    close(sockfd);

    send_counter++;
}

#else

static char post_request[REGULAR_MODE_POST_REQUEST_BUF_SIZE + REQUEST_HEADER_MAX_SIZE];

static void http_post_send_data_dump(char *ip_addr, char *data_dump_buf)
{
    int sockfd;
    struct sockaddr_in server_addr;
    int bytes_sent, bytes_received;
    char response[1000];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket create error");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(ip_addr);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket connect error");
        close(sockfd);
        return;
    }

	const char *request_header = "POST /data_dump HTTP/1.1\r\nHost: colibri1.uat.link\r\n"
						            "Content-Type: text/html; charset=utf-8\r\n"
						            "Content-Length: %d\r\n\r\n%s";
	snprintf(post_request, sizeof(post_request), request_header, strlen(data_dump_buf), data_dump_buf);

    bytes_sent = send(sockfd, post_request, strlen(post_request), 0);
    if (bytes_sent < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket send error");
        close(sockfd);
        return;
    }

    // We don't need any response from web-server now
#if 0
    memset(response, 0, sizeof(response));
    // MSG_DONTWAIT is temporary workaround to skip recv part since we don't need it yet
    bytes_received = recv(sockfd, response, sizeof(response) - 1, MSG_DONTWAIT);
    if (bytes_received < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket receive error");
    }
    else
    {
        DBG_LOG(HTTP_MODULE, "Server Response:\n %s", response);
    }
#endif

    close(sockfd);
}

#endif // HTTP_TEST_MODE

static void httpc_task(void *param)
{
    char ip_addr[SIZE_IP_ADDR] = {'\0'};
#if (0 == HTTP_TEST_MODE)
    char *data_dump_buf;
#endif // HTTP_TEST_MODE

    DBG_LOG(HTTP_MODULE, "HTTP Client task started!");

    for(;;)
    {
        if (true == m_server_found)
        {
            // do network stuff only in case if we discovered webserver IP via DNS
#if HTTP_TEST_MODE
            if (http_work_permission_get_state())
            {
                http_work_permission_take();
                            
                if(get_ip_addr(ip_addr))
                {
                    //http_post_request_sockets(ip_addr);

                    MQTT_demo_start();

                    osDelay(REQUEST_POST_DELAY);
                }

                http_work_permission_release();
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
                if (http_work_permission_take())
                {
                    drs_set_data_dump_state(DRS_DATA_DUMP_SENDING);

                    if (get_ip_addr(ip_addr))
                    {
                        data_dump_buf = drs_get_data_dump_str_buffer();
                        http_post_send_data_dump(ip_addr, data_dump_buf);

                        osDelay(REQUEST_POST_DELAY);
                        DBG_LOG(HTTP_MODULE, "Data dump sending complete");
                    }
                    else
                    {
                        DBG_ERR(HTTP_MODULE, "Can not get webserver IP address");
                    }

                    drs_set_data_dump_state(DRS_DATA_DUMP_SENT);

                    http_work_permission_release();
                }
            }
#endif // HTTP_TEST_MODE   
        }
        osDelay(REGULAR_MODE_TASK_DELAY);
    }
}

#define TEST_LINK "a2hueufpq2hwn9-ats.iot.eu-north-1.amazonaws.com"
void http_client_init(void)
{
   //create LTE task
  httpTaskHandle = osThreadNew(httpc_task, NULL, &httpTask_attributes);
  if (httpTaskHandle == NULL)
  {
	  for(;;)
      {
        // error
      }
  }

  init_dns();
  get_ip_to_connect(TEST_LINK);
//  get_ip_to_connect(SERVER_IP_LINK);

//
//  ssl_http_client_init();

// init_dns();
// get_ip_to_connect(TEST_LINK);
//
// osDelay(10000);
//
// MQTT_demo_start();

}

void http_client_task_suspend(void)
{
    TaskStatus_t taskDetails;
    if (NULL != httpTaskHandle)
    {
        vTaskGetInfo(httpTaskHandle, &taskDetails, pdTRUE, eInvalid);
        if (eRunning == taskDetails.eCurrentState)
        {
            vTaskSuspend(httpTaskHandle);
        }
    }
}

void http_client_task_resume(void)
{
    TaskStatus_t taskDetails;
    if (NULL != httpTaskHandle)
    {
        vTaskGetInfo(httpTaskHandle, &taskDetails, pdTRUE, eInvalid);
        if (eSuspended == taskDetails.eCurrentState)
        {
            vTaskResume(httpTaskHandle);
        }
    }
}

bool http_work_permission_init(void)
{
  bool status = false;

  http_lte_sem = xSemaphoreCreateMutex();
  if( http_lte_sem != NULL ) 
  {
    status = true;
  }
  return status;
}

bool http_work_permission_take(void)
{ 
  bool status = false;
  if (NULL != http_lte_sem)
  {
    if (xSemaphoreTake( http_lte_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE)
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

void http_work_permission_release(void)
{
  if (NULL != http_lte_sem)
  {
    xSemaphoreGive( http_lte_sem );
  }
}

bool http_work_permission_get_state(void)
{
    bool status = false;
    if (NULL != http_lte_sem)
    {
        status = (bool) uxSemaphoreGetCount(http_lte_sem);
    }

    return status;
}

// Unused function. Comment for now
#if 0
static void http_get_request_sockets(char * ip_addr)
{
	if(ip_addr == NULL){
		perror("Socket GEG IP ADDR error");
		return;
	}
    int sockfd;
    struct sockaddr_in server_addr;
    char request[500];
    int bytes_sent, bytes_received;
    char response[1000];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Socket error");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(ip_addr);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connect error");
        close(sockfd);
        return;
    }

    sprintf(request, "GET / HTTP/1.1\r\nHost: colibri1.uat.link\r\n\r\n");

    bytes_sent = send(sockfd, request, strlen(request), 0);
    if (bytes_sent < 0) {
        perror("Send error");
        close(sockfd);
        return;
    }

    memset(response, 0, sizeof(response));
    bytes_received = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_received < 0) {
        perror("Receive error");
    } else {

        printf("Response:\n%s\n", response);
    }

    close(sockfd);
}
#endif
