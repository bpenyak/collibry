#ifndef NETWORK_MNGR_H_
#define NETWORK_MNGR_H_

//#include "network.h"

// 0 - enable sending data to server by regular mode only
// 1 - enable test mode with ignoring events of regular mode
//#define NETWORK_TEST_MODE      1
#define MQTT_MODE			   1

void network_init(void);
void network_suspend(void);
void network_resume(void);
bool network_work_permission_init(void);
bool network_work_permission_take(void);
void network_work_permission_release(void);
bool network_work_permission_get_state(void);
void network_task_suspend(void);
void network_task_resume(void);

#endif /* NETWORK_MNGR_H_ */
