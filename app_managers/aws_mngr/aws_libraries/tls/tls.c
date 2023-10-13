#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <netdb.h>

#include "tls.h"
#include "tls_error_capture_internal.h"
#include <errno.h>

#include "FreeRTOS.h"
#include "task.h"
#include "logs.h"
#include "tls_mbedtls.h"
#include "FreeRTOS.h"
#include "task.h"
#include "mem_helper.h"

#define TLS_MODULE  "_TLS"

#ifdef CONFIG_TLS_USING_MBEDTLS
#define _tls_create_ssl_handle              tls_create_mbedtls_handle
#define _tls_handshake                      tls_mbedtls_handshake
#define _tls_read                           tls_mbedtls_read
#define _tls_write                          tls_mbedtls_write
#define _tls_conn_delete                    tls_mbedtls_conn_delete
#define _tls_net_init                       tls_mbedtls_net_init
#define _tls_get_client_session             tls_mbedtls_get_client_session
#ifdef CONFIG_TLS_SERVER
#define _tls_server_session_create          tls_mbedtls_server_session_create
#define _tls_server_session_delete          tls_mbedtls_server_session_delete
#define _tls_server_session_ticket_ctx_init    tls_mbedtls_server_session_ticket_ctx_init
#define _tls_server_session_ticket_ctx_free    tls_mbedtls_server_session_ticket_ctx_free
#endif  /* CONFIG_TLS_SERVER */
#define _tls_get_bytes_avail                tls_mbedtls_get_bytes_avail
#define _tls_init_global_ca_store           tls_mbedtls_init_global_ca_store
#define _tls_set_global_ca_store            tls_mbedtls_set_global_ca_store                 /*!< Callback function for setting global CA store data for TLS/SSL */
#define _tls_get_global_ca_store            tls_mbedtls_get_global_ca_store
#define _tls_free_global_ca_store           tls_mbedtls_free_global_ca_store                /*!< Callback function for freeing global ca store for TLS/SSL */
#else
#error "No TLS stack configured"
#endif

ssize_t tls_conn_write(tls_t *tls, const void *data, size_t datalen)
{
    return _tls_write (tls, (char *)data, datalen);
}

ssize_t tls_conn_read(tls_t *tls, void  *data, size_t datalen)
{
	return _tls_read (tls, (char *)data, datalen);
}

static tls_err_t tls_create_ssl_handle(const char *hostname, size_t hostlen, const void *cfg, tls_t *tls)
{
    return _tls_create_ssl_handle(hostname, hostlen, cfg, tls);
}

static tls_err_t tls_handshake(tls_t *tls, const tls_cfg_t *cfg)
{
    return _tls_handshake(tls, cfg);
}

static ssize_t tcp_read(tls_t *tls, char *data, size_t datalen)
{
    return recv(tls->sockfd, data, datalen, 0);
}

static ssize_t tcp_write(tls_t *tls, const char *data, size_t datalen)
{
    return send(tls->sockfd, data, datalen, 0);
}

/**
 * @brief      Close the TLS connection and free any allocated resources.
 */
void tls_conn_delete(tls_t *tls)
{
    tls_conn_destroy(tls);
}

int tls_conn_destroy(tls_t *tls)
{
    if (tls != NULL) {
        int ret = 0;
        _tls_conn_delete(tls);
        if (tls->sockfd >= 0) {
            ret = close(tls->sockfd);
        }
        tls_internal_event_tracker_destroy(tls->error_handle);
        vPortFree(tls);
        return ret;
    }
    return -1; // invalid argument
}

tls_t *tls_init(void)
{
    tls_t *tls = (tls_t *)pvPortCalloc(1, sizeof(tls_t));
    if (!tls) {
        return NULL;
    }
    tls->error_handle = tls_internal_event_tracker_create();
    if (!tls->error_handle) {
        vPortFree(tls);
        return NULL;
    }
    _tls_net_init(tls);
    tls->sockfd = -1;
    return tls;
}

