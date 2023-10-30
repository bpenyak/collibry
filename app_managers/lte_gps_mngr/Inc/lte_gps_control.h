#ifndef __LTE_GPS_CONROL_H__
#define __LTE_GPS_CONROL_H__

#include "stdbool.h"
#include "gps_parser.h"
#include "logs.h"
#include <time.h>
#include <ctype.h>
#include <stdint.h>
#include <math.h>
#include "common_types.h"
#include "device_cfg.h"

//#define LTE_LOG_ENABLE  1
#define DBG_AT_CMD 			0 //0 - disable, 1 - enable.
#define CONNECT_TO_INTERNET 1 //0 - disable, 1 - enable.

#define MODEM_TASK_STACK_SIZE  (1024 * 12)
#define MODEM_TASK_PRIORITY    (osPriority_t) osPriorityRealtime
#define MODEM_TASK_NAME        "modemTask"

#define MAX_MESSAGE_LENGTH 100 * 3
//#define MAX_MESSAGE_LENGTH 160
#define MAX_NMEA_MESSAGE_LENGTH 100 * 2
//#define MAX_NMEA_MESSAGE_LENGTH 160
#define NUMBER_OF_ATTEMPTS_WAIT_RESPONCE 10
#define MODULE_HW_RESET_DELAY_MS 100

#define MODULE_RESP_TERMINATOR      "\r\nOK\r\n"
#define TERMINATOR                   "\r\n"
#define MODULE_TOKEN_BETWEEN_VALUE     ":,"

/******** TEST CMD ************/
#define MODULE_TEST_AT                 "AT"
#define MODULE_TEST_AT_CMD_PIN         "AT+CPIN=?"
#define MODULE_TEST_AT_CMD_CSQ         "AT+CSQ=?"
#define MODULE_TEST_AT_CMD_CREG        "AT+CREG=?"
#define MODULE_TEST_AT_CMD_CGREG       "AT+CGREG=?"
#define MODULE_TEST_AT_CMD_CGPS        "AT+CGPS=?"
#define MODULE_TEST_AT_CMD_CGPSINFO    "AT+CGPSINFO=?"
#define MODULE_TEST_AT_CMD_CGPSAUTO    "AT+CGPSAUTO=?"

/******** READ CMD ************/
#define MODULE_READ_AT_CMD_PIN         "AT+CPIN?"
#define MODULE_READ_AT_CMD_CREG        "AT+CREG?"
#define MODULE_READ_AT_CMD_CGREG       "AT+CGREG?"
#define MODULE_READ_AT_CMD_CGPS        "AT+CGPS?"
#define MODULE_READ_AT_CMD_CGPSINFO    "AT+CGPSINFO?"
#define MODULE_READ_AT_CMD_CGPSAUTO    "AT+CGPSAUTO?"
#define MODULE_CHECK_ATTACH_TO_NETWORK "AT+CGATT?"
#define MODULE_GET_GPSINFO_DATA        "AT+CGPSINFO"
#define MODULE_READ_REGISTERED_IN_NETWORK "AT+CGDCONT?"
#define MODULE_CHECK_REGISTERED_IN_NETWORK "+CGDCONT=1,\"IP\",\"%s\""  // added APN after %s place: TM_LTE_APN_ADDRESS_DEF
#define MODULE_READ_SERIAL_NUMBER      "AT+CGSN"

/******** WRITE CMD ************/
#define MODULE_WRITE_DISABLE_ECHO      "ATE0" // Disable echo mode
#define MODULE_WRITE_ENABLE_ECHO       "ATE1" // Enable echo mode
#define MODULE_WRITE_ENABLE_DTR        "AT&D1" // Enable DTR feature
#define MODULE_WRITE_AT_CMD_PIN        "AT+CPIN=%s"
#define MODULE_WRITE_AT_CMD_CREG       "AT+CREG="
#define MODULE_WRITE_AT_CMD_CGREG      "AT+CGREG="
#define MODULE_WRITE_AT_CMD_CGPS       "AT+CGPS="
#define MODULE_WRITE_AT_CMD_CGPSINFO   "AT+CGPSINFO="
#define MODULE_WRITE_AT_CMD_CGPSAUTO   "AT+CGPSAUTO="
#define MODULE_WRITE_AT_CMD_IRP        "AT+IPR=%d"
#define MODULE_WRITE_AT_CMD_CGTCONT    MODULE_TEST_AT MODULE_CHECK_REGISTERED_IN_NETWORK//"AT+CGDCONT=1,\"IP\",\"internet\"" //Enable internet mode
#define MODULE_WRITE_AT_CMD_CMG        "AT+CMGF=%d"     //text mode
#define MODULE_WRITE_AT_CMD_CMGS       "AT+CMGS=\"%s\"" //send number of phone
#define MODULE_WRITE_END_TXT_MSG       0x1A             //last simbol sms msg
#define MODULE_WAIT_FOR_WRITE_MSG      "\r\n>"
#define MODULE_WRITE_DELETE_ALL_SMS    "AT+CMGD=1,4"    //clear all sms message

#define MODULE_WRITE_ATD_CMD_APN_CONNECT   "ATD" 
#define MODULE_WRITE_DISABLE_PPP_INTERNET  "ATH0"       //Close PPP connect

#define MODULE_WRITE_SWITCH_AT_MODE        "+++"
#define MODULE_WRITE_SWITCH_DATA_MODE      "ATO"

