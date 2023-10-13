#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include "tls_mbedtls.h"
#include "tls_error_capture_internal.h"
#include <errno.h>
#include "logs.h"

#define MBEDTLS_TLS_MODULE "MTLS"

#ifdef CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
#include "tls_crt_bundle.h"
#endif

static mbedtls_x509_crt *global_cacert = NULL;

/* This function shall return the error message when appropriate log level has been set, otherwise this function shall do nothing */
static void tls_mbedtls_print_error_msg(int error)
{
#if (CONFIG_LOG_DEFAULT_LEVEL_DEBUG || CONFIG_LOG_DEFAULT_LEVEL_VERBOSE)
    static char error_buf[100];
    mbedtls_strerror(error, error_buf, sizeof(error_buf));
    DBG_LOG(MBEDTLS_TLS_MODULE, "(%04X): %s", error, error_buf);
#endif
}

typedef struct tls_pki_t {
    mbedtls_x509_crt *public_cert;
    mbedtls_pk_context *pk_key;
    const unsigned char *publiccert_pem_buf;
    unsigned int publiccert_pem_bytes;
    const unsigned char *privkey_pem_buf;
    unsigned int privkey_pem_bytes;
    const unsigned char *privkey_password;
    unsigned int privkey_password_len;
} tls_pki_t;

tls_err_t tls_create_mbedtls_handle(const char *hostname, size_t hostlen, const void *cfg, tls_t *tls)
{
    assert(cfg != NULL);
    assert(tls != NULL);
    int ret;
    tls_err_t tls_ret = TLS_FAIL;
    tls->server_fd.fd = tls->sockfd;
    mbedtls_ssl_init(&tls->ssl);
    mbedtls_ctr_drbg_init(&tls->ctr_drbg);
    mbedtls_ssl_config_init(&tls->conf);
    mbedtls_entropy_init(&tls->entropy);

    if (tls->role == TLS_CLIENT) {
        tls_ret = set_client_config(hostname, hostlen, (tls_cfg_t *)cfg, tls);
        if (tls_ret != TLS_OK) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "Failed to set client configurations, returned [0x%04X] (%s)", tls_ret );
            goto exit;
        }
    } else if (tls->role == TLS_SERVER) {
#ifdef CONFIG_TLS_SERVER
        tls_ret = set_server_config((tls_cfg_server_t *) cfg, tls);
        if (tls_ret != 0) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "Failed to set server configurations, returned [0x%04X] (%s)", tls_ret, err_to_name(tls_ret));
            goto exit;
        }
#else
            DBG_ERR(MBEDTLS_TLS_MODULE, "TLS_SERVER Not enabled in Kconfig");
            goto exit;
#endif
    }

    if ((ret = mbedtls_ctr_drbg_seed(&tls->ctr_drbg,
                                     mbedtls_entropy_func, &tls->entropy, NULL, 0)) != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ctr_drbg_seed returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
        tls_ret = TLS_ERR_MBEDTLS_CTR_DRBG_SEED_FAILED;
        goto exit;
    }

    mbedtls_ssl_conf_rng(&tls->conf, mbedtls_ctr_drbg_random, &tls->ctr_drbg);

#ifdef CONFIG_MBEDTLS_DEBUG
    mbedtls_enable_debug_log(&tls->conf, CONFIG_MBEDTLS_DEBUG_LEVEL);
#endif

    if ((ret = mbedtls_ssl_setup(&tls->ssl, &tls->conf)) != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_setup returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
        tls_ret = TLS_ERR_MBEDTLS_SSL_SETUP_FAILED;
        goto exit;
    }
    mbedtls_ssl_set_bio(&tls->ssl, &tls->server_fd, mbedtls_net_send, mbedtls_net_recv, NULL);

    return TLS_OK;

exit:
    tls_mbedtls_cleanup(tls);
    return tls_ret;

}

