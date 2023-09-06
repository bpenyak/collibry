#ifndef CLIENT_CERT_H
#define CLIENT_CERT_H

#if 1
// For now the default certificate is for device_test_1
const char client_cert[] =                               			  \
"-----BEGIN CERTIFICATE-----\r\n"									  \
"MIIDWTCCAkGgAwIBAgIUHlDNc9LOGxYe/8KHk3dgaKqNj8MwDQYJKoZIhvcNAQEL\r\n"\
"BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g\r\n"\
"SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTIzMDkwMTE1NTY1\r\n"\
"NVoXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0\r\n"\
"ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBANj4Iz2F5CfF/x5ds4Q/\r\n"\
"fJaEswPIlwwelA8Ys3slUisiCUQNWTARlXHOktx68FLSwcv7bQJwFDTcvjKNtije\r\n"\
"ynquxjbz95Fszk60Vt+fJC49Yd/fgj0k4/W6vSkiaHIwuaJzxO2xECU8Bi+mplmy\r\n"\
"BwbtHYe6IMBWb81PkyGLBff6L5npORCl6o9fsv146t3yNUcRiV1Rax1ZPVcnOCVQ\r\n"\
"m58osKBmQ+PDYHZYrAc061pJAd55ZigUBL+CS+JuwUZSS3pbcHRHZrZwJEwC4hPo\r\n"\
"3MVpyGNO/KQ5HFM2cB0kc05W8f+YiLAKpXpKNs2mpkso8znzGvmF24gM2+u/7zK8\r\n"\
"UhsCAwEAAaNgMF4wHwYDVR0jBBgwFoAUDQv/vXbY21wPwXzsxvseWYw4GWAwHQYD\r\n"\
"VR0OBBYEFFM5tA1JSJrEXj8KjZmZMD8tCWoiMAwGA1UdEwEB/wQCMAAwDgYDVR0P\r\n"\
"AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQAiBq/gfdapVrboJyHYZ6NHghjY\r\n"\
"jb8CENcidcFLzsXQARfgqsKiM8it9NlC4/5pnYs5jT5efdQQIFrbNLgXKcsfQaUi\r\n"\
"7rrNKu8Fu/CqMk/l8fk2fUM3NYQ9+MJ7tlSMW7s45O9mmXVBCrJPpV0lEIdgG5r8\r\n"\
"uT+5PoVFg3n4KGg+ov+dDYpvGlQbpsFb2tcGeK3jTuFTfIRMXwjC+aqTpXjjRlr7\r\n"\
"jnXsJT0IArsFJFZLlrxSjoJnPPmMMW4xaFnOWRasDgHppzn/4veQho8W+8OG9W1a\r\n"\
"r8odHGjOBU5SXvaPFQLs0eqJwLUuGDMdbIgS9OuGhf7G4xUPy3k3OPCec8UZ\r\n"\
"-----END CERTIFICATE-----\r\n";

const uint32_t size_client_cert = sizeof(client_cert);

#else
#error "Client certificate should be inserted above"

const char *client_cert = NULL;
const uint32_t size_client_cert = 0;
#endif

#endif //CLIENT_CERT_H
