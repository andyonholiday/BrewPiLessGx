#ifndef SystemConfiguration_H
#define SystemConfiguration_H

#include <stdint.h>

// 156 bytes, stored as raw bytes at the start of the settings file
typedef struct _SystemConfiguration{
    char  username[32];
    char  password[32];
    char  hostnetworkname[32];
    char  titlelabel[32];
    uint32_t  screenSaverTime;
    uint32_t  ip;
    uint32_t  gw;
    uint32_t  netmask;
    uint32_t dns;
    uint16_t  port;
    uint16_t  sleepTimeout;
    uint8_t passwordLcd;
    uint8_t wifiMode;
    uint8_t skin;
    uint8_t glycolChilling;
    uint8_t securedAp;
    uint8_t brightness;
    uint8_t _padding[2+16];
}SystemConfiguration;

#endif
