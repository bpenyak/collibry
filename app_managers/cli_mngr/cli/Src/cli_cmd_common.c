#include <stdlib.h>
#include "cli_cmd_private.h"
#include "usart.h"
#include "can_control_mngr.h"
#include "can.h"
#include "lte_gps_control.h"
#include "drs.h"
#include "sd_card_mngr.h"
#include "gpio_mngr.h"
#include "cli_mngr.h"
#include "aws_mqtt_mngr.h"
#include "lte_gps_communication.h"
#include "can_comm_otwc.h"

/******************************************************************************/ 
/*                          PRIVATE FUNCTIONS                                  */ 
/******************************************************************************/

/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/

int cli_sys_reset(int argc, char **argv)
{
  sd_card_prepare_to_reboot(true);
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
    if((7 == argc) || (8 == argc))
    { //should be 8 parameters in cmd
      // get slot number
    	int16_t slot_nm = atoi(argv[1]);
      if (isNumeric(argv[1]))
      {

        if ((slot_nm >= 0) && (slot_nm < CAN_CTRL_SLOT_LENGH))
        {
          datasettings.can_id = (can_number_t)atoi(argv[2]);
          datasettings.msg_id = (uint32_t)strtol(argv[3], NULL, 16);
          if (CAN_CTRL_MAX_DATA_BIT >= atoi(argv[4]))
          {
            datasettings.start_bit = (uint8_t)atoi(argv[4]);
          }
          else
          {
            datasettings.start_bit = CAN_CTRL_MAX_DATA_BIT;
          }
          
          if (CAN_CTRL_MAX_DATA_BIT >= atoi(argv[5]))
          {
            datasettings.stop_bit = (uint8_t)atoi(argv[5]);
          }
          else
          {
            datasettings.stop_bit = CAN_CTRL_MAX_DATA_BIT;
          }
          
          if(!strcmp(argv[6], "T"))
          {
            datasettings.collection_type = CAN_CTRL_COLLECT_BY_TIME;
            datasettings.frequency_ms = (uint32_t)atoi(argv[7]);
          }
          else if (!strcmp(argv[6], "C"))
          {
            datasettings.collection_type = CAN_CTRL_COLLECT_BY_CHANGE;
          }
        }
        else
        {
          cli_printf("CAN slot setting number incorrect \n");
        }
      }
      else
      {
        cli_printf("CAN slot setting number not a digit \n");
        return -1;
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
    else
    {
      cli_printf("CAN slot setting is not setted: \n");
      cli_printf("Wrong number of arguments\n");
    }
  } else if(!strcmp(argv[0], "ERASE")) 
  {
    if(2 == argc) 
    { //should be 2 parameters in cmd
      int16_t slot_nm = 0;
      if (isNumeric(argv[1]))
      {
        slot_nm = atoi(argv[1]);
      }
      else
      {
        return -1;
      }
            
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
  } else if(!strcmp(argv[0], "GET"))
  {
    if(1 == argc) 
    { //should be 1 parameters in cmd to get all settings
      uint16_t settings_cnt = 0;
      cli_printf("Get all CAN slot settings\n");
      for (uint16_t i = 0; i< CAN_CTRL_SLOT_LENGH; i++)
      {
        status = can_ctrl_get_settings_from_slot(i, &datasettings);
        if( (RV_SUCCESS == status) 
          && (CAN_CTRL_SLOT_INIT == datasettings.is_init))
        {
          settings_cnt ++;
          cli_printf("CAN slot setting %d is setted: \n", i);
          cli_printf("Slot number: %d \n", i);
          cli_printf("CAN_ID: %d \n", datasettings.can_id);
          cli_printf("Message ID: %X \n", datasettings.msg_id);
          cli_printf("Start bit: %d \n", datasettings.start_bit);
          cli_printf("Stop bit: %d \n", datasettings.stop_bit);
          cli_printf("Collections type: %d \n", datasettings.collection_type);
          cli_printf("Collections frequency: %d \n", datasettings.frequency_ms);
          cli_printf("************************** \n");
        }
      }
      if (0 == settings_cnt)
      {
        cli_printf("CAN settings is empty\n");
      }
      
    }
    if(2 == argc) 
    { //should be 2 parameters in cmd
      if (isNumeric(argv[1]))
      {
        int16_t slot_nm = atoi(argv[1]);
        if ((slot_nm >= 0) && (slot_nm < CAN_CTRL_SLOT_LENGH))
        {
          status = can_ctrl_get_settings_from_slot((uint16_t)slot_nm, &datasettings);
          if(RV_SUCCESS == status)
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
            cli_printf("CAN slot get setting error \n");
          }
        }
        else
        {
          cli_printf("CAN slot setting number incorrect \n");
        }
      }
      else
      {
        cli_printf("CAN Slot number is not a digit\n");
        return -1;
      }
      
    }
  }
  else if (!strcmp(argv[0], "ERASE_ALL"))
  {
    if(1 == argc) 
    {
      can_ctrl_delete_all_settings_from_slots();
      cli_printf("All CAN slot setting erased\n");
    }else
    {
      cli_printf("CAN slot setting command incorrect argument\n");
    }
  }
  else 
  {
    return -1;
  }
	return 0;
}

int cli_can_set_speed(int argc, char **argv)
{
  can_settings_t can_setting = {0};
  uint16_t can_speed = 0;
  
  if(3 == argc) 
  { //should be 3 parameters in cmd
    if(!strcmp(argv[0], "SET")) 
    {
      can_setting.can_id = (can_number_t)strtol(argv[1], NULL, 10);
      if ((can_setting.can_id > CAN_UNDEF) && (can_setting.can_id < CAN_MAX_VAL))
      {
        can_setting.can_speed = (uint16_t)strtol(argv[2], NULL, 10);
        if (RV_SUCCESS == can_check_speed_setting(can_setting.can_speed))
        {
          set_msg_to_queue(get_canSpeedQueueHandler(), &can_setting, 0, CAN_TX_QUEUE_MSG_TIMEOUT);
        }
        else
        {
          cli_printf("CAN speed incorrect \n");
        }
      }
      else
      {
        cli_printf("CAN number incorrect \n");
      }
    }
  } 
  else if (2 == argc)
  {
    if(!strcmp(argv[0], "GET")) 
    {
      can_setting.can_id = (can_number_t)strtol(argv[1], NULL, 10);
      if ((can_setting.can_id > CAN_UNDEF) && (can_setting.can_id < CAN_MAX_VAL))
      {
        can_get_speed(&can_setting);
        cli_printf("CAN number: %d, CAN speed: %d \n",can_setting.can_id, can_setting.can_speed);
      }
      else
      {
        cli_printf("CAN number incorrect \n");
      }
    }
  }
  else
  {
    return -1;
  }
  
	return 0;
}

int cli_sim_pin_set(int argc, char **argv)
{
  uint8_t sim_code[LTE_MODULE_SIM_LENGHT+1] = {'\0'};
  if(!strcmp(argv[0], "SET")) 
  {
    if(2 == argc) 
    { 
      // should be 2 parameters in cmd
      if (RV_SUCCESS != set_sim_code(argv[1]))
      {
        cli_printf("PIN number incorrect \n");
      }
    }
    else
    {
      cli_printf("SCP SET command: argument incorrect \n");
    }
  } else if(!strcmp(argv[0], "GET")) 
  {
    if(1 == argc) 
    { 
      //should be 1 parameters in cmd
      get_sim_code(sim_code);
      cli_printf("LTE modem sim code is: %s \n", sim_code);
    }
    else
    {
      cli_printf("SCP GET command: argument incorrect \n");
    }
  }else 
  {
    return -1;
  }
	return 0;
}

int cli_gps_coll_freq(int argc, char **argv)
{
  uint32_t freq_gps;
  if(!strcmp(argv[0], "SET")) 
  {
    if(2 == argc) 
    { 
      if (isNumeric(argv[1]))
      {
        freq_gps = strtol(argv[1], NULL, 10);
        if (RV_SUCCESS != set_gps_freq(freq_gps))
        {
          cli_printf("GPS Frequency incorrect \n");
        } 
      }
      else
      {
        cli_printf("GPS Frequency incorrect \n");
      }
    }
    else
    {
      cli_printf("CGC SET command: argument incorrect \n");
    }
  } else if(!strcmp(argv[0], "GET")) 
  {
    if(1 == argc) 
    { 
      get_gps_freq(&freq_gps);
      cli_printf("GPS frequency is: %d\n", freq_gps);
    }
    else
    {
      cli_printf("CGC GET command: argument incorrect \n");
    }
  }else 
  {
    return -1;
  }
	return 0;
}

int cli_apn_set(int argc, char **argv)
{
  uint8_t apn_adr[TM_APN_ADDRESS_LEN] = {'\n'};

  if(!strcmp(argv[0], "SET")) 
  {
    if(2 == argc) 
    { 
      if (RV_SUCCESS != set_apn_address(argv[1]))
      {
        cli_printf("APN data incorrect \n");
      }
    }
    else
    {
      cli_printf("APN SET command: argument incorrect \n");
    }
  } else if(!strcmp(argv[0], "GET")) 
  {
    if(1 == argc) 
    { 
      get_apn_address(apn_adr);
      cli_printf("APN address is: %s \n", apn_adr);
    }
    else
    {
      cli_printf("APN GET command: argument incorrect \n");
    }
  }else 
  {
    return -1;
  }
	return 0;
}

int cli_internet_number_set(int argc, char **argv)
{
  uint8_t int_num[TM_INTERNET_NUMBER_LEN] = {'\0'};

  if(!strcmp(argv[0], "SET")) 
  {
    if(2 == argc) 
    { 
      if (RV_SUCCESS != set_internet_number(argv[1]))
      {
        cli_printf("Internet number incorrect \n");
      }
    }
    else
    {
      cli_printf("CIN SET command: argument incorrect \n");
    }
  } else if(!strcmp(argv[0], "GET")) 
  {
    if(1 == argc) 
    { 
      get_internet_number(int_num);
      cli_printf("Internet number is: %s \n", int_num);
    }
    else
    {
      cli_printf("CIN GET command: argument incorrect \n");
    }
  }else 
  {
    return -1;
  }
	return 0;
}

int cli_device_id_set(int argc, char **argv)
{
  uint32_t device_id = 0;
  
  if(!strcmp(argv[0], "SET")) 
  {
    if(2 == argc) 
    { 
      // should be 2 parameters in cmd
      if (RV_SUCCESS != set_device_id(argv[1]))
      {
        cli_printf("ID is incorrect. Must contain not more 6 hex digits \n");
      }
    }
    else
    {
      cli_printf("DID SET command: argument incorrect \n");
    }
  } else if(!strcmp(argv[0], "GET")) 
  {
    if(1 == argc) 
    { 
      //should be 1 parameters in cmd
      get_device_id(&device_id);
      cli_printf("Device ID is: %X \n", device_id);
    }
    else
    {
      cli_printf("DID GET command: argument incorrect \n");
    }
  }else 
  {
    return -1;
  }
	return 0;
}

int cli_delete_all_flash(int argc, char **argv)
{
  RV_t status = RV_FAILURE;

  if(0 == argc)
  {
    status = qspi_mngr_erase_all();
    if (RV_SUCCESS == status)
    {
      cli_printf("Flash erasing OK \n");
    }
    else
    {
      cli_printf("Flash erasing error \n");
    }
  }
  else 
  {
    return -1;
  }
  
	return 0;
}

int cli_configure_dig_output(int argc, char **argv)
{
  RV_t status = RV_FAILURE;

  if(!strcmp(argv[0], "SET"))
  {
    if(5 >= argc)
    { 
      gpio_handler_data_t gpio_data = {0};
      gpio_data.pin_type = GPIO_PIN_WORK_AS_OUTPUT;
      gpio_data.timeout = 0;
      gpio_data.input_start_time = 0;
      if (isNumeric(argv[1]))
      {
        gpio_data.io_pin = (gpio_io_t)atoi(argv[1]);
      }
      else
      {
        cli_printf("Pin number is wrong \n");
        return -1;
      }
      if (isNumeric(argv[2]))
      {
        gpio_data.PinState = (GPIO_PinState)atoi(argv[2]);      
      }
      else
      {
        cli_printf("Pin state is wrong \n");
        return -1;
      }

      if(!strcmp(argv[3], "T"))
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_BY_TIME;
        if (isNumeric(argv[4]))
        {
          gpio_data.timeout = strtol(argv[4], NULL, 10);
        }
        else
        {
          cli_printf("Timeout is not a digit \n");
          return -1;
        }
        
      }
      else if (!strcmp(argv[3], "P"))
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_PERMANENT;
      }
      else
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_MAX_VAL;
      }
      
      if (RV_SUCCESS == gpio_hndlr_data_output_validator(gpio_data))
      {
        set_data_to_gpio_queue(gpio_data);
      }
      else
      {
        cli_printf("GPIO data is wrong \n");
        return -1;
      }
    }
  } 
  // else if(!strcmp(argv[0], "GET"))
  // {
  //   if(2 == argc) 
  //   { //should be 2 parameters in cmd
  //     GPIO_PinState pin_state = GPIO_PIN_RESET;
  //     gpio_io_t pin_number = 0;
  //     pin_number = (gpio_io_t)atoi(argv[1]);

  //     if ((pin_number >= GPIO_OUT_0) && (pin_number <= GPIO_OUT_3))
  //     {
  //       gpio_mngr_pin_get_state(pin_number, &pin_state);
  //       cli_printf("State of output pin %d is %d: \n", pin_number, pin_state);
  //     }
  //     else
  //     {
  //       cli_printf("Pin number %d is wrong \n", pin_number);
  //       return -1;
  //     }
  //   }
  // }
  else if(!strcmp(argv[0], "GET"))
  {
    if(2 == argc) 
    { //should be 2 parameters in cmd
      gpio_handler_data_t gpo_conf = {0};
      if (isNumeric(argv[1]))
      {
        gpo_conf.io_pin = (gpio_io_t)atoi(argv[1]);
      }
      else
      {
        cli_printf("Pin number is wrong \n");
        return -1;
      }     

      if ((gpo_conf.io_pin >= GPIO_OUT_0) && (gpo_conf.io_pin <= GPIO_OUT_3))
      {
        gpio_mngr_get_gpio_settings(&gpo_conf);
        cli_printf("GPO pin: %d\n", gpo_conf.io_pin);
        cli_printf("GPO state: %d\n", gpo_conf.PinState);
        cli_printf("GPO behaviour: %d\n", gpo_conf.gpio_bhwr);
        cli_printf("GPO timeout: %d\n", gpo_conf.timeout);
      }
      else
      {
        cli_printf("Pin number %d is wrong \n", gpo_conf.io_pin);
        return -1;
      }
    }
    else if (1 == argc)
    {
      gpio_handler_data_t gpo_conf = {0};
      cli_printf("Print all GPO settings\n");
      
      for (size_t i = GPIO_OUT_0; i <= GPIO_OUT_3; i++)
      {
        gpo_conf.io_pin = i;
        gpio_mngr_get_gpio_settings(&gpo_conf);
        cli_printf("GPO pin: %d\n", gpo_conf.io_pin);
        cli_printf("GPO state: %d\n", gpo_conf.PinState);
        cli_printf("GPO behaviour: %d\n", gpo_conf.gpio_bhwr);
        cli_printf("GPO timeout: %d\n", gpo_conf.timeout);
        cli_printf("******************\n");
      }
    }
    
  }
  else 
  {
    return -1;
  }
	return 0;
}