static tls_err_t tls_hostname_to_fd(const char *host, size_t hostlen, int port, struct sockaddr_storage *address, int* fd)
{
    struct addrinfo *address_info;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    char *use_host = strndup(host, hostlen);
    if (!use_host) {
        return TLS_ERR_NO_MEM;
    }

    DBG_LOG(TLS_MODULE, "host:%s: strlen %lu", use_host, (unsigned long)hostlen);
    int res = getaddrinfo(use_host, NULL, &hints, &address_info);
    if (res != 0 || address_info == NULL) {
        DBG_ERR(TLS_MODULE, "couldn't get hostname for :%s: "
                      "getaddrinfo() returns %d, addrinfo=%p", use_host, res, address_info);
        free(use_host);
        return TLS_ERR_CANNOT_RESOLVE_HOSTNAME;
    }
    free(use_host);
    *fd = socket(address_info->ai_family, address_info->ai_socktype, address_info->ai_protocol);
    if (*fd < 0) {
        DBG_ERR(TLS_MODULE, "Failed to create socket (family %d socktype %d protocol %d)", address_info->ai_family, address_info->ai_socktype, address_info->ai_protocol);
        freeaddrinfo(address_info);
        return TLS_ERR_CANNOT_CREATE_SOCKET;
    }

    if (address_info->ai_family == AF_INET) {
        struct sockaddr_in *p = (struct sockaddr_in *)address_info->ai_addr;
        p->sin_port = htons(port);
        DBG_LOG(TLS_MODULE, "[sock=%d] Resolved IPv4 address: %s", *fd, ipaddr_ntoa((const ip_addr_t*)&p->sin_addr.s_addr));
        memcpy(address, p, sizeof(struct sockaddr ));
    }
#if CONFIG_LWIP_IPV6
    else if (address_info->ai_family == AF_INET6) {
        struct sockaddr_in6 *p = (struct sockaddr_in6 *)address_info->ai_addr;
        p->sin6_port = htons(port);
        p->sin6_family = AF_INET6;
        DBG_LOG(TLS_MODULE, "[sock=%d] Resolved IPv6 address: %s", *fd, ip6addr_ntoa((const ip6_addr_t*)&p->sin6_addr));
        memcpy(address, p, sizeof(struct sockaddr_in6 ));
    }
#endif
    else {
        DBG_ERR(TLS_MODULE, "Unsupported protocol family %d", address_info->ai_family);
        close(*fd);
        freeaddrinfo(address_info);
        return TLS_ERR_UNSUPPORTED_PROTOCOL_FAMILY;
    }

    freeaddrinfo(address_info);
    return TLS_OK;
}

static void ms_to_timeval(int timeout_ms, struct timeval *tv)
{
    tv->tv_sec = timeout_ms / 1000;
    tv->tv_usec = (timeout_ms % 1000) * 1000;
}

