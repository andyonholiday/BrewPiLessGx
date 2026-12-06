#ifndef QuietHours_H
#define QuietHours_H

#include "BPLSettings.h"
#include "TimeKeeper.h"
#include "TempControl.h"
#include "QuietPhase.h"
#include "TimeZoneRule.h"

extern QuietPhase appliedQuietPhase;

#define QUIET_PLAUSIBLE_EPOCH 1546265623

inline bool quietClockTrusted(time_t epoch){
	return TimeKeeper.isSynchronized() || epoch > QUIET_PLAUSIBLE_EPOCH;
}

inline int32_t quietUtcOffset(time_t epoch){
#ifdef LOCAL_TIME_ZONE
	static TimeZoneRule rule;
	static bool parsed = parseTimeZoneRule(LOCAL_TIME_ZONE, rule);
	if(parsed) return timeZoneOffsetAt(rule, epoch);
#endif
	return TimeKeeper.getTimezoneOffset();
}

inline uint32_t quietLocalSecondsOfDay(time_t epoch){
	int32_t local = (int32_t)(epoch % 86400) + quietUtcOffset(epoch) % 86400;
	return (uint32_t)((local + 86400) % 86400);
}

inline bool isQuietHoursActive(void){
	QuietHoursSettings *qh = theSettings.quietHoursSettings();
	if(!qh->enabled) return false;

	time_t epoch = TimeKeeper.getTimeSeconds();
	if(!quietClockTrusted(epoch)) return false;

	return quietWindowContains(qh->startMinutes, qh->endMinutes, quietLocalSecondsOfDay(epoch));
}

inline QuietPhase currentQuietPhase(void){
	QuietHoursSettings *qh = theSettings.quietHoursSettings();
	if(!qh->enabled) return QuietPhaseNormal;

	time_t epoch = TimeKeeper.getTimeSeconds();
	char mode = tempControl.getMode();

	QuietPhaseInput in;
	in.enabled = true;
	in.startMinutes = qh->startMinutes;
	in.endMinutes = qh->endMinutes;
	in.clockTrusted = quietClockTrusted(epoch);
	in.localSecondsOfDay = quietLocalSecondsOfDay(epoch);
	in.controllerAutomatic = mode != MODE_OFF && mode != MODE_TEST;
	in.compressorRunning = tempControl.stateIsCooling();
	in.compressorRunSeconds = tempControl.timeSinceIdle();
	in.minCoolSeconds = tempControl.cc.minCoolTime;
	return quietPhase(in);
}

#endif
