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

#define HTTP_LOG_HEADER "LvIP_HTTP"

#define SEND_DATA_TEST 2000
#define DELAY_TEST 2000

httpc_connection_t http_settings;
httpc_state_t *connection;
static const ip_addr_t * dns_addr;
SemaphoreHandle_t http_lte_sem;

#define HTTP_TASK_STACK_SIZE  (1024 * 6)
#define HTTP_TASK_PRIORITY    (osPriority_t) osPriorityAboveNormal7
#define HTTP_TASK_NAME        "httpTask"
osThreadId_t httpTaskHandle;
/* Definitions for Task */
const osThreadAttr_t httpTask_attributes = {
  .name = HTTP_TASK_NAME,
  .stack_size = HTTP_TASK_STACK_SIZE,
  .priority = HTTP_TASK_PRIORITY,
};


void http_post_recv(void);
void http_get_recv(void);

void http_suspend(void){
  vTaskSuspend(httpTaskHandle);
}

void http_resume(void){
  vTaskResume(httpTaskHandle);
}

static err_t my_http_cb(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err)
{
  DBG_LOG(HTTP_LOG_HEADER, "","tcp_recv_fn:\n");
  for(uint16_t i=0;i<p->len;i++)
    DBG_LOG(HTTP_LOG_HEADER, "", "%c", ((char*) p->payload)[i]);
  DBG_LOG("","","\n");
  return ERR_OK;
}

static void my_httpc_result_fn(void *arg, httpc_result_t httpc_result, u32_t rx_content_len, u32_t srv_res, err_t err)
{
   DBG_LOG(HTTP_LOG_HEADER, "", "my_httpc_result_fn %d %ld %ld\n", httpc_result, rx_content_len, srv_res);
   // if the download succeeds srv_res should be 200, httpc_result 0 (HTTPC_RESULT_OK) and rx_content_len!=0
}

void smtp_serverFound(const char *name, const ip_addr_t *ipaddr, void *callback_arg)
{
  dns_addr = ipaddr;
}

void get_ip_addr(char * ip_addr){

  if(ip_addr == NULL){
  	return;
  }
  memcpy(ip_addr, ip4addr_ntoa(dns_addr), strlen(ip4addr_ntoa(dns_addr)));
}

void init_dns(void){
  dns_init();
  dns_tmr();
}
void get_ip_to_connect(const char *site){
  
  if(site == NULL){
  	return;
  }
  
  ip_addr_t resolved;
  
  //switch(dns_gethostbyname(site, &resolved, smtp_serverFound, NULL)){
  switch(dns_gethostbyname("colibri1.uat.link", &resolved, smtp_serverFound, NULL)){
    case ERR_OK:
      DBG_LOG(HTTP_LOG_HEADER, "","numeric or cached, returned in resolved \r\n");
      break;
    case ERR_INPROGRESS:
      DBG_LOG(HTTP_LOG_HEADER, "","need to ask, will return data via callback \r\n");
      break;
    default:
      DBG_ERR(HTTP_LOG_HEADER, "","bad arguments in function call \r\n");
      break;
  }
}

//void try_http_conn(void)
//{
//	//wait to return ip addr
//
////	ip4_addr_t host;
////	IP4_ADDR(&host, 18,236,36,28);
////	http_settings.use_proxy = 0;
////	http_settings.headers_done_fn = NULL;
////	http_settings.result_fn = my_httpc_result_fn;
////	httpc_get_file(&host, 80, "www.testingmcafeesites.com//testcat_ac.html", &http_settings, my_http_cb, 0, &connection);
//
//
//	//http://colibri1.uat.link:8001/
//
//	init_dns();
//	get_ip_to_connect("colibri1.uat.link");
//
//while(1){
//
//	osDelay(1000 * 30);
//	http_post_recv();
//	osDelay(1000 * 30);
//	http_get_recv();
//}
//
//}

//static int counter = 0;



