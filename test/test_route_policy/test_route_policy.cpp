#include <unity.h>
#include <string.h>
#include "RoutePolicy.h"

static RouteHasParam params(const char *present){
	return [present](const char *name){
		return present != NULL && strcmp(present, name) == 0;
	};
}

static bool getNeedsLogin(const char *path, const char *param = NULL){
	return routeNeedsLogin(path, true, params(param));
}

static bool postNeedsLogin(const char *path){
	return routeNeedsLogin(path, false, params(NULL));
}

void setUp(void){}
void tearDown(void){}

void test_every_change_needs_login(void){
	const char *paths[] = {
		"/time", "/rh", "/ptc", "/quiethours", "/tschedule", "/config", "/mqtt",
		"/log", "/psi", "/fputs", "/list", "/rm", "/wificon", "/wifidisc", "/anything"
	};
	for(const char *p : paths){
		TEST_ASSERT_TRUE_MESSAGE(postNeedsLogin(p), p);
	}
}

void test_pages_status_and_charts_stay_open(void){
	const char *paths[] = {
		"/", "/index.htm", "/control.htm", "/config.htm", "/getstatus", "/time",
		"/quiethours", "/tschedule", "/ptc", "/chart.php", "/loglist.php", "/dygraph-combined.js"
	};
	for(const char *p : paths){
		TEST_ASSERT_FALSE_MESSAGE(getNeedsLogin(p), p);
	}
}

void test_settings_and_device_actions_need_login_to_read(void){
	const char *paths[] = {
		"/config", "/erasewifisetting", "/restart", "/wifiscan", "/wificon", "/wifidisc", "/coredump"
	};
	for(const char *p : paths){
		TEST_ASSERT_TRUE_MESSAGE(getNeedsLogin(p), p);
	}
}

void test_mqtt_status_is_open_but_settings_are_not(void){
	TEST_ASSERT_FALSE(getNeedsLogin("/mqtt", "status"));
	TEST_ASSERT_TRUE(getNeedsLogin("/mqtt"));
}

void test_remote_logging_settings_need_login(void){
	TEST_ASSERT_TRUE(getNeedsLogin("/log", "data"));
	TEST_ASSERT_FALSE(getNeedsLogin("/log"));
}

void test_log_list_and_download_open_but_changes_need_login(void){
	TEST_ASSERT_FALSE(getNeedsLogin("/loglist.php"));
	TEST_ASSERT_FALSE(getNeedsLogin("/loglist.php", "dl"));
	TEST_ASSERT_TRUE(getNeedsLogin("/loglist.php", "rm"));
	TEST_ASSERT_TRUE(getNeedsLogin("/loglist.php", "start"));
	TEST_ASSERT_TRUE(getNeedsLogin("/loglist.php", "stop"));
}

void test_private_files_need_login_including_compressed_copies(void){
	TEST_ASSERT_TRUE(getNeedsLogin("/bpl.cfg"));
	TEST_ASSERT_TRUE(getNeedsLogin("/bpl.cfg.gz"));
	TEST_ASSERT_TRUE(getNeedsLogin("/bpl.cfg.new"));
	TEST_ASSERT_TRUE(getNeedsLogin("/eeprom_settings"));
	TEST_ASSERT_FALSE(getNeedsLogin("/bpl.cf"));
}

void test_paths_match_exactly(void){
	TEST_ASSERT_FALSE(getNeedsLogin("/configuration.htm"));
	TEST_ASSERT_FALSE(getNeedsLogin("/config.htm"));
	TEST_ASSERT_FALSE(getNeedsLogin("/restarted"));
}

int main(void){
	UNITY_BEGIN();
	RUN_TEST(test_every_change_needs_login);
	RUN_TEST(test_pages_status_and_charts_stay_open);
	RUN_TEST(test_settings_and_device_actions_need_login_to_read);
	RUN_TEST(test_mqtt_status_is_open_but_settings_are_not);
	RUN_TEST(test_remote_logging_settings_need_login);
	RUN_TEST(test_log_list_and_download_open_but_changes_need_login);
	RUN_TEST(test_private_files_need_login_including_compressed_copies);
	RUN_TEST(test_paths_match_exactly);
	return UNITY_END();
}
