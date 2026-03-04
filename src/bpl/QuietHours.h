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

#define PRE_COOL_LEAD_MINUTES 30

inline bool isQuietHoursApproaching(void){
	QuietHoursSettings *qh = theSettings.quietHoursSettings();
	if(!qh->enabled) return false;

	time_t localTime = TimeKeeper.getLocalTimeSeconds();
	if(localTime == 0) return false;

	uint16_t nowMinutes = (uint16_t)((localTime % 86400) / 60);
	uint16_t start = qh->startMinutes;
	uint16_t leadStart = (start + 1440 - PRE_COOL_LEAD_MINUTES) % 1440;

	if(leadStart < start){
		// no midnight wrap in lead-up window
		return nowMinutes >= leadStart && nowMinutes < start;
	}else{
		// wraps midnight e.g. start=00:15 → leadStart=23:45
		return nowMinutes >= leadStart || nowMinutes < start;
	}
}

#endif
