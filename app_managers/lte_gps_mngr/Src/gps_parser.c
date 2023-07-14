#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <stdbool.h>
#include "gps_parser.h"

#define CGPSINFO_STR        "+CGPSINFO:"
#define CGPSINFO_SEPARATOR  ","

RV_t gps_parse_cgps(char *buf, gps_parse_data_t *gps_data)
{
	assert_param(buf && gps_data);

	RV_t status = RV_FAILURE;
	gps_parse_data_t temp_gps_data;
    char c;
    int val;
    struct tm temp_time;
    bool time_present = false;
    bool date_present = false;

    do
    {
		// --- get Latitude from buffer ---
		buf = strstr(buf, CGPSINFO_STR);
		if (NULL == buf)
		{
			break;
		}

		buf += strlen(CGPSINFO_STR);

		temp_gps_data.latitude = atof(buf);
		if (temp_gps_data.latitude == 0.0f)
		{
			// no latitude data
			temp_gps_data.latitude = NAN;
		}
		else
		{
			// convert to decimal degrees
			// save degrees before comma into temporarly value
			val = temp_gps_data.latitude / 100;
			temp_gps_data.latitude -= (val * 100);
			temp_gps_data.latitude /= 60;
			temp_gps_data.latitude += val;
			val = 0;
		}

		// get North or South pole sign
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		// skip the separator
		buf += strlen(CGPSINFO_SEPARATOR);
		// get pole sign
		c = buf[0];
		if (c == 'N' || c == 'n')
		{
			// we are okay, no changes needed
		}
		else if (c == 'S' || c == 's')
		{
			// need to invert latitude
			temp_gps_data.latitude *= (-1);
		}
		else
		{
			// incorrect pole sign, data is corrupted
			temp_gps_data.latitude = NAN;
		}

		//  --- get Longtitude from buffer ---
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		// skip the separator
		buf += strlen(CGPSINFO_SEPARATOR);

		temp_gps_data.longtitude = atof(buf);
		if (temp_gps_data.longtitude == 0.0f)
		{
			// no longtitude data
			temp_gps_data.longtitude = NAN;
		}
		else
		{
			// convert to decimal degrees
			// save degrees before comma into temporarly value
			val = temp_gps_data.longtitude / 100;
			temp_gps_data.longtitude -= (val * 100);
			temp_gps_data.longtitude /= 60;
			temp_gps_data.longtitude += val;
			val = 0;
		}

		// get East or West sign
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		// skip the separator
		buf += strlen(CGPSINFO_SEPARATOR);
		// get pole sign
		c = buf[0];
		if (c == 'E' || c == 'e')
		{
			// we are okay, no changes needed
		}
		else if (c == 'W' || c == 'w')
		{
			// need to invert latitude
			temp_gps_data.longtitude *= (-1);
		}
		else
		{
			// incorrect pole sign, data is corrupted
			temp_gps_data.longtitude = NAN;
		}

		// --- get date ---
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		// skip the separator
		buf += strlen(CGPSINFO_SEPARATOR);
		val = atoi(buf);
		if (0 != val)
		{
			temp_time.tm_mday = val / 10000;
			temp_time.tm_mon = (val - (temp_time.tm_mday * 10000)) / 100;
			temp_time.tm_year = ((val - ((temp_time.tm_mday * 10000))) - (temp_time.tm_mon * 100)) + 100;

			// set other elements of date-time structure to 0
			temp_time.tm_wday = 0;
			temp_time.tm_yday = 0;
			temp_time.tm_isdst = 0;

			if (temp_time.tm_mon > 0)
			{
				// subs 1 because tm_mon should start from 0
				temp_time.tm_mon -= 1;
			}

			date_present = true;
			val = 0;
		}

		// --- get time ---
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		buf += strlen(CGPSINFO_SEPARATOR);
		val = atoi(buf);
		if (0 != val)
		{
			temp_time.tm_hour = val / 10000;
			temp_time.tm_min = (val - (temp_time.tm_hour * 10000)) / 100;
			temp_time.tm_sec = (val - ((temp_time.tm_hour * 10000))) - (temp_time.tm_min * 100);
			time_present = true;
			val = 0;
		}
		// create timestamp from tm
		if (time_present && date_present)
		{
			temp_gps_data.timestamp = mktime(&temp_time);
		}
		else
		{
			temp_gps_data.timestamp = 0;
		}

		// --- get altitude ---
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		buf += strlen(CGPSINFO_SEPARATOR);
		temp_gps_data.altitude = atof(buf);
		if (temp_gps_data.altitude == 0.0f)
		{
			temp_gps_data.altitude = NAN;
		}

		// --- get speed ---
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		buf += strlen(CGPSINFO_SEPARATOR);
		temp_gps_data.speed = atof(buf);
		// speed can be equal to 0

		// --- get course ---
		buf = strstr(buf, CGPSINFO_SEPARATOR);
		if (NULL == buf)
		{
			break;
		}
		buf += strlen(CGPSINFO_SEPARATOR);
		temp_gps_data.course = atof(buf);
		// course can be equal to 0

		memcpy(gps_data, &temp_gps_data, sizeof(gps_parse_data_t));
		status = RV_SUCCESS;
	} while (0);

    return status;
}
