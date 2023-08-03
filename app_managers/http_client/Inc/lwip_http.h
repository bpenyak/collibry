#ifndef LWIP_HTTP_H_
#define LWIP_HTTP_H_

#include "http_client.h"

// 0 - enable sending data to server by regular mode only
// 1 - enable test mode with ignoring events of regular mode
#define HTTP_TEST_MODE      1

#if (HTTP_TEST_MODE == 1)

void http_post_request_sockets(char * ip_addr);

#else

void http_post_send_data_dump(char *ip_addr, char *data_dump_buf);

#endif //HTTP_TEST_MODE

#endif /* LWIP_HTTP_H_ */