/******** EXECUTION CMD ************/
#define MODULE_RESPONSE_READY_TO_WORK  "RDY"
#define MODULE_EXECUTION_AT_CMD_CSQ    "AT+CSQ"
#define MODULE_EXECUTION_CMD_CSQ_ERROR   99    //not known or not detectable
#define MODULE_EXECUTION_AT_CMD_CREG   "AT+CREG"
#define MODULE_EXECUTION_AT_CMD_CGREG   "AT+CGREG"
#define MODULE_EXECUTION_AT_CMD_CGPSINFO   "AT+CGPSINFO"

/******** RESPONSE CMD ************/
#define MODULE_RESPONSE_OK             "OK"
#define MODULE_RESPONSE_ERROR          "ERROR"
#define MODULE_RESPONSE_CONNECT        "CONNECT"

/******** PIN CODE STATE ************/
#define MODULE_RESPONSE_STATE_READY       "READY" 	//ME is not pending for any password
#define MODULE_RESPONSE_STATE_WAIT_PIN    "SIM PIN" //ME is waiting SIM PIN to be given
#define MODULE_RESPONSE_STATE_WAIT_PUK 	  "SIM PUK" //ME is waiting SIM PUK to be given
#define MODULE_RESPONSE_STATE_WAIT_PHSIM_PIN  "PH-SIM PIN" //ME is waiting phone-to-SIMcard password to be given
#define MODULE_RESPONSE_STATE_WAIT_PIN2   "SIM PIN2" //ME is waiting SIM PIN2 to be given
#define MODULE_RESPONSE_STATE_WAIT_PUK2    "SIM PUK2" //ME is waiting SIM PUK2 to be givenPH-NET PIN – ME is waiting network personalization

#define MODULE_WRITE_UNLOCK_PIN_CODE   "AT+CLCK=\"SC\",0,\"%s\""

#define MODULE_SIM_NUMBER_LEN     4
#define MODULE_WRITE_PIN    			TM_SIM_CARD_PIN_DEF
#define MODULE_WRITE_PUK 	  			"1234"
#define MODULE_WRITE_PHSIM_PIN  	"1234"
#define MODULE_WRITE_PIN2   			"1234"
#define MODULE_WRITE_PUK2  				"1234"

/********* Default value ************/
#define MODULE_DEFAULT_VALUE_CMD_CSQ      "+CSQ: 20,0"
#define MODULE_GPS_CONFIG_GPGGA           "AT+CGPSINFOCFG=20,1"
#define MODULE_GPS_CONFIG_GPRMC           "AT+CGPSINFOCFG=30,2"
#define MODULE_GPS_CONFIG_ALL             "AT+CGPSINFOCFG=10,3"
#define MODULE_GPS_NMEA_STOP              "AT+CGPSINFOCFG=0,0"

#define GPS_CTRL_QUEUE_MSG_PRIOR    0
#define GPS_CTRL_QUEUE_MSG_TIMEOUT  0

#define GPS_DEF_SEND_DATARECORD_DELAY_MS  1000
#define GPS_STOP_SEND_DATARECORD_DELAY_MS 0 
#define GPS_MIN_SEND_DATARECORD_DELAY_MS  5000
#define GPS_MAX_SEND_DATARECORD_DELAY_MS  60000

#define GPS_HOUR_UPDATE_ENABLE 13
#define GPS_MINUTE_UPDATE_ENABLE 25

#define GPS_HOUR_UPDATE_DISABLE 13
#define GPS_MINUTE_UPDATE_DISABLE 30

#define LTE_MODULE_SIM_LENGHT     4
#define LTE_MODULE_SIM_MIN        0
#define LTE_MODULE_SIM_MAX        9999

#define LTE_MODULE_IMEI_LEN       20

#define LTE_INTERNET_NUMBER_CHECK_PART_1  '*'
#define LTE_INTERNET_NUMBER_CHECK_PART_2  '#'

#define LTE_MODULE_MAX_SMS_LENGTH 160
#define LTE_MODULE_MAX_NUMBER_LENGTH 20

#define MAX_NUMBER_SIMBOLS 13
#define MIN_NUMBER_SIMBOLS 10

typedef struct {
  uint8_t phone_number[LTE_MODULE_MAX_NUMBER_LENGTH];
  uint8_t data_message[LTE_MODULE_MAX_SMS_LENGTH];
} lte_gps_sms_item;

void modemTask(void *argument);

bool lte_gps_drv_init(void);
bool lte_gps_drv_deinit(void);
bool lte_gps_drv_proc_raw_data(void);
bool lte_gps_drv_get_geoposition(void);
bool lte_gps_drv_get_date_time(void);
bool lte_gps_drv_disconnect(void);
bool lte_gps_drv_send(void);
bool lte_gps_drv_get_state(void);

RV_t sim_code_validator(char *data);
RV_t set_sim_code(uint8_t  *data);
void get_sim_code(uint8_t  *data);
RV_t init_sim_code(void);

RV_t gps_freq_validator(uint32_t freq);
RV_t set_gps_freq(uint32_t  gps_freq);
void get_gps_freq(uint32_t  *gps_freq);
RV_t init_gps_freq(void);

RV_t internet_number_validator(uint8_t len, char *int_num);
RV_t set_internet_number(uint8_t  *data);
void get_internet_number(uint8_t  *data);
RV_t init_internet_number(void);

RV_t apn_address_validator(uint8_t len, char *apn_data);
RV_t set_apn_address(uint8_t  *data);
void get_apn_address(uint8_t  *data);
RV_t init_apn_address(void);

uint8_t *lte_gps_ctrl_get_imei(void);
bool get_sms_queue_handle(QueueHandle_t **sms_queue);
bool send_sms_to_queue(lte_gps_sms_item *sms_item);
bool is_valid_phone_number(const char* phone_number);

bool isNumeric(const char* s);

#endif /* __LTE_GPS_CONROL_H__ */

