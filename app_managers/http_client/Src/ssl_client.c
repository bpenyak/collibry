
/**
  *
  *  Portions COPYRIGHT 2016 STMicroelectronics
  *  Copyright (C) 2006-2015, ARM Limited, All Rights Reserved
  *
  ******************************************************************************
  * @file    ssl_client.c 
  * @author  MCD Application Team
  * @brief   SSL client application 
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT(c) 2017 STMicroelectronics</center></h2>
  *
  * Redistribution and use in source and binary forms, with or without modification,
  * are permitted provided that the following conditions are met:
  *   1. Redistributions of source code must retain the above copyright notice,
  *      this list of conditions and the following disclaimer.
  *   2. Redistributions in binary form must reproduce the above copyright notice,
  *      this list of conditions and the following disclaimer in the documentation
  *      and/or other materials provided with the distribution.
  *   3. Neither the name of STMicroelectronics nor the names of its contributors
  *      may be used to endorse or promote products derived from this software
  *      without specific prior written permission.
  *
  * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
  * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
  * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
  * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
  * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *
  ******************************************************************************
  */ 

#if !defined(MBEDTLS_CONFIG_FILE)
#include "mbedtls/config.h"
#else
#include <mbedtls_config.h>
#endif

#if defined(MBEDTLS_PLATFORM_C)
#include "mbedtls/platform.h"
#else
#include <stdio.h>
#include <stdlib.h>
#define mbedtls_time       time 
#define mbedtls_time_t     time_t
#define mbedtls_fprintf    fprintf
#define mbedtls_printf     printf
#endif


#if !defined(MBEDTLS_BIGNUM_C) || !defined(MBEDTLS_ENTROPY_C) ||  \
    !defined(MBEDTLS_SSL_TLS_C) || !defined(MBEDTLS_SSL_CLI_C) || \
    !defined(MBEDTLS_NET_C) || !defined(MBEDTLS_RSA_C) ||         \
    !defined(MBEDTLS_CERTS_C) || !defined(MBEDTLS_PEM_PARSE_C) || \
    !defined(MBEDTLS_CTR_DRBG_C) || !defined(MBEDTLS_X509_CRT_PARSE_C)
#endif
#if 0
int main( void )
{

    mbedtls_printf("MBEDTLS_BIGNUM_C and/or MBEDTLS_ENTROPY_C and/or "
           "MBEDTLS_SSL_TLS_C and/or MBEDTLS_SSL_CLI_C and/or "
           "MBEDTLS_NET_C and/or MBEDTLS_RSA_C and/or "
           "MBEDTLS_CTR_DRBG_C and/or MBEDTLS_X509_CRT_PARSE_C "
           "not defined.\n");

    return( 0 );
}
#else

#include "mbedtls/net_sockets.h"
#include "mbedtls/debug.h"
#include "mbedtls/ssl.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/error.h"
#include "mbedtls/certs.h"
#include "mbedtls/memory_buffer_alloc.h"

#include "main.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"

#include <string.h>
#include "mbedtls.h"
#include "ssl_client.h"
#include "print_logs.h"

#define SERVER_PORT "443"
#define SERVER_NAME "216.58.208.196"//"185.95.21.12" //"192.168.0.101"
#define GET_REQUEST "GET / HTTP/1.0\r\nHost: www.google.com\r\n\r\n"
//"GET /download/anvanced_https_ota.bin HTTP/1.0\r\n\r\n"
//"GET /helloNucleo_f429zi.txt HTTP/1.0\r\n\r\n"

static mbedtls_net_context server_fd;
static uint32_t flags;
static uint8_t buf[1024];
static const uint8_t *pers = (uint8_t *)("ssl_client");
static uint8_t vrfy_buf[512];

static int ret;

mbedtls_entropy_context entropy;
mbedtls_ctr_drbg_context ctr_drbg;
mbedtls_ssl_context ssl;
mbedtls_ssl_config conf;
mbedtls_x509_crt cacert;


