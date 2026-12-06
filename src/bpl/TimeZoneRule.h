#ifndef TimeZoneRule_H
#define TimeZoneRule_H

#include <stdint.h>
#include <ctype.h>

// A POSIX TZ rule of the form STDoffset[DST[offset],Mm.w.d[/time],Mm.w.d[/time]],
// for example "AEST-10AEDT,M10.1.0,M4.1.0/3". Offsets here are seconds east of UTC.
struct TimeZoneTransition {
	uint8_t month;
	uint8_t week;
	uint8_t weekday;
	int32_t secondsIntoDay;
};

struct TimeZoneRule {
	int32_t standardOffset;
	bool hasDaylightSaving;
	int32_t daylightOffset;
	TimeZoneTransition start;
	TimeZoneTransition end;
};

inline const char *tzSkipName(const char *p){
	const char *begin = p;
	while(*p && isalpha((unsigned char)*p)) p++;
	return (p - begin >= 3) ? p : 0;
}

inline const char *tzReadNumber(const char *p, int32_t &value, int32_t max){
	if(!isdigit((unsigned char)*p)) return 0;
	value = 0;
	while(isdigit((unsigned char)*p)){
		value = value * 10 + (*p - '0');
		if(value > max) return 0;
		p++;
	}
	return p;
}

inline const char *tzReadTime(const char *p, int32_t &seconds){
	int sign = 1;
	if(*p == '+' || *p == '-'){
		if(*p == '-') sign = -1;
		p++;
	}
	int32_t hours, minutes = 0, secs = 0;
	if(!(p = tzReadNumber(p, hours, 167))) return 0;
	if(*p == ':'){
		if(!(p = tzReadNumber(p + 1, minutes, 59))) return 0;
		if(*p == ':' && !(p = tzReadNumber(p + 1, secs, 59))) return 0;
	}
	seconds = sign * (hours * 3600 + minutes * 60 + secs);
	return p;
}

inline const char *tzReadTransition(const char *p, TimeZoneTransition &t){
	if(*p != 'M') return 0;
	int32_t month, week, weekday;
	if(!(p = tzReadNumber(p + 1, month, 12)) || month < 1 || *p != '.') return 0;
	if(!(p = tzReadNumber(p + 1, week, 5)) || week < 1 || *p != '.') return 0;
	if(!(p = tzReadNumber(p + 1, weekday, 6))) return 0;
	t.month = (uint8_t)month;
	t.week = (uint8_t)week;
	t.weekday = (uint8_t)weekday;
	t.secondsIntoDay = 2 * 3600;
	if(*p == '/' && !(p = tzReadTime(p + 1, t.secondsIntoDay))) return 0;
	return p;
}

inline bool parseTimeZoneRule(const char *text, TimeZoneRule &rule){
	if(!text) return false;
	const char *p = tzSkipName(text);
	if(!p) return false;
	int32_t posixOffset;
	if(!(p = tzReadTime(p, posixOffset))) return false;
	rule.standardOffset = -posixOffset;
	rule.hasDaylightSaving = false;
	rule.daylightOffset = rule.standardOffset;
	if(*p == '\0') return true;

	if(!(p = tzSkipName(p))) return false;
	rule.daylightOffset = rule.standardOffset + 3600;
	if(*p != ',' && *p != '\0'){
		if(!(p = tzReadTime(p, posixOffset))) return false;
		rule.daylightOffset = -posixOffset;
	}
	if(*p != ',' || !(p = tzReadTransition(p + 1, rule.start))) return false;
	if(*p != ',' || !(p = tzReadTransition(p + 1, rule.end))) return false;
	if(*p != '\0') return false;
	rule.hasDaylightSaving = true;
	return true;
}

inline int64_t tzDaysFromCivil(int64_t y, int32_t m, int32_t d){
	y -= m <= 2;
	int64_t era = (y >= 0 ? y : y - 399) / 400;
	int64_t yoe = y - era * 400;
	int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + doe - 719468;
}

inline int64_t tzYearOfDay(int64_t days){
	days += 719468;
	int64_t era = (days >= 0 ? days : days - 146096) / 146097;
	int64_t doe = days - era * 146097;
	int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	int64_t mp = (5 * doy + 2) / 153;
	int64_t month = mp < 10 ? mp + 3 : mp - 9;
	return yoe + era * 400 + (month <= 2);
}

inline int32_t tzDaysInMonth(int64_t year, int32_t month){
	return (int32_t)(tzDaysFromCivil(month == 12 ? year + 1 : year, month == 12 ? 1 : month + 1, 1)
		- tzDaysFromCivil(year, month, 1));
}

inline int64_t tzTransitionLocalSeconds(const TimeZoneTransition &t, int64_t year){
	int64_t first = tzDaysFromCivil(year, t.month, 1);
	int32_t firstWeekday = (int32_t)(((first % 7) + 7 + 4) % 7);
	int32_t day = 1 + (t.weekday - firstWeekday + 7) % 7 + (t.week - 1) * 7;
	while(day > tzDaysInMonth(year, t.month)) day -= 7;
	return (first + day - 1) * 86400 + t.secondsIntoDay;
}

inline int32_t timeZoneOffsetAt(const TimeZoneRule &rule, int64_t utc){
	if(!rule.hasDaylightSaving) return rule.standardOffset;

	int64_t localStandard = utc + rule.standardOffset;
	int64_t days = (localStandard >= 0 ? localStandard : localStandard - 86399) / 86400;
	int64_t year = tzYearOfDay(days);

	int64_t start = tzTransitionLocalSeconds(rule.start, year) - rule.standardOffset;
	int64_t end = tzTransitionLocalSeconds(rule.end, year) - rule.daylightOffset;

	bool daylight = (start < end) ? (utc >= start && utc < end) : (utc >= start || utc < end);
	return daylight ? rule.daylightOffset : rule.standardOffset;
}

#endif