#ifdef CONFIG_TLS_CLIENT_SESSION_TICKETS
tls_client_session_t *tls_mbedtls_get_client_session(tls_t *tls)
{
    if (tls == NULL) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "tls session context cannot be NULL");
        return NULL;
    }

    tls_client_session_t *client_session = (tls_client_session_t*)calloc(1, sizeof(tls_client_session_t));
    if (client_session == NULL) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "Failed to allocate memory for client session ctx");
        return NULL;
    }

    int ret = mbedtls_ssl_get_session(&tls->ssl, &(client_session->saved_session));
    if (ret != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "Error in obtaining the client ssl session");
        tls_mbedtls_print_error_msg(ret);
        free(client_session);
        return NULL;
    }

    return client_session;
}
#endif /* CONFIG_TLS_CLIENT_SESSION_TICKETS */

int tls_mbedtls_handshake(tls_t *tls, const tls_cfg_t *cfg)
{
    int ret;
#ifdef CONFIG_TLS_CLIENT_SESSION_TICKETS
    if (cfg->client_session != NULL) {
        DBG_LOG(MBEDTLS_TLS_MODULE, "Reusing the already saved client session context");
        if ((ret = mbedtls_ssl_set_session(&tls->ssl, &(cfg->client_session->saved_session))) != 0 ) {
            DBG_ERR(MBEDTLS_TLS_MODULE, " mbedtls_ssl_conf_session returned -0x%04X", -ret);
            return -1;
        }
    }
#endif
    ret = mbedtls_ssl_handshake(&tls->ssl);
    if (ret == 0) {
        tls->conn_state = TLS_CONN_DONE;
        return 1;
    } else {
        if (ret != TLS_ERR_SSL_WANT_READ && ret != TLS_ERR_SSL_WANT_WRITE) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_handshake returned -0x%04X", -ret);
            tls_mbedtls_print_error_msg(ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE, TLS_ERR_MBEDTLS_SSL_HANDSHAKE_FAILED);
            if (cfg->cacert_buf != NULL || cfg->use_global_ca_store == true) {
                /* This is to check whether handshake failed due to invalid certificate*/
            	tls_mbedtls_verify_certificate(tls);
            }
            tls->conn_state = TLS_FAIL;
            return -1;
        }
        /* Irrespective of blocking or non-blocking I/O, we return on getting TLS_ERR_SSL_WANT_READ
        or TLS_ERR_SSL_WANT_WRITE during handshake */
        return 0;
    }
}

ssize_t tls_mbedtls_read(tls_t *tls, char *data, size_t datalen)
{

    ssize_t ret = mbedtls_ssl_read(&tls->ssl, (unsigned char *)data, datalen);
    if (ret < 0) {
        if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) {
            return 0;
        }
        if (ret != TLS_ERR_SSL_WANT_READ  && ret != TLS_ERR_SSL_WANT_WRITE) {
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            DBG_ERR(MBEDTLS_TLS_MODULE, "read error :-0x%04X:", -ret);
            tls_mbedtls_print_error_msg(ret);
        }
    }
    return ret;
}

ssize_t tls_mbedtls_write(tls_t *tls, const char *data, size_t datalen)
{
    size_t written = 0;
    size_t write_len = datalen;
    while (written < datalen) {
        if (write_len > MBEDTLS_SSL_OUT_CONTENT_LEN) {
            write_len = MBEDTLS_SSL_OUT_CONTENT_LEN;
        }
        if (datalen > MBEDTLS_SSL_OUT_CONTENT_LEN) {
            DBG_LOG(MBEDTLS_TLS_MODULE, "Fragmenting data of excessive size :%d, offset: %d, size %d", datalen, written, write_len);
        }
        ssize_t ret = mbedtls_ssl_write(&tls->ssl, (unsigned char*) data + written, write_len);
        if (ret <= 0) {
            if (ret != TLS_ERR_SSL_WANT_READ  && ret != TLS_ERR_SSL_WANT_WRITE && ret != 0) {
                TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle,TLS_ERR_TYPE_MBEDTLS, -ret);
                TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE, TLS_ERR_MBEDTLS_SSL_WRITE_FAILED);
                DBG_ERR(MBEDTLS_TLS_MODULE, "write error :-0x%04X:", -ret);
                tls_mbedtls_print_error_msg(ret);
                return ret;
            } else {
                // Exiting the tls-write process as less than desired datalen are writable
                DBG_LOG(MBEDTLS_TLS_MODULE, "mbedtls_ssl_write() returned -0x%04X, already written %d, exitting...", -ret, written);
                tls_mbedtls_print_error_msg(ret);
                return (written > 0) ? written : ret;
            }
        }
        written += ret;
        write_len = datalen - written;
    }
    return written;
}