// const char mbedtls_root_certificate[] =                               \
// "-----BEGIN CERTIFICATE-----\r\n"	\
// "MIIGKDCCBRCgAwIBAgIRAIauROEZi6UZsXV7t8pT0zgwDQYJKoZIhvcNAQELBQAw\r\n"	\
// "gY8xCzAJBgNVBAYTAkdCMRswGQYDVQQIExJHcmVhdGVyIE1hbmNoZXN0ZXIxEDAO\r\n"	\
// "BgNVBAcTB1NhbGZvcmQxGDAWBgNVBAoTD1NlY3RpZ28gTGltaXRlZDE3MDUGA1UE\r\n"	\
// "AxMuU2VjdGlnbyBSU0EgRG9tYWluIFZhbGlkYXRpb24gU2VjdXJlIFNlcnZlciBD\r\n"	\
// "QTAeFw0yMzA2MTMwMDAwMDBaFw0yNDA3MTEyMzU5NTlaMBUxEzARBgNVBAMMCiou\r\n"	\
// "dWF0LmxpbmswggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQCkWY0RjoEe\r\n"	\
// "EhpANbGe6h6V3OdV84BFawlxS42wyicLAmpIpbkJj0FlQC2OjdwmCW1dBsgdkkTR\r\n"	\
// "XhtgMuTfjZJV1Sr+8aXu1klgcej1yUqGoV/ZizDyQ4R1dJJT4/SNFIGjVTgGRQyx\r\n"	\
// "In9bgPnGQrmAjgGBvbFLWp6n07mAEucC+qwFZJ6pteXvsvN+5AAvjWXPHx2UX6Dk\r\n"	\
// "ulcgDxK829JMbN6i046CM7e7+1oYP7OZvYo8rfTtc/LNouAG6gDXWRYK+hmoj5Sf\r\n"	\
// "GtWuCJZRGDWw4trylQW7zo3kDN3+HxIlIFrO9N0VCVBeK/4SAGbMxJeSIanK7BOJ\r\n"	\
// "8BJ7dLcrJtRdAgMBAAGjggL2MIIC8jAfBgNVHSMEGDAWgBSNjF7EVK2K4Xfpm/mb\r\n"	\
// "BeG4AY1h4TAdBgNVHQ4EFgQU1s0aVZX0ZhdbHonwHnXMNTxaE0MwDgYDVR0PAQH/\r\n"	\
// "BAQDAgWgMAwGA1UdEwEB/wQCMAAwHQYDVR0lBBYwFAYIKwYBBQUHAwEGCCsGAQUF\r\n"	\
// "BwMCMEkGA1UdIARCMEAwNAYLKwYBBAGyMQECAgcwJTAjBggrBgEFBQcCARYXaHR0\r\n"	\
// "cHM6Ly9zZWN0aWdvLmNvbS9DUFMwCAYGZ4EMAQIBMIGEBggrBgEFBQcBAQR4MHYw\r\n"	\
// "TwYIKwYBBQUHMAKGQ2h0dHA6Ly9jcnQuc2VjdGlnby5jb20vU2VjdGlnb1JTQURv\r\n"	\
// "bWFpblZhbGlkYXRpb25TZWN1cmVTZXJ2ZXJDQS5jcnQwIwYIKwYBBQUHMAGGF2h0\r\n"	\
// "dHA6Ly9vY3NwLnNlY3RpZ28uY29tMB8GA1UdEQQYMBaCCioudWF0LmxpbmuCCHVh\r\n"	\
// "dC5saW5rMIIBfgYKKwYBBAHWeQIEAgSCAW4EggFqAWgAdQB2/4g/Crb7lVHCYcz1\r\n"	\
// "h7o0tKTNuyncaEIKn+ZnTFo6dAAAAYi0NxE2AAAEAwBGMEQCIEdoP3zW9YyzHpFE\r\n"	\
// "z0WFQPfPlnOWemib8RyouOVnljTAAiBDiY5nloZpwGQzfEMcN3rQ/ymThwFNpiXr\r\n"	\
// "wWo+2eQvlgB3ANq2v2s/tbYin5vCu1xr6HCRcWy7UYSFNL2kPTBI1/urAAABiLQ3\r\n"	\
// "EZgAAAQDAEgwRgIhAJNkFFrY2g9e9y9Z77UjtlVAo8dH+sTW6coXSEUoMsedAiEA\r\n"	\
// "oyjJhtziNZOfojoVb0z+nkpW56AjJ1ePJPUyULY4/a0AdgDuzdBk1dsazsVct520\r\n"	\
// "zROiModGfLzs3sNRSFlGcR+1mwAAAYi0NxGSAAAEAwBHMEUCIQCabtzIcFh1ZZAz\r\n"	\
// "M208r2/s2vzgrRRnL+4GpClFF7JpUQIgaAYWboNrNnbZ0LfPaLvLIe2tXned1XFJ\r\n"	\
// "sIG6w4DqW4AwDQYJKoZIhvcNAQELBQADggEBAMHlw6CWOrmVMQxunmH3eIfwK4Pv\r\n"	\
// "DSAvCi8G/7zlgq0oAofwaDsZ+FkBp0b2xpxt50PdHhP06OSt/5tl6cyOAOiVFbCw\r\n"	\
// "/JWJv8s+8S1V8hb7kte8ZqpDAEq4Lk+K3fwyHvyVixHyKcYxFjyVbaARzp5AuCZU\r\n"	\
// "8db6ONbKyvn/eOToAgKHwXLBaf6OA0IAE1OhU9PNKIBaUvM4ZWQXK07sIhLmedR/\r\n"	\
// "YqhdxndpAFRM//XKi3SMtRFTlWngi/mxhwOes5mwFYsibpdkWOu5HV7+Rqh6/va5\r\n"	\
// "eZt+bRqbS6AkHR5jT0edKk7YylpU0CRbKLJa8y+sdxEgDKVSi398/UYeW1Q=\r\n"	\
// "-----END CERTIFICATE-----\r\n";


