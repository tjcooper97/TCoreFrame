#ifndef TCF_H
#define TCF_H
  #include "TCF_Config.h"
  #include "TCF_Config_Check.h"

  #include <Arduino.h>
  #include <functional>
  #include <vector>
  #include <map>
  #include <cstdint>
  #include <mbed.h>
  #include <memory>
  
  #include <TSoftwareVersion.h>
  #include <TThread.h>
  #include <TTime.h>
  
  #include <SPI.h>
    #include "TCF_FRAM.h"
    #include <Adafruit_FRAM_SPI.h>
    #ifdef TPC_HW_SD
      #include <SdFat.h>
      #include "TCF_SD.h"

      struct TCF_SD_Struct {      
        SdFs     card;
        bool     found     = false;
        bool     connected = false;
        uint8_t  speed     = 0;
        uint32_t size      = 0; // in mb
        csd_t    csd;
        uint8_t  cspin  = 0;
        uint8_t  detpin = 0;

        String loadedpath = "";
        std::vector<SDFileInfo> pathitems;
      };
    #endif
  
  #include <Wire.h>
    #include <TDS3231.h>
    #include <Adafruit_BME280.h>
    #ifdef TPC_HW_BMP3XX
      #include <Adafruit_BMP3XX.h>
    #endif
    #ifdef TPC_HW_CCS811
      #include <SparkFunCCS811.h>
    #endif
    #ifdef TPC_HW_ICM20948
      #include <Adafruit_ICM20X.h>
      #include <Adafruit_ICM20948.h>
      #define MAXRADS 2.0 // rad/s ≈ 115°/s
      struct Quaternion { double w, x, y, z; };
      Quaternion quatMultiply(const Quaternion& a, const Quaternion& b);
      Quaternion quatNormalize(const Quaternion& q);
      std::array<double, 3> quatRotateVector(const Quaternion& q, const std::array<double, 3>& v);
    #endif
    #ifdef TPC_HW_MCP23008
      #include <Adafruit_MCP23X08.h>
      struct TCF_MCP8 { uint8_t i2caddr = 0; bool connected = false; Adafruit_MCP23X08 mcp; void (*initStandalone)() = nullptr; void* initObject = nullptr; std::function<void(void*)> initMethod = nullptr; };
    #endif
    #ifdef TPC_HW_MCP23017
      #include <Adafruit_MCP23X17.h>
      struct TCF_MCP17 { uint8_t i2caddr = 0; bool connected = false; Adafruit_MCP23X17 mcp; void (*initStandalone)() = nullptr; void* initObject = nullptr; std::function<void(void*)> initMethod = nullptr; };
    #endif
    #ifdef TPC_HW_VCNL4040
      #include <Adafruit_VCNL4040.h>
    #endif
    #ifdef TPC_HW_VEML7700
      #include <Adafruit_VEML7700.h>
    #endif

  #ifdef TPC_HW_CANBUS
    #include <Arduino_CAN.h>
    #define CANBUS_FILTER_MAX 49 // this is tied to fram, if you change this, check fram
  #endif

  #ifdef TPC_HW_BEEPER
    #include <TBeeper.h>
  #endif
  
  #include <ArduinoBLE.h>
  #include <WiFi.h>

  #ifdef TPC_HW_RA8875
    #include <Adafruit_RA8875.h>
    uint16_t color565(uint8_t r, uint8_t g, uint8_t b);
  #elif defined(TPC_HW_RA6963)
    #include <U8g2lib.h>
  #endif

  


  constexpr char CMD_DELIM = ';';

  // Standard strings
    constexpr const char* OUT_HELP   = "HELP"; // this is used in runCommand to signify help output was requested
    constexpr const char* OUT_PARAMS = "Parameters:";
    constexpr const char* CMD_TRUE   = "true";
    constexpr const char* CMD_FALSE  = "false";

  // Error returns
    constexpr const char* DEVICE_NOT_FOUND = "Device not found";
    constexpr const char* THREAD_NOT_FOUND = "Thread does not exist";
    constexpr const char* APP_NOT_FOUND    = "Application does not exist";
    constexpr const char* POINTER_NOT_SET  = "The pointer has not been set";

  // Frequently used param names
    constexpr const char* PSTR_ENAB   = "enable";
    constexpr const char* PSTR_VAL    = "val";
    constexpr const char* PSTR_ADDR   = "addr";
    constexpr const char* PSTR_YEAR   = "year";
    constexpr const char* PSTR_MON    = "mon";
    constexpr const char* PSTR_DAY    = "day";
    constexpr const char* PSTR_HOUR   = "hour";
    constexpr const char* PSTR_MIN    = "min";
    constexpr const char* PSTR_SEC    = "sec";
    constexpr const char* PSTR_THREAD = "thread";

  // Type variables (these function as String, the items below are built in the constructor, so that they display all their possible options)
    extern String PSTR_DOTypes;
    extern String PSTR_EventTypes;
    extern String PSTR_FMeths;
    extern String PSTR_TextAlignX;
    extern String PSTR_TextAlignY;
    extern String PSTR_DrawModes;
    extern String PSTR_CommandLevels;




  // Display objects
  enum class DOType : uint8_t                  {  NotSet,   Container,   AppContainer,   Label,   HLine,   VLine,   TextBox,   ComboBox,   CheckBox,   Toggle,   Button,   TabStrip,   SpinButton,   ProgressBar,   ListView,   Bitmap,  Count };
  static constexpr const char* DOTypeNames[] = { "NotSet", "Container", "AppContainer", "Label", "HLine", "VLine", "TextBox", "ComboBox", "CheckBox", "Toggle", "Button", "TabStrip", "SpinButton", "ProgressBar", "ListView", "Bitmap", "" };
  String DOTypeStr(DOType t);
  DOType StrToDOType(const String& s);
  
  enum class TextAlign : uint8_t                  {  Left,   Right,   Top,   Bottom,   Center,  Count };
  static constexpr const char* TextAlignNames[] = { "Left", "Right", "Top", "Bottom", "Center", ""};
  String    TextAlignStr(TextAlign t);
  TextAlign StrToTextAlign(const String& s);

  enum class DrawMode : uint8_t                  {  None,   Partial,   Full,  Count };
  static constexpr const char* DrawModeNames[] = { "None", "Partial", "Full", "" };
  String DrawModeStr(DrawMode t);
  DrawMode StrToDrawMode(const String& s);

  enum class EventType : uint8_t                  {  MouseDown,   MouseUp,   KeyDown,   KeyUp,   StrChanged,   FontChanged,   GetFocus,   LeaveFocus,  Count };
  static constexpr const char* EventTypeNames[] = { "MouseDown", "MouseUp", "KeyDown", "KeyUp", "StrChanged", "FontChanged", "GetFocus", "LeaveFocus", "" };
  String EventTypeStr(EventType t);
  EventType StrToEventType(const String& s);

  struct TCF_Bitmap_Struct {
    uint16_t width;
    uint16_t height;
    uint8_t  bpp; // bits per pixel: 1 = mono, 16 = RGB565, etc.
    uint32_t frampos;
    bool     fromProgmem;
    const uint8_t* data;
  };

  struct TCF_Listview_Item_Struct {
    TCF_Bitmap_Struct bmap;
    std::vector<String> subitems;
    bool checked;
  };
  
  #include "TCF_DisplayObjects_Base.h"
  class TCF_DisplayObject; // Forward declaration
  class TCF_Container;     // Forward declaration
  class TCF_AppContainer;  // Forward declaration

  struct EventSubscriberList {
    bool triggered = false;
    std::vector<TCF_DisplayObject*> subscribers;
  };



  // Formats
  #define FORMAT_TEMP_F 0
  #define FORMAT_TEMP_C 1
  #define FORMAT_DISTANCE_IMPERIAL 0
  #define FORMAT_DISTANCE_METRIC   1

  // Filter Methods
  enum class FMeth : uint8_t                  {  None,   Include,   Exclude,  Count };
  static constexpr const char* FMethNames[] = { "None", "Include", "Exclude", "" };
  String FMethStr(FMeth f);
  FMeth StrToFMeth(const String& s);
  

  #define SAFE_AMOUNT_OF_FREE_RAM 350 // in kb (this is after MBed we're saying, so like total available to us to actually use)


  


  // Threading
  #define DEFAULT_THREAD_PARENT "User/" // if a thread doesn't have a parent in the path, this parent is used, and threads with this parent will NOT be saved to FRAM
  #define FWT_USAGE     "FW/Usage"
  #define FWT_ADAPT     "FW/Adaptation"
  #define FWT_USAGE     "FW/Usage"
  #define FWT_TIME      "FW/Time"
  #define FWT_AIRQ      "FW/AirQuality"
  #define FWT_ALTITUDE  "FW/Altitude"
  #define FWT_SERIAL    "FW/Serial"
  #define FWT_DEVICES   "FW/Devices"
  #define FWT_FRAM      "FW/FRAM"
  #define FWT_WIFI      "FW/WiFi"
  #define FWT_BLUETOOTH "FW/Bluetooth"
  #define FWT_CANBUS    "FW/CANBUS"
  #ifdef TPC_HW_ICM20948
    #define FWT_ICM      "FW/ICM20948"
    #define FWT_GYROACCL "FW/GyroAccl"
    #define FWT_MAG      "FW/Mag"
  #endif
  #ifdef TPC_HW_SD
    #define FWT_SD "FW/SDCard"
  #endif
  #if defined(TPC_HW_VCNL4040) || defined(TPC_HW_VEML7700)
    #define FWT_LIGHT "FW/Light"
    #ifdef TPC_HW_VCNL4040
      #define FWT_PROXIMITY "FW/Proximity"
    #endif
  #endif
  #ifdef TPC_HW_DISPLAY
    #define GLT_DRAW "GL/Draw"
    #define GLT_SCMD "GL/StringCommand"
  #endif



  struct TCFTThread {
    TThread t;
    String parent;
    uint32_t defaultinterval;
    uint32_t mininterval;
    uint32_t maxinterval;
  };




  
  
  // Commands
  String   u64Str(uint64_t value);
  String   i64Str(int64_t  value);
  uint64_t strToU64(const String& s);
  int64_t  strToI64(const String& s);
  std::vector<String> parseStringToVector(const String& input, const char& delim);
  enum class VType : uint8_t                  {  flag,   str,      u8,      u16,      u32,      u64,      i16,     i32,     i64,     dbl,     Count };
  static constexpr const char* VTypeNames[] = { "bool", "String", "uint8", "uint16", "uint32", "uint64", "int16", "int32", "int64", "double", "" };
  String VTypeStr(VType t);
  VType  StrToVType(const String& s);
  bool VTypeIsValid(VType t, String& val, bool autocorrect);

  enum class CommandLevel : uint8_t                  {  User,   Admin,   Developer,  Count };
  static constexpr const char* CommandLevelNames[] = { "User", "Admin", "Developer", "" };
  String CommandLevelStr(CommandLevel cl);
  CommandLevel StrToCommandLevel(const String& s);

  struct OSCommand {
    VType  type;
    String path;
    String description;
    std::function<bool(const std::vector<String>&, std::vector<String>&)> callback;
    std::vector<VType>  paramTypes;
    std::vector<String> paramNames;
  };


  // Scripts
  enum class ItemExistence : uint8_t                  {  New,   Unchanged,   Updated,   Deleted,  Count };
  static constexpr const char* ItemExistenceNames[] = { "New", "Unchanged", "Updated", "Deleted", "" };
  String ItemExistenceStr(ItemExistence ie);
  ItemExistence StrToItemExistence(const String& s);

  #define ScriptInfo_MaxStrLength  30
  #define ScriptInfo_MaxVerLength  8
  #define ScriptInfo_BaseSize      10 // this is the size of all the supporting vars, but does not include any string lengths
  #define ScriptInfo_MinHeaderSize ScriptInfo_BaseSize + 3 // +3 for our 3 strings
  #define ScriptInfo_MaxHeaderSize ScriptInfo_BaseSize + (ScriptInfo_MaxStrLength*2) + ScriptInfo_MaxVerLength
  struct ScriptInfo {
    ItemExistence status;
    uint32_t headerpos; // position of the header in FRAM
    uint32_t headersize; // stored as a u8, defined as a u32 to make it easier to do math with headerpos & validating max header size constraints
    String   name;
    String   creator;
    String   version;
    uint32_t frampos; // position of the script lines in FRAM (if none, then 0)
    uint16_t framsize;
  };


  // Libraries
  struct FWLibrary {
    String name;
    ItemExistence status;
    const TSoftwareVersion* version;
  };


  // Appplications
  #define AppInfo_MaxStrLength 30
  struct AppInfo {
    uint32_t     headerpos; // 0 for hardcoded
    uint16_t     headersize;
    uint32_t     frampos;
    uint16_t     framsize;
    String       name;
    String       creator;
    String       version;
    CommandLevel permissionLevel;
    bool         isLoaded;
  };


  #define SYS_SBAR "StatusBar"

  #define BIA_LOCK "Locked"
  #define BIA_HOME "Home"









  class TCF {
    friend class TThread;

    protected:
      bool _setupcomplete;

      CommandLevel _commandlevel;
      
      bool _serialconnected;

      bool _framprefssaved;
        uint8_t  _dateformat;
        uint8_t  _timeformat;
        uint8_t  _tempformat;
        uint8_t  _distformat;
        bool     _showseconds;
        bool     _showcc;
        SunEventRegion _region;
        TimeZone _timezone;

      uint32_t _bootcount;
      bool     _bootednewos;
      bool     _bootednewfram;
      
      std::map<String, TCFTThread> _thrd;
        bool _framthreadsaved;
        bool _isThreadValid(const String& path);
        bool _fixBadThreads();

        void _thread_Usage();
          double _totalCPUUsage;
        void _thread_Adaptation();
        void _thread_Time();
        void _thread_Serial();
        void _thread_Devices();
        void _thread_FRAM();
        void _thread_WiFi();
        void _thread_Bluetooth();
        void _thread_AirQuality();
        void _thread_Altitude();
        #ifdef TPC_HW_ICM20948
          void _thread_ICM();
          void _thread_GyroAccl();
          void _thread_Mag();
        #endif
        #ifdef TPC_HW_SD
          void _thread_SD();
        #endif
        #if defined(TPC_HW_VCNL4040) || defined(TPC_HW_VEML7700)
          void _thread_Light();
          #ifdef TPC_HW_VCNL4040
            void _thread_Proximity();
          #endif
        #endif
        #ifdef TPC_HW_CANBUS
          void _thread_CANBUS();
        #endif
        #ifdef TPC_HW_DISPLAY
          void _thread_Draw();
          void _thread_StrCommand();
        #endif

      TDS3231 _rtc;
        bool   _rtcfound;
        bool   _rtclostpower;
        double _rtctemp;

      Adafruit_FRAM_SPI _fram;
        bool     _framfound;
        bool     _framwriteenabled;
        bool     _framWriteEnable(bool enable);
        uint32_t _framsize;
        bool     _framZeroFill(uint32_t start, uint32_t end);
        bool     _applyPreferences();
        bool     _framSavePreferences();
        bool     _framLoadPreferences();
        bool     _framSaveThreads();
        bool     _framLoadThreads();
        int32_t  _framReadBack(uint32_t addr, int32_t datar);
        double   _framReadDBL(uint32_t addr);
        int16_t  _framReadI16(uint32_t addr);
        uint16_t _framReadU16(uint32_t addr);
        int32_t  _framReadI32(uint32_t addr);
        uint32_t _framReadU32(uint32_t addr);
        String   _framReadStr(uint32_t addr, uint8_t len);
        bool     _framWriteDBL(uint32_t addr, double   val);
        bool     _framWriteI16(uint32_t addr, int16_t  val);
        bool     _framWriteU16(uint32_t addr, uint16_t val);
        bool     _framWriteI32(uint32_t addr, int32_t  val);
        bool     _framWriteU32(uint32_t addr, uint32_t val);
        bool     _framWriteStr(uint32_t addr, const String& val);
        bool     _framCopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart);
        bool     _framStoreStrVector(const uint32_t& frampos, const std::vector<String>& sv);
        std::vector<String> _framLoadToStrVector(const uint32_t& frampos, const uint32_t& size);

      #ifdef TPC_HW_FRAM2
        Adafruit_FRAM_SPI _fram2;
          bool     _fram2found;
          bool     _bootednewfram2;
          bool     _fram2writeenabled;
          bool     _fram2WriteEnable(bool enable);
          uint32_t _fram2size;
          bool     _fram2ZeroFill(uint32_t start, uint32_t end);
          int32_t  _fram2ReadBack(uint32_t addr, int32_t datar);
          double   _fram2ReadDBL(uint32_t addr);
          int16_t  _fram2ReadI16(uint32_t addr);
          uint16_t _fram2ReadU16(uint32_t addr);
          int32_t  _fram2ReadI32(uint32_t addr);
          uint32_t _fram2ReadU32(uint32_t addr);
          String   _fram2ReadStr(uint32_t addr, uint8_t len);
          bool     _fram2WriteDBL(uint32_t addr, double   val);
          bool     _fram2WriteI16(uint32_t addr, int16_t  val);
          bool     _fram2WriteU16(uint32_t addr, uint16_t val);
          bool     _fram2WriteI32(uint32_t addr, int32_t  val);
          bool     _fram2WriteU32(uint32_t addr, uint32_t val);
          bool     _fram2WriteStr(uint32_t addr, const String& val);
          bool     _fram2CopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart);
          bool     _fram2StoreStrVector(const uint32_t& frampos, const std::vector<String>& sv); // NOT MADE
          std::vector<String> _fram2LoadToStrVector(const uint32_t& frampos, const uint32_t& size); // NOT MADE
      #endif
        
      #ifdef TPC_HW_SD
        struct TCF_SD_Struct _sd1;
        #ifdef TPC_HW_SD2
          struct TCF_SD_Struct _sd2;
        #endif
        TCF_SD_Struct* _sdGet(uint8_t c = 0);
      #endif
      
      double _sealevelinhg;
      Adafruit_BME280 _bme;
        bool    _bmefound;
        double  _bmetemp;
        double  _bmetempoffset; // NOT YET IMPLEMENTED
        double  _bmehumid;
        double  _bmehumidoffset; // NOT YET IMPLEMENTED
        double  _bmehpa;
        double  _bmehpaoffset; // NOT YET IMPLEMENTED
        int16_t _bmealtitude;
        double  _bmeinhg;
      #ifdef TPC_HW_BMP3XX
      Adafruit_BMP3XX _bmp;
        bool    _bmpfound;
        double  _bmptemp;
        double  _bmptempoffset; // NOT YET IMPLEMENTED
        double  _bmphpa;
        double  _bmphpaoffset; // NOT YET IMPLEMENTED
        int16_t _bmpaltitude;
        double  _bmpinhg;
      #endif

      #ifdef TPC_HW_CCS811
        CCS811   _ccs = CCS811(0x5A);
        bool     _ccsfound;
        uint16_t _co2;
        uint16_t _voc;
      #endif

      #ifdef TPC_HW_ICM20948
        Adafruit_ICM20948 _icm;
        bool _icmfound;

        // Sensor event containers (used in some legacy code or compass thread)
        sensors_event_t _acclevent;
        sensors_event_t _gyroevent;
        sensors_event_t _magevent;
        sensors_event_t _tempevent;

        // Raw sensor data storage
        std::array<double, 3> _gforcexyz = {0.0, 0.0, 0.0};
        std::array<double, 3> _acclxyz = {0.0, 0.0, 0.0};
        double _magxyz[3];

        // Orientation (typically computed from sensor fusion or compensated angles)
        Quaternion _orientationQuat = {1.0, 0.0, 0.0, 0.0};
        double _roll;
        double _pitch;
        double _heading;

        double _steadiness;

        // Magnetometer calibration
        bool     _magsaved;
        bool     _magcalibrate;
        double   _magmin[3];    // {9999, 9999, 9999};
        double   _magmax[3];    // {-9999, -9999, -9999};
        double   _magoffset[3]; // {0, 0, 0};
        double   _magscale[3];  // {1, 1, 1};

        // Gyro calibration
        bool     _gyroiscalibrated;
        bool     _gyroautocalibrate;
        bool     _gyrocalibrating;
        uint32_t _gyrolastcalibration;
        double   _gyroaccum[3];
        uint32_t _gyroaccumcount;
        double   _gyrobias[3];

        // Orientation offsets (optional corrections or zeroing)
        double _rolloffset;
        double _pitchoffset;
        double _headingoffset;

        // Calibration methods
        bool _magResetCalibration();
        bool _magSaveCalibration();
        bool _magLoadCalibration();
        bool _gyroResetCalibration();
        bool _gyroStartCalibration();
      #endif
      
      #ifdef TPC_HW_MCP23008
        std::vector<TCF_MCP8> _mcp8List;

        bool _registerMCP8(uint8_t i2caddr);
        bool _registerMCP8(uint8_t i2caddr, void (*method)()) {
          if (!_registerMCP8(i2caddr)) { return false; };
          TCF_MCP8* chip = _mcp8Get(i2caddr);
          if (!chip) { return false; };
          chip->initStandalone = method;
          return true;
        }
        template <typename MCP8InitType>
        bool _registerMCP8(uint8_t i2caddr, MCP8InitType* obj, void (MCP8InitType::*method)()) {
          if (!_registerMCP8(i2caddr)) { return false; };
          TCF_MCP8* chip = _mcp8Get(i2caddr);
          if (!chip) { return false; };
          _bindMCP8Init(*chip, obj, method);
          return true;
        }
        
        template <typename MCP8InitType>
        inline void _bindMCP8Init(TCF_MCP8& chip, MCP8InitType* obj, void (MCP8InitType::*method)()) {
          chip.initObject = static_cast<void*>(obj);
          chip.initMethod = [method](void* o) { (static_cast<MCP8InitType*>(o)->*method)(); };
        }
        inline void _runMCP8Init(TCF_MCP8& chip) {
          if (chip.initStandalone) { chip.initStandalone(); return; };
          if (chip.initObject && chip.initMethod) { chip.initMethod(chip.initObject); };
        }

        inline TCF_MCP8* _mcp8Get(uint8_t i2caddr) { for (auto& m : _mcp8List) { if (m.i2caddr == i2caddr) { return &m; }; }; return nullptr; }
        bool _mcp8Found(uint8_t i2caddr);
      #endif

      #ifdef TPC_HW_MCP23017
        std::vector<TCF_MCP17> _mcp17List;

        bool _registerMCP17(uint8_t i2caddr);
        bool _registerMCP17(uint8_t i2caddr, void (*method)()) {
          if (!_registerMCP17(i2caddr)) { return false; };
          TCF_MCP17* chip = _mcp17Get(i2caddr);
          if (!chip) { return false; };
          chip->initStandalone = method;
          return true;
        }
        template <typename MCP17InitType>
        bool _registerMCP17(uint8_t i2caddr, MCP17InitType* obj, void (MCP17InitType::*method)()) {
          if (!_registerMCP17(i2caddr)) { return false; };
          TCF_MCP17* chip = _mcp17Get(i2caddr);
          if (!chip) { return false; };
          _bindMCP17Init(*chip, obj, method);
          return true;
        }

        template <typename MCP17InitType>
        inline void _bindMCP17Init(TCF_MCP17& chip, MCP17InitType* obj, void (MCP17InitType::*method)()) {
          chip.initObject = static_cast<void*>(obj);
          chip.initMethod = [method](void* o) { (static_cast<MCP17InitType*>(o)->*method)(); };
        }
        inline void _runMCP17Init(TCF_MCP17& chip) {
          if (chip.initStandalone) { chip.initStandalone(); return; };
          if (chip.initObject && chip.initMethod) { chip.initMethod(chip.initObject); };
        }

        inline TCF_MCP17* _mcp17Get(uint8_t i2caddr) { for (auto& m : _mcp17List) { if (m.i2caddr == i2caddr) { return &m; }; }; return nullptr; }
        bool _mcp17Found(uint8_t i2caddr);
      #endif

      #ifdef TPC_HW_VCNL4040
        Adafruit_VCNL4040 _vcnl;
        bool   _vcnlfound;
        double _vcnllight;
        double _vcnllightoffset;
        double _prox;
        double _proxoffset;
      #endif

      #ifdef TPC_HW_VEML7700
        Adafruit_VEML7700 _veml;
        bool   _vemlfound;
        double _lux;
        double _luxoffset;
      #endif
      
      #ifdef TPC_HW_CANBUS
        bool _canfound;
        bool _canconnected;
        bool _framcansaved;
        CanMsg _msg;
        std::map<uint32_t, std::array<uint8_t, 12>> _candata;
        FMeth _canfiltermeth;
        std::vector<uint32_t> _canfilterids;
        bool _canBegin();
        void _registerCANCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
        bool _canFiltersSave();
        bool _canFiltersLoad();
      #endif

      bool _wifienabled;
      bool _autowifienabled;
      
      BLEDevice _central;
      bool _btenabled;
      bool _btconnected;
      
      bool _validateI2cConnections();
      bool _connectI2cDevices();
      bool _connectSPIDevices();
      
    // Commands
      std::map<String, OSCommand>  _commandMap;            // Available OSCommands
        String                     _lastCommandRegistered; // Makes it easier to add parameters to commands during registration
        std::vector<String>        _lastCommandOutput;     // Output from the last OSCommand that was ran
      bool _serialecho;
      bool _runCommand(const String& fullCommand);
        bool _resolveCommand(const String& fullCommand, String& resolvedCommand);
        inline std::vector<String> _parseCommandParameters(const String& paramString);

    // Scripts
      void _registerScriptCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
      void _registerScriptLSCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
      void _registerScriptLCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
      #ifdef TPC_HW_SD
        void _registerSDCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
        void _registerSDPathCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
        void _registerSDLPathCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
      #endif
      std::map<String, ScriptInfo> _scriptMap;             // Scripts the user has stored to FRAM
      ScriptInfo*                  _workingscriptinfo;     // Pointer to the header info for the script the user is currently working on
      std::vector<String>          _workingscript;         // This is how the user edits scripts, by loading them from FRAM (or new blank ones) to this vector, then using OSCommands to modify it, then store it back to FRAM
      bool                         _workingscriptloaded;   // Script lines for the workingscript pointer
      uint16_t                     _workingscriptlindex;   // Working line index in the loaded script lines
      inline bool     _doesScriptExist(const String& script);
      inline uint32_t _scriptHeaderSize(const String& name, const String& creator, const String& version);
      inline uint32_t _scriptHeaderSize(const ScriptInfo& si);
      bool            _scriptHeaderPositionIsValid(const uint32_t& p);
      ScriptInfo      _framScriptInfoRead(const uint32_t& headerpos);
      bool            _framScriptInfoStore(ScriptInfo& si);
      bool            _scriptCreate(const String& name, const String& creator, const String& version);
      bool            _scriptCopy(const ScriptInfo& script, const String& newname, const String& creator, const String& version);
      bool            _scriptDelete(const ScriptInfo& script);
      inline uint32_t _scriptInfoNextFRAMPosition();
      inline uint32_t _scriptNextFRAMPosition();
      inline bool     _framLoadScriptInfo();
      std::vector<String> _framScriptLoadLines(const ScriptInfo& script);
      bool            _framScriptLoadLinesToEdit(const ScriptInfo& script);
      bool            _framScriptStoreLines(ScriptInfo& si, const std::vector<String>& lines);
      bool            _framScriptRun(const ScriptInfo& script);
      bool            _scriptInfoPointerSet(const String& script);

    // Libraries
      std::map<String, FWLibrary> _libMap;
      inline bool _doesLibraryExist(const String& lib);
      inline bool _framUpdateLibraries();
      inline bool _framSaveLibraries();

    // Applications
      bool _fullscreen;
      bool _statusbar;
      uint16_t _statusbarheight;

      std::map<String, AppInfo>                      _appHeaders;
      std::vector<std::unique_ptr<TCF_AppContainer>> _appContainers;
      std::vector<std::unique_ptr<TCF_AppContainer>> _sysContainers;
      
      std::vector<TCF_DisplayObject*>          _strCommands;
      std::map<EventType, EventSubscriberList> _eventDObjs;

      inline bool _doesAppExist(String app);
      TCF_AppContainer* _initApp(const String& name);
      TCF_AppContainer* _createSysContainer(const String& name);
      TCF_AppContainer* _getSysContainer(const String& name);
      TCF_AppContainer* _getAppContainer(const String& name);

      TCF_DisplayObject* _workingwithdobj; // use a command to set this pointer, then all other dobj commands reference this pointer
      bool _setWorkingDisplayObject(const String& path, const String& name);

      virtual bool _loadStatusBar();
        TCF_AppContainer* _sbar;
      virtual bool _loadLockApp();
      virtual bool _loadHomeApp();
      virtual bool _loadBuiltInAppHeaders();
      virtual bool _loadBuiltInApp(const String& name);

    // Display
      #ifdef TPC_HW_DISPLAY
        bool    _dspfound;
        uint8_t _dspbrightness;

        bool _dspBegin();
        
        virtual bool _dspDrawBoot();

        #ifdef TPC_HW_RA6963
          U8G2_T6963_240X64_F_8080 _dsp = U8G2_T6963_240X64_F_8080(U8G2_R0, TPC_HW_RA6963_D0PIN, TPC_HW_RA6963_D1PIN, TPC_HW_RA6963_D2PIN, TPC_HW_RA6963_D3PIN,
                                                                            TPC_HW_RA6963_D4PIN, TPC_HW_RA6963_D5PIN, TPC_HW_RA6963_D6PIN, TPC_HW_RA6963_D7PIN, 
                                                                            TPC_HW_RA6963_WRPIN, TPC_HW_RA6963_CEPIN, TPC_HW_RA6963_CDPIN, TPC_HW_RA6963_RSPIN); // Connect RD with +5V
          uint8_t _dspci;
          const uint8_t* _dspfont;
        #else
          Adafruit_RA8875 _dsp = Adafruit_RA8875(TPC_HW_RA8875_CSPIN, TPC_HW_RA8875_RSTPIN);
          bool    _dspgraphicsmode;
          uint8_t _dspfontsize;
          uint8_t _dspfontdefault;
        #endif
      #endif

    // Ram
      bool     _recalcRamUsage();
      uint32_t _ramfree;
      uint32_t _ramused;





    public:
      TSoftwareVersion version;

      TTime_Full now;

      #ifdef TPC_HW_BEEPER
        TBeeper beeper;
      #endif
      
      TCF();
      ~TCF();
      virtual bool begin();

      bool VTypeIsValid(VType t, String& val, bool autocorrect, bool outputToLastCommand);

      uint32_t getFreeRam();
      uint32_t getUsedRam();

      bool setBoardRGB(bool r, bool g, bool b);

      uint8_t  getDateFormat();
      uint8_t  getTimeFormat();
      uint8_t  getTempFormat();
      uint8_t  getDistanceFormat();
      bool     getShowSeconds();
      bool     getShowCC();
      SunEventRegion getRegion();
      TimeZone getTimeZone();

      bool     setDateFormat(uint8_t dateformat);
      bool     setTimeFormat(uint8_t timeformat);
      bool     setTempFormat(uint8_t tempformat);
      bool     setDistanceFormat(uint8_t distformat);
      bool     setShowSeconds(bool show);
      bool     setShowCC(bool show);
      bool     setRegion(SunEventRegion region);
      bool     setTimeZone(TimeZone zone);

      uint32_t getBootCount();
      bool     getBootedNewFW();
      bool     getBootedNewFRAM();

      bool syncRTC();


      inline bool doesThreadExist(const String& path);
      bool defaultThreads();
      bool defaultThread(const String& path);
      bool runThreads(); // call this from the main loop
      bool runThread(const String& path, bool withforce);
      bool setThreadInterval(const String& path, uint32_t interval);
      bool getThreadInterval(const String& path);
      bool setThreadPaused(const String& path, bool pause);
      bool getThreadPaused(const String& path);
      bool setThreadTriggered(const String& path);
      bool setThreadTriggered(const String& path, bool triggered);

      bool defaultPreferences();

      uint8_t  framVersion();
      bool     framFound();
      uint32_t framSize();
      bool     framWriteEnable(bool enable);
      uint8_t  framReadU8 (uint32_t addr);
      double   framReadDBL(uint32_t addr);
      int16_t  framReadI16(uint32_t addr);
      uint16_t framReadU16(uint32_t addr);
      int32_t  framReadI32(uint32_t addr);
      uint32_t framReadU32(uint32_t addr);
      String   framReadStr(uint32_t addr, uint8_t len);
      bool     framWriteU8 (uint32_t addr, uint8_t  val);
      bool     framWriteDBL(uint32_t addr, double   val);
      bool     framWriteI16(uint32_t addr, int16_t  val);
      bool     framWriteU16(uint32_t addr, uint16_t val);
      bool     framWriteI32(uint32_t addr, int32_t  val);
      bool     framWriteU32(uint32_t addr, uint32_t val);
      bool     framWriteStr(uint32_t addr, const String& val);
      bool     framCopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart);

      #ifdef TPC_HW_FRAM2
        uint8_t  fram2Version();
        bool     fram2Found();
        uint32_t fram2Size();
        bool     fram2WriteEnable(bool enable);
        uint8_t  fram2ReadU8 (uint32_t addr);
        double   fram2ReadDBL(uint32_t addr);
        int16_t  fram2ReadI16(uint32_t addr);
        uint16_t fram2ReadU16(uint32_t addr);
        int32_t  fram2ReadI32(uint32_t addr);
        uint32_t fram2ReadU32(uint32_t addr);
        String   fram2ReadStr(uint32_t addr, uint8_t len);
        bool     fram2WriteU8 (uint32_t addr, uint8_t  val);
        bool     fram2WriteDBL(uint32_t addr, double   val);
        bool     fram2WriteI16(uint32_t addr, int16_t  val);
        bool     fram2WriteU16(uint32_t addr, uint16_t val);
        bool     fram2WriteI32(uint32_t addr, int32_t  val);
        bool     fram2WriteU32(uint32_t addr, uint32_t val);
        bool     fram2WriteStr(uint32_t addr, const String& val);
        bool     fram2CopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart);
      #endif

      #ifdef TPC_HW_SD
        bool     sdFound(uint8_t c = 0);
        bool     sdConnected(uint8_t c = 0);
        uint8_t  sdSpeed(uint8_t c = 0);
        uint32_t sdSize(uint8_t c = 0);
        bool     sdInit(uint8_t c = 0);
        bool     sdEnd(uint8_t c = 0); // Not Done
        bool     sdFormat(uint8_t c = 0); // Not Done
        bool     sdRename(uint8_t c, const String& path, const String& newpath);
        bool     sdMove(uint8_t c, const String& path, const String& newpath);
        bool     sdCopy(uint8_t c, const String& path, const String& newpath);
        bool     sdDelete(uint8_t c, const String& path);
        bool     sdFolderExists(uint8_t c, const String& path);
        bool     sdLoadPathItems(uint8_t c, const String& path);
        std::vector<SDFileInfo> sdLoadedPathItems(uint8_t c = 0);
        std::vector<SDFileInfo> sdPathItems(uint8_t c, const String& path);
      #endif

      bool    getRTCFound();
      bool    getRTCLostPower();
      double  getRTCTemperature();

      bool    setSeaLevelinHg(double sealevelinhg);
      double  getSeaLevelinHg();

      bool    getBMEFound();
      double  getBMETemperature();
      double  getBMETemperatureOffset();
      bool    setBMETemperatureOffset(double offset);
      double  getBMEHumidity();
      double  getBMEHumidityOffset();
      bool    setBMEHumidityOffset(double offset);
      double  getBMEhPa();
      double  getBMEhPaOffset();
      bool    setBMEhPaOffset(double offset);
      int16_t getBMEAltitude();
      double  getBMEinHg();
      
      #ifdef TPC_HW_BMP3XX
        bool    getBMPFound();
        double  getBMPTemperature();
        double  getBMPTemperatureOffset();
        bool    setBMPTemperatureOffset(double offset);
        double  getBMPhPa();
        double  getBMPhPaOffset();
        bool    setBMPhPaOffset(double offset);
        int16_t getBMPAltitude();
        double  getBMPinHg();
      #endif
    
      #ifdef TPC_HW_CCS811
        bool     getCCSFound();
        uint16_t getCO2();
        uint16_t getTOC();
      #endif

      #ifdef TPC_HW_ICM20948
        bool     getICMFound();
        bool     isMagCalibrating();
        bool     enableMagCalibration(bool enable);
        bool     getGyroAutoCalibrate();
        bool     setGyroAutoCalibrate(bool enable);
        uint32_t getGyroLastCalibrate();
        bool     isGyroCalibrated();
        double   getMPS2(uint8_t xyz);
        double   getGForce(uint8_t xyz);
        double   getRoll();
        double   getRollOffset();
        bool     setRollOffset(double offset);
        double   getPitch();
        double   getPitchOffset();
        bool     setPitchOffset(double offset);
        double   getHeading();
        double   getHeadingOffset();
        bool     setHeadingOffset(double offset);
        String   getHeadingStr(bool shorthand);
      #endif     
      
      #ifdef TPC_HW_VCNL4040
        bool   getVCNLFound();
        double getVCNLLight();
        double getVCNLLightOffset();
        bool   setVCNLLightOffset(double offset);
        double getProximity();
        double getProximityOffset();
        bool   setProximityOffset(double offset);
      #endif
      #ifdef TPC_HW_VEML7700
        bool   getVEMLFound();
        double getLUX();
        double getLUXOffset();
        bool   setLUXOffset(double offset);
      #endif

      #ifdef TPC_HW_CANBUS
        bool canFound();
        bool canConnected();

        bool canFilterExists(const uint32_t& msgid);
        bool canFilterAdd(const uint32_t& id);
        bool canFilterRemove(const uint32_t& id);
        bool canFiltersClear();

        bool canGetData(const uint32_t& id, uint8_t* buf, uint8_t* len);
      #endif
      
      bool    getWiFiEnabled();
      bool    setWiFiEnabled(bool enable);
      bool    getAutoWiFiEnabled();
      bool    setAutoWiFiEnabled(bool enable);
      uint8_t getWiFiStatus();
      long    getWiFiSignal();

      bool getBluetoothEnabled();
      bool enableBluetooth();
      bool disableBluetooth();
      bool getBluetoothConnected();

      #ifdef TPC_HW_DISPLAY
        bool setDisplayBrightness(uint8_t brightness);
        virtual uint8_t getDisplayBrightness();
        virtual bool    setDisplayBrightness(uint8_t brightness, uint8_t interval);

        uint16_t dspWidth();
        uint16_t dspHeight();

        bool dspRefresh();

        bool dspDrawBitmap(int16_t x, int16_t y, const TCF_Bitmap_Struct& tbmp, bool transparent = false, bool invert = false, uint8_t rotate90 = 0, bool mirror = false);

        #ifdef TPC_HW_RA6963
          uint16_t dspFontWidth();
          uint16_t dspFontWidth(const uint8_t* font);
          uint16_t dspFontHeight();
          uint16_t dspFontHeight(const uint8_t* font);
    
          uint16_t dspStringWidth(const String& str);
          uint16_t dspStringWidth(const String& str, const uint8_t* font);

          uint16_t dspFontAscent();
          uint16_t dspFontDescent();

          bool dspSetClipWindow(int16_t x = 0, int16_t y = 0, int16_t w = 0, int16_t h = 0);

          bool    dspSetColorIndex(uint8_t ci);
          uint8_t dspGetColorIndex();
          
          bool dspSetFont(const uint8_t* f);
          const uint8_t* dspGetFont();

          bool dspDrawString(int16_t x, int16_t y, String dstr);

          bool dspDrawLine(int16_t x, int16_t y, uint16_t l, uint8_t h);
          bool dspDrawHLine(int16_t x, int16_t y, uint16_t l, uint8_t h);
          bool dspDrawVLine(int16_t x, int16_t y, uint16_t l, uint8_t w);

          bool dspDrawRect     (int16_t x, int16_t y, int16_t w, int16_t h);
          bool dspFillRect     (int16_t x, int16_t y, int16_t w, int16_t h);
          bool dspDrawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r);
          bool dspFillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r);

        #else
          uint16_t dspFontWidth(uint8_t s = 255);
          uint16_t dspFontHeight(uint8_t s = 255);          
    
          uint16_t dspStringWidth(const String& str); // not yet created
          uint16_t dspStringWidth(const String& str, uint8_t s = 255); // not yet created

          bool dspSetGraphicsMode();
          bool dspSetTextMode();

          bool dspSetScrollWindow(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode);

          bool    dspSetFontSize(uint8_t s);
          uint8_t dspGetFontSize();
          bool    dspSetDefaultFontSize(uint8_t defaultfont);
          uint8_t dspGetDefaultFontSize() const;
          
          bool dspDrawString (int16_t x, int16_t y, uint16_t clr, String dstr);
          bool dspDrawSString(int16_t x, int16_t y, uint16_t bclr, uint16_t clr, String dstr);

          bool dspDrawLine(int16_t x, int16_t y, uint16_t l, uint8_t h, uint16_t clr);

          bool dspDrawRect     (int16_t x, int16_t y, int16_t w, int16_t h, uint16_t clr);
          bool dspDrawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t clr);
          bool dspFillRect     (int16_t x, int16_t y, int16_t w, int16_t h, uint16_t clr);
          bool dspFillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t clr);
        #endif        
      #endif

      bool     isFullScreen() const;
      bool     enableFullScreen(bool enable);
      bool     hasStatusBar() const;
      bool     enableStatusBar(bool enable);
      uint16_t getStatusBarHeight() const;
      bool     setAppFocus(const String& appname);
      bool     minimizeApp(const String& appname);
      bool     closeApp(const String& appname);

      bool registerStrCommandObject(TCF_DisplayObject* obj);
      bool unregisterStrCommandObject(TCF_DisplayObject* obj);
      
      bool registerEventSubscriber(EventType event, TCF_DisplayObject* obj);
      bool unregisterEventSubscriber(EventType event, TCF_DisplayObject* obj);

      bool registerAppInfo(uint32_t framposition, const String& name, const String& creator, const String& version, CommandLevel permissionLevel);
        bool createDisplayObject(const String& containerpath, const String& containername, const String& newname, DOType type);
      void registerLibrary(const String& name, const TSoftwareVersion& version);
      
      bool registerThread(const String& path, const bool& allowpause, const uint32_t& defaultinterval, const uint32_t& mininterval, const uint32_t& maxinterval);
      template <typename T>
      bool initThread(const String& path, T* obj, void (T::*method)()) { if (!obj || !method || !doesThreadExist(path)) { return false; }; return _thrd[path].t.init(obj, method); }
      bool initThread(const String& path, void (*prog)())              { if (!prog           || !doesThreadExist(path)) { return false; }; return _thrd[path].t.init(prog); }

      void registerCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>&, std::vector<String>&)> callback);
      void registerDeviceCommand(const VType& type, const String& path, const String& description, bool& sensorfound, std::function<String(const std::vector<String>& args)> callback);
      void registerDObjCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
      void registerDObjsCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback);
      void addParameterToLastCommand(const VType& type, const String& name);

      inline bool runScriptSerial(const String& input);
      inline bool runScriptStr(const String& input);
      bool runScript(const std::vector<String>& input);
  };
#endif