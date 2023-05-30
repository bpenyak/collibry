#include "cli_cmd_private.h"
#include "usart.h"

/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/
static void led_set(uint8_t led, GPIO_PinState PinState)
{
  switch (led)
  {
  case 0:
    HAL_GPIO_WritePin(LED0_GPIO_Port, LED0_Pin, PinState);
    break;

  case 1:
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, PinState);
    break;

  case 2:
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, PinState);
    break;  

  default:
    break;
  }
}

int cli_led(int argc, char **argv)
{
  int16_t led = 0;
  GPIO_PinState state = GPIO_PIN_RESET;

  if(!strcmp(argv[0], "set")) {
    if(3 == argc) { //should be 4 parameters in cmd
      // set led
      if(!strcmp(argv[1], "0")) led = 0;
      if(!strcmp(argv[1], "1")) led = 1;
      if(!strcmp(argv[1], "2")) led = 2;
      // set state
      if(!strcmp(argv[2], "0")) state = GPIO_PIN_SET;
      if(!strcmp(argv[2], "1")) state = GPIO_PIN_RESET;
      led_set(led, state);
    }
  } else 
  {
    return -1;
  }


	return 0;
}

int cli_rst(int argc, char **argv)
{
  NVIC_SystemReset();
	return 0;
}
