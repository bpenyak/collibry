#ifndef CLIENT_CERT_H
#define CLIENT_CERT_H

#if 1
// For now the default certificate is for device_test_1
const char client_cert[] =                                            \
"-----BEGIN CERTIFICATE-----\r\n"\
"MIIDWjCCAkKgAwIBAgIVANILm0hB/c90pZttWkyXglKVQWMPMA0GCSqGSIb3DQEB\r\n"\
"CwUAME0xSzBJBgNVBAsMQkFtYXpvbiBXZWIgU2VydmljZXMgTz1BbWF6b24uY29t\r\n"\
"IEluYy4gTD1TZWF0dGxlIFNUPVdhc2hpbmd0b24gQz1VUzAeFw0yMzEwMDUwOTAw\r\n"\
"MTlaFw00OTEyMzEyMzU5NTlaMB4xHDAaBgNVBAMME0FXUyBJb1QgQ2VydGlmaWNh\r\n"\
"dGUwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQC7/nJQACppzGlbfqNJ\r\n"\
"wRTfnvNKPh8Oo6jBcxqrCjuDzVdGNqr35W4EV4MgWzDD9hv0xLayvIyY+vQ/6Bj4\r\n"\
"Y/YMmeRC8rGcHunk6tjGLYaPNW1dlA/iS6Y+MwvackpXyMO/YxeYfk4BpBVxXxPm\r\n"\
"Bad2kMSJnLUj/cVLdfxt4yZKco6MSrtpRLx8wzwgWEBoysyrOB7t79k+k1uvtu48\r\n"\
"lr/N6LTyNj8z9AsY/sYTsKC86jxqTSVadwwIHm2C2jB92/DMYp+qWV0jWXVdBhQW\r\n"\
"z8+hZqJOFm+HbYcHumWvZUYEXN0Rouok+5k7WnBSSl9Brx0CcUS9RyoZAeceAITK\r\n"\
"9brDAgMBAAGjYDBeMB8GA1UdIwQYMBaAFEBWJ2UxRxB6kTFvD/86ZxIJqLiVMB0G\r\n"\
"A1UdDgQWBBTa2viGmKCfz206T955GDm4L3JRIzAMBgNVHRMBAf8EAjAAMA4GA1Ud\r\n"\
"DwEB/wQEAwIHgDANBgkqhkiG9w0BAQsFAAOCAQEAMcNRXLhfBvgPb3hNgx5dW/4w\r\n"\
"nKQUAUzttaXZO9PeNC3+eCe3T7umiidkLdm8Bhhs8RZlKYP6aLa8pRpSnz5XS4AN\r\n"\
"gD6KqQRvMOit/vx8kXAmIO5hyfmpO6q5070s5/CiTeD9vbXreXOkpUsh3k+rhsge\r\n"\
"3BfMZWkrG5glzExnfjUDEP08lMa74lgMO4p4MS5IVRYk2X1hh+th9VZacDVC1Hmm\r\n"\
"K597+TPHka9tSy32AAp5sKvhKpnX20FuN2+moc8v2SkXVQZjouF1CYJIgRJgmM/8\r\n"\
"70SIMjgrPN3tocthWyj+dlIdrK4PWvFxtx4q7QC4X1wL/uwyvxhyqMqOdbbXNw==\r\n"\
"-----END CERTIFICATE-----\r\n";

                             			  
// "-----BEGIN CERTIFICATE-----\r\n"									  \
// "MIIDWjCCAkKgAwIBAgIVAK869bFHKv2rmYFUx+wk1vWXvPZCMA0GCSqGSIb3DQEB\r\n"\
// "CwUAME0xSzBJBgNVBAsMQkFtYXpvbiBXZWIgU2VydmljZXMgTz1BbWF6b24uY29t\r\n"\
// "IEluYy4gTD1TZWF0dGxlIFNUPVdhc2hpbmd0b24gQz1VUzAeFw0yMzA3MTMxMzM1\r\n"\
// "MjZaFw00OTEyMzEyMzU5NTlaMB4xHDAaBgNVBAMME0FXUyBJb1QgQ2VydGlmaWNh\r\n"\
// "dGUwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDWOlHO8CPY1kLttDBF\r\n"\
// "sP+U/IxMyjGDcu6uQZ8gXC08tX2ueQgbnX78zIqi4FswCjnWFHvcJOqzY6mAs0P3\r\n"\
// "wRTJuO/8Ku4g2PN9gknNf83FFjViV5JzmvOP1l+hX22FMI26QVeWPWmIpozhJolu\r\n"\
// "2mgE1GFtOaY0QieWa6YGOzXIJLOIrbxsDFgLXXZfTadY1vEIqI7BZ4mqomGeM6H5\r\n"\
// "XBjMMfjTN1eNz4BTRBPoQOymS+hY34rnnVFaZ894xht1Pmz9e6W6M3efg2u2fPGm\r\n"\
// "ohufrrlm0OX4CkqtcmsJw/qjl/Sjtb7TqeMhGRUvCdE9RoThQBRjIyPfuQVG4EgE\r\n"\
// "LIHvAgMBAAGjYDBeMB8GA1UdIwQYMBaAFB3sPUkzEfQLGDFo4Ww4iUSbPWhQMB0G\r\n"\
// "A1UdDgQWBBSKquu7XIUAu/t2Z6Lb3n7GF0PI/DAMBgNVHRMBAf8EAjAAMA4GA1Ud\r\n"\
// "DwEB/wQEAwIHgDANBgkqhkiG9w0BAQsFAAOCAQEAclVNkwAp2x95gBj4bZNF45j2\r\n"\
// "CnONxcDvxtKhqWv0NJdDN3xbO+F83CzMf9jbO2hvtEwlz4ZOhhwmKDuHTZacBziE\r\n"\
// "ZkURV8y2ppkgzSsvlwIN9B8BCMpv0lFBT0EngD+5/7dW8bsFgfgxTMMjpta0ml1P\r\n"\
// "jCdIvXRzpKsaE8hfxZcmOguH/R2/6E49lik+wvgVTcdVem7P8s3aeirXXTwMCw0J\r\n"\
// "1LI0g3nFDQ5AjsRPF9K+g4aVLagBwVjn9GE6L8jT8XJaXuQpk28+5maJzJl5skpG\r\n"\
// "5HV00DAgbJXcwP/2yqL/sbtaxHsPk/rb4P0q5L3xxLmUmVH1fhJOBZTQeruc6g==\r\n"\
// "-----END CERTIFICATE-----\r\n";

const uint32_t size_client_cert = sizeof(client_cert);

#else
#error "Client certificate should be inserted above"

const char *client_cert = NULL;
const uint32_t size_client_cert = 0;
#endif

#endif //CLIENT_CERT_H