static tls_err_t tls_set_socket_options(int fd, const tls_cfg_t *cfg)
{
    if (cfg) {
        if (cfg->timeout_ms >= 0) {
            struct timeval tv;
            ms_to_timeval(cfg->timeout_ms, &tv);
            if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) != 0) {
                DBG_ERR(TLS_MODULE, "Fail to setsockopt SO_RCVTIMEO");
                return TLS_ERR_SOCKET_SETOPT_FAILED;
            }
            if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) != 0) {
                DBG_ERR(TLS_MODULE, "Fail to setsockopt SO_SNDTIMEO");
                return TLS_ERR_SOCKET_SETOPT_FAILED;
            }
        }
        if (cfg->keep_alive_cfg && cfg->keep_alive_cfg->keep_alive_enable) {
            int keep_alive_enable = 1;
            int keep_alive_idle = cfg->keep_alive_cfg->keep_alive_idle;
            int keep_alive_interval = cfg->keep_alive_cfg->keep_alive_interval;
            int keep_alive_count = cfg->keep_alive_cfg->keep_alive_count;

            DBG_LOG(TLS_MODULE, "Enable TCP keep alive. idle: %d, interval: %d, count: %d", keep_alive_idle, keep_alive_interval, keep_alive_count);
            if (setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &keep_alive_enable, sizeof(keep_alive_enable)) != 0) {
                DBG_ERR(TLS_MODULE, "Fail to setsockopt SO_KEEPALIVE");
                return TLS_ERR_SOCKET_SETOPT_FAILED;
            }
            if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &keep_alive_idle, sizeof(keep_alive_idle)) != 0) {
                DBG_ERR(TLS_MODULE, "Fail to setsockopt TCP_KEEPIDLE");
                return TLS_ERR_SOCKET_SETOPT_FAILED;
            }
            if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &keep_alive_interval, sizeof(keep_alive_interval)) != 0) {
                DBG_ERR(TLS_MODULE, "Fail to setsockopt TCP_KEEPINTVL");
                return TLS_ERR_SOCKET_SETOPT_FAILED;
            }
            if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &keep_alive_count, sizeof(keep_alive_count)) != 0) {
                DBG_ERR(TLS_MODULE, "Fail to setsockopt TCP_KEEPCNT");
                return TLS_ERR_SOCKET_SETOPT_FAILED;
            }
        }
        if (cfg->if_name) {
            if (cfg->if_name->ifr_name[0] != 0) {
                DBG_LOG(TLS_MODULE, "Bind [sock=%d] to interface %s", fd, cfg->if_name->ifr_name);
                if (setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE,  cfg->if_name, sizeof(struct ifreq)) != 0) {
                    DBG_ERR(TLS_MODULE, "Bind [sock=%d] to interface %s fail", fd, cfg->if_name->ifr_name);
                    return TLS_ERR_SOCKET_SETOPT_FAILED;
                }
            }
        }
    }
    return TLS_OK;
}

static tls_err_t tls_set_socket_non_blocking(int fd, bool non_blocking)
{
    int flags;
    if ((flags = lfcntl(fd, F_GETFL, 0)) < 0) {
        DBG_ERR(TLS_MODULE, "[sock=%d] get file flags error: %s", fd, strerror(errno));
        return TLS_ERR_SOCKET_SETOPT_FAILED;
    }

    int temp_data = 1; //= O_NONBLOCK;

    if (non_blocking) {
        flags |= temp_data; //O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }

//    if (non_blocking) {
//        flags |= O_NONBLOCK;
//    } else {
//        flags &= ~O_NONBLOCK;
//    }

    if (lfcntl(fd, F_SETFL, flags) < 0) {
        DBG_ERR(TLS_MODULE, "[sock=%d] set blocking/nonblocking error: %s", fd, strerror(errno));
        return TLS_ERR_SOCKET_SETOPT_FAILED;
    }
    return TLS_OK;
}

static inline tls_err_t tcp_connect(const char *host, int hostlen, int port, const tls_cfg_t *cfg, tls_error_handle_t error_handle, int *sockfd)
{
    struct sockaddr_storage address;
    int fd;
    tls_err_t ret = tls_hostname_to_fd(host, hostlen, port, &address, &fd);
    if (ret != TLS_OK) {
        TLS_INT_EVENT_TRACKER_CAPTURE(error_handle, TLS_ERR_TYPE_SYSTEM, errno);
        return ret;
    }

    // Set timeout options, keep-alive options and bind device options if configured
    ret = tls_set_socket_options(fd, cfg);
    if (ret != TLS_OK) {
        goto err;
    }

    // Set to non block before connecting to better control connection timeout
    ret = tls_set_socket_non_blocking(fd, true);
    if (ret != TLS_OK) {
        goto err;
    }

    ret = TLS_ERR_FAILED_CONNECT_TO_HOST;
    DBG_LOG(TLS_MODULE, "[sock=%d] Connecting to server. HOST: %s, Port: %d", fd, host, port);
    if (connect(fd, (struct sockaddr *)&address, sizeof(struct sockaddr)) < 0) {
        if (errno == EINPROGRESS) {
            fd_set fdset;
            struct timeval tv = { .tv_usec = 0, .tv_sec = 10 }; // Default connection timeout is 10 s

            if (cfg && cfg->non_block) {
                // Non-blocking mode -> just return successfully at this stage
                *sockfd = fd;
                return TLS_OK;
            }

            if ( cfg && cfg->timeout_ms > 0 ) {
                ms_to_timeval(cfg->timeout_ms, &tv);
            }
            FD_ZERO(&fdset);
            FD_SET(fd, &fdset);

            int res = select(fd+1, NULL, &fdset, NULL, &tv);
            if (res < 0) {
                DBG_ERR(TLS_MODULE, "[sock=%d] select() error: %s", fd, strerror(errno));
                TLS_INT_EVENT_TRACKER_CAPTURE(error_handle, TLS_ERR_TYPE_SYSTEM, errno);
                goto err;
            }
            else if (res == 0) {
                DBG_ERR(TLS_MODULE, "[sock=%d] select() timeout", fd);
                ret = TLS_ERR_CONNECTION_TIMEOUT;
                goto err;
            } else {
                int sockerr;
                socklen_t len = (socklen_t)sizeof(int);

                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (void*)(&sockerr), &len) < 0) {
                    DBG_ERR(TLS_MODULE, "[sock=%d] getsockopt() error: %s", fd, strerror(errno));
                    ret = TLS_ERR_SOCKET_SETOPT_FAILED;
                    goto err;
                }
                else if (sockerr) {
                    TLS_INT_EVENT_TRACKER_CAPTURE(error_handle, TLS_ERR_TYPE_SYSTEM, sockerr);
                    DBG_ERR(TLS_MODULE, "[sock=%d] delayed connect error: %s", fd, strerror(sockerr));
                    goto err;
                }
            }
        } else {
            DBG_ERR(TLS_MODULE, "[sock=%d] connect() error: %s", fd, strerror(errno));
            goto err;
        }
    }

    if (cfg && cfg->non_block == false) {
        // reset back to blocking mode (unless non_block configured)
        ret = tls_set_socket_non_blocking(fd, false);
        if (ret != TLS_OK) {
            goto err;
        }
    }

    *sockfd = fd;
    return TLS_OK;