int cli_configure_dig_input(int argc, char **argv)
{
  RV_t status = RV_FAILURE;

  if(!strcmp(argv[0], "SET"))
  {
    if((3 <= argc) && (4 >= argc))
    { 
      gpio_handler_data_t gpio_data = {0};
      gpio_data.pin_type = GPIO_PIN_WORK_AS_INPUT;
      gpio_data.timeout = 0;
      gpio_data.input_start_time = 0;
      if (isNumeric(argv[1]))
      {
        gpio_data.io_pin = (gpio_io_t)atoi(argv[1]) + (GPIO_OUT_3 + 1);
      }
      else
      {
        cli_printf("Pin number is not a digit\n");
        return -1;
      }
      gpio_data.PinState = 0;

      if(!strcmp(argv[2], "T"))
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_BY_TIME;
        if (isNumeric(argv[3]))
        {
          gpio_data.timeout = strtol(argv[3], NULL, 10);
        }
        else
        {
          cli_printf("Timeout in not a digit\n");
          return -1;
        }
      }
      else if (!strcmp(argv[2], "C"))
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_BY_CHANGE;
      }
      else if (!strcmp(argv[2], "D"))
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_DISABLED;
      }
      else
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_MAX_VAL;
      }
      
      if (RV_SUCCESS == gpio_hndlr_data_input_validator(gpio_data))
      {
        set_data_to_gpio_queue(gpio_data);
      }
      else
      {
        cli_printf("GPIO data is wrong \n");
        return -1;
      }
    }
    else
    {
    	return -1;
    }
  } 
  // else if(!strcmp(argv[0], "GET"))
  // {
  //   if(2 == argc) 
  //   { //should be 2 parameters in cmd
  //     GPIO_PinState pin_state = GPIO_PIN_RESET;
  //     gpio_io_t pin_number = 0;
  //     pin_number = (gpio_io_t)atoi(argv[1]) + (GPIO_OUT_3 + 1);

  //     if ((pin_number >= GPIO_IN_0) && (pin_number <= GPIO_IN_3))
  //     {
  //       gpio_mngr_pin_get_state(pin_number, &pin_state);
  //       cli_printf("State of input pin %d is %d: \n", (gpio_io_t)atoi(argv[1]), pin_state);
  //     }
  //     else
  //     {
  //       cli_printf("Pin number %d is wrong \n", pin_number - (GPIO_OUT_3 + 1));
  //       return -1;
  //     }
  //   }
  // }
  else if(!strcmp(argv[0], "GET"))
  {
    if(2 == argc) 
    { //should be 2 parameters in cmd
      gpio_handler_data_t gpo_conf = {0};

      if (isNumeric(argv[1]))
      {
        gpo_conf.io_pin  = (gpio_io_t)atoi(argv[1]) + (GPIO_OUT_3 + 1);
      }
      else
      {
        cli_printf("Pin number is not a digit\n");
        return -1;
      }
      
      if ((gpo_conf.io_pin >= GPIO_IN_0) && (gpo_conf.io_pin <= GPIO_IN_3))
      {
        gpio_mngr_get_gpio_settings(&gpo_conf);
        cli_printf("GPI pin: %d\n", gpo_conf.io_pin - (GPIO_OUT_3 + 1));
        cli_printf("GPI behaviour: %d\n", gpo_conf.gpio_bhwr);
        cli_printf("GPI timeout: %d\n", gpo_conf.timeout);
      }
      else
      {
        cli_printf("Pin number %d is wrong \n", gpo_conf.io_pin - (GPIO_OUT_3 + 1));
        return -1;
      }
    }
    else if(1 == argc)
    {
      gpio_handler_data_t gpo_conf = {0};
      /* get all config */
      cli_printf("Get all GPI config\n");
      for (size_t i = GPIO_IN_0; i <= GPIO_IN_3; i++)
      {
        gpo_conf.io_pin = i;
        gpio_mngr_get_gpio_settings(&gpo_conf);
        cli_printf("GPI pin: %d\n", gpo_conf.io_pin - (GPIO_OUT_3 + 1));
        cli_printf("GPI behaviour: %d\n", gpo_conf.gpio_bhwr);
        cli_printf("GPI timeout: %d\n", gpo_conf.timeout);
        cli_printf("********************\n");
      }
    }
  }
  else 
  {
    return -1;
  }
	return 0;
}

