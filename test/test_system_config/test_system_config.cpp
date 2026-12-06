#include <unity.h>
#include "SystemConfigCheck.h"

static const char *PAGE_SAVE =
	"{\"saver\":\"180\",\"aoff\":\"30\",\"title\":\"Keezer\",\"name\":\"keezer\","
	"\"port\":\"80\",\"user\":\"brewer\",\"pass\":\"secret\",\"protect\":0,"
	"\"ip\":\"\",\"gw\":\"\",\"mask\":\"\",\"dns\":\"\",\"eap\":0,\"bright\":\"200\","
	"\"glycol\":1,\"wifi\":\"3\",\"skin\":\"0\"}";

static SystemConfiguration current(void){
	SystemConfiguration cfg;
	memset(&cfg, 0, sizeof(cfg));
	strcpy(cfg.username, "olduser");
	strcpy(cfg.password, "oldpass");
	strcpy(cfg.hostnetworkname, "oldname");
	strcpy(cfg.titlelabel, "Old title");
	cfg.port = 8080;
	cfg.wifiMode = 1;
	cfg.screenSaverTime = 60;
	cfg.sleepTimeout = 10;
	cfg.brightness = 255;
	cfg.skin = 2;
	return cfg;
}

static SystemConfiguration defaults(void){
	SystemConfiguration cfg;
	memset(&cfg, 0, sizeof(cfg));
	strcpy(cfg.username, "brewpiless");
	strcpy(cfg.password, "brewpiless");
	strcpy(cfg.hostnetworkname, "brewpiless");
	strcpy(cfg.titlelabel, "BrewPiLess");
	cfg.wifiMode = 3;
	return cfg;
}

static const char *rejectionReason(const char *json){
	SystemConfiguration cfg = current();
	SystemConfiguration before = cfg;
	const char *reason = NULL;
	TEST_ASSERT_FALSE(applySystemConfigurationJson(json, cfg, &reason));
	TEST_ASSERT_EQUAL_MEMORY(&before, &cfg, sizeof(cfg));
	TEST_ASSERT_NOT_NULL(reason);
	return reason;
}

static void assertRejectedAndUntouched(const char *json){
	rejectionReason(json);
}

void setUp(void){}
void tearDown(void){}

void test_page_save_applies_every_field(void){
	SystemConfiguration cfg = current();
	TEST_ASSERT_TRUE(applySystemConfigurationJson(PAGE_SAVE, cfg));
	TEST_ASSERT_EQUAL_STRING("keezer", cfg.hostnetworkname);
	TEST_ASSERT_EQUAL_STRING("Keezer", cfg.titlelabel);
	TEST_ASSERT_EQUAL_STRING("brewer", cfg.username);
	TEST_ASSERT_EQUAL_STRING("secret", cfg.password);
	TEST_ASSERT_EQUAL(80, cfg.port);
	TEST_ASSERT_EQUAL(3, cfg.wifiMode);
	TEST_ASSERT_EQUAL(180, cfg.screenSaverTime);
	TEST_ASSERT_EQUAL(30, cfg.sleepTimeout);
	TEST_ASSERT_EQUAL(200, cfg.brightness);
	TEST_ASSERT_EQUAL(1, cfg.glycolChilling);
	TEST_ASSERT_EQUAL(0, cfg.skin);
}

void test_missing_optional_fields_keep_their_values(void){
	SystemConfiguration cfg = current();
	TEST_ASSERT_TRUE(applySystemConfigurationJson(
		"{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":2}", cfg));
	TEST_ASSERT_EQUAL_STRING("keezer", cfg.hostnetworkname);
	TEST_ASSERT_EQUAL(2, cfg.wifiMode);
	TEST_ASSERT_EQUAL_STRING("Old title", cfg.titlelabel);
	TEST_ASSERT_EQUAL(8080, cfg.port);
	TEST_ASSERT_EQUAL(60, cfg.screenSaverTime);
	TEST_ASSERT_EQUAL(255, cfg.brightness);
	TEST_ASSERT_EQUAL(2, cfg.skin);
}

void test_empty_form_from_broken_page_is_rejected(void){
	assertRejectedAndUntouched(
		"{\"saver\":\"\",\"aoff\":\"\",\"title\":\"\",\"name\":\"\",\"port\":\"\","
		"\"user\":\"\",\"pass\":\"\",\"protect\":0,\"eap\":0,\"bright\":\"\",\"wifi\":\"\",\"skin\":\"\"}");
}

void test_empty_name_is_rejected(void){
	assertRejectedAndUntouched("{\"name\":\"\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":3}");
}

void test_empty_user_is_rejected(void){
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"\",\"pass\":\"secret\",\"wifi\":3}");
}