err:
    close(fd);
    return ret;
}

static int tls_low_level_conn(const char *hostname, int hostlen, int port, const tls_cfg_t *cfg, tls_t *tls)
{
    if (!tls) {
        DBG_ERR(TLS_MODULE, "empty tls parameter");
        return -1;
    }
    tls_err_t tls_ret;
    /* These states are used to keep a tab on connection progress in case of non-blocking connect,
    and in case of blocking connect these cases will get executed one after the other */
    switch (tls->conn_state) {
    case TLS_INIT:
        tls->sockfd = -1;
        if (cfg != NULL && cfg->is_plain_tcp == false) {
            _tls_net_init(tls);
            tls->is_tls = true;
        }
        if ((tls_ret = tcp_connect(hostname, hostlen, port, cfg, tls->error_handle, &tls->sockfd)) != TLS_OK) {
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE, tls_ret);
            return -1;
        }
        if (tls->is_tls == false) {
            tls->read = tcp_read;
            tls->write = tcp_write;
            DBG_LOG(TLS_MODULE, "non-tls connection established");
            return 1;
        }
        if (cfg && cfg->non_block) {
            FD_ZERO(&tls->rset);
            FD_SET(tls->sockfd, &tls->rset);
            tls->wset = tls->rset;
        }
        tls->conn_state = TLS_CONNECTING;
    /* falls through */
    case TLS_CONNECTING:
        if (cfg && cfg->non_block) {
            DBG_LOG(TLS_MODULE, "connecting...");
            struct timeval tv;
            ms_to_timeval(cfg->timeout_ms, &tv);

            /* In case of non-blocking I/O, we use the select() API to check whether
               connection has been established or not*/
            if (select(tls->sockfd + 1, &tls->rset, &tls->wset, NULL,
                       cfg->timeout_ms>0 ? &tv : NULL) == 0) {
                DBG_LOG(TLS_MODULE, "select() timed out");
                return 0;
            }
            if (FD_ISSET(tls->sockfd, &tls->rset) || FD_ISSET(tls->sockfd, &tls->wset)) {
                int error;
                socklen_t len = sizeof(error);
                /* pending error check */
                if (getsockopt(tls->sockfd, SOL_SOCKET, SO_ERROR, &error, &len) < 0) {
                    DBG_LOG(TLS_MODULE, "Non blocking connect failed");
                    TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_SYSTEM, errno);
                    TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE, TLS_ERR_SOCKET_SETOPT_FAILED);
                    tls->conn_state = TLS_FAIL;
                    return -1;
                }
            }
        }
        /* By now, the connection has been established */
        tls_ret = tls_create_ssl_handle(hostname, hostlen, cfg, tls);
        if (tls_ret != TLS_OK) {
            DBG_ERR(TLS_MODULE, "create_ssl_handle failed");
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE, tls_ret);
            tls->conn_state = TLS_FAIL;
            return -1;
        }
        tls->read = _tls_read;
        tls->write = _tls_write;
        tls->conn_state = TLS_HANDSHAKE;
    /* falls through */
    case TLS_HANDSHAKE:
        DBG_LOG(TLS_MODULE, "handshake in progress...");
        return tls_handshake(tls, cfg);
        break;
    case TLS_CONN_FAIL:
        DBG_ERR(TLS_MODULE, "failed to open a new connection");;
        break;
    default:
        DBG_ERR(TLS_MODULE, "invalid tls state");
        break;
    }
    return -1;
}