int cli_configure_adc_input(int argc, char **argv)
{
  RV_t status = RV_FAILURE;

  if(!strcmp(argv[0], "SET"))
  {
    if(4 >= argc)
    { 
      gpio_handler_data_t gpio_data = {0};
      gpio_data.pin_type = GPIO_PIN_WORK_AS_ADC;
      gpio_data.timeout = 0;
      gpio_data.input_start_time = 0;
      if (isNumeric(argv[1]))
      {
        gpio_data.io_pin = (gpio_io_t)atoi(argv[1]) + (GPIO_IN_3 + 1);
      }
      else
      {
        cli_printf("Pin number data is not a digit\n");
        return -1;
      }

      gpio_data.PinState = 0;

      if(!strcmp(argv[2], "T"))
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_BY_TIME;
        if (isNumeric(argv[3]))
        {
          gpio_data.timeout = strtol(argv[3], NULL, 10);
        }
        else
        {
          cli_printf("Timeout data is not a digit\n");
          return -1;
        }
      }
      else if (!strcmp(argv[2], "D"))
      {
        gpio_data.gpio_bhwr = GPIO_BHWR_DISABLED;
      }
      else
      {
        // TODO: refactor
        return -1;
      }
      
      if (RV_SUCCESS == gpio_hndlr_data_adc_validator(gpio_data))
      {
        set_data_to_gpio_queue(gpio_data);
      }
      else
      {
        cli_printf("ADC data is wrong \n");
        return -1;
      }
    }
  } 
  // else if(!strcmp(argv[0], "GET"))
  // {
  //   if(2 == argc) 
  //   { //should be 2 parameters in cmd
  //     float adc_val = 0.0;
  //     gpio_io_t pin_number = 0;
  //     pin_number = (gpio_io_t)atoi(argv[1]) + (GPIO_IN_3 + 1);

  //     if ((pin_number >= GPIO_ADC_0) && (pin_number <= GPIO_ADC_3))
  //     {
  //       gpio_mngr_adc_pin_get_val(pin_number, &adc_val);
  //       cli_printf("State of ADC input pin %d is %.2f V: \n", (gpio_io_t)atoi(argv[1]), adc_val);
  //     }
  //     else
  //     {
  //       cli_printf("Pin ADC number %d is wrong \n", pin_number - (GPIO_IN_3 + 1));
  //       return -1;
  //     }
  //   }
  // }
  else if(!strcmp(argv[0], "GET"))
  {
    if(2 == argc) 
    { //should be 2 parameters in cmd
      gpio_handler_data_t gpo_conf = {0};

      if (isNumeric(argv[1]))
      {
        gpo_conf.io_pin = (gpio_io_t)atoi(argv[1]) + (GPIO_IN_3 + 1);
      }
      else
      {
        cli_printf("Pin number data is not a digit\n");
        return -1;
      }

      if ((gpo_conf.io_pin >= GPIO_ADC_0) && (gpo_conf.io_pin <= GPIO_ADC_3))
      {
        gpio_mngr_get_gpio_settings(&gpo_conf);
        cli_printf("ADC pin: %d\n", gpo_conf.io_pin - (GPIO_IN_3 + 1));
        cli_printf("ADC behaviour: %d\n", gpo_conf.gpio_bhwr);
        cli_printf("ADC timeout: %d\n", gpo_conf.timeout);
      }
      else
      {
        cli_printf("Pin ADC number %d is wrong \n", gpo_conf.io_pin - (GPIO_IN_3 + 1));
        return -1;
      }
    }
    else if(1 == argc) 
    {
       cli_printf("Print all ADC settings\n");
       gpio_handler_data_t gpo_conf = {0};

       for (size_t i = GPIO_ADC_0; i <= GPIO_ADC_3; i++)
       {
          gpo_conf.io_pin = i;
          gpio_mngr_get_gpio_settings(&gpo_conf);
          cli_printf("ADC pin: %d\n", gpo_conf.io_pin - (GPIO_IN_3 + 1));
          cli_printf("ADC behaviour: %d\n", gpo_conf.gpio_bhwr);
          cli_printf("ADC timeout: %d\n", gpo_conf.timeout);
          cli_printf("*****************\n");
       }
    }
  }
  else 
  {
    return -1;
  }
	return 0;
}

