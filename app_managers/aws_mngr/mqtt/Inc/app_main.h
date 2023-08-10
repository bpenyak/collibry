#ifndef APP_MAIN_H
#define APP_MAIN_H

#include <stdbool.h>

//bool aws_mqtt_client_init(void);

void aws_iot_demo_main(void);
void mqtt_demo_loop(void);

void MQTT_demo_start(void);

bool mqtt_init(void);

bool mqtt_is_init(void);

bool mqtt_connect(void);

bool mqtt_is_connected(void);

bool mqtt_disconnecting(void);

bool mqtt_is_wait_to_connect(void);

bool mqtt_get_message(void);

bool mqtt_publish_message(char * topic_name, uint16_t topic_len, char * data, uint16_t data_len);

bool subscribe_to_topic( char * topic_name, uint16_t topic_len );

void mqtt_process_loop(void);

void periodic_send_data(void);

#endif /* ifndef APP_MAIN_H */
