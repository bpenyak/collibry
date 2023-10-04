#ifndef CLIENT_CERT_H
#define CLIENT_CERT_H

#if 1
// For now the default certificate is for device_test_1
const char client_cert[] =                                            \
"-----BEGIN CERTIFICATE-----\r\n"                                     \
"MIIDWjCCAkKgAwIBAgIVAIo5269X56hVZIat0pYQl4WvZz0LMA0GCSqGSIb3DQEB\r\n"\
"CwUAME0xSzBJBgNVBAsMQkFtYXpvbiBXZWIgU2VydmljZXMgTz1BbWF6b24uY29t\r\n"\
"IEluYy4gTD1TZWF0dGxlIFNUPVdhc2hpbmd0b24gQz1VUzAeFw0yMzA5MjYxMTU3\r\n"\
"MDZaFw00OTEyMzEyMzU5NTlaMB4xHDAaBgNVBAMME0FXUyBJb1QgQ2VydGlmaWNh\r\n"\
"dGUwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDOMzTj5QiFOTQYWSX5\r\n"\
"F2bS0Bpt/kXqQaQbNitktRw9pIoaOpEEqG4D7+dMEnJD6Z2B4hntMaEaJtKd9Xuz\r\n"\
"Zv+5zrlHUWyIWq+Ow045Fg6OewXpqFZ3e3DNDbDdZcQoILyLXyD6/fArm/3/U7eF\r\n"\
"EJa73DXsJ4ktISB7cfGePcKwJO5QteXuypBUc41cbDEJokXXgnqajOyorCZz9c1x\r\n"\
"Fo8OQAtSepZPJbrI4bov48HJEzevYeL7TlifHH5DnysT0rpW89QAZkDqUV6+SksV\r\n"\
"fBmyA36NwJBM+e9UDxYLhFGajL1b0U/5M5jCVMBKBIWMOyf7UGuwKu8o0xHOwhgc\r\n"\
"mW4DAgMBAAGjYDBeMB8GA1UdIwQYMBaAFG/4GCZ9nywjI4l18uJ4z95YkHO1MB0G\r\n"\
"A1UdDgQWBBTfyluooBeHY4eWGqUYzSf0AnCc6zAMBgNVHRMBAf8EAjAAMA4GA1Ud\r\n"\
"DwEB/wQEAwIHgDANBgkqhkiG9w0BAQsFAAOCAQEALw/hyaknWMfFRcdUhNofAa8K\r\n"\
"+WeaVGdYk73h8D0CUwFb7+8DXljiDliPf5I5hibyMfrc20lUAe0ncn9pnSiRn2iQ\r\n"\
"7zuQ2AWQq+86ZUtp14jBsMXyKobd+z627d8M9tKHKPgk2ehPZCj11e6iznfuTxt0\r\n"\
"Ulngh9oK6LTe1s68CJiXspIZ/iYkg15GhWifkzSZKXfDQG0+eJIFlMl9DSVZBWLW\r\n"\
"od14VBh7+QxVg7pFfZpXhjPo/W2UI0Rcjou5cqqK2JpqTiY/BevWiCCWgfrtZ7rr\r\n"\
"khqaAfUYGV1unhRjf4cD9mJrLblXLlNcV7jTMSRTTsOz37VyqgIgRk/TH3Q1ig==\r\n"\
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
