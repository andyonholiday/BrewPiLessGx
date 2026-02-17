#ifndef QuietHours_H
#define QuietHours_H

#include "BPLSettings.h"
#include "TimeKeeper.h"

inline bool isQuietHoursActive(void){
	QuietHoursSettings *qh = theSettings.quietHoursSettings();
	if(!qh->enabled) return false;

	time_t localTime = TimeKeeper.getLocalTimeSeconds();
	if(localTime == 0) return false; // time not set

	uint16_t nowMinutes = (uint16_t)((localTime % 86400) / 60);
	uint16_t start = qh->startMinutes;
	uint16_t end = qh->endMinutes;

	if(start <= end){
		// same-day window e.g. 09:00-17:00
		return nowMinutes >= start && nowMinutes < end;
	}else{
		// wraps midnight e.g. 22:00-07:00
		return nowMinutes >= start || nowMinutes < end;
	}
}

#endif
