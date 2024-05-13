/*******************************************************************************
 * Includes
 ******************************************************************************/
#include "stdio.h"
#include "stdlib.h"
#include "stdbool.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "print_logs.h"
#include "string.h"
#include "cmsis_os2.h"
#include "semphr.h"
#include "http_client.h"
#include "dns.h"
#include "api.h"
#include "lwip_http.h"
#include "logs.h"
#include "lwip/sockets.h"
#include "drs.h"
#include "device_cfg.h"
//#include "ssl_client.h"

#define SEND_DATA_TEST                      1024 * 2
#define REGULAR_MODE_TASK_DELAY             100
#define REGULAR_MODE_POST_REQUEST_BUF_SIZE  4096
#define REQUEST_HEADER_MAX_SIZE             512

#define SERVER_PORT     TM_WEBSERVER_PORT

#define HTTP_MODULE           "HTTP"

#if HTTP_TEST_MODE

static char data[SEND_DATA_TEST + 500] = { 0 };
static char request[SEND_DATA_TEST + 500];

void http_post_request_sockets(char * ip_addr)
{
	if(ip_addr == NULL){
		DBG_ERR(HTTP_MODULE,"Socket POST IP ADDR error");
		return;
	}
    int sockfd;
    struct sockaddr_in server_addr;
    int bytes_sent, bytes_received;
    char response[1000];
    char temp_str[20] = {0};
    static int send_counter = 0;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        DBG_ERR(HTTP_MODULE,"Socket error");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(ip_addr);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)
    {
        DBG_ERR(HTTP_MODULE,"Connect error");
        close(sockfd);
        return;
    }

    memset(data, 'F', SEND_DATA_TEST);

	data[0] = '{';
	data[1] = '\"';

    // create device ID
    uint32_t dev_id = 0;
    get_device_id(&dev_id);
    snprintf(temp_str, 20, "ID - %d |  ", dev_id);
    memcpy(&data[2], temp_str, strlen(temp_str));

    // create packed send counter
    snprintf(temp_str, 20, "counter - %d ", send_counter);
    memcpy(&data[12], temp_str, strlen(temp_str));

	data[SEND_DATA_TEST - 2] = '\"';
	data[SEND_DATA_TEST - 1] = '}';

	const char *request_ = "POST /data_dump HTTP/1.1\r\nHost: colibri1.uat.link\r\n"
						"Content-Type: text/html; charset=utf-8\r\n"
						"Content-Length: %d\r\n\r\n%s";
	snprintf(request, sizeof(request), request_, strlen(data), data);

    bytes_sent = send(sockfd, request, strlen(request), 0);
    if (bytes_sent < 0) {
        DBG_ERR(HTTP_MODULE,"Send error");
        close(sockfd);
        return;
    }

    memset(response, 0, sizeof(response));
    bytes_received = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_received < 0)
    {
        DBG_ERR(HTTP_MODULE,"Receive error");
    }
    else
    {
        DBG_LOG(HTTP_MODULE,"Response:\n%s \r\n", response);
    }

    close(sockfd);

    send_counter++;
}

#else

static char post_request[REGULAR_MODE_POST_REQUEST_BUF_SIZE + REQUEST_HEADER_MAX_SIZE];

void http_post_send_data_dump(char *ip_addr, char *data_dump_buf)
{
    int sockfd;
    struct sockaddr_in server_addr;
    int bytes_sent, bytes_received;
    char response[1000];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket create error");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(ip_addr);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket connect error");
        close(sockfd);
        return;
    }

	const char *request_header = "POST /data_dump HTTP/1.1\r\nHost: colibri1.uat.link\r\n"
						            "Content-Type: text/html; charset=utf-8\r\n"
						            "Content-Length: %d\r\n\r\n%s";
	snprintf(post_request, sizeof(post_request), request_header, strlen(data_dump_buf), data_dump_buf);

    bytes_sent = send(sockfd, post_request, strlen(post_request), 0);
    if (bytes_sent < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket send error");
        close(sockfd);
        return;
    }

    // We don't need any response from web-server now
#if 0
    memset(response, 0, sizeof(response));
    // MSG_DONTWAIT is temporary workaround to skip recv part since we don't need it yet
    bytes_received = recv(sockfd, response, sizeof(response) - 1, MSG_DONTWAIT);
    if (bytes_received < 0)
    {
        DBG_ERR(HTTP_MODULE, "Socket receive error");
    }
    else
    {
        DBG_LOG(HTTP_MODULE, "Server Response:\n %s", response);
    }
#endif

    close(sockfd);
}
#endif // HTTP_TEST_MODE


// Unused function. Comment for now
#if 0
static void http_get_request_sockets(char * ip_addr)
{
	if(ip_addr == NULL){
		perror("Socket GEG IP ADDR error");
		return;
	}
    int sockfd;
    struct sockaddr_in server_addr;
    char request[500];
    int bytes_sent, bytes_received;
    char response[1000];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Socket error");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(ip_addr);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connect error");
        close(sockfd);
        return;
    }

    sprintf(request, "GET / HTTP/1.1\r\nHost: colibri1.uat.link\r\n\r\n");

    bytes_sent = send(sockfd, request, strlen(request), 0);
    if (bytes_sent < 0) {
        perror("Send error");
        close(sockfd);
        return;
    }

    memset(response, 0, sizeof(response));
    bytes_received = recv(sockfd, response, sizeof(response) - 1, 0);
    if (bytes_received < 0) {
        perror("Receive error");
    } else {

        printf("Response:\n%s\n", response);
    }

    close(sockfd);
}
#endif
