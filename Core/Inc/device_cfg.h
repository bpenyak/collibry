#include <stdint.h>

#define TM_FW_VERSION_MAJOR             0
#define TM_FW_VERSION_MINOR             2
#define TM_FW_VERSION_BUILD             3



#define TM_WEBSERVER_IP_LINK			      "colibri1.uat.link"
#define TM_WEBSERVER_IP                 "185.95.21.12" // not used for now, please enter correct link in TM_WEBSERVER_IP_LINK
#define TM_WEBSERVER_PORT               8001
#define TM_SIM_CARD_PIN_DEF             "5924"

#define TM_CALL_INTERNET_NUMBER_DEF     "*99***1#"
#define TM_INTERNET_NUMBER_LEN          20

#define TM_LTE_APN_ADDRESS_DEF          "internet"
#define TM_APN_ADDRESS_LEN              100
#define TM_APN_ADDRESS_MIN_LEN          5

#define TM_DEVICE_ID_DEF                0x1
#define TM_DEVICE_ID_LEN                4
#define TM_DEVICE_ID_MIN                0x0
#define TM_DEVICE_ID_MAX                0xFFFF


#define PACKED __attribute__((packed, aligned(1)))