static bool cli_verification_certs(unsigned char *cert_data, const char *header,const char *footer)
{
  const unsigned char *s1, *s2;

  if( cert_data == NULL )
  {
    return false;
  }

  s1 = (unsigned char *) strstr( (const char *) cert_data, header );

  if( s1 == NULL )
  {
    return false;
  }

  s2 = (unsigned char *) strstr( (const char *) cert_data, footer );

  if( s2 == NULL || s2 <= s1 )
  {
    return false;
  }
  return true;
}

int cli_upload_client_cert(int argc, char **argv)
{
  if(!strcmp(argv[0], "SET"))
  {
    if(1 == argc)
    { 
      cli_set_mode(CLI_UCC_MODE);
      cli_printf("Start upload client certificate \r\n");
      set_exit_from_normal_md_time(pdTICKS_TO_MS(xTaskGetTickCount()));
    }
  } 
  else if(!strcmp(argv[0], "GET"))
  {
    if(2 == argc) 
    {
      if (!strcmp(argv[1], CLI_PIN_CODE))
      {
        unsigned char *cert_data = NULL;
        cert_data = avs_get_sdram_sert_pntr(CLI_UCC_MODE);

        if(!cli_verification_certs(cert_data,
                                  "-----BEGIN CERTIFICATE-----",
                                  "-----END CERTIFICATE-----"))
        {
          cli_printf("The client certificate is missing !\r\n");
          return 0;
        }

        for (size_t i = 0; i < strlen(cert_data); i++)
        {
          cli_printf("%c", cert_data[i]);
        }
        cli_printf("\r\n");
      }
      else
      {
        return -1;
      }
    }
    else
    {
      return -1;
    }
  }
  else 
  {
    return -1;
  }
	return 0;
}

