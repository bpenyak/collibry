#ifndef LWIP_HTTP_H_
#define LWIP_HTTP_H_

#include "http_client.h"

// 0 - enable sending data to server by regular mode only
// 1 - enable test mode with ignoring events of regular mode
#define HTTP_TEST_MODE      1

void http_client_init(void);
void http_suspend(void);
void http_resume(void);
bool http_work_permission_init(void);
bool http_work_permission_take(void);
void http_work_permission_release(void);
bool http_work_permission_get_state(void);
void http_client_task_suspend(void);
void http_client_task_resume(void);

#endif /* LWIP_HTTP_H_ */
