#ifndef CLIENT_PRIVATE_KEY_H
#define CLIENT_PRIVATE_KEY_H

#if 1
// For now the default key is for device_test_4
const char client_private_key [] =                                    \
"-----BEGIN RSA PRIVATE KEY-----\r\n"                                 \
"MIIEpAIBAAKCAQEA2PgjPYXkJ8X/Hl2zhD98loSzA8iXDB6UDxizeyVSKyIJRA1Z\r\n"\
"MBGVcc6S3HrwUtLBy/ttAnAUNNy+Mo22KN7Keq7GNvP3kWzOTrRW358kLj1h39+C\r\n"\
"PSTj9bq9KSJocjC5onPE7bEQJTwGL6amWbIHBu0dh7ogwFZvzU+TIYsF9/ovmek5\r\n"\
"EKXqj1+y/Xjq3fI1RxGJXVFrHVk9Vyc4JVCbnyiwoGZD48NgdlisBzTrWkkB3nlm\r\n"\
"KBQEv4JL4m7BRlJLeltwdEdmtnAkTALiE+jcxWnIY078pDkcUzZwHSRzTlbx/5iI\r\n"\
"sAqleko2zaamSyjzOfMa+YXbiAzb67/vMrxSGwIDAQABAoIBAQC6PkYByazPd2ZG\r\n"\
"6qfuHZEUo1QHK2h9PsJZMxrd2mtuGwlZIRwt5uohhvEJ0X35mnBAaNJqBUtTFSku\r\n"\
"u/Zhntyv8tay1Tjt3Dg71xG7Yx/rkUUypullEwWbKXC2npKJcsnmaPniDtuNGrk0\r\n"\
"rhidZfQiPefbWipC7++IjYX+hRfag5Hkv6diO0ZtJurGzAJg/0fGim7Om0vwMqVl\r\n"\
"5S5le5ELnxLE/tOKZGI1NsDkIJqUOmbSj5RptJcDuFzhXGH6SMmg3EnsAyz9jUyJ\r\n"\
"z0GQynpXfGfiYd9GYLVQczIdC1xlPsURrlLfd/d63gIN850gl85pY433H9o0psXb\r\n"\
"bpH6mfYBAoGBAP+rtZW8VAd6fVEoGhAAxRXnYqI1keAHnIrD+bCeXabsTsF81sRP\r\n"\
"C/cUAYGH+qrV36ix98o6gi6VVgPUAnIvpBRn+ajzgaNgkOcJCsWRSact6Z64jvpi\r\n"\
"zCbrLifc9pWARSFU8DL9glGIRTiX22sl4RSMcwVRqfmNzdPbtwdAhd23AoGBANk/\r\n"\
"q0hO63oNGxCpJNs93EN2Bp1biv/R4nXio2On9Z7AB4VBL9wnPzfBwO5hE9BwzY6z\r\n"\
"+gFPYqcE0wN/dHLO10MdRspgrS9h1r9XOsDqP6HHTl0TjVNUEKe2e5oD52qLQIMf\r\n"\
"NgCXsGojuUjb2QO30yjwQhb9kPSGCXfjhxj6dW69AoGAb6DC6ZuOfK1oZbTCnFYZ\r\n"\
"ttSN5hDJniz0lkm2jPy4Gxd101j0VEXHDZu4hJugQFKdEoSRkcQ17qzZH1bDsqNG\r\n"\
"WnqDMNcQtQqGebki8NvccpfDNr+R/ZSBWkS4pEL/joqwpDr3nOu+qGZ9ApabAI9L\r\n"\
"VLN1zM65DfJx+Zwmr43mZMUCgYAw9uOw+XCjYp7OA4F2FJw3bDuTbdWHURPchAdV\r\n"\
"Z765WAiZ5RZXZVUfSQEl+SVRHouF9VSMxQq0ICc7K5fgZHQqAUg6Rs3h1whiudNZ\r\n"\
"NbK/0L79xXFd7Z2PX1a+YNDgt6ADrZ4rRgUR9xlEraBc8SqbmIMc0WvBYRBzQAnr\r\n"\
"/E9JdQKBgQC5UjJ433hONLYvlqEDfmVCpBjxhtOCqsuL+/vdSqxxX/OSDqX4YMEj\r\n"\
"GZUKPl7yf8sav/G+Wv3qy1F4zTG+4JKKUfg049Tz7wk4cG6/rrbJgoQPQsZHNe/3\r\n"\
"U9EvxlGwXNwMWG6nFlO9yVCKEPwqa082w/Tke/hNq/aqsB7+JZS/0g==\r\n"\
"-----END RSA PRIVATE KEY-----\r\n";

const uint32_t size_client_private_key = sizeof(client_private_key);

#else
#error "Client private key should be inserted above"

const char *client_private_key = NULL;
const uint32_t size_client_private_key = 0;
#endif

#endif //CLIENT_PRIVATE_KEY_H
