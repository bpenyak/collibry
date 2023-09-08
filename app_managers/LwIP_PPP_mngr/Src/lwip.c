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
#include <string.h>
#include "usart.h"
#include "pppos.h"
#include "sio.h"
#include "ppp.h"
#include "lte_gps_communication.h"
#include "print_logs.h"
#include "semphr.h"
#include "dns.h"
#include "ip4_addr.h"
#include "network_mngr.h"
#include "logs.h"

#define LPPP "LPPP"

#if (!USE_HAL_ETH_REGISTER_CALLBACKS)
#undef  USE_HAL_ETH_REGISTER_CALLBACKS
#define USE_HAL_ETH_REGISTER_CALLBACKS 1U
#endif

#define PPP_TASK_STACK_SIZE            (1024 * 4)
#define PPP_CONNECT_RERTY_COUNT        (40)
#define PPP_CONNECT_RERTY_DELAY        (500)

static ppp_pcb *ppp;
struct netif pppos_netif;
//extern SemaphoreHandle_t xSemaphore;
extern bool g_at_flag;

/* Variables Initialization */
static struct netif gnetif;
static ip_addr_t dns_server1;
static ip_addr_t dns_server2;
static int ppp_connect_state = 0xFF;
ip4_addr_t ipaddr;
ip4_addr_t netmask;
ip4_addr_t gw;

bool state_data_mode = 0;
static TaskHandle_t ppp_task_handle = NULL;
static TaskHandle_t tcp_task_Handle = NULL;
osThreadId_t pppTaskHandle;
SemaphoreHandle_t lwip_ppp_sem;

void send_sys_thread_handle(osThreadId_t sys_thread_id){
  tcp_task_Handle = (TaskHandle_t)sys_thread_id;
}

static bool task_is_suspended = false;

void lwip_ppp_task_suspend(void)
{
//    TaskStatus_t task_details;
    if (NULL != tcp_task_Handle)
    {
//        vTaskGetInfo(tcp_task_Handle, &task_details, pdTRUE, eInvalid);
//        if (eRunning == task_details.eCurrentState)
//        {
        	DBG_WRN(LPPP,"TASK suspend !!!");
            vTaskSuspend(tcp_task_Handle);
            task_is_suspended = true;
//        }
    }
}

void lwip_ppp_task_resume(void)
{
//    TaskStatus_t task_details;
    if (NULL != tcp_task_Handle)
    {
//        vTaskGetInfo(tcp_task_Handle, &task_details, pdTRUE, eInvalid);
//        if (eSuspended == task_details.eCurrentState)
//        {
        	DBG_WRN(LPPP,"TASK resume !!!");
            vTaskResume(tcp_task_Handle);
            task_is_suspended = false;
//        }
    }
}

bool lwip_ppp_task_is_suspend(void)
{
  return task_is_suspended;
}


bool lwip_ppp_work_permission_init(void)
{
  bool status = false;

  lwip_ppp_sem = xSemaphoreCreateRecursiveMutex();
  if( lwip_ppp_sem != NULL )
  {
    status = true;
  }
  return status;
}

