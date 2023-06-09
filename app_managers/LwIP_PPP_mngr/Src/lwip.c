/**
 ******************************************************************************
  * File Name          : LWIP.c
  * Description        : This file provides initialization code for LWIP
  *                      middleWare.
  ******************************************************************************
  * @attention
  *                             www.st.com
  *
  ******************************************************************************
  */
  
#include "lwip.h"
/* Includes ------------------------------------------------------------------*/
#include "lwip/init.h"
#include "lwip/netif.h"
#if defined ( __CC_ARM )  /* MDK ARM Compiler */
#include "lwip/sio.h"
#endif /* MDK ARM Compiler */

/* USER CODE BEGIN 0 */
#include "usart.h"
#include "pppos.h"
#include "sio.h"
#include "ppp.h"
#include "lte_gps_communication.h"
#include "print_logs.h"
#include "semphr.h"
#include "dns.h"
#include "ip4_addr.h"
#include "lwip_http.h"
#include "logs.h"

#define LVIP_LOG_HEADER "LvIP"

static ppp_pcb *ppp;
struct netif pppos_netif;
extern SemaphoreHandle_t xSemaphore;

/* Variables Initialization */
static struct netif gnetif;
static ip_addr_t dns_server1;
static ip_addr_t dns_server2;
ip4_addr_t ipaddr;
ip4_addr_t netmask;
ip4_addr_t gw;

bool state_data_mode = 0;
static TaskHandle_t ppp_task_handle = NULL;
static TaskHandle_t tcp_task_Handle = NULL;

void suspend_lwip_task(void){
  vTaskSuspend(tcp_task_Handle);
  vTaskSuspend(ppp_task_handle);
}

void resume_lwip_task(void){
  vTaskResume(ppp_task_handle);
  vTaskResume(tcp_task_Handle);
}

void send_sys_thread_handle(osThreadId_t sys_thread_id){
  tcp_task_Handle = (TaskHandle_t)sys_thread_id;
}

void PppGetTask(void * argument)
{
  uint8_t recv[2048];
  uint16_t length = 0;
  for(;;)
  {
    //read data from UART
    length = usart_recv(recv, 2048);
    if (length)
    {
      pppos_input(ppp, recv, length);
      //printf("read - PppGetTask() len = %d\r\n", length);
    }
    osDelay(1); //10
  }
}

static void setup_static_dns_servers() {
  ip_addr_set_ip4_u32(&dns_server1, ipaddr_addr("8.8.8.8"));
  ip_addr_set_ip4_u32(&dns_server2, ipaddr_addr("8.8.4.4"));

  dns_setserver(0, &dns_server1);
  dns_setserver(1, &dns_server2);
}

static void ppp_link_status_cb(ppp_pcb *pcb, int err_code, void *ctx)
{
  struct netif *pppif = ppp_netif(pcb);
  //gnetif = *pppif;
  LWIP_UNUSED_ARG(ctx);

  switch(err_code)
  {
    case PPPERR_NONE:               /* No error. */
    {
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_NONE\n\r");
      DBG_LOG(LVIP_LOG_HEADER, "","   our_ip4addr = %s\n\r", ip4addr_ntoa(netif_ip4_addr(pppif)));
      DBG_LOG(LVIP_LOG_HEADER, "","   his_ipaddr  = %s\n\r", ip4addr_ntoa(netif_ip4_gw(pppif)));
      DBG_LOG(LVIP_LOG_HEADER, "","   netmask     = %s\n\r", ip4addr_ntoa(netif_ip4_netmask(pppif)));

      ppp_set_usepeerdns(pcb, 1);

      setup_static_dns_servers();
    }
    break;

    case PPPERR_PARAM:             /* Invalid parameter. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_PARAM\r\n");
        break;

    case PPPERR_OPEN:              /* Unable to open PPP session. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_OPEN\r\n");
        break;

    case PPPERR_DEVICE:            /* Invalid I/O device for PPP. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_DEVICE\r\n");
        break;

    case PPPERR_ALLOC:             /* Unable to allocate resources. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_ALLOC\r\n");
        break;

    case PPPERR_USER:              /* User interrupt. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_USER\r\n");
        break;

    case PPPERR_CONNECT:           /* Connection lost. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_CONNECT\r\n");
        break;

    case PPPERR_AUTHFAIL:          /* Failed authentication challenge. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_AUTHFAIL\r\n");
        break;

    case PPPERR_PROTOCOL:          /* Failed to meet protocol. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_PROTOCOL\r\n");
        break;

    case PPPERR_PEERDEAD:          /* Connection timeout. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_PEERDEAD\r\n");
        break;

    case PPPERR_IDLETIMEOUT:       /* Idle Timeout. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_IDLETIMEOUT\r\n");
        break;

    case PPPERR_CONNECTTIME:       /* PPPERR_CONNECTTIME. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_CONNECTTIME\r\n");
        break;

    case PPPERR_LOOPBACK:          /* Connection timeout. */
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: PPPERR_LOOPBACK\r\n");
        break;
    default:
      DBG_LOG(LVIP_LOG_HEADER, "","ppp_link_status_cb: unknown errCode %d\n", err_code);
        break;
  }
}

