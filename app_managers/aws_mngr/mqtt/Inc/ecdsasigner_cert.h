#ifndef ECDSASIGNER_CERT_H
#define ECDSASIGNER_CERT_H

#if 1
// For now the default certificate is for device_ota_test

const char ecdsasigner_cert[] = 
"-----BEGIN CERTIFICATE-----\r\n"\
"MIIBojCCAUmgAwIBAgIUX3l+X8VQwYBuqKMOyPPKdT3MWBkwCgYIKoZIzj0EAwIw\r\n"\
"LzEtMCsGA1UEAwwkdmFkeW0ub3N0YXBjaHVrQGxlbWJlcmdzb2x1dGlvbnMuY29t\r\n"\
"MB4XDTIzMDkxODE1MzAzNloXDTI0MDkxNzE1MzAzNlowLzEtMCsGA1UEAwwkdmFk\r\n"\
"eW0ub3N0YXBjaHVrQGxlbWJlcmdzb2x1dGlvbnMuY29tMFkwEwYHKoZIzj0CAQYI\r\n"\
"KoZIzj0DAQcDQgAEtVvzyGYyyJLQyxlf7Nlj+2Hqsml9/aXRPR8jEfHXY8tbnqMb\r\n"\
"Mi03uFAkH0Y1nitHVu53PR4lIpb10DR2khzq0KNDMEEwCwYDVR0PBAQDAgeAMBMG\r\n"\
"A1UdJQQMMAoGCCsGAQUFBwMDMB0GA1UdDgQWBBTkLjQGQwVF2bErUAD5WjOK+89C\r\n"\
"eTAKBggqhkjOPQQDAgNHADBEAiBqdZ5MKp+L5DyUgZzQtPZe28TRssBGhsj5lVVR\r\n"\
"c2uIzgIgMXF9oV5A02UgO28YhkOwImiKWq3YOJslx20I2i2yyLk=\r\n"\
"-----END CERTIFICATE-----\r\n";


const uint32_t size_ecdsasigner_cert = sizeof(ecdsasigner_cert);

#else
#error "Client certificate should be inserted above"

const char *ecdsasigner_cert = NULL;
const uint32_t size_ecdsasigner_cert = 0;
#endif

#endif //ECDSASIGNER_CERT_H