void tls_mbedtls_conn_delete(tls_t *tls)
{
    if (tls != NULL) {
        tls_mbedtls_cleanup(tls);
        if (tls->is_tls) {
            mbedtls_net_free(&tls->server_fd);
            tls->sockfd = tls->server_fd.fd;
        }
    }
}

void tls_mbedtls_verify_certificate(tls_t *tls)
{
    int flags;

    if ((flags = mbedtls_ssl_get_verify_result(&tls->ssl)) != 0) {
        DBG_LOG(MBEDTLS_TLS_MODULE, "Failed to verify peer certificate!");
        TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS_CERT_FLAGS, flags);
#if (CONFIG_LOG_DEFAULT_LEVEL > CONFIG_LOG_DEFAULT_LEVEL_DEBUG)
        char buf[100];
        bzero(buf, sizeof(buf));
        mbedtls_x509_crt_verify_info(buf, sizeof(buf), "  ! ", flags);
        DBG_LOG(MBEDTLS_TLS_MODULE, "verification info: %s", buf);
#endif
    } else {
        DBG_LOG(MBEDTLS_TLS_MODULE, "Certificate verified.");
    }
}

ssize_t tls_mbedtls_get_bytes_avail(tls_t *tls)
{
    if (!tls) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "empty arg passed to tls_get_bytes_avail()");
        return TLS_FAIL;
    }
    return mbedtls_ssl_get_bytes_avail(&tls->ssl);
}

void tls_mbedtls_cleanup(tls_t *tls)
{
    if (!tls) {
        return;
    }
    if (tls->cacert_ptr != global_cacert) {
        mbedtls_x509_crt_free(tls->cacert_ptr);
    }
    tls->cacert_ptr = NULL;
#ifdef CONFIG_TLS_SERVER
    mbedtls_x509_crt_free(&tls->servercert);
    mbedtls_pk_free(&tls->serverkey);
#endif
    mbedtls_x509_crt_free(&tls->cacert);
    mbedtls_x509_crt_free(&tls->clientcert);
    mbedtls_pk_free(&tls->clientkey);
    mbedtls_entropy_free(&tls->entropy);
    mbedtls_ssl_config_free(&tls->conf);
    mbedtls_ctr_drbg_free(&tls->ctr_drbg);
    mbedtls_ssl_free(&tls->ssl);
#ifdef CONFIG_TLS_USE_SECURE_ELEMENT
    atcab_release();
#endif
}

static tls_err_t set_ca_cert(tls_t *tls, const unsigned char *cacert, size_t cacert_len)
{
    assert(tls);
    tls->cacert_ptr = &tls->cacert;
    mbedtls_x509_crt_init(tls->cacert_ptr);
    int ret = mbedtls_x509_crt_parse(tls->cacert_ptr, cacert, cacert_len);
    if (ret < 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_x509_crt_parse returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
        return TLS_ERR_MBEDTLS_X509_CRT_PARSE_FAILED;
    }
    if (ret > 0) {
        /* This will happen if the CA chain contains one or more invalid certs, going ahead as the hadshake
         * may still succeed if the other certificates in the CA chain are enough for the authentication */
        DBG_WRN(MBEDTLS_TLS_MODULE, "mbedtls_x509_crt_parse was partly successful. No. of failed certificates: %d", ret);
    }
    mbedtls_ssl_conf_authmode(&tls->conf, MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&tls->conf, tls->cacert_ptr, NULL);
    return TLS_OK;
}