/*
const char mbedtls_root_certificate[] = 								\
"-----BEGIN CERTIFICATE-----\r\n"										\
"MIID+zCCAuOgAwIBAgIJAIb9T2xUuv9fMA0GCSqGSIb3DQEBCwUAMIGTMQswCQYD\r\n"	\
"VQQGEwJVQTEQMA4GA1UECAwHVWtyYWluZTERMA8GA1UEBwwIQm9yeXNwaWwxDTAL\r\n"	\
"BgNVBAoMBEhvbWUxDTALBgNVBAsMBFVuaXQxFjAUBgNVBAMMDTE5Mi4xNjguMC4x\r\n"	\
"MDExKTAnBgkqhkiG9w0BCQEWGmRldmVsb3BlckBjeGVtb3RleG5pa2Eub3JnMB4X\r\n"	\
"DTE4MTAxOTEwNTUyOVoXDTE5MTAxOTEwNTUyOVowgZMxCzAJBgNVBAYTAlVBMRAw\r\n"	\
"DgYDVQQIDAdVa3JhaW5lMREwDwYDVQQHDAhCb3J5c3BpbDENMAsGA1UECgwESG9t\r\n"	\
"ZTENMAsGA1UECwwEVW5pdDEWMBQGA1UEAwwNMTkyLjE2OC4wLjEwMTEpMCcGCSqG\r\n"	\
"SIb3DQEJARYaZGV2ZWxvcGVyQGN4ZW1vdGV4bmlrYS5vcmcwggEiMA0GCSqGSIb3\r\n"	\
"DQEBAQUAA4IBDwAwggEKAoIBAQCqQHAmf+IdSQtf8zDeCf8TgBlcitPYhoWaZHXx\r\n"	\
"clZDrGQlKc16KbEU+DCu9uQX9N563NtNBlsRtaoNJHT0s6PnVk+nHuU6mtN8o0c1\r\n"	\
"oDRGu0mYx3RQYWyjCdYWiE6uq20j+qE7Ms7hXQJ65sp3XMk7Gh1/XtbLK9Cz3e1C\r\n"	\
"y7eUrPkwFFDjsWQQRa4l1xN+65cNprcOqMsZkL7U8/UrX20mheypn2W7wKx95WAC\r\n"	\
"ZDR8gMTurH014hoZkr54Oc1xVm254VE/6YTtg98GA0SlB4fa/icBaZS+hj86f2iV\r\n"	\
"Y06XwjW+O4XSEROhHs2sOSNGPouA3v5/VuP90thKrh345y13AgMBAAGjUDBOMB0G\r\n"	\
"A1UdDgQWBBQyKTSZdIOlJwXRDm2V8rd2MFcmCTAfBgNVHSMEGDAWgBQyKTSZdIOl\r\n"	\
"JwXRDm2V8rd2MFcmCTAMBgNVHRMEBTADAQH/MA0GCSqGSIb3DQEBCwUAA4IBAQCH\r\n"	\
"nA/HWk0S/5cLhtkbwtF2SZJUbr4u80VICPkH/8nmj+FTgjV88wjv/CAd/PCHfOC1\r\n"	\
"DZ7Zx+bE1Z8T6ono7KlWxsPRpLrpt4hIr+B/iP+cmF1sg3xecoSlPXvEcDJKzHuQ\r\n"	\
"6v+f9lj2iZ5LfnNxVpfSJ3EoaA4WDfAnPl5LNbqEevwVY6ELDTfI2jHwzAvnFahM\r\n"	\
"wRB2huvDk/LERuZXecbRSusQ+QNrMhXPKHAvq2/3zGCUpREBJMtk+lwM4W/d8c0H\r\n"	\
"AXbXB2vPNacx/tiGE8hKJcCBomyjQs/jUAfGC44Xs9BtLpDBdB43pwXfoqp7ASDq\r\n"	\
"W/+oJH8rSz5am3wgNmNF\r\n"												\
"-----END CERTIFICATE-----\r\n";
*/