int cli_upload_root_cert(int argc, char **argv)
{
  if(!strcmp(argv[0], "SET"))
  {
    if(1 == argc)
    { 
      cli_set_mode(CLI_URC_MODE);
      cli_printf("Start upload client certificate \r\n");
      set_exit_from_normal_md_time(pdTICKS_TO_MS(xTaskGetTickCount()));
    }
  } 
  else if(!strcmp(argv[0], "GET"))
  {
    if(2 == argc) 
    {
      if (!strcmp(argv[1], CLI_PIN_CODE))
      {
        unsigned char *cert_data = NULL;
        cert_data = avs_get_sdram_sert_pntr(CLI_URC_MODE);

        if(!cli_verification_certs(cert_data,
                                  "-----BEGIN CERTIFICATE-----",
                                  "-----END CERTIFICATE-----"))
        {
          cli_printf("The root certificate is missing !\r\n");
          return 0;
        }

        for (size_t i = 0; i < strlen(cert_data); i++)
        {
          cli_printf("%c", cert_data[i]);
        }
        cli_printf("\r\n");
      }
      else
      {
        return -1;
      }
    }
    else
    {
      return -1;
    }
  }
  else 
  {
    return -1;
  }
	return 0;
}

int cli_upload_private_key(int argc, char **argv)
{
  if(!strcmp(argv[0], "SET"))
  {
    if(1 == argc)
    { 
      cli_set_mode(CLI_UPK_MODE);
      cli_printf("Start upload client certificate \r\n");
      set_exit_from_normal_md_time(pdTICKS_TO_MS(xTaskGetTickCount()));
    }
  } 
  else if(!strcmp(argv[0], "GET"))
  {
    if(2 == argc) 
    {
      if (!strcmp(argv[1], CLI_PIN_CODE))
      {
        unsigned char *cert_data = NULL;
        cert_data = avs_get_sdram_sert_pntr(CLI_UPK_MODE);

        if(!cli_verification_certs(cert_data,
                                  "-----BEGIN RSA PRIVATE KEY-----",
                                  "-----END RSA PRIVATE KEY-----"))
        {
          cli_printf("The private key certificate is missing !\r\n");
          return 0;
        }

        for (size_t i = 0; i < strlen(cert_data); i++)
        {
          cli_printf("%c", cert_data[i]);
        }
        cli_printf("\r\n");
      }
      else
      {
        return -1;
      }
    }
    else
    {
      return -1;
    }
  }
  else 
  {
    return -1;
  }
	return 0;
}