bool lwip_ppp_work_permission_take(void)
{
  bool status = false;
  if (NULL != lwip_ppp_sem)
  {
    if (xSemaphoreTakeRecursive( lwip_ppp_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE)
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

void lwip_ppp_work_permission_release(void)
{
  if (NULL != lwip_ppp_sem)
  {
    xSemaphoreGiveRecursive( lwip_ppp_sem );
  }
}

bool lwip_ppp_work_permission_get_state(void)
{
    bool status = false;
    if (NULL != lwip_ppp_sem)
    {
        status = (bool) uxSemaphoreGetCount(lwip_ppp_sem);
    }

    return status;
}


void PppGetTask(void * argument)
{
  uint8_t recv[2048];
  uint16_t length = 0;
  for(;;)
  {
    //read data from UART
    length = usart_recv_ppp(recv, 2048);
    if (length)
    {
      pppos_input(ppp, recv, length);
      //printf("read - PppGetTask() len = %d\r\n", length);
    }
    osDelay(10); //10
  }
}

static void setup_static_dns_servers(void)
{
  ip_addr_set_ip4_u32(&dns_server1, ipaddr_addr("8.8.8.8"));
  ip_addr_set_ip4_u32(&dns_server2, ipaddr_addr("8.8.4.4"));

  dns_setserver(0, &dns_server1);
  dns_setserver(1, &dns_server2);
}

static void ppp_link_status_cb(ppp_pcb *pcb, int err_code, void *ctx)
{
  struct netif *pppif = ppp_netif(pcb);
  LWIP_UNUSED_ARG(ctx);
  
  ppp_connect_state = err_code;
  
  switch(err_code)
  {
    case PPPERR_NONE:               /* No error. */
    {
      printf("ppp_link_status_cb: PPPERR_NONE\r\n");
      printf("   our_ip4addr = %s\r\n", ip4addr_ntoa(netif_ip4_addr(pppif)));
      printf("   his_ipaddr  = %s\r\n", ip4addr_ntoa(netif_ip4_gw(pppif)));
      printf("   netmask     = %s\r\n", ip4addr_ntoa(netif_ip4_netmask(pppif)));

      ppp_set_usepeerdns(pcb, 1);

      setup_static_dns_servers();

      network_task_resume();
    }
    break;

    case PPPERR_PARAM:             /* Invalid parameter. */
        printf("ppp_link_status_cb: PPPERR_PARAM\r\n");
        break;

    case PPPERR_OPEN:              /* Unable to open PPP session. */
        printf("ppp_link_status_cb: PPPERR_OPEN\r\n");
        break;

    case PPPERR_DEVICE:            /* Invalid I/O device for PPP. */
        printf("ppp_link_status_cb: PPPERR_DEVICE\r\n");
        break;

    case PPPERR_ALLOC:             /* Unable to allocate resources. */
        printf("ppp_link_status_cb: PPPERR_ALLOC\r\n");
        break;

    case PPPERR_USER:              /* User interrupt. */
        printf("ppp_link_status_cb: PPPERR_USER\r\n");
        break;

    case PPPERR_CONNECT:           /* Connection lost. */
        printf("ppp_link_status_cb: PPPERR_CONNECT\r\n");
        break;

    case PPPERR_AUTHFAIL:          /* Failed authentication challenge. */
        printf("ppp_link_status_cb: PPPERR_AUTHFAIL\r\n");
        break;

    case PPPERR_PROTOCOL:          /* Failed to meet protocol. */
        printf("ppp_link_status_cb: PPPERR_PROTOCOL\r\n");
        break;

    case PPPERR_PEERDEAD:          /* Connection timeout. */
        printf("ppp_link_status_cb: PPPERR_PEERDEAD\r\n");
        break;

    case PPPERR_IDLETIMEOUT:       /* Idle Timeout. */
        printf("ppp_link_status_cb: PPPERR_IDLETIMEOUT\r\n");
        break;

    case PPPERR_CONNECTTIME:       /* PPPERR_CONNECTTIME. */
        printf("ppp_link_status_cb: PPPERR_CONNECTTIME\r\n");
        break;

    case PPPERR_LOOPBACK:          /* Connection timeout. */
      printf("ppp_link_status_cb: PPPERR_LOOPBACK\r\n");
        break;
    
    default:
      printf("ppp_link_status_cb: unknown errCode %d\r\n", err_code);
        break;
  }
}

// Callback used by ppp connection
static u32_t ppp_output_cb(ppp_pcb *pcb, u8_t *data, u32_t len, void *ctx)
{
  LWIP_UNUSED_ARG(pcb);
  LWIP_UNUSED_ARG(ctx);

//  lwip_ppp_work_permission_take();

  if (len > 0)
  {
// TODO: check ppp mode after suspend ppp
	if (g_at_flag == true)
	{
		DBG_ERR(LPPP,"PPP works in the AT mode");
	}

    if (!usart_send(data, len)){
      return 0x05;
    }
  }  

//  lwip_ppp_work_permission_release();
  return len;     
}

bool get_ppp_is_connect_internet(void)
{
  bool ret_val = false;
  if(ppp_connect_state == PPPERR_NONE)
  {
    ret_val = true;
  }
  return ret_val;
}

void pppConnect(void)
{
	if(NULL != ppp_task_handle){
//		pppDisconnect();
//		vTaskDelay(500);
	}
	ppp = pppos_create(&pppos_netif, ppp_output_cb, ppp_link_status_cb, NULL);
	ppp_set_default(ppp);

	xTaskCreate( PppGetTask, "PPP_GET_TASK_NAME", PPP_TASK_STACK_SIZE, NULL, osPriorityLow, &ppp_task_handle ); //128*20

	printf("Create PPP_GET_TASK_NAME\r\n");

	err_t err = ppp_connect(ppp, 0);
	if (err == ERR_ALREADY)
	{
	  printf("Connected successfully\r\n");
	}

	for(int i = 0; i < PPP_CONNECT_RERTY_COUNT; i++)
	{
		osDelay(PPP_CONNECT_RERTY_DELAY);
		if (ppp->phase >= PPP_PHASE_RUNNING)
		{
		  break;
		}
	}

}

void pppCreate(void)
{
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
void pppDisconnect(void)
{
  ppp_close(ppp, 0);

  for(int i = 0; i < PPP_CONNECT_RERTY_COUNT; i++)
  {
    osDelay(PPP_CONNECT_RERTY_DELAY);
    if (ppp->phase == PPP_PHASE_DEAD)
    {
      break;
    }  
  }
  
  ppp_free(ppp);
  
  memset(&pppos_netif, 0, sizeof(pppos_netif));
  
  if (ppp_task_handle != NULL)
  {
    vTaskDelete(ppp_task_handle);
  }
}
/* USER CODE END 2 */

/**
  * LwIP initialization function
  */
void MX_LWIP_Init(void)
{
  /* Initilialize the LwIP stack with RTOS */
  printf("tcpip_init \r\n");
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

/* USER CODE BEGIN 3 */
  printf("Start pppConnect() \r\n");
  
//  lwip_ppp_work_permission_init();

  pppConnect();  
/* USER CODE END 3 */
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
