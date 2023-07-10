#include "cli_cmd_private.h"
#include "usart.h"
#include "can_control_mngr.h"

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

int cli_sys_reset(int argc, char **argv)
{
  HAL_NVIC_SystemReset();
  return 0;
}

int cli_sys_nop(int argc, char **argv)
{
  cli_printf("OK \n");
  return 0;
}

int cli_can_dataslot_filter(int argc, char **argv)
{
  can_slot_settings_t datasettings = CAN_CTRL_SLOT_SETTINGS_INIT;
  RV_t status = RV_FAILURE;

  if(!strcmp(argv[0], "SET")) 
  {
    if(8 == argc) 
    { //should be 8 parameters in cmd
      // get slot number
      int16_t slot_nm = atoi(argv[1]);
      if ((slot_nm >= 0) && (slot_nm < CAN_CTRL_SLOT_LENGH))
      {
        datasettings.can_id = (can_number_t)atoi(argv[2]);
        datasettings.msg_id = (uint32_t)strtol(argv[3], NULL, 16);
        datasettings.start_bit = (uint8_t)atoi(argv[4]);
        datasettings.stop_bit = (uint8_t)atoi(argv[5]);
        if(!strcmp(argv[6], "T"))
        {
          datasettings.collection_type = CAN_CTRL_COLLECT_BY_TIME;
        }
        else if (!strcmp(argv[6], "C"))
        {
          datasettings.collection_type = CAN_CTRL_COLLECT_BY_CHANGE;
        }
        datasettings.frequency_ms = (uint16_t)atoi(argv[7]);
      }
      else
      {
        cli_printf("CAN slot setting number incorrect \n");
      }
      status = can_ctrl_set_settings_to_slot_for_number(slot_nm, datasettings);
      if (RV_SUCCESS == status)
      {
        cli_printf("CAN slot setting %d is setted: \n", slot_nm);
        cli_printf("Slot number: %d \n", slot_nm);
        cli_printf("CAN_ID: %d \n", datasettings.can_id);
        cli_printf("Message ID: %X \n", datasettings.msg_id);
        cli_printf("Start bit: %d \n", datasettings.start_bit);
        cli_printf("Stop bit: %d \n", datasettings.stop_bit);
        cli_printf("Collections type: %d \n", datasettings.collection_type);
        cli_printf("Collections frequency: %d \n", datasettings.frequency_ms);
      }
      else
      {
        cli_printf("CAN slot setting %d is not setted: \n", slot_nm);
      }
    }
  } else if(!strcmp(argv[0], "ERASE")) 
  {
    if(2 == argc) 
    { //should be 3 parameters in cmd
      int16_t slot_nm = atoi(argv[1]);
      if ((slot_nm >= 0) && (slot_nm < CAN_CTRL_SLOT_LENGH))
      {
        status = can_ctrl_delete_settings_from_slot((uint16_t)slot_nm);
        if(RV_SUCCESS == status)
        {
          cli_printf("CAN slot setting %d is deleted \n", slot_nm);
        }
        else
        {
          cli_printf("CAN slot setting error \n");
        }
      }
      else
      {
        cli_printf("CAN slot setting number incorrect \n");
      }
    }
  }else 
  {
    return -1;
  }
	return 0;
}

