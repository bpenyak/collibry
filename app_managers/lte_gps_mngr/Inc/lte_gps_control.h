#ifndef __LTE_GPS_CONROL_H__
#define __LTE_GPS_CONROL_H__

#include "stdbool.h"
#include "logs.h"
#include "minmea.h"
#include <time.h>
#include <ctype.h>
#include <stdint.h>
#include <math.h>
#include "common_types.h"

//#define LTE_LOG_ENABLE  1
#define DBG_AT_CMD 			0 //0 - disable, 1 - enable.
#define CONNECT_TO_INTERNET 1 //0 - disable, 1 - enable.

#define MODEM_TASK_STACK_SIZE  (1024 * 7)
#define MODEM_TASK_PRIORITY    (osPriority_t) osPriorityAboveNormal7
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
#define MODULE_READ_REGISTERED_IN_NETWORK "AT+CGDCONT?"
#define MODULE_CHECK_REGISTERED_IN_NETWORK "+CGDCONT=1,\"IP\",\"internet\""

/******** WRITE CMD ************/
#define MODULE_WRITE_DISABLE_ECHO      "ATE0" // Disable echo mode
#define MODULE_WRITE_ENABLE_ECHO       "ATE1" // Enable echo mode
#define MODULE_WRITE_ENABLE_DTR        "AT&D1" // Enable DTR feature
#define MODULE_WRITE_AT_CMD_PIN        "AT+CPIN=%d"
#define MODULE_WRITE_AT_CMD_CREG       "AT+CREG="
#define MODULE_WRITE_AT_CMD_CGREG      "AT+CGREG="
#define MODULE_WRITE_AT_CMD_CGPS       "AT+CGPS="
#define MODULE_WRITE_AT_CMD_CGPSINFO   "AT+CGPSINFO="
#define MODULE_WRITE_AT_CMD_CGPSAUTO   "AT+CGPSAUTO="
#define MODULE_WRITE_AT_CMD_IRP        "AT+IPR=%d"

#define MODULE_WRITE_AT_CMD_CGTCONT        MODULE_TEST_AT MODULE_CHECK_REGISTERED_IN_NETWORK//"AT+CGDCONT=1,\"IP\",\"internet\"" //Enable internet mode
#define MODULE_WRITE_ATD_CMD_APN_CONNECT   "ATD*99***1#"					  //APN call and enable PPP connect
#define MODULE_WRITE_DISABLE_PPP_INTERNET  "ATH0"                   //Close PPP connect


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
#define MODULE_RESPONSE_CONNECT        "\r\nCONNECT"

/******** PIN CODE STATE ************/
#define MODULE_RESPONSE_STATE_READY       "READY" 	//ME is not pending for any password
#define MODULE_RESPONSE_STATE_WAIT_PIN    "SIM PIN" //ME is waiting SIM PIN to be given
#define MODULE_RESPONSE_STATE_WAIT_PUK 	  "SIM PUK" //ME is waiting SIM PUK to be given
#define MODULE_RESPONSE_STATE_WAIT_PHSIM_PIN  "PH-SIM PIN" //ME is waiting phone-to-SIMcard password to be given
#define MODULE_RESPONSE_STATE_WAIT_PIN2   "SIM PIN2" //ME is waiting SIM PIN2 to be given
#define MODULE_RESPONSE_STATE_WAIT_PUK2    "SIM PUK2" //ME is waiting SIM PUK2 to be givenPH-NET PIN – ME is waiting network personalization

#define MODULE_WRITE_UNLOCK_PIN_CODE   "AT+CLCK=\"SC\",0,\"%d\""

#define MODULE_WRITE_PIN    			5924 //for "+380938666365 pin-8845"
#define MODULE_WRITE_PUK 	  			1234
#define MODULE_WRITE_PHSIM_PIN  		1234
#define MODULE_WRITE_PIN2   			1234
#define MODULE_WRITE_PUK2  				1234

/********* Default value ************/
#define MODULE_DEFAULT_VALUE_CMD_CSQ      "+CSQ: 20,0"
#define MODULE_GPS_CONFIG_GPGGA           "AT+CGPSINFOCFG=20,1"
#define MODULE_GPS_CONFIG_GPRMC           "AT+CGPSINFOCFG=30,2"
#define MODULE_GPS_CONFIG_ALL             "AT+CGPSINFOCFG=10,3"
#define MODULE_GPS_NMEA_STOP              "AT+CGPSINFOCFG=0,0"

typedef enum 
{
  LTE_GPS_GPGGA = 0,
  LTE_GPS_GPRMC,
  LTE_GPS_ALL,
}lte_gps_info_t;

typedef struct 
{
  struct minmea_sentence_rmc  rmc_data;
  struct minmea_sentence_gbs  gbs_data;
  struct minmea_sentence_gga  gga_data;
  struct minmea_sentence_gll  gll_data;
  struct minmea_sentence_gst  gst_data;
  struct minmea_sentence_gsa  gsa_data;
  struct minmea_sentence_gsv  gsv_data;
  struct minmea_sentence_vtg  vtg_data;
  struct minmea_sentence_zda  zda_data;
}gps_data_t;



#define IND_NORD    "N"
#define IND_SOUTH   "S"
#define IND_EAST    "E"
#define IND_WEST    "W"
#define IND_UNDEF   " "

#define GPS_GPGGA_HEAD  "$GPGGA"
#define GPS_GPRMC_HEAD  "$GPRMC"  


typedef enum
{
  INDICATOR_UNDEF = 0,
  INDICATOR_N,
  INDICATOR_S,
  INDICATOR_E,
  INDICATOR_W,
}gps_indicator_type_t;

typedef struct
{
  float latitude;
  gps_indicator_type_t ns_type;
  float longitude;
  gps_indicator_type_t ew_type;
  struct timespec ts;
  float altitude;
  float speed;
  float course;

}gps_pars_data_t;


void lte_modem_enable(void);
void modemTask(void *argument);

bool lte_gps_drv_init(void);
bool lte_gps_drv_deinit(void);
bool lte_gps_drv_enable_geo_track(void);
bool lte_gps_drv_proc_raw_data(void);
bool lte_gps_drv_get_geoposition(void);
bool lte_gps_drv_get_date_time(void);
bool lte_gps_drv_connect(void);
bool lte_gps_drv_disconnect(void);
bool lte_gps_drv_send(void);
bool lte_gps_drv_get_state(void);

RV_t gps_data_parser(uint8_t *inp, gps_data_t *gps_data, gps_pars_data_t *gps_data_parse);

#endif /* __LTE_GPS_CONROL_H__ */