int cli_delete_all_flash_settings(int argc, char **argv)
{
  int status = -1;

  if (RV_SUCCESS == qspi_mngr_erase_all())
  {
    status = 0;
  }
    
	return status;
}

int cli_config_otwc_settings(int argc, char **argv)
{
  otwc_record_cfg_descr_t otwc_config = OTWC_CFG_INIT;
  RV_t status = RV_FAILURE;

  if(!strcmp(argv[0], "SET")) 
  {
    if(7 < argc)
    { //should be most 7 parameters in cmd
      // check is dataslot number is digit
      if (isNumeric(argv[1]))
      {
        otwc_config.slot_id = atoi(argv[1]);    
      }
      else
      {
        cli_printf("OTWC slot ID not a digit\n");
        return -1;
      }

      //check CAN number is digit
      if (isNumeric(argv[2]))
      {
        otwc_config.request_descr.can_id = atoi(argv[2]);
      }
      else
      {
        cli_printf("OTWC CAN number not a digit\n");
        return -1;
      }
      //check msg request ID is digit
      if (strlen(argv[3]) > 0)
      {
        for (size_t i = 0; i < strlen(argv[3]); i++)
        {
          if (0 == isxdigit(argv[3][i]))
          {
            cli_printf("OTWC request msg ID not hex digit\n");
            return -1;
          }
        }

        if (((strtol(argv[3], NULL, 16)) > CAN_1_ID_END))
        {
          cli_printf("OTWC request msg ID out of range\n");
          return -1;
        }
        otwc_config.request_descr.msg_id = (uint32_t)strtol(argv[3], NULL, 16);
      }
      else
      {
        cli_printf("OTWC request msg ID not valid\n");
        return -1;
      }
      //check msg response ID is digit
      if (strlen(argv[4]) > 0)
      {
        for (size_t i = 0; i < strlen(argv[4]); i++)
        {
          if (0 == isxdigit(argv[4][i]))
          {
            cli_printf("OTWC response msg ID not hex data\n");
            return -1;
          }
        }
        if (((strtol(argv[4], NULL, 16)) > CAN_1_ID_END))
        {
               
          cli_printf("OTWC response msg ID out of range\n");
          return -1;
        }
        otwc_config.response_id = (uint32_t)strtol(argv[4], NULL, 16);
      }
      else
      {
        cli_printf("OTWC response msg ID not valid\n");
        return -1;
      }
      //check msg payload lenght is digit
      uint8_t arg_counter = 5; // position payload len data
      uint8_t payload_start = 5;
      if (isNumeric(argv[arg_counter]))
      {
        otwc_config.request_descr.msg_len = atoi(argv[arg_counter]);
        //check payload data len
        if ((otwc_config.request_descr.msg_len <= CAN_MAX_DATA_LEN)
            && (otwc_config.request_descr.msg_len > 0))
        {
          //check payload data
          arg_counter ++;
          for (size_t i = 0; i < otwc_config.request_descr.msg_len; i++)
          {
            for (size_t j = 0; j < strlen(argv[arg_counter]); j++)
            {
              if (0 == isxdigit(argv[arg_counter][j]))
              {
                cli_printf("OTWC payload data %d is not a HEX data \n", arg_counter - payload_start);
                return -1;
              }
            }
            otwc_config.request_descr.msg_data[i] = strtol(argv[arg_counter], NULL, 16);
            arg_counter ++;          
          }
        }
        else
        {
          cli_printf("OTWC msg lenght incorrect\n");
        }
      }
      else
      {
        cli_printf("OTWC msg lenght not a digit\n");
        return -1;
      }
      //check resp state data
      if (isNumeric(argv[arg_counter]))
      {
        uint8_t value = 0;
        value = atoi(argv[arg_counter]);

        if ((value == 0) || (value == 1))
        {
          otwc_config.check_response = (bool)value;
        }
        else
        {
          cli_printf("OTWC check response state data incorrect\n");
          return -1;
        }        
      }  
      else
      {
    	 cli_printf("OTWC response data incorrect\n");
    	 return -1;
      }

      // set data to dataslot
      RV_t status = otwc_set_settings_to_slot_for_number(otwc_config.slot_id, otwc_config);
      
      if (RV_SUCCESS == status)
      {
        cli_printf("OTWC data set in slot %d OK\n", otwc_config.slot_id);
      }
      else
      {
        cli_printf("OTWC data set in slot %d ERROR\n", otwc_config.slot_id);
      }
    
    }

  } else if(!strcmp(argv[0], "ERASE")) 
  {
    if(2 == argc) 
    { //should be 2 parameters in cmd
      //check slot id data
      if (isNumeric(argv[1]))
      {
        RV_t status = otwc_delete_settings_from_slot(atoi(argv[1]));
        if (RV_SUCCESS != status)
        {
          cli_printf("OTWC data slot %d not erase\n", atoi(argv[1]));
        }
      }
    }
  } else if(!strcmp(argv[0], "GET"))
  {
    if(1 == argc) 
    { //should be 1 parameters in cmd to get all settings
      for (size_t i = 0; i < OTWC_CFG_LENGHT; i++)
      {
        otwc_record_cfg_descr_t otwc_config = OTWC_CFG_INIT;
        otwc_get_settings_from_slot(i, &otwc_config);

        if (OTWC_SLOT_INIT == otwc_config.is_init)
        {
          cli_printf("OTW slot ID: %d\n", otwc_config.slot_id);
          cli_printf("OTW CAN number:%d\n", otwc_config.request_descr.can_id);
          cli_printf("OTW request msg ID: %X\n", otwc_config.request_descr.msg_id);
          cli_printf("OTW response msg ID: %X\n", otwc_config.response_id);
          cli_printf("OTW request data len: %X\n", otwc_config.request_descr.msg_len);

          for (size_t i = 0; i < otwc_config.request_descr.msg_len; i++)
          {
            cli_printf("OTW request data: %X\n", otwc_config.request_descr.msg_data[i]);
          }
          cli_printf("OTW check response status: %X\n", otwc_config.check_response);
          cli_printf("**************************\n");
        }
      }
    }
    if(2 == argc) 
    { //should be 2 parameters in cmd
      if (isNumeric(argv[1]))
      {
        uint16_t slot_id = atoi(argv[1]);
        otwc_record_cfg_descr_t otwc_config = OTWC_CFG_INIT;
        RV_t status = otwc_get_settings_from_slot(slot_id, &otwc_config);

        if (RV_SUCCESS == status)
        {
          if (OTWC_SLOT_INIT == otwc_config.is_init)
          {
            cli_printf("OTW slot ID: %d\n", otwc_config.slot_id);
            cli_printf("OTW CAN number:%d\n", otwc_config.request_descr.can_id);
            cli_printf("OTW request msg ID: %X\n", otwc_config.request_descr.msg_id);
            cli_printf("OTW response msg ID: %X\n", otwc_config.response_id);
            cli_printf("OTW request data len: %X\n", otwc_config.request_descr.msg_len);

            for (size_t i = 0; i < otwc_config.request_descr.msg_len; i++)
            {
              cli_printf("OTW request data: %X\n", otwc_config.request_descr.msg_data[i]);
            }
            cli_printf("OTW check response status: %X\n", otwc_config.check_response);

          }
        }
        else
        {
          cli_printf("OTW slot id incorrect, or data slot is empty\n");
          return -1;
        }
      }
      else
      {
        cli_printf("OTW slot id not a digit\n");
        return -1;
      }
    }
  }
  else if (!strcmp(argv[0], "ERASE_ALL"))
  {
    if(1 == argc) 
    {
      RV_t status = otwc_delete_all_settings_from_slots();
      if (RV_SUCCESS == status)
      {
        cli_printf("All OTWC slot setting erased\n");
      }
      else
      {
        cli_printf("All OTWC slot setting not erased\n");
      }
    }else
    {
      cli_printf("OTWC ERASE_ALL slot setting command incorrect argument\n");
    }
  }
  else if (!strcmp(argv[0], "EXEC"))
  {
    if(2 == argc) 
    {
      if (isNumeric(argv[1]))
      {
        uint16_t slot_id = atoi(argv[1]);
        RV_t status = otwc_requested_data(slot_id);
        if (RV_SUCCESS == status)
        {
          cli_printf("OTWC EXEC command %d send ok \n");
        }
        else
        {
          cli_printf("OTWC EXEC command %d send error \n");
        }
      }
    }else
    {
      cli_printf("OTWC EXEC command incorrect argument\n");
    }
  }
  else 
  {
    return -1;
  }
	return 0;
}


