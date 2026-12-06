#ifndef SystemConfigCheck_H
#define SystemConfigCheck_H

#include <string.h>
#include <ArduinoJson.h>
#include "SystemConfiguration.h"

#define  KeySleepTime "aoff"
#define  KeyScreenSaverTime "saver"
#define  KeyPageTitle "title"
#define  KeyHostName "name"
#define  KeyPort     "port"
#define  KeyUsername  "user"
#define  KeyPassword  "pass"
#define  KeyProtect   "protect"
#define  KeyWifi      "wifi"
#define  KeySecuredAP "eap"
#define  KeyBrightness "bright"
#define  KeySkin "skin"
#define  KeyGlycol "glycol"

#define SYSCFG_WIFI_MODE_MIN 1
#define SYSCFG_WIFI_MODE_MAX 3
// WiFiSetup starts the hotspot without a password when the password is shorter than this
#define SYSCFG_HOTSPOT_PASSWORD_MIN 8

inline bool syscfgTextTerminated(const char *text, size_t size){
	return memchr(text, '\0', size) != NULL;
}

inline bool syscfgTextPresent(const char *text, size_t size){
	return syscfgTextTerminated(text, size) && text[0] != '\0';
}

inline bool syscfgWifiModeValid(long mode){
	return mode >= SYSCFG_WIFI_MODE_MIN && mode <= SYSCFG_WIFI_MODE_MAX;
}

template<size_t N>
inline bool syscfgReadText(char (&dst)[N], JsonVariantConst value){
	if(!value.is<const char*>()) return false;
	const char *src = value.as<const char*>();
	strncpy(dst, src, N - 1);
	dst[N - 1] = '\0';
	return true;
}

template<typename T>
inline void syscfgReadNumber(T &dst, JsonObjectConst root, const char *key){
	if(root.containsKey(key)) dst = root[key].as<T>();
}

// Applies a config page save to cfg. On any problem it returns false and leaves cfg untouched.
inline bool applySystemConfigurationJson(const char *json, SystemConfiguration &cfg){
	DynamicJsonDocument doc(JSON_OBJECT_SIZE(32) + JSON_ARRAY_SIZE(8) + strlen(json));
	if(deserializeJson(doc, json)) return false;
	JsonObjectConst root = doc.as<JsonObjectConst>();
	if(root.isNull()) return false;

	SystemConfiguration next = cfg;

	if(!syscfgReadText(next.hostnetworkname, root[KeyHostName])) return false;
	if(!syscfgReadText(next.username, root[KeyUsername])) return false;
	if(!syscfgReadText(next.password, root[KeyPassword])) return false;
	if(!root.containsKey(KeyWifi)) return false;
	long wifiMode = root[KeyWifi].as<long>();
	if(!syscfgWifiModeValid(wifiMode)) return false;
	next.wifiMode = (uint8_t)wifiMode;

	if(root.containsKey(KeyPageTitle) && !syscfgReadText(next.titlelabel, root[KeyPageTitle])) return false;
	syscfgReadNumber(next.port, root, KeyPort);
	syscfgReadNumber(next.passwordLcd, root, KeyProtect);
	syscfgReadNumber(next.securedAp, root, KeySecuredAP);
	syscfgReadNumber(next.screenSaverTime, root, KeyScreenSaverTime);
	syscfgReadNumber(next.sleepTimeout, root, KeySleepTime);
	syscfgReadNumber(next.skin, root, KeySkin);
	syscfgReadNumber(next.glycolChilling, root, KeyGlycol);
	syscfgReadNumber(next.brightness, root, KeyBrightness);

	if(!syscfgTextPresent(next.hostnetworkname, sizeof(next.hostnetworkname))) return false;
	if(!syscfgTextPresent(next.username, sizeof(next.username))) return false;
	if(!syscfgTextPresent(next.password, sizeof(next.password))) return false;
	if(next.securedAp && strlen(next.password) < SYSCFG_HOTSPOT_PASSWORD_MIN) return false;

	cfg = next;
	return true;
}

template<size_t N>
inline bool syscfgRepairText(char (&text)[N], const char (&fallback)[N], bool emptyAllowed){
	bool valid = emptyAllowed ? syscfgTextTerminated(text, N) : syscfgTextPresent(text, N);
	if(valid) return false;
	memcpy(text, fallback, N);
	return true;
}

// Replaces only the fields that are unusable. Returns true when anything changed.
inline bool repairSystemConfiguration(SystemConfiguration &cfg, const SystemConfiguration &defaults){
	bool changed = false;
	changed |= syscfgRepairText(cfg.hostnetworkname, defaults.hostnetworkname, false);
	changed |= syscfgRepairText(cfg.username, defaults.username, false);
	changed |= syscfgRepairText(cfg.password, defaults.password, false);
	changed |= syscfgRepairText(cfg.titlelabel, defaults.titlelabel, true);
	if(!syscfgWifiModeValid(cfg.wifiMode)){
		cfg.wifiMode = defaults.wifiMode;
		changed = true;
	}
	return changed;
}

#endif
