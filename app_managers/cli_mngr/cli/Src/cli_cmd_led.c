#include "cli_cmd_private.h"
#include "usart.h"

/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/
int cli_led(int argc, char **argv)
{
  // int8_t led = BSP_LED_LINK;
  // bool state = false;
  // bsp_led_init();
  // if(!strcmp(argv[0], "set")) {
  //   if(3 == argc) { //should be 4 parameters in cmd
  //     // set led
  //     if(!strcmp(argv[1], "0")) led = BSP_LED_LINK;
  //     if(!strcmp(argv[1], "1")) led = BSP_LED_STATUS;
  //     // set state
  //     if(!strcmp(argv[2], "0")) state = false;
  //     if(!strcmp(argv[2], "1")) state = true;
  //     bsp_led_set(led, state);
  //   }
  // } else if(!strcmp(argv[0], "toggle")) {
  //   if(2 == argc) { //should be 3 parameters in cmd
  //     // set led
  //     if(!strcmp(argv[1], "0")) led = BSP_LED_LINK;
  //     if(!strcmp(argv[1], "1")) led = BSP_LED_STATUS;
  //     bsp_led_toggle(led);
  //   }
  // } else if(!strcmp(argv[0], "pat")) {
  //   if(!strcmp(argv[1], "0")) led_status_set(LED_STATUS_NORMAL);
  //   if(!strcmp(argv[1], "1")) led_status_set(LED_STATUS_ERROR);
  //   if(!strcmp(argv[1], "2")) led_status_set(LED_STATUS_BIND);
  // } else {
  //   return -1;
  // }


	return 0;
}