const char mbedtls_root_certificate[] =                               \
"-----BEGIN CERTIFICATE-----\r\n"
"MIIOPDCCDSSgAwIBAgIRAIL1YOXCpi0SCR8u2Lz1CqMwDQYJKoZIhvcNAQELBQAw\r\n"	\
"RjELMAkGA1UEBhMCVVMxIjAgBgNVBAoTGUdvb2dsZSBUcnVzdCBTZXJ2aWNlcyBM\r\n"	\
"TEMxEzARBgNVBAMTCkdUUyBDQSAxQzMwHhcNMjMwNjE5MDgxNjA5WhcNMjMwOTEx\r\n"	\
"MDgxNjA4WjAXMRUwEwYDVQQDDAwqLmdvb2dsZS5jb20wWTATBgcqhkjOPQIBBggq\r\n"	\
"hkjOPQMBBwNCAARP8SMRj0YzWif2VrHfaXfYsXCl2iwtAIgKa/F2w6egEJSh13Ix\r\n"	\
"I/IZxEr3/DooqA6UzFJhs7olp5E73vZXRkHTo4IMHTCCDBkwDgYDVR0PAQH/BAQD\r\n"	\
"AgeAMBMGA1UdJQQMMAoGCCsGAQUFBwMBMAwGA1UdEwEB/wQCMAAwHQYDVR0OBBYE\r\n"	\
"FEB7ruW8eJks0jvcUy26TTQfZxB4MB8GA1UdIwQYMBaAFIp0f6+Fze6VzT2c0OJG\r\n"	\
"FPNxNR0nMGoGCCsGAQUFBwEBBF4wXDAnBggrBgEFBQcwAYYbaHR0cDovL29jc3Au\r\n"	\
"cGtpLmdvb2cvZ3RzMWMzMDEGCCsGAQUFBzAChiVodHRwOi8vcGtpLmdvb2cvcmVw\r\n"	\
"by9jZXJ0cy9ndHMxYzMuZGVyMIIJzQYDVR0RBIIJxDCCCcCCDCouZ29vZ2xlLmNv\r\n"	\
"bYIWKi5hcHBlbmdpbmUuZ29vZ2xlLmNvbYIJKi5iZG4uZGV2ghUqLm9yaWdpbi10\r\n"	\
"ZXN0LmJkbi5kZXaCEiouY2xvdWQuZ29vZ2xlLmNvbYIYKi5jcm93ZHNvdXJjZS5n\r\n"	\
"b29nbGUuY29tghgqLmRhdGFjb21wdXRlLmdvb2dsZS5jb22CCyouZ29vZ2xlLmNh\r\n"	\
"ggsqLmdvb2dsZS5jbIIOKi5nb29nbGUuY28uaW6CDiouZ29vZ2xlLmNvLmpwgg4q\r\n"	\
"Lmdvb2dsZS5jby51a4IPKi5nb29nbGUuY29tLmFygg8qLmdvb2dsZS5jb20uYXWC\r\n"	\
"DyouZ29vZ2xlLmNvbS5icoIPKi5nb29nbGUuY29tLmNvgg8qLmdvb2dsZS5jb20u\r\n"	\
"bXiCDyouZ29vZ2xlLmNvbS50coIPKi5nb29nbGUuY29tLnZuggsqLmdvb2dsZS5k\r\n"	\
"ZYILKi5nb29nbGUuZXOCCyouZ29vZ2xlLmZyggsqLmdvb2dsZS5odYILKi5nb29n\r\n"	\
"bGUuaXSCCyouZ29vZ2xlLm5sggsqLmdvb2dsZS5wbIILKi5nb29nbGUucHSCEiou\r\n"	\
"Z29vZ2xlYWRhcGlzLmNvbYIPKi5nb29nbGVhcGlzLmNughEqLmdvb2dsZXZpZGVv\r\n"	\
"LmNvbYIMKi5nc3RhdGljLmNughAqLmdzdGF0aWMtY24uY29tgg9nb29nbGVjbmFw\r\n"	\
"cHMuY26CESouZ29vZ2xlY25hcHBzLmNughFnb29nbGVhcHBzLWNuLmNvbYITKi5n\r\n"	\
"b29nbGVhcHBzLWNuLmNvbYIMZ2tlY25hcHBzLmNugg4qLmdrZWNuYXBwcy5jboIS\r\n"	\
"Z29vZ2xlZG93bmxvYWRzLmNughQqLmdvb2dsZWRvd25sb2Fkcy5jboIQcmVjYXB0\r\n"	\
"Y2hhLm5ldC5jboISKi5yZWNhcHRjaGEubmV0LmNughByZWNhcHRjaGEtY24ubmV0\r\n"	\
"ghIqLnJlY2FwdGNoYS1jbi5uZXSCC3dpZGV2aW5lLmNugg0qLndpZGV2aW5lLmNu\r\n"	\
"ghFhbXBwcm9qZWN0Lm9yZy5jboITKi5hbXBwcm9qZWN0Lm9yZy5jboIRYW1wcHJv\r\n"	\
"amVjdC5uZXQuY26CEyouYW1wcHJvamVjdC5uZXQuY26CF2dvb2dsZS1hbmFseXRp\r\n"	\
"Y3MtY24uY29tghkqLmdvb2dsZS1hbmFseXRpY3MtY24uY29tghdnb29nbGVhZHNl\r\n"	\
"cnZpY2VzLWNuLmNvbYIZKi5nb29nbGVhZHNlcnZpY2VzLWNuLmNvbYIRZ29vZ2xl\r\n"	\
"dmFkcy1jbi5jb22CEyouZ29vZ2xldmFkcy1jbi5jb22CEWdvb2dsZWFwaXMtY24u\r\n"	\
"Y29tghMqLmdvb2dsZWFwaXMtY24uY29tghVnb29nbGVvcHRpbWl6ZS1jbi5jb22C\r\n"	\
"FyouZ29vZ2xlb3B0aW1pemUtY24uY29tghJkb3VibGVjbGljay1jbi5uZXSCFCou\r\n"	\
"ZG91YmxlY2xpY2stY24ubmV0ghgqLmZscy5kb3VibGVjbGljay1jbi5uZXSCFiou\r\n"	\
"Zy5kb3VibGVjbGljay1jbi5uZXSCDmRvdWJsZWNsaWNrLmNughAqLmRvdWJsZWNs\r\n"	\
"aWNrLmNughQqLmZscy5kb3VibGVjbGljay5jboISKi5nLmRvdWJsZWNsaWNrLmNu\r\n"	\
"ghFkYXJ0c2VhcmNoLWNuLm5ldIITKi5kYXJ0c2VhcmNoLWNuLm5ldIIdZ29vZ2xl\r\n"	\
"dHJhdmVsYWRzZXJ2aWNlcy1jbi5jb22CHyouZ29vZ2xldHJhdmVsYWRzZXJ2aWNl\r\n"	\
"cy1jbi5jb22CGGdvb2dsZXRhZ3NlcnZpY2VzLWNuLmNvbYIaKi5nb29nbGV0YWdz\r\n"	\
"ZXJ2aWNlcy1jbi5jb22CF2dvb2dsZXRhZ21hbmFnZXItY24uY29tghkqLmdvb2ds\r\n"	\
"ZXRhZ21hbmFnZXItY24uY29tghhnb29nbGVzeW5kaWNhdGlvbi1jbi5jb22CGiou\r\n"	\
"Z29vZ2xlc3luZGljYXRpb24tY24uY29tgiQqLnNhZmVmcmFtZS5nb29nbGVzeW5k\r\n"	\
"aWNhdGlvbi1jbi5jb22CFmFwcC1tZWFzdXJlbWVudC1jbi5jb22CGCouYXBwLW1l\r\n"	\
"YXN1cmVtZW50LWNuLmNvbYILZ3Z0MS1jbi5jb22CDSouZ3Z0MS1jbi5jb22CC2d2\r\n"	\
"dDItY24uY29tgg0qLmd2dDItY24uY29tggsybWRuLWNuLm5ldIINKi4ybWRuLWNu\r\n"	\
"Lm5ldIIUZ29vZ2xlZmxpZ2h0cy1jbi5uZXSCFiouZ29vZ2xlZmxpZ2h0cy1jbi5u\r\n"	\
"ZXSCDGFkbW9iLWNuLmNvbYIOKi5hZG1vYi1jbi5jb22CFGdvb2dsZXNhbmRib3gt\r\n"	\
"Y24uY29tghYqLmdvb2dsZXNhbmRib3gtY24uY29tgh4qLnNhZmVudXAuZ29vZ2xl\r\n"	\
"c2FuZGJveC1jbi5jb22CDSouZ3N0YXRpYy5jb22CFCoubWV0cmljLmdzdGF0aWMu\r\n"	\
"Y29tggoqLmd2dDEuY29tghEqLmdjcGNkbi5ndnQxLmNvbYIKKi5ndnQyLmNvbYIO\r\n"	\
"Ki5nY3AuZ3Z0Mi5jb22CECoudXJsLmdvb2dsZS5jb22CFioueW91dHViZS1ub2Nv\r\n"	\
"b2tpZS5jb22CCyoueXRpbWcuY29tggthbmRyb2lkLmNvbYINKi5hbmRyb2lkLmNv\r\n"	\
"bYITKi5mbGFzaC5hbmRyb2lkLmNvbYIEZy5jboIGKi5nLmNuggRnLmNvggYqLmcu\r\n"	\
"Y2+CBmdvby5nbIIKd3d3Lmdvby5nbIIUZ29vZ2xlLWFuYWx5dGljcy5jb22CFiou\r\n"	\
"Z29vZ2xlLWFuYWx5dGljcy5jb22CCmdvb2dsZS5jb22CEmdvb2dsZWNvbW1lcmNl\r\n"	\
"LmNvbYIUKi5nb29nbGVjb21tZXJjZS5jb22CCGdncGh0LmNuggoqLmdncGh0LmNu\r\n"	\
"ggp1cmNoaW4uY29tggwqLnVyY2hpbi5jb22CCHlvdXR1LmJlggt5b3V0dWJlLmNv\r\n"	\
"bYINKi55b3V0dWJlLmNvbYIUeW91dHViZWVkdWNhdGlvbi5jb22CFioueW91dHVi\r\n"	\
"ZWVkdWNhdGlvbi5jb22CD3lvdXR1YmVraWRzLmNvbYIRKi55b3V0dWJla2lkcy5j\r\n"	\
"b22CBXl0LmJlggcqLnl0LmJlghphbmRyb2lkLmNsaWVudHMuZ29vZ2xlLmNvbYIb\r\n"	\
"ZGV2ZWxvcGVyLmFuZHJvaWQuZ29vZ2xlLmNughxkZXZlbG9wZXJzLmFuZHJvaWQu\r\n"	\
"Z29vZ2xlLmNughhzb3VyY2UuYW5kcm9pZC5nb29nbGUuY24wIQYDVR0gBBowGDAI\r\n"	\
"BgZngQwBAgEwDAYKKwYBBAHWeQIFAzA8BgNVHR8ENTAzMDGgL6AthitodHRwOi8v\r\n"	\
"Y3Jscy5wa2kuZ29vZy9ndHMxYzMvbW9WRGZJU2lhMmsuY3JsMIIBBAYKKwYBBAHW\r\n"	\
"eQIEAgSB9QSB8gDwAHYAejKMVNi3LbYg6jjgUh7phBZwMhOFTTvSK8E6V6NS61IA\r\n"	\
"AAGI0vDCHAAABAMARzBFAiEA6bvBvq0LnWWmt6WBWykSkGjvDJ3FNxLkF7EyTXTN\r\n"	\
"rusCIF59xcmfcSjaMduBt7gmqkMihQzxi0xo92Hu+ijXgJWvAHYArfe++nz/EMiL\r\n"	\
"nT2cHj4YarRnKV3PsQwkyoWGNOvcgooAAAGI0vDGBAAABAMARzBFAiEAirMVWH33\r\n"	\
"qhSY03OweVThrKOVS4I+cdgqqleUF6qFqtoCIGRLHJILt+tIwVwM9qxtBdDbIaEL\r\n"	\
"1zycUZKWqEyqpnP4MA0GCSqGSIb3DQEBCwUAA4IBAQCjgQXZ3KNkznDt+4Y5EhkO\r\n"	\
"73r6IZESOz3DOklLZ37xK/+AgtIDyzT6Gz1pP0hm1QbZacCir+v1f8fH9DTCSD6S\r\n"	\
"D1YF85ds+9FEpXckVqaVu4cAdQg2yqPLkDao6tOyegoi7O0wzP37i8OaIbJrrQyg\r\n"	\
"Pn+3tAoGhdtvjk02+iGEJiho29drn+gyu9QGFUGdOUI8ImycPPBcD1fR+fbw5vk9\r\n"	\
"f9P1SY+VHP6BjDXzbUXjM+9liBNXslGoMYDzkpehbAwjB/4Z5ZUg+RIiCPTa+0W3\r\n"	\
"Bd39im3RPsOhQqrhZzV0u3n5MilncAwEKZCB3vYNXAa/z8kjyPUUqsWIvawse2gI\r\n"	\
"-----END CERTIFICATE-----\r\n";