static tls_err_t set_pki_context(tls_t *tls, const tls_pki_t *pki)
{
    assert(tls);
    assert(pki);
    int ret;

    if (pki->publiccert_pem_buf != NULL &&
        pki->public_cert != NULL &&
        pki->pk_key != NULL) {

        mbedtls_x509_crt_init(pki->public_cert);
        mbedtls_pk_init(pki->pk_key);

        ret = mbedtls_x509_crt_parse(pki->public_cert, pki->publiccert_pem_buf, pki->publiccert_pem_bytes);
        if (ret < 0) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_x509_crt_parse returned -0x%04X", -ret);
            tls_mbedtls_print_error_msg(ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            return TLS_ERR_MBEDTLS_X509_CRT_PARSE_FAILED;
        }

        if (pki->privkey_pem_buf != NULL) {
            ret = mbedtls_pk_parse_key(pki->pk_key, pki->privkey_pem_buf, pki->privkey_pem_bytes,
                                       pki->privkey_password, pki->privkey_password_len);
        } else {
            return TLS_ERR_INVALID_ARG;
        }

        if (ret < 0) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_pk_parse_keyfile returned -0x%04X", -ret);
            tls_mbedtls_print_error_msg(ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            return TLS_ERR_MBEDTLS_PK_PARSE_KEY_FAILED;
        }

        ret = mbedtls_ssl_conf_own_cert(&tls->conf, pki->public_cert, pki->pk_key);
        if (ret < 0) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_conf_own_cert returned -0x%04X", -ret);
            tls_mbedtls_print_error_msg(ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            return TLS_ERR_MBEDTLS_SSL_CONF_OWN_CERT_FAILED;
        }
    } else {
        return TLS_ERR_INVALID_ARG;
    }
    return TLS_OK;
}

static tls_err_t set_global_ca_store(tls_t *tls)
{
    assert(tls);
    if (global_cacert == NULL) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "global_cacert is NULL");
        return TLS_ERR_INVALID_STATE;
    }
    tls->cacert_ptr = global_cacert;
    mbedtls_ssl_conf_authmode(&tls->conf, MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&tls->conf, tls->cacert_ptr, NULL);
    return TLS_OK;
}

#ifdef CONFIG_TLS_SERVER
#ifdef CONFIG_TLS_SERVER_SESSION_TICKETS
int tls_mbedtls_server_session_ticket_write(void *p_ticket, const mbedtls_ssl_session *session, unsigned char *start, const unsigned char *end, size_t *tlen, uint32_t *lifetime)
{
    int ret = mbedtls_ssl_ticket_write(p_ticket, session, start, end, tlen, lifetime);
#ifndef NDEBUG
    if (ret != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "Writing session ticket resulted in error code -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
    }
#endif
    return ret;
}