int cli_telemetry_conf(int argc, char **argv)
{
  drs_telemetry_conf_t  telemetry_conf = {0};
  RV_t status = RV_FAILURE;
  
  if(3 == argc) 
  { //should be 3 parameters in cmd
    if(!strcmp(argv[0], "SET")) 
    {
      if (isNumeric(argv[1]) && (strlen(argv[1]) > 0))
      {
        telemetry_conf.telemetry_collect_type = strtol(argv[1], NULL, 10);
      }
      else
      {
        cli_printf("Telemetry sending type incorrect\n");
        return -1;
      }
      if (isNumeric(argv[2]) && (strlen(argv[2]) > 0))
      {
        telemetry_conf.telemetry_conf_data = strtol(argv[2], NULL, 10);
      }
      else
      {
        cli_printf("Telemetry frequency or num of records incorrect\n");
        return -1;
      }

        if ((telemetry_conf.telemetry_collect_type < DRS_TELEMETRY_COLLECTION_COUNT)
          && (telemetry_conf.telemetry_conf_data <= DRS_MAX_TELEMETRY_CONF_TIME)
          && (telemetry_conf.telemetry_conf_data >= DRS_MIN_TELEMETRY_CONF_TIME))
        {
          status = flash_set_drs_collection_data(&telemetry_conf);
          if (RV_SUCCESS != status)
          {
            cli_printf("Set telemetry config error\n");
            return -1;
          }
        }
        else
        {
          cli_printf("Telemetry data out of range\n");
          return -1;
        }
    }
  } 
  else if (1 == argc)
  {
    if(!strcmp(argv[0], "GET")) 
    {
      status = get_drs_collection_data(&telemetry_conf);
      if (RV_SUCCESS == status)
      {
        cli_printf("Telemetry collection type: %d, config data: %d\n", telemetry_conf.telemetry_collect_type, telemetry_conf.telemetry_conf_data);
      }
      else
      {
        cli_printf("Get telemetry data error\n");
        return -1;
      }
    }
  }
  else
  {
    return -1;
  }
	return 0;
}