const size_t mbedtls_root_certificate_len = sizeof(mbedtls_root_certificate);

/* use static allocation to keep the heap size as low as possible */
#ifdef MBEDTLS_MEMORY_BUFFER_ALLOC_C
uint8_t memory_buf[MAX_MEM_SIZE];
#endif

#define SSL_HTTP_TASK_STACK_SIZE  (1024 * 4)
#define SSL_HTTP_TASK_PRIORITY    (osPriority_t) osPriorityBelowNormal
#define SSL_HTTP_TASK_NAME        "ssl_httpcTask"

#define SSL_HTTP_MODULE           "SSL_HTTP"

static osThreadId_t ssl_httpTaskHandle;
// Definitions for Task
const osThreadAttr_t ssl_httpTask_attributes = {
  .name = SSL_HTTP_TASK_NAME,
  .stack_size = SSL_HTTP_TASK_STACK_SIZE,
  .priority = SSL_HTTP_TASK_PRIORITY,
};

static void ssl_httpc_task(void *param);

void ssl_http_client_init(void)
{
  // create LTE task
  ssl_httpTaskHandle = osThreadNew(ssl_httpc_task, NULL, &ssl_httpTask_attributes);
  if (ssl_httpTaskHandle == NULL)
  {
	  for(;;)
      {
        // error
      }
  }
}