int tls_mbedtls_server_session_ticket_parse(void *p_ticket, mbedtls_ssl_session *session, unsigned char *buf, size_t len)
{
    int ret = mbedtls_ssl_ticket_parse(p_ticket, session, buf, len);
#ifndef NDEBUG
    if (ret != 0) {
        DBG_LOG(MBEDTLS_TLS_MODULE, "Parsing session ticket resulted in error code -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
    }
#endif
    return ret;
}

tls_err_t tls_mbedtls_server_session_ticket_ctx_init(tls_server_session_ticket_ctx_t *ctx)
{
    if (!ctx) {
        return TLS_ERR_INVALID_ARG;
    }
    mbedtls_ctr_drbg_init(&ctx->ctr_drbg);
    mbedtls_entropy_init(&ctx->entropy);
    mbedtls_ssl_ticket_init(&ctx->ticket_ctx);
    int ret;
    tls_err_t tls_ret;
    if ((ret = mbedtls_ctr_drbg_seed(&ctx->ctr_drbg,
                    mbedtls_entropy_func, &ctx->entropy, NULL, 0)) != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ctr_drbg_seed returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        tls_ret = TLS_ERR_MBEDTLS_CTR_DRBG_SEED_FAILED;
        goto exit;
    }

    if((ret = mbedtls_ssl_ticket_setup(&ctx->ticket_ctx,
                    mbedtls_ctr_drbg_random, &ctx->ctr_drbg,
                    MBEDTLS_CIPHER_AES_256_GCM,
                    CONFIG_TLS_SERVER_SESSION_TICKET_TIMEOUT)) != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_ticket_setup returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        tls_ret = TLS_ERR_MBEDTLS_SSL_TICKET_SETUP_FAILED;
        goto exit;
    }
    return TLS_OK;
exit:
    tls_mbedtls_server_session_ticket_ctx_free(ctx);
    return tls_ret;
}

void tls_mbedtls_server_session_ticket_ctx_free(tls_server_session_ticket_ctx_t *ctx)
{
    if (ctx) {
        mbedtls_ssl_ticket_free(&ctx->ticket_ctx);
        mbedtls_ctr_drbg_init(&ctx->ctr_drbg);
        mbedtls_entropy_free(&ctx->entropy);
    }
}
#endif

tls_err_t set_server_config(tls_cfg_server_t *cfg, tls_t *tls)
{
    assert(cfg != NULL);
    assert(tls != NULL);
    int ret;
    tls_err_t tls_ret;
    if ((ret = mbedtls_ssl_config_defaults(&tls->conf,
                    MBEDTLS_SSL_IS_SERVER,
                    MBEDTLS_SSL_TRANSPORT_STREAM,
                    MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_config_defaults returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
        return TLS_ERR_MBEDTLS_SSL_CONFIG_DEFAULTS_FAILED;
    }

#ifdef CONFIG_MBEDTLS_SSL_ALPN
    if (cfg->alpn_protos) {
        mbedtls_ssl_conf_alpn_protocols(&tls->conf, cfg->alpn_protos);
    }
#endif

    if (cfg->cacert_buf != NULL) {
        tls_ret = set_ca_cert(tls, cfg->cacert_buf, cfg->cacert_bytes);
        if (tls_ret != TLS_OK) {
            return tls_ret;
        }
    } else {
        mbedtls_ssl_conf_authmode(&tls->conf, MBEDTLS_SSL_VERIFY_OPTIONAL);
    }

    if (cfg->servercert_buf != NULL && cfg->serverkey_buf != NULL) {
        tls_pki_t pki = {
            .public_cert = &tls->servercert,
            .pk_key = &tls->serverkey,
            .publiccert_pem_buf = cfg->servercert_buf,
            .publiccert_pem_bytes = cfg->servercert_bytes,
            .privkey_pem_buf = cfg->serverkey_buf,
            .privkey_pem_bytes = cfg->serverkey_bytes,
            .privkey_password = cfg->serverkey_password,
            .privkey_password_len = cfg->serverkey_password_len,
        };
        tls_ret = set_pki_context(tls, &pki);
        if (tls_ret != TLS_OK) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "Failed to set server pki context");
            return tls_ret;
        }
    } else {
        DBG_ERR(MBEDTLS_TLS_MODULE, "Missing server certificate and/or key");
        return TLS_ERR_INVALID_STATE;
    }

#ifdef CONFIG_TLS_SERVER_SESSION_TICKETS
    if (cfg->ticket_ctx) {
        DBG_LOG(MBEDTLS_TLS_MODULE, "Enabling server-side tls session ticket support");

        mbedtls_ssl_conf_session_tickets_cb( &tls->conf,
                tls_mbedtls_server_session_ticket_write,
                tls_mbedtls_server_session_ticket_parse,
                &cfg->ticket_ctx->ticket_ctx );
    }
#endif

    return TLS_OK;
}
#endif /* ! CONFIG_TLS_SERVER */

tls_err_t set_client_config(const char *hostname, size_t hostlen, tls_cfg_t *cfg, tls_t *tls)
{
    assert(cfg != NULL);
    assert(tls != NULL);
    int ret;
    if (!cfg->skip_common_name) {
        char *use_host = NULL;
        if (cfg->common_name != NULL) {
            use_host = strndup(cfg->common_name, strlen(cfg->common_name));
        } else {
            use_host = strndup(hostname, hostlen);
        }

        if (use_host == NULL) {
            return TLS_ERR_NO_MEM;
        }
        /* Hostname set here should match CN in server certificate */
        if ((ret = mbedtls_ssl_set_hostname(&tls->ssl, use_host)) != 0) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_set_hostname returned -0x%04X", -ret);
            tls_mbedtls_print_error_msg(ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            free(use_host);
            return TLS_ERR_MBEDTLS_SSL_SET_HOSTNAME_FAILED;
        }
        free(use_host);
    }

    if ((ret = mbedtls_ssl_config_defaults(&tls->conf,
                                           MBEDTLS_SSL_IS_CLIENT,
                                           MBEDTLS_SSL_TRANSPORT_STREAM,
                                           MBEDTLS_SSL_PRESET_DEFAULT)) != 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_config_defaults returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
        return TLS_ERR_MBEDTLS_SSL_CONFIG_DEFAULTS_FAILED;
    }

#ifdef CONFIG_MBEDTLS_SSL_RENEGOTIATION
    mbedtls_ssl_conf_renegotiation(&tls->conf, MBEDTLS_SSL_RENEGOTIATION_ENABLED);
#endif

    if (cfg->alpn_protos) {
#ifdef CONFIG_MBEDTLS_SSL_ALPN
        if ((ret = mbedtls_ssl_conf_alpn_protocols(&tls->conf, cfg->alpn_protos)) != 0) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_conf_alpn_protocols returned -0x%04X", -ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            tls_mbedtls_print_error_msg(ret);
            return TLS_ERR_MBEDTLS_SSL_CONF_ALPN_PROTOCOLS_FAILED;
        }
#else
        DBG_ERR(MBEDTLS_TLS_MODULE, "alpn_protos configured but not enabled in menuconfig: Please enable MBEDTLS_SSL_ALPN option");
        return TLS_ERR_INVALID_STATE;
#endif
    }

#ifdef CONFIG_TLS_CLIENT_SESSION_TICKETS
    DBG_LOG(MBEDTLS_TLS_MODULE, "Enabling client-side tls session ticket support");
    mbedtls_ssl_conf_session_tickets(&tls->conf, MBEDTLS_SSL_SESSION_TICKETS_ENABLED);
    mbedtls_ssl_conf_renegotiation(&tls->conf, MBEDTLS_SSL_RENEGOTIATION_ENABLED);

#endif /* CONFIG_TLS_CLIENT_SESSION_TICKETS */

    if (cfg->crt_bundle_attach != NULL) {
#ifdef CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
        DBG_LOG(MBEDTLS_TLS_MODULE, "Use certificate bundle");
        mbedtls_ssl_conf_authmode(&tls->conf, MBEDTLS_SSL_VERIFY_REQUIRED);
        cfg->crt_bundle_attach(&tls->conf);
#else //CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
        DBG_ERR(MBEDTLS_TLS_MODULE, "use_crt_bundle configured but not enabled in menuconfig: Please enable MBEDTLS_CERTIFICATE_BUNDLE option");
        return TLS_ERR_INVALID_STATE;
#endif
    } else if (cfg->use_global_ca_store == true) {
        tls_err_t tls_ret = set_global_ca_store(tls);
        if (tls_ret != TLS_OK) {
            return tls_ret;
        }
    } else if (cfg->cacert_buf != NULL) {
        tls_err_t tls_ret = set_ca_cert(tls, cfg->cacert_buf, cfg->cacert_bytes);
        if (tls_ret != TLS_OK) {
            return tls_ret;
        }
        mbedtls_ssl_conf_ca_chain(&tls->conf, tls->cacert_ptr, NULL);
    } else if (cfg->psk_hint_key) {
#if defined(CONFIG_TLS_PSK_VERIFICATION)
        //
        // PSK encryption mode is configured only if no certificate supplied and psk pointer not null
        DBG_LOG(MBEDTLS_TLS_MODULE, "ssl psk authentication");
        ret = mbedtls_ssl_conf_psk(&tls->conf, cfg->psk_hint_key->key, cfg->psk_hint_key->key_size,
                                   (const unsigned char *)cfg->psk_hint_key->hint, strlen(cfg->psk_hint_key->hint));
        if (ret != 0) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_conf_psk returned -0x%04X", -ret);
            tls_mbedtls_print_error_msg(ret);
            TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE_MBEDTLS, -ret);
            return TLS_ERR_MBEDTLS_SSL_CONF_PSK_FAILED;
        }
