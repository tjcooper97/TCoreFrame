// SPI
  #define TPC_HW_FRAM_CSPIN 4
  #define TPC_HW_FRAM2
    #define TPC_HW_FRAM2_CSPIN 5
  #define TPC_HW_BME280_SPI
    #define TPC_HW_BME280_CSPIN 22
  #define TPC_HW_BMP3XX_SPI
    #define TPC_HW_BMP3XX_CSPIN 3
  #define TPC_HW_ICM20948_SPI
    #define TPC_HW_ICM20948_CSPIN 2
  #define TPC_HW_SD1
    #define TPC_HW_SD1_CSPIN  7
    #define TPC_HW_SD1_DETPIN 8
  #define TPC_HW_SD2
    #define TPC_HW_SD2_CSPIN  6
    #define TPC_HW_SD2_DETPIN 9


// I2C
  #define TPC_HW_BMP3XX
  #define TPC_HW_CCS811
  #define TPC_HW_ICM20948
  #define TPC_HW_INA228 // not yet setup
  #define TPC_HW_MCP23008
  #define TPC_HW_MCP23017
  #define TPC_HW_VCNL4040
  #define TPC_HW_VEML7700  


// Display
  // #define TPC_HW_RA8875
  //   #define TPC_HW_RA8875_INTPIN 6
  //   #define TPC_HW_RA8875_CSPIN  7
  //   #define TPC_HW_RA8875_RSTPIN 13
  #define TPC_HW_RA6963
    #define TPC_HW_RA6963_D0PIN 21
    #define TPC_HW_RA6963_D1PIN 23
    #define TPC_HW_RA6963_D2PIN 25
    #define TPC_HW_RA6963_D3PIN 27
    #define TPC_HW_RA6963_D4PIN 29
    #define TPC_HW_RA6963_D5PIN 31
    #define TPC_HW_RA6963_D6PIN 33
    #define TPC_HW_RA6963_D7PIN 35
    #define TPC_HW_RA6963_CDPIN 37
    #define TPC_HW_RA6963_RSPIN 39
    #define TPC_HW_RA6963_WRPIN 41
    #define TPC_HW_RA6963_CEPIN 43


// Other
  #define TPC_HW_CANBUS
    #define TPC_HW_CANBUS_SPEED 500000
  #define TPC_HW_BEEPER
    #define TPC_HW_BEEPER_PIN 52
  #define TPC_HW_BATTERY // not done
    #define TPC_HW_BATTERY_DISABLE_PIN 50 // currently setting to low for enable, double check this is right