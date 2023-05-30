/*******************************************************************************
 * Includes
 ******************************************************************************/
#include "stdio.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "print_logs.h"
#include "string.h"
#include "cmsis_os2.h"
#include "http_client.h"
#include "dns.h"
#include "api.h"

httpc_connection_t http_settings;
httpc_state_t *connection;
static const ip_addr_t * dns_addr;

void http_post_recv(void);
void http_get_recv(void);

static err_t my_http_cb(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err)
{
  printf("tcp_recv_fn:\n");
  for(uint16_t i=0;i<p->len;i++)
    printf("%c", ((char*) p->payload)[i]);
  printf("\n");
  return ERR_OK;
}

static void my_httpc_result_fn(void *arg, httpc_result_t httpc_result, u32_t rx_content_len, u32_t srv_res, err_t err)
{
   printf("my_httpc_result_fn %d %ld %ld\n", httpc_result, rx_content_len, srv_res);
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
  printf("Write - %s", request);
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
  printf("%s", buffer);
  
  netbuf_delete(response);
  netconn_delete(conn);
}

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
  const char *data = "{"
  						"\"userId\": 1,\""
  						"\"id\": 3,"
  						"\"title\": \"HI\","
  						"\"completed\": false"
  					"}";
  
  const char *request = "POST /data_dump HTTP/1.1\r\nHost: colibri1.uat.link\r\n"
  						"Content-Type: text/html; charset=utf-8\r\n"
  						"Content-Length: %d\r\n\r\n%s";
  
  char request_buffer[256];
  snprintf(request_buffer, sizeof(request_buffer), request, strlen(data), data);
  
  printf("%s \r\n", request_buffer);
  
  err = netconn_write(conn, request_buffer, strlen(request_buffer), NETCONN_COPY);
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
  
  printf("%s \r\n", buffer);
  
  netbuf_delete(response);
  netconn_delete(conn);
}

static void httpc_task(void *param) {

  printf("\r\n Start __httpc_task__\r\n");

  for(;;){
    
    osDelay(1000 * 30);
    http_post_recv();
    
    osDelay(1000 * 30);
    http_get_recv();
    
    printf(" \r\n smtp_serverFound ip - %s  \r\n ", ip4addr_ntoa(dns_addr));
    
    osDelay(60);
  }
}

void http_client_init(void){

  if (xTaskCreate(httpc_task, "httpc_task", 1024 * 4, NULL, tskIDLE_PRIORITY+1, NULL) != pdPASS) {
    for(;;){} /* error */
  }

  init_dns();
  get_ip_to_connect("colibri1.uat.link");
}