int cli_rapid_mode_conf(int argc, char **argv)
{
  drs_rapid_mode_t  rm_data = {0};
  RV_t status = RV_FAILURE;
  
  if(3 == argc) 
  { //should be 3 parameters in cmd
    if(!strcmp(argv[0], "SET")) 
    {
      if (isNumeric(argv[1]) && (strlen(argv[1]) > 0))
      {
        rm_data.rapid_mode_freq = strtol(argv[1], NULL, 10);
      }
      else
      {
        cli_printf("Rapid mode frequency incorrect\n");
        return -1;
      }
      if (isNumeric(argv[2]) && (strlen(argv[2]) > 0))
      {
        rm_data.rapid_mode_timeout = strtol(argv[2], NULL, 10);
      }
      else
      {
        cli_printf("Rapid mode timeout incorrect\n");
        return -1;
      }

        status = drs_set_rapid_mode(rm_data);
        if (RV_SUCCESS != status)
        {
          cli_printf("Set Rapid mode error\n");
          return -1;
        }
    }
  } 
  else if (1 == argc)
  {
    if(!strcmp(argv[0], "GET")) 
    {
      status = drs_get_rapid_mode(&rm_data);
      if (RV_SUCCESS == status)
      {
        cli_printf("Rapid mode freq: %d, timeout: %d\n", rm_data.rapid_mode_freq, rm_data.rapid_mode_timeout);
      }
      else
      {
        cli_printf("Get Rapid mode data error\n");
        return -1;
      }
    }
  }
  else
  {
    return -1;
  }
	return 0;
}

int cli_block_com_uart(int argc, char **argv)
{
  bool block_enable;

  if ((1 == argc) && (0 == strcmp(argv[0], "GET")))
  {
    block_enable = lte_gps_com_get_block_uart();
    cli_printf("LTE GPS COM UART block state - %d\n", block_enable);

    return 0;
  }
  else if ((2 == argc) && (0 == strcmp(argv[0], "SET")))
  {
    if (isNumeric(argv[1]) && (strlen(argv[1]) > 0))
    {
      block_enable = (bool)strtol(argv[1], NULL, 10);

      lte_gps_com_set_block_uart(block_enable);

      return 0;
    }
  }

  return -1;
}