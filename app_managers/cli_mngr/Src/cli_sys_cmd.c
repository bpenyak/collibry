#include "cli_cmd_private.h"
#include "usart.h"
#include "stdlib.h"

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

static void convert_str_to_uint32(char *str, uint32_t *arr) {
    char *token = strtok(str, ",");
    int i = 0;
    while (token != NULL) {
        arr[i++] = atoi(token);
        token = strtok(NULL, ",");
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

int cli_sdram(int argc, char **argv)
{
  int16_t led = 0;
  GPIO_PinState state = GPIO_PIN_RESET;
  uint32_t data = 0;

  if(!strcmp(argv[0], "set")) 
  {
    if(3 == argc) 
    {
      data = atoi(argv[2]);
      sdram_mngr_write_data_32((uint32_t)atoi(argv[1]), &data, strlen(argv[2]));

      DBG_LOG("","Address set: %d", (uint32_t)atoi(argv[1]));
      DBG_LOG("","Data set: %d", data);
    }
  } 

  else if(!strcmp(argv[0], "get")) 
  {
    if(3 == argc) 
    { 
      sdram_mngr_read_data_32((uint32_t)atoi(argv[1]), &data, atoi(argv[2]));

      DBG_LOG("","Address get: %d", (uint32_t)atoi(argv[1]));
      DBG_LOG("","Data get: %d", data);
    }
  }

  else
  {
    return -1;
  }


	return 0;
}
