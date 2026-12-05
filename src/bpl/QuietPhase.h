#ifndef QuietPhase_H
#define QuietPhase_H

#include <stdint.h>

#define PRE_COOL_LEAD_MINUTES 30

enum QuietPhase {
	QuietPhaseNormal,
	QuietPhasePreCool,
	QuietPhaseHold
};

struct QuietPhaseInput {
	bool enabled;
	uint16_t startMinutes;
	uint16_t endMinutes;
	bool clockTrusted;
	uint32_t localSecondsOfDay;
	bool controllerAutomatic;
	bool compressorRunning;
	uint32_t compressorRunSeconds;
	uint32_t minCoolSeconds;
};

inline bool quietWindowContains(uint16_t startMinutes, uint16_t endMinutes, uint32_t localSecondsOfDay){
	uint32_t nowMinutes = localSecondsOfDay / 60;
	if(startMinutes <= endMinutes){
		return nowMinutes >= startMinutes && nowMinutes < endMinutes;
	}
	return nowMinutes >= startMinutes || nowMinutes < endMinutes;
}

inline QuietPhase quietPhase(const QuietPhaseInput &in){
	const uint32_t secondsPerDay = 86400;
	const uint32_t leadSeconds = PRE_COOL_LEAD_MINUTES * 60;

	if(!in.enabled || !in.clockTrusted || !in.controllerAutomatic) return QuietPhaseNormal;
	if(in.startMinutes == in.endMinutes) return QuietPhaseNormal;

	uint32_t now = in.localSecondsOfDay % secondsPerDay;

	if(quietWindowContains(in.startMinutes, in.endMinutes, now)){
		// <= matches the controller, which only lets a cooling run end once it has passed the minimum
		bool finishingMinimumRun = in.compressorRunning && in.compressorRunSeconds <= in.minCoolSeconds;
		return finishingMinimumRun ? QuietPhaseNormal : QuietPhaseHold;
	}

	uint32_t secondsUntilStart = ((uint32_t)in.startMinutes * 60 + secondsPerDay - now) % secondsPerDay;
	if(secondsUntilStart > leadSeconds) return QuietPhaseNormal;

	uint32_t noStartSeconds = in.minCoolSeconds < leadSeconds ? in.minCoolSeconds : leadSeconds;
	if(secondsUntilStart <= noStartSeconds && !in.compressorRunning) return QuietPhaseHold;

	return QuietPhasePreCool;
}

#endif
