#ifndef RoutePolicy_H
#define RoutePolicy_H

#include <string.h>
#include <functional>

typedef std::function<bool(const char *name)> RouteHasParam;

inline bool routeStartsWith(const char *path, const char *prefix){
	return strncmp(path, prefix, strlen(prefix)) == 0;
}

inline bool routeIsPrivateFile(const char *path){
	return routeStartsWith(path, "/bpl.cfg") || routeStartsWith(path, "/eeprom_");
}

// Covers the routes served by BrewPiWebHandler, LogHandler, NetworkConfig and CoredumpHandler.
inline bool routeNeedsLogin(const char *path, bool isGet, const RouteHasParam &hasParam){
	static const char *const alwaysPrivate[] = {
		"/config", "/erasewifisetting", "/restart",
		"/wifiscan", "/wificon", "/wifidisc", "/coredump"
	};

	if(!isGet) return true;
	for(const char *p : alwaysPrivate){
		if(strcmp(path, p) == 0) return true;
	}
	if(strcmp(path, "/mqtt") == 0) return !hasParam("status");
	if(strcmp(path, "/log") == 0) return hasParam("data");
	if(strcmp(path, "/loglist.php") == 0) return hasParam("rm") || hasParam("start") || hasParam("stop");
	return routeIsPrivateFile(path);
}

#endif
