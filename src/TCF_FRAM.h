#define FRAMLEN_TCF     49999 // space reserved for the framework, the public read/write methods all ensure there is no external access to this area
#define FRAM_FW_VERSION 1

// 10 - 199 FW backend type stuff
#define FP_CHECK      2  // double
#define FP_CHECK_VAL  3.12
#define FP_VER_FRAM   10 // U16
#define FP_VER_MAJOR  12 // U8
#define FP_VER_MINOR  13 // U8
#define FP_VER_PATCH  14 // U8
#define FP_FRAM_SIZE  15 // U32
#define FP_BOOT_COUNT 19 // U32

// 200 - 1000 Threading (fits up to 160)
#define FP_FWT_INTERVALS 200 // U32
#define FP_FWT_PAUSED    840 // U8

// 1000 - 1399 Data calculation
#define FP_BME_OFFSET_TEMP    1000 // double
#define FP_BME_OFFSET_HUMID   1008 // double
#define FP_BME_OFFSET_HPA     1016 // double
#define FP_BMP_OFFSET_Temp    1024 // double
#define FP_BMP_OFFSET_HPA     1032 // double
#define FP_ICM_OFFSET_PITCH   1040 // double
#define FP_ICM_OFFSET_ROLL    1048 // double
#define FP_ICM_OFFSET_HEADING 1056 // double

// 1400 - 1499 Compass calibration
#define FP_ICM_MAX    1400 // 3 doubles
#define FP_ICM_MIN    1425 // 3 doubles
#define FP_ICM_OFFSET 1450 // 3 doubles
#define FP_ICM_SCALE  1475 // 3 doubles

// 1500 - 1699 CAN filters (holds 49 u32 message ids (CANBUS_FILTER_MAX))
#define FP_CAN_FILTER_METH  1500 // U8
// 1501 unused
// 1502 unused
// 1503 unused
#define FP_CAN_FILTER_START 1504
#define FP_CAN_FILTER_END   1699

// 1700 - 2499 not yet used

// 2500 - 3299 Preferences
#define FP_SEALEVEL    2500 // DBL
#define FP_FORMAT_DATE 2508 // U8
#define FP_FORMAT_TIME 2509 // U8
#define FP_FORMAT_TEMP 2510 // U8
#define FP_FORMAT_DIST 2511 // U8
#define FP_SHOW_SECS   2512 // U8
#define FP_SHOW_CC     2513 // U8
#define FP_SEREGION    2514 // U8
#define FP_TIMEZONE    2515 // U8

// 3300 - 4999 Libraries (~50-75 libraries)
#define FP_LIBRARIES_START 3300 // name len (u8), name (chars), major (u8), minor (u8), patch (u8)
#define FP_LIBRARIES_END   4999

// 5000 - 19999 App info (~200-300 app headers)
#define FP_APPINFO_START 5000
#define FP_APPINFO_END   19999

// 20000 - 39999 Script info (~250-363 script headers) (rn script headers are 50-75 bytes long, adding in the 5 bytes needed for backtask gets us to the total possible 250-363 number)
#define FP_SCRIPTINFO_START 20000
#define FP_SCRIPTINFO_END   39999

// 40000 - 49999 not yet used

// Start of user storage (for apps and scripts)
#define FP_USER_START 50000













// FRAM 2
#define FRAM2LEN_TCF 1000
#define FRAM2_FW_VERSION 1

// 10 - 99 FW backend type stuff
#define FP2_CHECK      10 // U8
#define FP2_VER_FRAM   11 // U8
#define FP2_FRAM_SIZE  12 // U32