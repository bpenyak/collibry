/*
 * AWS IoT Device SDK for Embedded C 202103.00
 * Copyright (C) 2020 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef AWS_MQTT_MNGR_H_
#define AWS_MQTT_MNGR_H_

#include <stdint.h>
#include "device_cfg.h"

/**************************************************/
/******* DO NOT CHANGE the following order ********/
/**************************************************/

/* Logging configuration for the Demo. */
#ifndef LIBRARY_LOG_NAME
    #define LIBRARY_LOG_NAME     "MQTT_DEMO"
#endif

/************ End of logging configuration ****************/


/**
 * @brief Details of the MQTT broker to connect to.
 *
 * @note Your AWS IoT Core endpoint can be found in the AWS IoT console under
 * Settings/Custom Endpoint, or using the describe-endpoint API.
 *
 */
#ifndef AWS_IOT_ENDPOINT
    #define AWS_IOT_ENDPOINT    "a2hueufpq2hwn9-ats.iot.eu-central-1.amazonaws.com"
#endif

#define PPP_PING_ENDPOINT    "google.com"

/**
 * @brief AWS IoT MQTT broker port number.
 *
 * In general, port 8883 is for secured MQTT connections.
 *
 * @note Port 443 requires use of the ALPN TLS extension with the ALPN protocol
 * name. When using port 8883, ALPN is not required.
 */
#ifndef AWS_MQTT_PORT
    #define AWS_MQTT_PORT    (8883)
#endif

/**
 * @brief MQTT client identifier.
 *
 * No two clients may use the same client identifier simultaneously.
 */
#ifndef CLIENT_IDENTIFIER
    #define CLIENT_IDENTIFIER    AWS_DEVICE_NAME
#endif

/**
 * @brief The topic to subscribe and publish to in the example.
 *
 * The topic name starts with the client identifier to ensure that each demo
 * interacts with a unique topic name.
 */
// TODO: Ruslan please check and change topics for next steps !!!

#define MQTT_TOPIC_MAX_LEN                       100

//#define MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC     CLIENT_IDENTIFIER "/configuration_commands/command_set"
#define MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC     "/configuration_commands/command_set"
uint8_t* aws_get_mqtt_comm_set_data_sub_topic_ptr(void);

// #define MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC       CLIENT_IDENTIFIER "/command_responce"
#define MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC       "/command_responce"
uint8_t* aws_get_mqtt_comm_get_data_pub_topic_ptr(void);

//#define MQTT_EXAMPLE_SUBSCRIBE_TOPIC             CLIENT_IDENTIFIER "/example/topic_recv"

// #define MQTT_EXAMPLE_PUBLISH_TOPIC               CLIENT_IDENTIFIER "/example/topic_data"
#define MQTT_EXAMPLE_PUBLISH_TOPIC                "/example/topic_data"
uint8_t* aws_get_mqtt_comm_example_pub_topic_ptr(void);

//#define MQTT_EXAMPLE_FILTER_TOPIC                 CLIENT_IDENTIFIER 

// #define MQTT_TELEMETRY_DATA_TX_TOPIC              CLIENT_IDENTIFIER "/telemetry_data"
#define MQTT_TELEMETRY_DATA_TX_TOPIC              "/telemetry_data"
uint8_t* aws_get_mqtt_telemetry_data_topic_ptr(void);

#define MQTT_DEBUG_LOGS_TOPIC                     "/debug_logs"
uint8_t* aws_get_mqtt_debug_logs_topic_ptr(void);

/**
 * @brief The common prefix for all OTA topics.
 */
#define OTA_TOPIC_PREFIX    "$aws/things/+/"

/**
 * @brief The string used for jobs topics.
 */
#define OTA_TOPIC_JOBS      "jobs"

/**
 * @brief The string used for streaming service topics.
 */
#define OTA_TOPIC_STREAM    "streams"

/**
 * @brief Size of the network buffer for MQTT packets.
 */
#define NETWORK_BUFFER_SIZE       (8192)

/**
 * @brief The name of the operating system that the application is running on.
 * The current value is given as an example. Please update for your specific
 * operating system.
 */
#define OS_NAME                   "FreeRTOS"

/**
 * @brief The version of the operating system that the application is running
 * on. The current value is given as an example. Please update for your specific
 * operating system version.
 */
#define OS_VERSION                tskKERNEL_VERSION_NUMBER

/**
 * @brief The name of the hardware platform the application is running on. The
 * current value is given as an example. Please update for your specific
 * hardware platform.
 */
#define HARDWARE_PLATFORM_NAME    "HARDWARE_PLATFORM_NAME"

/**
 * @brief The name of the MQTT library used and its version, following an "@"
 * symbol.
 */
#include "core_mqtt.h"
#include "common_types.h"
#include "cli_mngr.h"
#include "flash_common.h"

#define MQTT_LIB    "core-mqtt@" MQTT_LIBRARY_VERSION
#define MQTT_WILD_CARD_TOPIC_CNT  3
#define MQTT_WILD_CARD_TOPIC_LEN  50
#define MQTT_OTA_TOPIC_JOBS_POS   0
#define MQTT_OTA_TOPIC_STREAM_POS 1
#define MQTT_OTA_TOPIC_FILTER_POS 2


void mqtt_loop(void);
void test_periodic_send_data(void);
bool mqtt_send_data(const char * const pacTopic, uint16_t topicLen, const char * pMsg, uint32_t msgSize);
RV_t aws_upload_cert_from_flash(cli_mngr_mode_t cert_type);
unsigned char* avs_get_sdram_sert_pntr(cli_mngr_mode_t cert_type);
void topic_data_init(void);

#endif /* ifndef AWS_MQTT_MNGR_H_ */