#else
        DBG_ERR(MBEDTLS_TLS_MODULE, "psk_hint_key configured but not enabled in menuconfig: Please enable TLS_PSK_VERIFICATION option");
        return TLS_ERR_INVALID_STATE;
#endif
#ifdef CONFIG_TLS_CLIENT_SESSION_TICKETS
    } else if (cfg->client_session != NULL) {
        DBG_LOG(MBEDTLS_TLS_MODULE, "Resuing the saved client session");
#endif
    } else {
#ifdef CONFIG_TLS_SKIP_SERVER_CERT_VERIFY
        mbedtls_ssl_conf_authmode(&tls->conf, MBEDTLS_SSL_VERIFY_NONE);
#else
        DBG_ERR(MBEDTLS_TLS_MODULE, "No server verification option set in tls_cfg_t structure. Check tls API reference");
        return TLS_ERR_MBEDTLS_SSL_SETUP_FAILED;
#endif
    }

    if (cfg->use_secure_element) {

        DBG_ERR(MBEDTLS_TLS_MODULE, "Please enable secure element support for TLS in menuconfig");
        return TLS_FAIL;

    } else if (cfg->ds_data != NULL) {

        DBG_ERR(MBEDTLS_TLS_MODULE, "Please enable the DS peripheral support for the TLS in menuconfig.");
        return TLS_FAIL;

    } else if (cfg->clientcert_pem_buf != NULL && cfg->clientkey_pem_buf != NULL) {
        tls_pki_t pki = {
            .public_cert = &tls->clientcert,
            .pk_key = &tls->clientkey,
            .publiccert_pem_buf = cfg->clientcert_buf,
            .publiccert_pem_bytes = cfg->clientcert_bytes,
            .privkey_pem_buf = cfg->clientkey_buf,
            .privkey_pem_bytes = cfg->clientkey_bytes,
            .privkey_password = cfg->clientkey_password,
            .privkey_password_len = cfg->clientkey_password_len,
        };
        tls_err_t tls_ret = set_pki_context(tls, &pki);
        if (tls_ret != TLS_OK) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "Failed to set client pki context");
            return tls_ret;
        }
    } else if (cfg->clientcert_buf != NULL || cfg->clientkey_buf != NULL) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "You have to provide both clientcert_buf and clientkey_buf for mutual authentication");
        return TLS_ERR_INVALID_STATE;
    }
    return TLS_OK;
}

