#include <unity.h>
#include "QuietPhase.h"

static uint32_t at(uint32_t hours, uint32_t minutes, uint32_t seconds = 0){
	return hours * 3600 + minutes * 60 + seconds;
}

static QuietPhaseInput overnight(uint32_t now){
	QuietPhaseInput in;
	in.enabled = true;
	in.startMinutes = 22 * 60;
	in.endMinutes = 7 * 60;
	in.clockTrusted = true;
	in.localSecondsOfDay = now;
	in.controllerAutomatic = true;
	in.compressorRunning = false;
	in.compressorRunSeconds = 0;
	in.minCoolSeconds = 180;
	return in;
}

static QuietPhaseInput running(QuietPhaseInput in, uint32_t seconds){
	in.compressorRunning = true;
	in.compressorRunSeconds = seconds;
	return in;
}

void setUp(void){}
void tearDown(void){}

void test_overnight_window(void){
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(overnight(at(12, 0))));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(overnight(at(22, 0))));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(overnight(at(23, 59, 59))));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(overnight(at(0, 0))));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(overnight(at(6, 59, 59))));
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(overnight(at(7, 0))));
}

void test_same_day_window(void){
	QuietPhaseInput in = overnight(at(9, 0));
	in.startMinutes = 9 * 60;
	in.endMinutes = 17 * 60;
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(in));
	in.localSecondsOfDay = at(16, 59, 59);
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(in));
	in.localSecondsOfDay = at(17, 0);
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
	in.localSecondsOfDay = at(3, 0);
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
}

void test_pre_cool_lead(void){
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(overnight(at(21, 29, 59))));
	TEST_ASSERT_EQUAL(QuietPhasePreCool, quietPhase(overnight(at(21, 30))));
	TEST_ASSERT_EQUAL(QuietPhasePreCool, quietPhase(overnight(at(21, 56, 59))));
}

void test_pre_cool_lead_crosses_midnight(void){
	QuietPhaseInput in = overnight(at(23, 44, 59));
	in.startMinutes = 15;
	in.endMinutes = 6 * 60;
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
	in.localSecondsOfDay = at(23, 45);
	TEST_ASSERT_EQUAL(QuietPhasePreCool, quietPhase(in));
	in.localSecondsOfDay = at(0, 5);
	TEST_ASSERT_EQUAL(QuietPhasePreCool, quietPhase(in));
	in.localSecondsOfDay = at(0, 15);
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(in));
}

void test_no_compressor_start_just_before_window(void){
	TEST_ASSERT_EQUAL(QuietPhasePreCool, quietPhase(overnight(at(21, 56, 59))));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(overnight(at(21, 57))));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(overnight(at(21, 59, 59))));
}

void test_running_compressor_carries_on_just_before_window(void){
	TEST_ASSERT_EQUAL(QuietPhasePreCool, quietPhase(running(overnight(at(21, 58)), 20)));
	TEST_ASSERT_EQUAL(QuietPhasePreCool, quietPhase(running(overnight(at(21, 59, 59)), 900)));
}

void test_compressor_finishes_minimum_run_inside_window(void){
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(running(overnight(at(22, 0)), 60)));
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(running(overnight(at(22, 2)), 180)));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(running(overnight(at(22, 2, 1)), 181)));
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(running(overnight(at(3, 0)), 2000)));
}

void test_no_start_period_is_capped_at_the_lead(void){
	QuietPhaseInput in = overnight(at(21, 20));
	in.minCoolSeconds = 3600;
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
	in.localSecondsOfDay = at(21, 30);
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(in));
}

void test_untrusted_clock_is_normal(void){
	QuietPhaseInput in = overnight(at(23, 0));
	in.clockTrusted = false;
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
	in.localSecondsOfDay = at(21, 45);
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
}

void test_disabled_is_normal(void){
	QuietPhaseInput in = overnight(at(23, 0));
	in.enabled = false;
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
}

void test_off_or_test_mode_is_normal(void){
	QuietPhaseInput in = overnight(at(23, 0));
	in.controllerAutomatic = false;
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
	in.localSecondsOfDay = at(21, 45);
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
}

void test_start_equal_to_end_is_never_quiet(void){
	QuietPhaseInput in = overnight(at(22, 0));
	in.endMinutes = in.startMinutes;
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
	in.localSecondsOfDay = at(21, 45);
	TEST_ASSERT_EQUAL(QuietPhaseNormal, quietPhase(in));
}

void test_quiet_wins_over_pre_cool(void){
	QuietPhaseInput in = overnight(at(21, 45));
	in.endMinutes = 21 * 60 + 50;
	TEST_ASSERT_EQUAL(QuietPhaseHold, quietPhase(in));
}

int main(void){
	UNITY_BEGIN();
	RUN_TEST(test_overnight_window);
	RUN_TEST(test_same_day_window);
	RUN_TEST(test_pre_cool_lead);
	RUN_TEST(test_pre_cool_lead_crosses_midnight);
	RUN_TEST(test_no_compressor_start_just_before_window);
	RUN_TEST(test_running_compressor_carries_on_just_before_window);
	RUN_TEST(test_compressor_finishes_minimum_run_inside_window);
	RUN_TEST(test_no_start_period_is_capped_at_the_lead);
	RUN_TEST(test_untrusted_clock_is_normal);
	RUN_TEST(test_disabled_is_normal);
	RUN_TEST(test_off_or_test_mode_is_normal);
	RUN_TEST(test_start_equal_to_end_is_never_quiet);
	RUN_TEST(test_quiet_wins_over_pre_cool);
	return UNITY_END();
}