// Callback used by ppp connection
static u32_t ppp_output_cb(ppp_pcb *pcb, u8_t *data, u32_t len, void *ctx)
{
  LWIP_UNUSED_ARG(pcb);
  LWIP_UNUSED_ARG(ctx);

  if (len > 0)
  {
    if (!usart_send(data, len)){
      return 0x05;
    }
  }  
  return len;     
}

osThreadId_t pppTaskHandle;

void pppConnect(void)
{
  ppp = pppos_create(&pppos_netif, ppp_output_cb, ppp_link_status_cb, NULL);
  ppp_set_default(ppp);

  xTaskCreate( PppGetTask, "PPP_GET_TASK_NAME", 1024*4, NULL, osPriorityLow, &ppp_task_handle ); //128*20

  DBG_LOG(LVIP_LOG_HEADER, "","Create PPP_GET_TASK_NAME\r\n");

  err_t err = ppp_connect(ppp,0);
  if (err == ERR_ALREADY)
  {
    DBG_LOG(LVIP_LOG_HEADER, "","Connected successfully\r\n");
  }

  for(int i=0;i<40;i++)
  {
    osDelay(500); //500
    if (ppp->phase >= PPP_PHASE_RUNNING){
      break;
    }  
  }
}

void pppCreate(void){
//****************************************************************************** 
  ipaddr.addr = 0;
  netmask.addr = 0;
  gw.addr = 0;
  
    /* add the network interface (IPv4/IPv6) with RTOS */
  netif_add(&gnetif, &ipaddr, &netmask, &gw, NULL, &ethernetif_init, &tcpip_input);
  
  /* Registers the default network interface */
  netif_set_default(&gnetif);

  if (netif_is_link_up(&gnetif))
  {
    /* When the netif is fully configured this function must be called */
    netif_set_up(&gnetif);
  }
  else
  {
    /* When the netif link is down this function must be called */
    netif_set_down(&gnetif);
  }

  /* Start DHCP negotiation for a network interface (IPv4) */
  dhcp_start(&gnetif);
//******************************************************************************  

}
/* USER CODE END 0 */
/* Private function prototypes -----------------------------------------------*/
/* ETH Variables initialization ----------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/* USER CODE BEGIN 2 */
void pppDisconnect(void){

  netif_set_down(&gnetif);
  ppp_close(ppp, 0);
  ppp_free(ppp);
  
  if( ppp_task_handle != NULL )
  {
    vTaskDelete( ppp_task_handle );
  }
  
  netif_remove(&gnetif);
}
/* USER CODE END 2 */

/**
  * LwIP initialization function
  */
void MX_LWIP_Init(void)
{
  /* Initilialize the LwIP stack with RTOS */
  DBG_LOG(LVIP_LOG_HEADER, "", "tcpip_init \r\n");
  tcpip_init( NULL, NULL );

  /* IP addresses initialization with DHCP (IPv4) */
  ipaddr.addr = 0;
  netmask.addr = 0;
  gw.addr = 0;

  /* add the network interface (IPv4/IPv6) with RTOS */
  netif_add(&gnetif, &ipaddr, &netmask, &gw, NULL, &ethernetif_init, &tcpip_input);

  /* Registers the default network interface */
  netif_set_default(&gnetif);

  if (netif_is_link_up(&gnetif))
  {
    /* When the netif is fully configured this function must be called */
    netif_set_up(&gnetif);
  }
  else
  {
    /* When the netif link is down this function must be called */
    netif_set_down(&gnetif);
  }

  /* Start DHCP negotiation for a network interface (IPv4) */
  //dhcp_start(&gnetif);

/* USER CODE BEGIN 3 */
#if 1
  DBG_LOG(LVIP_LOG_HEADER, "", "Start pppConnect() \r\n");
  pppConnect();
#endif        
/* USER CODE END 3 */
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
