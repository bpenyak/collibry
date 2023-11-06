#ifndef NETWORK_MNGR_H_
#define NETWORK_MNGR_H_

#include <stdbool.h>

// 0 - enable sending data to server by regular mode only
// 1 - enable test mode with ignoring events of regular mode
//#define NETWORK_TEST_MODE      1
#define MQTT_MODE			   1
#define NETWORK_MNGR_PING_WAIT_SEC    30 // wait 30 sec

void network_init(void);
void network_suspend(void);
void network_resume(void);
bool network_work_permission_init(void);
bool network_work_permission_take(void);
void network_work_permission_release(void);
bool network_work_permission_get_state(void);
void network_task_suspend(void);
void network_task_resume(void);
void network_set_dns_flag(bool flag);
bool get_ping_state(void);

#endif /* NETWORK_MNGR_H_ */
