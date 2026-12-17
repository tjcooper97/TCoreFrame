#include "TCF_Config.h"

  
// SPI
  #ifndef TPC_HW_FRAM_CSPIN
    #error "TPC_HW_FRAM_CSPIN has not been defined in TOS_Config.h"
  #endif  
  #ifdef TPC_HW_FRAM2
    #ifndef TPC_HW_FRAM2_CSPIN
      #error "TPC_HW_FRAM2 is configured but TPC_HW_FRAM2_CSPIN has not been defined in TOS_Config.h"
    #endif
  #endif
  #ifdef TPC_HW_BME280_SPI
    #ifndef TPC_HW_BME280_CSPIN
      #error "BME280 is configured for SPI but TPC_HW_BME280_CSPIN has not been defined in TOS_Config.h"
    #endif
  #endif
  #ifdef TPC_HW_BMP3XX_SPI
   #define TPC_HW_BMP3XX
    #ifndef TPC_HW_BMP3XX_CSPIN
      #error "BMP3XX is configured for SPI but TPC_HW_BMP3XX_CSPIN has not been defined in TOS_Config.h"
    #endif
  #endif
  #ifdef TPC_HW_ICM20948_SPI
    #define TPC_HW_ICM20948
    #ifndef TPC_HW_ICM20948_CSPIN
      #error "ICM20948 is configured for SPI but TPC_HW_ICM20948_CSPIN has not been defined in TOS_Config.h"
    #endif
  #endif
  #ifdef TPC_HW_SD1
    #define TPC_HW_SD
    #ifndef TPC_HW_SD1_CSPIN
      #error "SD card reader is configured but TPC_HW_SD1_CSPIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_SD1_DETPIN
      #error "SD card reader is configured but TPC_HW_SD1_DETPIN has not been defined in TOS_Config.h"
    #endif
  #endif
  #ifdef TPC_HW_SD2
    #ifndef TPC_HW_SD1
      #error "SD card reader 2 is configured but SD card reader 1 has not been configured in TOS_Config.h"
    #endif
    #ifndef TPC_HW_SD2_CSPIN
      #error "SD card reader 2 is configured but TPC_HW_SD2_CSPIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_SD2_DETPIN
      #error "SD card reader 2 is configured but TPC_HW_SD2_DETPIN has not been defined in TOS_Config.h"
    #endif
  #endif


// Display
  #ifdef TPC_HW_RA8875
    #define TPC_HW_DISPLAY
    #ifdef TPC_HW_RA6963
      #error "Both RA6963 & RA8875 are configured in TOS_Config.h but these display drivers are not compatible"
    #endif
    #ifndef TPC_HW_RA8875_INTPIN
      #error "RA8875 is configured but TPC_HW_RA8875_INTPIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA8875_CSPIN
      #error "RA8875 is configured but TPC_HW_RA8875_CSPIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA8875_RSTPIN
      #error "RA8875 is configured but TPC_HW_RA8875_RSTPIN has not been defined in TOS_Config.h"
    #endif
  #endif
  
  #ifdef TPC_HW_RA6963
    #define TPC_HW_DISPLAY
    #ifndef TPC_HW_RA6963_CDPIN
      #error "RA6963 is configured but TPC_HW_RA6963_CDPIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_CEPIN
      #error "RA6963 is configured but TPC_HW_RA6963_CEPIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D0PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D0PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D1PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D1PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D2PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D2PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D3PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D3PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D4PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D4PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D5PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D5PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D6PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D6PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_D7PIN
      #error "RA6963 is configured but TPC_HW_RA6963_D7PIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_RSPIN
      #error "RA6963 is configured but TPC_HW_RA6963_RSPIN has not been defined in TOS_Config.h"
    #endif
    #ifndef TPC_HW_RA6963_WRPIN
      #error "RA6963 is configured but TPC_HW_RA6963_WRPIN has not been defined in TOS_Config.h"
    #endif
  #endif


// Other
  #ifdef TPC_HW_CANBUS
    #ifndef TPC_HW_CANBUS_SPEED
      #error "CANBUS is configured but TPC_HW_CANBUS_SPEED has not been defined in TOS_Config.h"
    #elif !(TPC_HW_CANBUS_SPEED == 125000  || \
            TPC_HW_CANBUS_SPEED == 250000  || \
            TPC_HW_CANBUS_SPEED == 500000  || \
            TPC_HW_CANBUS_SPEED == 1000000)
      #error "TPC_HW_CANBUS_SPEED defined in TOS_Config.h is not a valid CAN bus speed"
    #endif
  #endif
  #ifdef TPC_HW_BEEPER
    #ifndef TPC_HW_BEEPER_PIN
      #error "Beeper is configured but TPC_HW_BEEPER_PIN has not been defined in TOS_Config.h"
    #endif
  #endif