void test_empty_password_is_rejected(void){
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"\",\"wifi\":3}");
}

void test_missing_required_field_is_rejected(void){
	assertRejectedAndUntouched("{\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":3}");
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"pass\":\"secret\",\"wifi\":3}");
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"wifi\":3}");
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\"}");
}

void test_wifi_mode_out_of_range_is_rejected(void){
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":0}");
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":4}");
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":\"x\"}");
}

void test_text_where_a_string_belongs_must_be_a_string(void){
	assertRejectedAndUntouched("{\"name\":42,\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":3}");
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":3,\"title\":null}");
}

void test_secured_hotspot_needs_a_password_of_eight_characters(void){
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"1234567\",\"wifi\":3,\"eap\":1}");
	assertRejectedAndUntouched("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"1234567\",\"wifi\":3,\"eap\":\"1\"}");

	SystemConfiguration cfg = current();
	TEST_ASSERT_TRUE(applySystemConfigurationJson(
		"{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"12345678\",\"wifi\":3,\"eap\":1}", cfg));
	TEST_ASSERT_EQUAL(1, cfg.securedAp);
}

void test_open_hotspot_allows_a_short_password(void){
	SystemConfiguration cfg = current();
	TEST_ASSERT_TRUE(applySystemConfigurationJson(
		"{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"short\",\"wifi\":3,\"eap\":0}", cfg));
	TEST_ASSERT_EQUAL_STRING("short", cfg.password);
}

void test_turning_on_the_hotspot_password_checks_the_stored_password(void){
	SystemConfiguration cfg = current();
	strcpy(cfg.password, "short");
	SystemConfiguration before = cfg;
	TEST_ASSERT_FALSE(applySystemConfigurationJson(
		"{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"short\",\"wifi\":3,\"eap\":1}", cfg));
	TEST_ASSERT_EQUAL_MEMORY(&before, &cfg, sizeof(cfg));
}