#ifdef CONFIG_TLS_SERVER
/**
 * @brief      Create TLS/SSL server session
 */
int tls_mbedtls_server_session_create(tls_cfg_server_t *cfg, int sockfd, tls_t *tls)
{
    if (tls == NULL || cfg == NULL) {
        return -1;
    }
    tls->role = TLS_SERVER;
    tls->sockfd = sockfd;
    tls_err_t tls_ret = tls_create_mbedtls_handle(NULL, 0, cfg, tls);
    if (tls_ret != TLS_OK) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "create_ssl_handle failed, returned [0x%04X] (%s)", tls_ret, tls_err_to_name(tls_ret));
        TLS_INT_EVENT_TRACKER_CAPTURE(tls->error_handle, TLS_ERR_TYPE, tls_ret);
        tls->conn_state = TLS_FAIL;
        return -1;
    }
    tls->read = tls_mbedtls_read;
    tls->write = tls_mbedtls_write;
    int ret;
    while ((ret = mbedtls_ssl_handshake(&tls->ssl)) != 0) {
        if (ret != TLS_ERR_SSL_WANT_READ && ret != TLS_ERR_SSL_WANT_WRITE) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_ssl_handshake returned -0x%04X", -ret);
            tls_mbedtls_print_error_msg(ret);
            tls->conn_state = TLS_FAIL;
            return ret;
        }
    }
    return 0;
}
/**
 * @brief      Close the server side TLS/SSL connection and free any allocated resources.
 */
