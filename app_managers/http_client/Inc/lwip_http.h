#ifndef LWIP_HTTP_H_
#define LWIP_HTTP_H_

#include "http_client.h"

void http_client_init(void);
void try_http_conn(void);
void http_suspend(void);
void http_resume(void);

#endif /* LWIP_HTTP_H_ */
