#include <unity.h>
#include "TimeZoneRule.h"

static const char *SYDNEY = "AEST-10AEDT,M10.1.0,M4.1.0/3";
static const char *LONDON = "GMT0BST,M3.5.0/1,M10.5.0";

static const int32_t HOUR = 3600;

static int32_t offsetAt(const char *rule, int64_t utc){
	TimeZoneRule tz;
	TEST_ASSERT_TRUE(parseTimeZoneRule(rule, tz));
	return timeZoneOffsetAt(tz, utc);
}

void setUp(void){}
void tearDown(void){}

void test_sydney_summer_and_winter(void){
	TEST_ASSERT_EQUAL(11 * HOUR, offsetAt(SYDNEY, 1767225600));
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt(SYDNEY, 1782864000));
}

void test_sydney_daylight_saving_ends_in_april(void){
	TEST_ASSERT_EQUAL(11 * HOUR, offsetAt(SYDNEY, 1775318400 - 1));
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt(SYDNEY, 1775318400));
}

void test_sydney_daylight_saving_starts_in_october(void){
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt(SYDNEY, 1791043200 - 1));
	TEST_ASSERT_EQUAL(11 * HOUR, offsetAt(SYDNEY, 1791043200));
}

void test_sydney_changeovers_in_later_years(void){
	TEST_ASSERT_EQUAL(11 * HOUR, offsetAt(SYDNEY, 1806768000 - 1));
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt(SYDNEY, 1806768000));
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt(SYDNEY, 1917446400 - 1));
	TEST_ASSERT_EQUAL(11 * HOUR, offsetAt(SYDNEY, 1917446400));
	TEST_ASSERT_EQUAL(11 * HOUR, offsetAt(SYDNEY, 1901721600 - 1));
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt(SYDNEY, 1901721600));
}

void test_last_sunday_rule_in_the_northern_hemisphere(void){
	TEST_ASSERT_EQUAL(0, offsetAt(LONDON, 1774746000 - 1));
	TEST_ASSERT_EQUAL(1 * HOUR, offsetAt(LONDON, 1774746000));
	TEST_ASSERT_EQUAL(1 * HOUR, offsetAt(LONDON, 1792890000 - 1));
	TEST_ASSERT_EQUAL(0, offsetAt(LONDON, 1792890000));
}

void test_zone_without_daylight_saving(void){
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt("AEST-10", 1767225600));
	TEST_ASSERT_EQUAL(10 * HOUR, offsetAt("AEST-10", 1782864000));
}

void test_half_hour_offset(void){
	TEST_ASSERT_EQUAL(9 * HOUR + 1800, offsetAt("ACST-9:30", 1782864000));
	TEST_ASSERT_EQUAL(10 * HOUR + 1800, offsetAt("ACST-9:30ACDT,M10.1.0,M4.1.0/3", 1767225600));
}

void test_bad_rules_are_refused(void){
	TimeZoneRule tz;
	TEST_ASSERT_FALSE(parseTimeZoneRule("", tz));
	TEST_ASSERT_FALSE(parseTimeZoneRule("AEST", tz));
	TEST_ASSERT_FALSE(parseTimeZoneRule("AEST-10AEDT", tz));
	TEST_ASSERT_FALSE(parseTimeZoneRule("AEST-10AEDT,M13.1.0,M4.1.0/3", tz));
	TEST_ASSERT_FALSE(parseTimeZoneRule("AEST-10AEDT,M10.6.0,M4.1.0/3", tz));
	TEST_ASSERT_FALSE(parseTimeZoneRule("AEST-10AEDT,J60,J300", tz));
	TEST_ASSERT_FALSE(parseTimeZoneRule(NULL, tz));
}

int main(void){
	UNITY_BEGIN();
	RUN_TEST(test_sydney_summer_and_winter);
	RUN_TEST(test_sydney_daylight_saving_ends_in_april);
	RUN_TEST(test_sydney_daylight_saving_starts_in_october);
	RUN_TEST(test_sydney_changeovers_in_later_years);
	RUN_TEST(test_last_sunday_rule_in_the_northern_hemisphere);
	RUN_TEST(test_zone_without_daylight_saving);
	RUN_TEST(test_half_hour_offset);
	RUN_TEST(test_bad_rules_are_refused);
	return UNITY_END();
}