void tls_mbedtls_server_session_delete(tls_tls_t *tls)
{
    if (tls != NULL) {
        tls_mbedtls_cleanup(tls);
        tls_tls_internal_event_tracker_destroy(tls->error_handle);
        free(tls);
    }
};
#endif /* ! CONFIG_TLS_SERVER */

tls_err_t tls_mbedtls_init_global_ca_store(void)
{
    if (global_cacert == NULL) {
        global_cacert = (mbedtls_x509_crt *)calloc(1, sizeof(mbedtls_x509_crt));
        if (global_cacert == NULL) {
            DBG_ERR(MBEDTLS_TLS_MODULE, "global_cacert not allocated");
            return TLS_ERR_NO_MEM;
        }
        mbedtls_x509_crt_init(global_cacert);
    }
    return TLS_OK;
}

tls_err_t tls_mbedtls_set_global_ca_store(const unsigned char *cacert_pem_buf, const unsigned int cacert_pem_bytes)
{
#ifdef CONFIG_MBEDTLS_DYNAMIC_FREE_CA_CERT
    DBG_ERR(MBEDTLS_TLS_MODULE, "Please disable dynamic freeing of ca cert in mbedtls (CONFIG_MBEDTLS_DYNAMIC_FREE_CA_CERT)\n in order to use the global ca_store");
    return TLS_FAIL;
#endif
    if (cacert_pem_buf == NULL) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "cacert_pem_buf is null");
        return TLS_ERR_INVALID_ARG;
    }
    int ret;
    if (global_cacert == NULL) {
        ret = tls_mbedtls_init_global_ca_store();
        if (ret != TLS_OK) {
            return ret;
        }
    }
    ret = mbedtls_x509_crt_parse(global_cacert, cacert_pem_buf, cacert_pem_bytes);
    if (ret < 0) {
        DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_x509_crt_parse returned -0x%04X", -ret);
        tls_mbedtls_print_error_msg(ret);
        mbedtls_x509_crt_free(global_cacert);
        free(global_cacert);
        global_cacert = NULL;
        return TLS_FAIL;
    } else if (ret > 0) {
    	DBG_ERR(MBEDTLS_TLS_MODULE, "mbedtls_x509_crt_parse was partly successful. No. of failed certificates: %d", ret);
        return TLS_ERR_MBEDTLS_CERT_PARTLY_OK;
    }
    return TLS_OK;
}

mbedtls_x509_crt *tls_mbedtls_get_global_ca_store(void)
{
    return global_cacert;
}

void tls_mbedtls_free_global_ca_store(void)
{
    if (global_cacert) {
        mbedtls_x509_crt_free(global_cacert);
        free(global_cacert);
        global_cacert = NULL;
    }
}
