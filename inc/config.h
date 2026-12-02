#ifndef _CONFIG_H_
#define _CONFIG_H_

// Define library version
#define SGDK_VERSION        2.00

// Set to 1 to enable debugging tools
#define LIB_DEBUG           0

// Set to 1 to enable bank switch support (for ROM > 4MB)
#define ENABLE_BANK_SWITCH  1

// Set to 1 to enable MegaWiFi support
#define MODULE_MEGAWIFI     0

// Set to 1 to enable EverDrive support
#define MODULE_EVERDRIVE    0

// Set to 1 to enable FAT16 support (requires EverDrive)
#define MODULE_FAT16        0

// Set to 1 to enable Link Cable protocol
#define MODULE_LINK_CABLE   0

// Set to 1 to enable PCM single channel sample player driver
#define Z80_DRIVER_PCM      1

// Set to 1 to enable 2 channels ADPCM sample player driver
#define Z80_DRIVER_2ADPCM   1

// Set to 1 to enable 4 channels PCM sample player driver
#define Z80_DRIVER_4PCM     1

// Set to 1 to enable 4 channels PCM sample player driver with volume control
#define Z80_DRIVER_4PCM_ENV 1

// Set to 1 to enable VGM music player driver
#define Z80_DRIVER_VGM      1

// Set to 1 to enable XGM music player driver
#define Z80_DRIVER_XGM      1

// Set to 1 to enable XGM2 music player driver
#define Z80_DRIVER_XGM2     1

// Set to 1 to enable software Math functions
#define MATH_BIG_TABLES     0

// Set to 1 to enable standard libc replacement
#define ENABLE_NEWLIB       0

#endif
