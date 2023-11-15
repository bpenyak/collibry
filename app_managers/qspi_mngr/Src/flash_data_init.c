#include "device_cfg.h"
#include "drs.h"
#include "lte_gps_control.h"
#include "can.h"
#include "can_control_mngr.h"
#include "cli_mngr.h"
#include "aws_mqtt_mngr.h"
#include "can_comm_otwc.h"

void flash_data_init(void)
{
  init_device_id();
  init_sim_code();
  init_can_speed();
  can_ctrl_init_filter();
  init_gps_freq();
  init_internet_number();
  init_apn_address();
  init_gpio_mngr_setting_from_flash();
  aws_upload_cert_from_flash(CLI_UCC_MODE);
  aws_upload_cert_from_flash(CLI_URC_MODE);
  aws_upload_cert_from_flash(CLI_UPK_MODE);
  init_drs_nvm_cfg();
  otwc_init_flash_data();
  topic_data_init();
}
