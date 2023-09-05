#ifndef CLIENT_PRIVATE_KEY_H
#define CLIENT_PRIVATE_KEY_H

#if 1
// For now the default key is for device_test_1
const char client_private_key [] =                                    \
"-----BEGIN RSA PRIVATE KEY-----\r\n"                                 \
"MIIEowIBAAKCAQEA1jpRzvAj2NZC7bQwRbD/lPyMTMoxg3LurkGfIFwtPLV9rnkI\r\n"\
"G51+/MyKouBbMAo51hR73CTqs2OpgLND98EUybjv/CruINjzfYJJzX/NxRY1YleS\r\n"\
"c5rzj9ZfoV9thTCNukFXlj1piKaM4SaJbtpoBNRhbTmmNEInlmumBjs1yCSziK28\r\n"\
"bAxYC112X02nWNbxCKiOwWeJqqJhnjOh+VwYzDH40zdXjc+AU0QT6EDspkvoWN+K\r\n"\
"551RWmfPeMYbdT5s/XulujN3n4NrtnzxpqIbn665ZtDl+ApKrXJrCcP6o5f0o7W+\r\n"\
"06njIRkVLwnRPUaE4UAUYyMj37kFRuBIBCyB7wIDAQABAoIBAQDOy2czKo5//3yF\r\n"\
"9x1t+MkO6acJbVjUefq7Da9szm4An3WeGUlhVuxBXbUqOwbrXcOsywMxZBWHa1ox\r\n"\
"WVrv61uEylgnBM3vuV16N23EyG06phCMSNqfa+FXZOnVXcfb/R2iwPaqmceo2JU/\r\n"\
"tjKOZphoqRcPF8o/wehzBKE0fK2S705j1ccPyN2U1hYHtBm3PgFn0k42Z/om+zcB\r\n"\
"zAEhVvU6HZ7kkpvDIWraeSz9TKn+9k534sRKRTp2MoJsx/V5+p+rOSspm2bumhrA\r\n"\
"9jOC8B8Vb/ujnI/Gxw9Zx8bV6jojbdPaDQuPrvEApIDKkF+WYCwywUm7LUnHepLM\r\n"\
"poIbsWeZAoGBAPGPyQBoWVgkLP1YIP21PFeTkMCxMv19MW3vLgryTvXjHWHYXlEH\r\n"\
"y53sHSWyJwgEHkRRD36iphgH88UNdi7ldWV6Z1kDZJ90SmRRzy6dzC0MeLKWY2be\r\n"\
"KBP9tAiJDjSfDB47nyHpq+C/ODtTz+YJYhwlCyWtODriQkh3zFs9nXqzAoGBAOMI\r\n"\
"SkWpSldIUjrjqTYTLYhq+T6wfYN6PHBwtlZtHkqp+W3QI067aMlRigBkCh9Pip0Z\r\n"\
"EQHchFBQKbwKGFvy13DSQ4i3zRkf9PaxVGH447btkTl5pch6CiMIZm3wkN5JXvWo\r\n"\
"sl48w2yFs2j0uizT0Z9bQaH9QEDJOpiJz5pk5mnVAoGARXbRmFppht0wStIy+oJJ\r\n"\
"je2TbLYIMbj0o+Zp2SAA8NiUtHRh+u9A8HLbluF6M+XrRj4BNKtVFAgFY58RYz78\r\n"\
"2WevnHtLTkdEtUCJUaBy/GlftAtnHke4QrdsNCAlg6BQ/cirZDcsA/85DmZ1nHMK\r\n"\
"UYmdgQIk71ntMaWxkHNRe90CgYA8kkCml0UTRmNR/N1vZOx4AfpfpFzIUDuB0ECF\r\n"\
"jHVRfEnk52wUHGIXnB6Sfh5JPkKAKWjlMz1F5C1OUu8u0PpzylVkS413z5PeoW8e\r\n"\
"+HVgn79oMzFs7Ep6EEqruEweUjr4lbqI8/M7p+w261wki5rYxlMbceLLpiRxAAuY\r\n"\
"aKUkxQKBgEUAWIewYJk5ycZDGhclakQ/witI1DlHqb7aZrNXeUJ2JTmDDtHC9g8H\r\n"\
"/mtt+MywhyU3cn3MbpQezNBZO0un/WMsVicSxvUghIOemPafdnhh9pIPDbGAWLOe\r\n"\
"fSLfR51cVaRabjaiX2/f5IBYHkYxBU3P4YTXRsvjujbmn5u7DxIj\r\n"            \
"-----END RSA PRIVATE KEY-----\r\n";

const uint32_t size_client_private_key = sizeof(client_private_key);

#else
#error "Client private key should be inserted above"

const char *client_private_key = NULL;
const uint32_t size_client_private_key = 0;
#endif

#endif //CLIENT_PRIVATE_KEY_H