/**
 * @brief Create a new plain TCP connection
 */
tls_err_t tls_plain_tcp_connect(const char *host, int hostlen, int port, const tls_cfg_t *cfg, tls_error_handle_t error_handle, int *sockfd)
{
    if (sockfd == NULL || error_handle == NULL) {
        return TLS_ERR_INVALID_ARG;
    }
    return tcp_connect(host, hostlen, port, cfg, error_handle, sockfd);
}

/**
 * @brief      Create a new TLS/SSL connection
 */
tls_t *tls_conn_new(const char *hostname, int hostlen, int port, const tls_cfg_t *cfg)
{
    tls_t *tls = tls_init();
    if (!tls) {
        return NULL;
    }
    /* tls_conn_new() API establishes connection in a blocking manner thus this loop ensures that tls_conn_new()
       API returns only after connection is established unless there is an error*/
    size_t start = xTaskGetTickCount();
    while (1) {
        int ret = tls_low_level_conn(hostname, hostlen, port, cfg, tls);
        if (ret == 1) {
            return tls;
        } else if (ret == -1) {
            tls_conn_delete(tls);
            DBG_ERR(TLS_MODULE, "Failed to open new connection");
            return NULL;
        } else if (ret == 0 && cfg->timeout_ms >= 0) {
            size_t timeout_ticks = pdMS_TO_TICKS(cfg->timeout_ms);
            uint32_t expired = xTaskGetTickCount() - start;
            if (expired >= timeout_ticks) {
                tls_conn_delete(tls);
                DBG_ERR(TLS_MODULE, "Failed to open new connection in specified timeout");
                return NULL;
            }
        }
    }
    return NULL;
}

int tls_conn_new_sync(const char *hostname, int hostlen, int port, const tls_cfg_t *cfg, tls_t *tls)
{
    /* tls_conn_new_sync() is a sync alternative to tls_conn_new_async() with symmetric function prototype
    it is an alternative to tls_conn_new() which is left for compatibility reasons */
    size_t start = xTaskGetTickCount();
    while (1) {
        int ret = tls_low_level_conn(hostname, hostlen, port, cfg, tls);
        if (ret == 1) {
            return ret;
        } else if (ret == -1) {
            DBG_ERR(TLS_MODULE, "Failed to open new connection");
            return -1;
        } else if (ret == 0 && cfg->timeout_ms >= 0) {
            size_t timeout_ticks = cfg->timeout_ms;//pdMS_TO_TICKS(cfg->timeout_ms);
            uint32_t expired = xTaskGetTickCount() - start;
            if (expired >= timeout_ticks) {
            	DBG_ERR(TLS_MODULE, "Failed to open new connection in specified timeout");
                TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE, TLS_ERR_CONNECTION_TIMEOUT);
                return 0;
            }
        }
    }
    return 0;
}