void http_get_recv(void){
  
  struct netconn *conn = netconn_new(NETCONN_TCP);
  if (conn == NULL) {
  	return;
  }

  err_t err;
  ip_addr_t server_ip;
  IP4_ADDR(&server_ip, 185,95,21,12);//172,67,69,149);//18,236,36,28);
  
  err = netconn_connect(conn, &server_ip, 8001);
  if (err != ERR_OK) {
  	netconn_delete(conn);
  	return;
  }
  
  const char *request = "GET / HTTP/1.1\r\nHost: colibri1.uat.link\r\n\r\n";
  DBG_LOG(HTTP_LOG_HEADER, "", "Write - %s", request);
  err = netconn_write(conn, request, strlen(request), NETCONN_COPY);
  if (err != ERR_OK) {
    netconn_delete(conn);
    return;
  }
  
  struct netbuf *response;
  err = netconn_recv(conn, &response);
  if (err != ERR_OK) {
    netconn_delete(conn);
    return;
  }
  
  char *buffer;
  u16_t length;
  
  netbuf_data(response, (void**)&buffer, &length);
  buffer[length] = '\0';
  DBG_LOG(HTTP_LOG_HEADER, "","%s", buffer);
  
  netbuf_delete(response);
  netconn_delete(conn);
}

char request_buffer[SEND_DATA_TEST + 500];
char data[SEND_DATA_TEST + 500] = {'1'};


void http_post_recv(void){

  err_t err;
  ip_addr_t server_ip;

  struct netconn *conn = netconn_new(NETCONN_TCP);
  if (conn == NULL) {
    return;
  }

  IP4_ADDR(&server_ip, 185,95,21,12);//172,67,69,149);//18,236,36,28);
  
  err = netconn_connect(conn, &server_ip, 8001);
  if (err != ERR_OK) {
    netconn_delete(conn);
    return;
  }
//  char *data = "{"
//		  	  	  	  	"\"userId\": 1,\""
//  						"\"id\": 3,"
//  						"\"title\": \"HI\","
//  						"\"completed\": false"
//  				"}";



  memset(data, '1', SEND_DATA_TEST);

  data[0] = '{';
  data[1] = '\"';

  data[SEND_DATA_TEST - 2] = '\"';
  data[SEND_DATA_TEST - 1] = '}';
  
  //counter ++;

  const char *request = "POST /data_dump HTTP/1.1\r\nHost: colibri1.uat.link\r\n"
  						"Content-Type: text/html; charset=utf-8\r\n"
  						"Content-Length: %d\r\n\r\n%s";
  

  snprintf(request_buffer, sizeof(request_buffer), request, strlen(data), data);
  
  DBG_LOG(HTTP_LOG_HEADER, "", "%s \r\n", request_buffer);
  

  TickType_t start = xTaskGetTickCount();

  if (request_buffer != NULL)
  {
    err = netconn_write(conn, request_buffer, strlen(request_buffer), NETCONN_COPY);
    if (err != ERR_OK) {
      netconn_delete(conn);
      return;
    }
  }
  


  

  TickType_t end = xTaskGetTickCount();

  TickType_t executionTime = end - start;

  int executionTimeMs = executionTime * portTICK_PERIOD_MS;

  DBG_LOG(HTTP_LOG_HEADER, "", "Time in ms - %d\r\n", executionTimeMs);



  struct netbuf *response;
  err = netconn_recv(conn, &response);
  if (err != ERR_OK) {
    netconn_delete(conn);
    return;
  }
  
  char *buffer;
  u16_t length;
  netbuf_data(response, (void**)&buffer, &length);
  
  buffer[length] = '\0';

  DBG_LOG(HTTP_LOG_HEADER, "", "%s \r\n", buffer);
  
  netbuf_delete(response);
  netconn_delete(conn);
}

static void httpc_task(void *param) {

  //printf("\r\n Start __httpc_task__\r\n");

  for(;;)
  {

  if (http_work_permission_take() ) 
  {

    http_post_recv();
		osDelay(DELAY_TEST);// * 30);
		
    http_get_recv();
		osDelay(DELAY_TEST);// * 30);
		
    http_work_permission_release();

  }

    //printf(" \r\n smtp_serverFound ip - %s  \r\n ", ip4addr_ntoa(dns_addr));
    osDelay(60);
  }
}

void http_client_init(void){

  //create LTE task
  httpTaskHandle = osThreadNew(httpc_task, NULL, &httpTask_attributes);
  if (httpTaskHandle == NULL){
	  for(;;){} /* error */
  }
  http_suspend();
  init_dns();
  get_ip_to_connect("colibri1.uat.link");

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