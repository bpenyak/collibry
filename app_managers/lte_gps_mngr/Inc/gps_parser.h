#ifndef _GPS_PARSER_H_
#define _GPS_PARSER_H_

#include <stdint.h>
#include "main.h"
#include "common_types.h"

typedef struct
{
	float latitude;
	float longtitude;
	uint32_t timestamp;
	float altitude;
	float speed;
	float course;
} gps_parse_data_t;

RV_t gps_parse_cgps(char *buf, gps_parse_data_t *gps_data);

#endif // _GPS_PARSER_H_