//void SSL_client_start(void)
//{
//	/* Start SSL Client task : Connect to SSL server and provide the SSL handshake protocol */
//	osThreadDef(Client, SSL_Client, osPriorityHigh, 0, configMINIMAL_STACK_SIZE * 20);
//	osThreadCreate (osThread(Client), NULL);
//}

void Success_Handler(void)
{
  while (1)
  {
	  printf("\nSuccess_Handler()");
      osDelay(1200);
  }
}

static void ssl_httpc_task(void *param)
{
  int len;

  /*
   * 0. Initialize the RNG and the session data
   */
#ifdef MBEDTLS_MEMORY_BUFFER_ALLOC_C
  mbedtls_memory_buffer_alloc_init(memory_buf, sizeof(memory_buf));
#endif
  //mbedtls_net_init(NULL);
  mbedtls_ssl_init(&ssl);
  mbedtls_ssl_config_init(&conf);
  mbedtls_x509_crt_init(&cacert);
  mbedtls_ctr_drbg_init(&ctr_drbg);

  printf( "\n  . Seeding the random number generator..." );
  
  mbedtls_entropy_init( &entropy );
  len = strlen((char *)pers);
  if( ( ret = mbedtls_ctr_drbg_seed( &ctr_drbg, mbedtls_entropy_func, &entropy,
                             (const unsigned char *) pers, len ) ) != 0 )
  {
	  printf( " failed\n  ! mbedtls_ctr_drbg_seed returned %d\r\n", ret );
    goto exit;
  }

  printf( " ok\n" );

  //mbedtls_debug_init(&conf);

  /*
   * 0. Initialize certificates
   */
  printf( "  . Loading the CA root certificate ...\r\n" );

  //ret = mbedtls_x509_crt_parse( &cacert, (const unsigned char *) mbedtls_test_cas_pem,
  //                      mbedtls_test_cas_pem_len );
  //printf("\nmbedtls_root_certificate_len = %d", mbedtls_root_certificate_len);

  ret = mbedtls_x509_crt_parse( &cacert, (const unsigned char *) mbedtls_root_certificate,
  		  	  	  	  	  mbedtls_root_certificate_len );
  if( ret < 0 )
  {
	  printf( " failed\n  !  mbedtls_x509_crt_parse returned -0x%x\n\n", -ret );
    goto exit;
  }

  printf( " ok (%d skipped)\r\n", ret );

  /*
   * 1. Start the connection
   */
  printf( "  . Connecting to tcp/%s/%s...\r\n", SERVER_NAME, SERVER_PORT );
  
  if( ( ret = mbedtls_net_connect( &server_fd, SERVER_NAME,
                                       SERVER_PORT, MBEDTLS_NET_PROTO_TCP ) ) != 0 )
  {
	  printf( " failed\n  ! mbedtls_net_connect returned %d\n\n", ret );
    goto exit;
  }

  printf( " ok\n" );

  /*
   * 2. Setup stuff
   */
  printf( "  . Setting up the SSL/TLS structure..." );
  
  if( ( ret = mbedtls_ssl_config_defaults( &conf,
                  MBEDTLS_SSL_IS_CLIENT,
                  MBEDTLS_SSL_TRANSPORT_STREAM,
                  MBEDTLS_SSL_PRESET_DEFAULT ) ) != 0 )
  {
	printf( " failed\n  ! mbedtls_ssl_config_defaults returned %d\n\n", ret );
    goto exit;
  }

  printf( " ok\n" );

  /* OPTIONAL is not optimal for security,
   * but makes interop easier in this simplified example */
  mbedtls_ssl_conf_authmode( &conf, MBEDTLS_SSL_VERIFY_OPTIONAL );
  mbedtls_ssl_conf_ca_chain( &conf, &cacert, NULL );
  mbedtls_ssl_conf_rng( &conf, mbedtls_ctr_drbg_random, &ctr_drbg );

  if( ( ret = mbedtls_ssl_setup( &ssl, &conf ) ) != 0 )
  {
	  printf( " failed\n  ! mbedtls_ssl_setup returned %d\n\n", ret );
    goto exit;
  }

  if( ( ret = mbedtls_ssl_set_hostname( &ssl, "mbed TLS Server 1" ) ) != 0 )
  {
	  printf( " failed\n  ! mbedtls_ssl_set_hostname returned %d\n\n", ret );
    goto exit;
  }

  mbedtls_ssl_set_bio( &ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

  /*
   * 4. Handshake
   */
  printf( "  . Performing the SSL/TLS handshake..." );

  while( ( ret = mbedtls_ssl_handshake( &ssl ) ) != 0 )
  {
    if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
    {
    	printf( " failed\n  ! mbedtls_ssl_handshake returned -0x%x\n\n", -ret );
      goto exit;
    }
  }

  printf( " ok\n" );

  /*
   * 5. Verify the server certificate
   */
  printf( "  . Verifying peer X.509 certificate..." );

  if( ( flags = mbedtls_ssl_get_verify_result( &ssl ) ) != 0 )
  {
  
	printf( " failed\n" );
    mbedtls_x509_crt_verify_info( (char *)vrfy_buf, sizeof( vrfy_buf ), "  ! ", flags );

    printf( "%s\n", vrfy_buf );
  }
  else
  {
	  printf( " ok\n" );
  }
  
  /*
   * 6. Write the GET request
   */
  
  printf( "  > Write to server:" );
  
  sprintf( (char *) buf, GET_REQUEST );
  len = strlen((char *) buf);
  
  while( ( ret = mbedtls_ssl_write( &ssl, buf, len ) ) <= 0 )
  {
    if( ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE )
    {
    	printf( " failed\n  ! mbedtls_ssl_write returned %d\n\n", ret );
      goto exit;
    }
  }

  len = ret;
  printf( " %d bytes written\n\n%s", len, (char *) buf );

  /*
   * 7. Read the HTTP response
   */
  printf( "  < Read from server:" );

  do
  {
    len = sizeof( buf ) - 1;
    memset( buf, 0, sizeof( buf ) );
    ret = mbedtls_ssl_read( &ssl, buf, len );

    if( ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE )
    {
      continue;
    }
    
    if( ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY )
    {
      break;
    }

    if( ret < 0 )
    {
      printf( "failed\n  ! mbedtls_ssl_read returned %d\n\n", ret );
      break;
    }

    if( ret == 0 )
    {
      printf( "\n\nEOF\n\n" );
      break;
    }

    len = ret;
    printf( " %d bytes read\n\n%s", len, (char *) buf );
  }
  while( 1 );

  mbedtls_ssl_close_notify( &ssl );

exit:
  mbedtls_net_free( &server_fd );

  mbedtls_x509_crt_free( &cacert );
  mbedtls_ssl_free( &ssl );
  mbedtls_ssl_config_free( &conf );
  mbedtls_ctr_drbg_free( &ctr_drbg );
  mbedtls_entropy_free( &entropy );
  
  if ((ret < 0) && (ret != MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY))
  {
    Error_Handler();
  }
  else
  {
    Success_Handler();
  }
}

#endif /* MBEDTLS_BIGNUM_C && MBEDTLS_ENTROPY_C && MBEDTLS_SSL_TLS_C &&
          MBEDTLS_SSL_CLI_C && MBEDTLS_NET_C && MBEDTLS_RSA_C &&
          MBEDTLS_CERTS_C && MBEDTLS_PEM_PARSE_C && MBEDTLS_CTR_DRBG_C &&
          MBEDTLS_X509_CRT_PARSE_C */
