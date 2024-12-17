#define TM_FW_VERSION_MAJOR             0
#define TM_FW_VERSION_MINOR             3
#define TM_FW_VERSION_BUILD             62

#if 1
#define TM_DEVICE_NAME                  "colibri_"
#else
#error "Device name should be set according to AWS configuration"
#define TM_DEVICE_NAME         ""
#endif

#define AWS_DEVICE_NAME                 TM_DEVICE_NAME

#define USING_IWDT                      1
#define IWDT_DELAY_MS                   1000

#define MQTT_TEST                       0

#define COM_PROTOCOL_VER_MAJOR          0
#define COM_PROTOCOL_VER_MINOR          0
#define COM_PROTOCOL_VER_PATCH          0

#define TM_WEBSERVER_IP_LINK            "colibri1.uat.link"
#define TM_WEBSERVER_IP                 "185.95.21.12" // not used for now, please enter correct link in TM_WEBSERVER_IP_LINK
#define TM_WEBSERVER_PORT               8001

#define TM_SIM_CARD_PIN_DEF             "5924"

#define TM_CALL_INTERNET_NUMBER_DEF     "*99***1#"
#define TM_INTERNET_NUMBER_LEN          20

#define TM_INTERNET_STATE_LED_NUM       0

#define TM_LTE_APN_ADDRESS_DEF          "internet"
#define TM_APN_ADDRESS_LEN              100
#define TM_APN_ADDRESS_MIN_LEN          5

#define TM_DEVICE_ID_DEF                0x1
#define TM_DEVICE_ID_LEN                6
#define TM_DEVICE_ID_MIN                0x0
#define TM_DEVICE_ID_MAX                0xFFFFFF

#define ENABLE_REMOTE_LOGS              1

#define SYS_EVT_POWER_ON                      "POWER_ON"
#define SYS_EVT_CONNECTED_TO_INTERNET         "CONNECTED_TO_INTERNET"
#define SYS_EVT_CONNECTED_TO_AWS              "CONNECTED_TO_AWS"
#define SYS_EVT_LOST_CONNECTION_TO_AWS        "LOST_CONNECTION_TO_AWS"
#define SYS_EVT_LOST_CONNECTION_TO_INTERNET   "LOST_CONNECTION_TO_INTERNET"

#define GPIO_MNGR_LOG_ENABLE            0
#define SD_CARD_LOG_ENABLE              0
#define MEASURE_FREERTOS_HEAP           0
#define NETWORK_DEBUG_LOGS              0
#define ENABLE_AWS_OTA_DBG_STAT         0
#define CAN_CTRL_LOG_ENABLE             0
#define LTE_LOG_ENABLE                  0

#ifndef pdTICKS_TO_MS
	#define pdTICKS_TO_MS( xTicks )       ( ( uint32_t ) ( xTicks ) * 1000 / configTICK_RATE_HZ )
#endif

#define NVM_MAGIC_NUMBER                0xDEADBEEF

#define PACKED __attribute__((packed, aligned(1)))
