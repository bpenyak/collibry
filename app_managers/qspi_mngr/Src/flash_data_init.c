#include "device_cfg.h"
#include "drs.h"
#include "lte_gps_control.h"
#include "can.h"


void flash_data_init(void)
{
  init_device_id();
  init_sim_code();
  init_can_speed();
}