void test_rejection_says_why(void){
	TEST_ASSERT_EQUAL_STRING("Enter a device name.",
		rejectionReason("{\"name\":\"\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":3}"));
	TEST_ASSERT_EQUAL_STRING("Enter a user name.",
		rejectionReason("{\"name\":\"keezer\",\"user\":\"\",\"pass\":\"secret\",\"wifi\":3}"));
	TEST_ASSERT_EQUAL_STRING("Enter a password.",
		rejectionReason("{\"name\":\"keezer\",\"user\":\"brewer\",\"wifi\":3}"));
	TEST_ASSERT_EQUAL_STRING("Choose a WiFi mode.",
		rejectionReason("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":0}"));
	TEST_ASSERT_EQUAL_STRING("The page title is not valid.",
		rejectionReason("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":3,\"title\":null}"));
	TEST_ASSERT_EQUAL_STRING("The password needs at least 8 characters when the hotspot password is on.",
		rejectionReason("{\"name\":\"keezer\",\"user\":\"brewer\",\"pass\":\"1234567\",\"wifi\":3,\"eap\":1}"));
	TEST_ASSERT_EQUAL_STRING("The settings could not be read.", rejectionReason("{\"name\":"));
}

void test_accepted_save_leaves_no_reason(void){
	SystemConfiguration cfg = current();
	const char *reason = "untouched";
	TEST_ASSERT_TRUE(applySystemConfigurationJson(PAGE_SAVE, cfg, &reason));
	TEST_ASSERT_NULL(reason);
}

void test_malformed_json_is_rejected(void){
	assertRejectedAndUntouched("");
	assertRejectedAndUntouched("{\"name\":");
	assertRejectedAndUntouched("[1,2,3]");
}

void test_long_text_is_cut_to_fit(void){
	SystemConfiguration cfg = current();
	TEST_ASSERT_TRUE(applySystemConfigurationJson(
		"{\"name\":\"0123456789012345678901234567890123456789\",\"user\":\"brewer\",\"pass\":\"secret\",\"wifi\":3}", cfg));
	TEST_ASSERT_EQUAL(31, strlen(cfg.hostnetworkname));
}

void test_restore_of_downloaded_backup_is_accepted(void){
	SystemConfiguration cfg = current();
	TEST_ASSERT_TRUE(applySystemConfigurationJson(
		"{\"title\":\"BrewPiLess\",\"name\":\"brewpiless\",\"user\":\"brewer\",\"pass\":\"secret\",\"port\":80,"
		"\"protect\":0,\"wifi\":3,\"saver\":180,\"aoff\":30,\"ip\":\"0.0.0.0\",\"gw\":\"0.0.0.0\","
		"\"mask\":\"0.0.0.0\",\"dns\":\"0.0.0.0\",\"skin\":0,\"glycol\":0,\"eap\":0,\"bright\":255,"
		"\"fid\":13123606,\"frsize\":4194304,\"fs\":196608,\"fsize\":4194304,\"date\":\"Dec  6 2026\","
		"\"mac\":[180,230,45,205,202,109],\"eskins\":[]}", cfg));
	TEST_ASSERT_EQUAL_STRING("brewpiless", cfg.hostnetworkname);
}

void test_repair_leaves_a_good_configuration_alone(void){
	SystemConfiguration cfg = current();
	SystemConfiguration before = cfg;
	TEST_ASSERT_FALSE(repairSystemConfiguration(cfg, defaults()));
	TEST_ASSERT_EQUAL_MEMORY(&before, &cfg, sizeof(cfg));
}

void test_repair_fixes_only_the_bad_fields(void){
	SystemConfiguration cfg = current();
	cfg.hostnetworkname[0] = '\0';
	cfg.wifiMode = 0;
	TEST_ASSERT_TRUE(repairSystemConfiguration(cfg, defaults()));
	TEST_ASSERT_EQUAL_STRING("brewpiless", cfg.hostnetworkname);
	TEST_ASSERT_EQUAL(3, cfg.wifiMode);
	TEST_ASSERT_EQUAL_STRING("olduser", cfg.username);
	TEST_ASSERT_EQUAL_STRING("oldpass", cfg.password);
	TEST_ASSERT_EQUAL_STRING("Old title", cfg.titlelabel);
	TEST_ASSERT_EQUAL(8080, cfg.port);
}

void test_repair_fixes_unterminated_text(void){
	SystemConfiguration cfg = current();
	memset(cfg.titlelabel, 'x', sizeof(cfg.titlelabel));
	memset(cfg.password, 'y', sizeof(cfg.password));
	TEST_ASSERT_TRUE(repairSystemConfiguration(cfg, defaults()));
	TEST_ASSERT_EQUAL_STRING("BrewPiLess", cfg.titlelabel);
	TEST_ASSERT_EQUAL_STRING("brewpiless", cfg.password);
	TEST_ASSERT_EQUAL_STRING("olduser", cfg.username);
}

void test_repair_allows_an_empty_title(void){
	SystemConfiguration cfg = current();
	cfg.titlelabel[0] = '\0';
	TEST_ASSERT_FALSE(repairSystemConfiguration(cfg, defaults()));
}

void test_repair_restores_an_empty_login(void){
	SystemConfiguration cfg = current();
	cfg.username[0] = '\0';
	TEST_ASSERT_TRUE(repairSystemConfiguration(cfg, defaults()));
	TEST_ASSERT_EQUAL_STRING("brewpiless", cfg.username);
	TEST_ASSERT_EQUAL_STRING("oldpass", cfg.password);
}

int main(void){
	UNITY_BEGIN();
	RUN_TEST(test_page_save_applies_every_field);
	RUN_TEST(test_missing_optional_fields_keep_their_values);
	RUN_TEST(test_empty_form_from_broken_page_is_rejected);
	RUN_TEST(test_empty_name_is_rejected);
	RUN_TEST(test_empty_user_is_rejected);
	RUN_TEST(test_empty_password_is_rejected);
	RUN_TEST(test_missing_required_field_is_rejected);
	RUN_TEST(test_wifi_mode_out_of_range_is_rejected);
	RUN_TEST(test_text_where_a_string_belongs_must_be_a_string);
	RUN_TEST(test_secured_hotspot_needs_a_password_of_eight_characters);
	RUN_TEST(test_open_hotspot_allows_a_short_password);
	RUN_TEST(test_turning_on_the_hotspot_password_checks_the_stored_password);
	RUN_TEST(test_rejection_says_why);
	RUN_TEST(test_accepted_save_leaves_no_reason);
	RUN_TEST(test_malformed_json_is_rejected);
	RUN_TEST(test_long_text_is_cut_to_fit);
	RUN_TEST(test_restore_of_downloaded_backup_is_accepted);
	RUN_TEST(test_repair_leaves_a_good_configuration_alone);
	RUN_TEST(test_repair_fixes_only_the_bad_fields);
	RUN_TEST(test_repair_fixes_unterminated_text);
	RUN_TEST(test_repair_allows_an_empty_title);
	RUN_TEST(test_repair_restores_an_empty_login);
	return UNITY_END();
}