/*
 * @brief      Create a new TLS/SSL non-blocking connection
 */
int tls_conn_new_async(const char *hostname, int hostlen, int port, const tls_cfg_t *cfg, tls_t *tls)
{
    return tls_low_level_conn(hostname, hostlen, port, cfg, tls);
}

#ifdef CONFIG_TLS_USING_MBEDTLS

mbedtls_x509_crt *tls_get_global_ca_store(void)
{
    return _tls_get_global_ca_store();
}

#endif /* CONFIG_TLS_USING_MBEDTLS */

#ifdef CONFIG_TLS_CLIENT_SESSION_TICKETS
tls_client_session_t *tls_get_client_session(tls_t *tls)
{
    return _tls_get_client_session(tls);
}
#endif /* CONFIG_TLS_CLIENT_SESSION_TICKETS */


#ifdef CONFIG_TLS_SERVER
tls_err_t tls_cfg_server_session_tickets_init(tls_cfg_server_t *cfg)
{
#if defined(CONFIG_TLS_SERVER_SESSION_TICKETS)
    if (!cfg || cfg->ticket_ctx) {
        return TLS_ERR_INVALID_ARG;
    }
    cfg->ticket_ctx = pvPortCalloc(1, sizeof(tls_server_session_ticket_ctx_t));
    if (!cfg->ticket_ctx) {
        return TLS_ERR_NO_MEM;
    }
    tls_err_t ret =  _tls_server_session_ticket_ctx_init(cfg->ticket_ctx);
    if (ret != TLS_OK) {
        vPortFree(cfg->ticket_ctx);
    }
    return ret;
#else
    return TLS_ERR_NOT_SUPPORTED;
#endif
}

void tls_cfg_server_session_tickets_free(tls_cfg_server_t *cfg)
{
#if defined(CONFIG_TLS_SERVER_SESSION_TICKETS)
    if (cfg && cfg->ticket_ctx) {
        _tls_server_session_ticket_ctx_free(cfg->ticket_ctx);
    }
#endif
}

/**
 * @brief      Create a server side TLS/SSL connection
 */
int tls_server_session_create(tls_cfg_server_t *cfg, int sockfd, tls_t *tls)
{
    return _tls_server_session_create(cfg, sockfd, tls);
}
/**
 * @brief      Close the server side TLS/SSL connection and free any allocated resources.
 */
void tls_server_session_delete(tls_t *tls)
{
    return _tls_server_session_delete(tls);
}
#endif /* CONFIG_TLS_SERVER */

ssize_t tls_get_bytes_avail(tls_t *tls)
{
    return _tls_get_bytes_avail(tls);
}

tls_err_t tls_get_conn_sockfd(tls_t *tls, int *sockfd)
{
    if (!tls || !sockfd) {
        DBG_ERR(TLS_MODULE, "Invalid arguments passed");
        return TLS_ERR_INVALID_ARG;
    }
    *sockfd = tls->sockfd;
    return TLS_OK;
}

tls_err_t tls_get_and_clear_last_error(tls_error_handle_t h, int *tls_code, int *tls_flags)
{
    if (!h) {
        return TLS_ERR_INVALID_STATE;
    }
    tls_err_t last_err = h->last_error;
    if (tls_code) {
        *tls_code = h->tls_error_code;
    }
    if (tls_flags) {
        *tls_flags = h->tls_flags;
    }
    memset(h, 0, sizeof(tls_last_error_t));
    return last_err;
}

tls_err_t tls_init_global_ca_store(void)
{
    return _tls_init_global_ca_store();
}

tls_err_t tls_set_global_ca_store(const unsigned char *cacert_pem_buf, const unsigned int cacert_pem_bytes)
{
    return _tls_set_global_ca_store(cacert_pem_buf, cacert_pem_bytes);
}

void tls_free_global_ca_store(void)
{
    return _tls_free_global_ca_store();
}
