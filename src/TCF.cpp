#include "TCF_Config.h"
#include "TCF_FRAM.h"
#include "TCF_DisplayObjects_Base.h"
#include "TCF_SD.h"
#include "TCF.h"


String PSTR_DOTypes       = "";
String PSTR_EventTypes    = "";
String PSTR_FMeths        = "";
String PSTR_TextAlignX    = "";
String PSTR_TextAlignY    = "";
String PSTR_DrawModes     = "";
String PSTR_CommandLevels = "";


#ifdef TPC_HW_RA8875
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return ((r>>3) << 11) | ((g>>2) << 5) | b >> 3; }
#endif

String   u64Str(uint64_t value)    { char buf[32]; sprintf(buf, "%llu", value); return String(buf); }
String   i64Str(int64_t  value)    { char buf[32]; sprintf(buf, "%lld", value); return String(buf); }
uint64_t strToU64(const String& s) { return strtoull(s.c_str(), nullptr, 10); }
int64_t  strToI64(const String& s) { return strtoll(s.c_str(), nullptr, 10); }


std::vector<String> parseStringToVector(const String& input, const char& delim) {
  std::vector<String> output;
  if (input.length() < 1 || delim == '\0') { return output; };

  String workinginput = input;
  String currentitem;

  while (workinginput.length() > 0) {
    int semi = workinginput.indexOf(delim);
    if (semi != -1) {
      currentitem = workinginput.substring(0, semi); 
      currentitem.trim();
      if (currentitem.length() > 0) { output.push_back(currentitem); };
      workinginput = workinginput.substring(semi + 1);
    }
    else { 
      workinginput.trim();
      if (workinginput.length() > 0) { output.push_back(workinginput); };
      break; 
    };
  };
  return output;
}


String DOTypeStr(DOType t)          { auto i = static_cast<uint8_t>(t); if (i < static_cast<uint8_t>(DOType::Count)) { return String(DOTypeNames[i]); }; return ""; }
DOType StrToDOType(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(DOType::Count); i++) { if (s.equalsIgnoreCase(DOTypeNames[i])) { return static_cast<DOType>(i); }; }; return DOType::NotSet; }

String FMethStr(FMeth f)           { auto i = static_cast<uint8_t>(f); if (i < static_cast<uint8_t>(FMeth::Count)) { return String(FMethNames[i]); }; return ""; }
FMeth  StrToFMeth(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(FMeth::Count); i++) { if (s.equalsIgnoreCase(FMethNames[i])) { return static_cast<FMeth>(i); }; }; return FMeth::None; }

String    TextAlignStr(TextAlign t)       { auto i = static_cast<uint8_t>(t); if (i < static_cast<uint8_t>(TextAlign::Count)) { return String(TextAlignNames[i]); }; return ""; }
TextAlign StrToTextAlign(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(TextAlign::Count); i++) { if (s.equalsIgnoreCase(TextAlignNames[i])) { return static_cast<TextAlign>(i); }; }; return TextAlign::Count; }

String   DrawModeStr(DrawMode t)        { auto i = static_cast<uint8_t>(t); if (i < static_cast<uint8_t>(DrawMode::Count)) { return String(DrawModeNames[i]); }; return ""; }
DrawMode StrToDrawMode(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(DrawMode::Count); i++) { if (s.equalsIgnoreCase(DrawModeNames[i])) { return static_cast<DrawMode>(i); }; }; return DrawMode::Count; }

String    EventTypeStr(EventType t)       { auto i = static_cast<uint8_t>(t); if (i < static_cast<uint8_t>(EventType::Count)) { return String(EventTypeNames[i]); }; return ""; }
EventType StrToEventType(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(EventType::Count); i++) { if (s.equalsIgnoreCase(EventTypeNames[i])) { return static_cast<EventType>(i); }; }; return EventType::Count; }

String VTypeStr(VType t)          { auto i = static_cast<uint8_t>(t); if (i < static_cast<uint8_t>(VType::Count)) { return String(VTypeNames[i]); }; return ""; }
VType StrToVType(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(VType::Count); i++) { if (s.equalsIgnoreCase(VTypeNames[i])) { return static_cast<VType>(i); }; }; return VType::Count; }
bool  VTypeIsValid(VType t, String& val, bool autocorrect) {
  if      (t == VType::str)  { return true; }
  else if (t == VType::flag) { 
    if      (val == CMD_TRUE || val == CMD_FALSE) { return true; }
    else if (autocorrect) { if (val.equalsIgnoreCase(CMD_TRUE)) { val = CMD_TRUE; return true; } else if (val.equalsIgnoreCase(CMD_FALSE)) { val = CMD_FALSE; return true; }; };
  }
  else if (t == VType::u8 || t == VType::u16 || t == VType::u32 || t == VType::u64 || t == VType::i16 || t == VType::i32 || t == VType::i64 || t == VType::dbl) { 
    if (val.length() < 1 || val == ".") { if (autocorrect) { val = "0"; return true; }; } // don't combine these ifs, you need this setup so you can fall through to the false output if !autocorrect
    else {
      bool decfound = false;
      bool isneg = false;
      bool allowsneg = (t == VType::dbl || t == VType::i16 || t == VType::i32 || t == VType::i64);

      for (uint16_t c = 0; c < val.length(); c++) {
        if      (val[c] == '-')    { if (c > 0 || (!allowsneg && !autocorrect)) { return false; }; isneg = true; }
        else if (val[c] == '.')    { if (decfound || (t != VType::dbl && !autocorrect)) { return false; }; decfound = true; }
        else if (!isDigit(val[c])) { return false; };

        if (decfound && t != VType::dbl) { // we already broke out if !autocorrect, so dont need to check again
          if (c < (isneg ? 2 : 1)) { return false; } // remember you're 0 indexed
          
          val = val.substring(0,c); // truncate at the decimal
          if (isneg && !allowsneg) { // remove negative symbol and properly overflow when uint
            if      (t == VType::u8)  { uint8_t  nv = uint8_t(val.toInt());  val = String(nv); }
            else if (t == VType::u16) { uint16_t nv = uint16_t(val.toInt()); val = String(nv); }
            else if (t == VType::u32) { uint32_t nv = uint32_t(val.toInt()); val = String(nv); }
            else                      { uint64_t nv = strToU64(val);         val = u64Str(nv); };
          };
          return true;
        };
      };
    };
  };
  return true;
}
bool TCF::VTypeIsValid(VType t, String& val, bool autocorrect, bool outputToLastCommand) {
  bool result = ::VTypeIsValid(t,val,autocorrect);
  if (!result && outputToLastCommand) { _lastCommandOutput.push_back(val.length() > 0 ? "'" + val + "' is not a valid value for type '" + VTypeStr(t) + "'" : "No value provided"); };
  return result;
}

  

String ItemExistenceStr(ItemExistence ie)         { auto i = static_cast<uint8_t>(ie); if (i < static_cast<uint8_t>(ItemExistence::Count)) { return String(ItemExistenceNames[i]); }; return ""; }
ItemExistence StrToItemExistence(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(ItemExistence::Count); i++) { if (s.equalsIgnoreCase(ItemExistenceNames[i])) { return static_cast<ItemExistence>(i); }; }; return ItemExistence::Count; }

String CommandLevelStr(CommandLevel cl)         { auto i = static_cast<uint8_t>(cl); if (i < static_cast<uint8_t>(CommandLevel::Count)) { return String(CommandLevelNames[i]); }; return ""; }
CommandLevel StrToCommandLevel(const String& s) { for (uint8_t i = 0; i < static_cast<uint8_t>(CommandLevel::Count); i++) { if (s.equalsIgnoreCase(CommandLevelNames[i])) { return static_cast<CommandLevel>(i); }; }; return CommandLevel::Count; }


#ifdef TPC_HW_ICM20948
  Quaternion quatMultiply(const Quaternion& a, const Quaternion& b) {
    return {
      a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z,
      a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
      a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
      a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w
    };
  }

  Quaternion quatNormalize(const Quaternion& q) {
    double mag = sqrt(q.w*q.w + q.x*q.x + q.y*q.y + q.z*q.z);
    return { q.w/mag, q.x/mag, q.y/mag, q.z/mag };
  }

  std::array<double, 3> quatRotateVector(const Quaternion& q, const std::array<double, 3>& v) {
    Quaternion vq = {0.0, v[0], v[1], v[2]};
    Quaternion qConj = {q.w, -q.x, -q.y, -q.z};
    Quaternion result = quatMultiply(quatMultiply(q, vq), qConj);
    return {result.x, result.y, result.z};
  }
#endif




TCF::TCF() : version(0,16,5), _fram(TPC_HW_FRAM_CSPIN)
  #ifdef TPC_HW_FRAM2
    , _fram2(TPC_HW_FRAM2_CSPIN)
  #endif
  #ifdef TPC_HW_BME280_SPI
    , _bme(TPC_HW_BME280_CSPIN)
  #endif
  #ifdef TPC_HW_BEEPER
    , beeper(TPC_HW_BEEPER_PIN)
  #endif
{
  PSTR_DOTypes = "DOType (";
  for (uint8_t dotl = 1; dotl < static_cast<uint8_t>(DOType::Count); dotl++) {
    PSTR_DOTypes += ::DOTypeStr(static_cast<DOType>(dotl));
    if (dotl != static_cast<uint8_t>(DOType::Count) - 1) { PSTR_DOTypes += ", "; };
  }
  PSTR_DOTypes += ")";

  PSTR_EventTypes = "EventType (";
  for (uint8_t dotl = 1; dotl < static_cast<uint8_t>(EventType::Count); dotl++) {
    PSTR_EventTypes += ::EventTypeStr(static_cast<EventType>(dotl));
    if (dotl != static_cast<uint8_t>(EventType::Count) - 1) { PSTR_EventTypes += ", "; };
  }
  PSTR_EventTypes += ")";
  
  PSTR_FMeths = "FltrMthd (";
  for (uint8_t fm = 1; fm < static_cast<uint8_t>(FMeth::Count); fm++) {
    PSTR_FMeths += ::FMethStr(static_cast<FMeth>(fm));
    if (fm != static_cast<uint8_t>(FMeth::Count) - 1) { PSTR_FMeths += ", "; };
  }
  PSTR_FMeths += ")";
  
  PSTR_TextAlignX = "TextAlignX (" + TextAlignStr(TextAlign::Left) + ", " + TextAlignStr(TextAlign::Center) + ", " + TextAlignStr(TextAlign::Right)  + ")";
  PSTR_TextAlignY = "TextAlignY (" + TextAlignStr(TextAlign::Top)  + ", " + TextAlignStr(TextAlign::Center) + ", " + TextAlignStr(TextAlign::Bottom) + ")";

  PSTR_DrawModes = "DrawMode (";
  for (uint8_t dotl = 1; dotl < static_cast<uint8_t>(DrawMode::Count); dotl++) {
    PSTR_DrawModes += ::DrawModeStr(static_cast<DrawMode>(dotl));
    if (dotl != static_cast<uint8_t>(DrawMode::Count) - 1) { PSTR_DrawModes += ", "; };
  }
  PSTR_DrawModes += ")";

  PSTR_CommandLevels = "CommandLevel (";
  for (uint8_t cl = 0; cl < static_cast<uint8_t>(CommandLevel::Count); cl++) {
    PSTR_CommandLevels += ::CommandLevelStr(static_cast<CommandLevel>(cl));
    if (cl != static_cast<uint8_t>(CommandLevel::Count) - 1) { PSTR_CommandLevels += ", "; };
  }
  PSTR_CommandLevels += ")";



  // General commands - Strings
    registerCommand(VType::u16, "str/len", "Length of given string", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(args[0].length())); return true; });
      addParameterToLastCommand(VType::str, "value");
    registerCommand(VType::str, "str/concat", "Combines two strings into one", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back((args[0] + args[1])); return true; });
      addParameterToLastCommand(VType::str, "value1");
      addParameterToLastCommand(VType::str, "value2");
    registerCommand(VType::str, "str/left", "Returns the first x number of characters", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(args[0].substring(0,args[1].toInt())); return true; });
      addParameterToLastCommand(VType::str, "value");
      addParameterToLastCommand(VType::u16, "length");
    registerCommand(VType::str, "str/mid", "Returns the first x number of characters from the starting character", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(args[0].substring(args[1].toInt(),args[2].toInt())); return true; });
      addParameterToLastCommand(VType::str, "value");
      addParameterToLastCommand(VType::u16, "start");
      addParameterToLastCommand(VType::u16, "length");
    registerCommand(VType::str, "str/replace", "Replace 'find' in 'value' with 'replace'", [this](const std::vector<String>& args, std::vector<String>& output) { String v = args[0]; v.replace(args[1], args[2]); output.emplace_back(v); return true; });
      addParameterToLastCommand(VType::str, "value");
      addParameterToLastCommand(VType::str, "find");
      addParameterToLastCommand(VType::str, "replace");

  // General commands - Numbers
    registerCommand(VType::i32, "dbl/trunc", "Converts a dbl to a i32 (thereby truncating)", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(int32_t(args[0].toDouble()))); return true; });
      addParameterToLastCommand(VType::dbl, "value");

      


  registerCommand(VType::str, "os/version/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->version.getVersionStr()); return true; });
  registerCommand(VType::str, "os/creator/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back("Tristan Cooper"); return true; });
  
  registerCommand(VType::str, "commandlevel/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(::CommandLevelStr(this->_commandlevel)); return true; });
  registerCommand(VType::flag, "commandlevel/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { 
    CommandLevel updateto = ::StrToCommandLevel(args[0]);
    if (updateto == CommandLevel::Count) { output.push_back("Invalid command level given"); return false; };
    this->_commandlevel = updateto; output.push_back(CMD_TRUE); return true; });
    addParameterToLastCommand(VType::str, PSTR_CommandLevels);
    
  registerCommand(VType::u32, "ram/used/get", "Bytes", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(this->_ramused)); return true; });
  registerCommand(VType::u32, "ram/free/get", "Bytes", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(this->_ramfree)); return true; });


  registerCommand(VType::flag, "sbar/enabled/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->hasStatusBar() ? CMD_TRUE : CMD_FALSE); return true; });
  registerCommand(VType::flag, "sbar/enabled/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->enableStatusBar((args[0] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::flag, PSTR_ENAB);
  registerCommand(VType::u16,  "sbar/height/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(this->getStatusBarHeight())); return true; });

  #ifdef TPC_HW_DISPLAY
    registerCommand(VType::flag, "dsp/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_dspfound ? CMD_TRUE : CMD_FALSE); return true; });
    registerDeviceCommand(VType::u16,  "dsp/width/get",      "", _dspfound, [this](const std::vector<String>& args) { return String(this->dspWidth()); });
    registerDeviceCommand(VType::u16,  "dsp/height/get",     "", _dspfound, [this](const std::vector<String>& args) { return String(this->dspHeight()); });
    registerDeviceCommand(VType::u8,   "dsp/brightness/get", "", _dspfound, [this](const std::vector<String>& args) { return String(this->_dspbrightness); });
    registerDeviceCommand(VType::flag, "dsp/brightness/set", "", _dspfound, [this](const std::vector<String>& args) { uint8_t r = uint8_t(args[0].toInt()); if (r > 100) { return CMD_FALSE; }; return (this->setDisplayBrightness(r) ? CMD_TRUE : CMD_FALSE); });
      addParameterToLastCommand(VType::u8, "brightness");
    registerDeviceCommand(VType::flag, "dsp/refresh", "Completely redraws all screen contents", _dspfound, [this](const std::vector<String>& args) { return this->dspRefresh() ? CMD_TRUE : CMD_FALSE; });

    #ifdef TPC_HW_RA8875
      registerDeviceCommand(VType::u8,   "dsp/font/default/get", "", _dspfound, [this](const std::vector<String>& args) { return String(this->dspGetDefaultFontSize()); });
      registerDeviceCommand(VType::flag, "dsp/font/default/set", "", _dspfound, [this](const std::vector<String>& args) { return (this->dspSetDefaultFontSize(uint8_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); });
        addParameterToLastCommand(VType::u8, "size (0-3)");
    #elif defined(TPC_HW_RA6963)

    #endif
  #endif

  
  registerCommand(VType::flag, "app/register", "Register the existence of an application", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if (args[1].length() < 1)                    { output.push_back("No name provided"); return false; };
    if (args[1].length() > AppInfo_MaxStrLength) { output.push_back("Name is too long"); return false; };
    if (args[2].length() < 1)                    { output.push_back("No creator provided"); return false; };
    if (args[2].length() > AppInfo_MaxStrLength) { output.push_back("Creator is too long"); return false; };
    if (args[3].length() < 1)                    { output.push_back("No version provided"); return false; };
    if (args[3].length() > 8)                    { output.push_back("Version is too long"); return false; };
    
    CommandLevel cl = ::StrToCommandLevel(args[4]);
    if (cl == CommandLevel::Count) { output.push_back("Invalid CommandLevel"); return false; };
    
    output.push_back(registerAppInfo(args[0].toInt(), args[1], args[2], args[3], cl) ? CMD_TRUE : CMD_FALSE);
    return true; });
    addParameterToLastCommand(VType::u32, "framposition (0 for built in)");
    addParameterToLastCommand(VType::str, "name");
    addParameterToLastCommand(VType::str, "creator");
    addParameterToLastCommand(VType::str, "version");
    addParameterToLastCommand(VType::str, PSTR_CommandLevels);
  registerCommand(VType::str,  "app/focus/get", "Currently focused app", [this](const std::vector<String>& args, std::vector<String>& output) { if (_appContainers.empty() || !_appContainers[0]) { output.push_back(""); } else { output.push_back(_appContainers[0]->getName()); }; return true; });
  registerCommand(VType::flag, "app/focus/set", "Load the app if needed, then bring it to the front", [this](const std::vector<String>& args, std::vector<String>& output) { if (!_doesAppExist(args[0])) { output.push_back(APP_NOT_FOUND); return false; }; output.push_back(setAppFocus(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "app");
  registerCommand(VType::flag, "app/minimize", "Hide the application while keeping it loaded", [this](const std::vector<String>& args, std::vector<String>& output) { if (!_doesAppExist(args[0])) { output.push_back(APP_NOT_FOUND); return false; }; output.push_back(minimizeApp(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "app");
  registerCommand(VType::flag, "app/close", "Unload all display objects related to the app", [this](const std::vector<String>& args, std::vector<String>& output) { if (!_doesAppExist(args[0])) { output.push_back(APP_NOT_FOUND); return false; }; output.push_back(closeApp(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "app");
  registerCommand(VType::str, "app/creator/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { if (!_doesAppExist(args[0])) { output.push_back(APP_NOT_FOUND); return false; }; output.push_back(_appHeaders[args[0]].creator); return true; });
    addParameterToLastCommand(VType::str, "app");
  registerCommand(VType::str, "app/version/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { if (!_doesAppExist(args[0])) { output.push_back(APP_NOT_FOUND); return false; }; output.push_back(_appHeaders[args[0]].version); return true; });
    addParameterToLastCommand(VType::str, "app");
  registerCommand(VType::str, "app/permission/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { if (!_doesAppExist(args[0])) { output.push_back(APP_NOT_FOUND); return false; }; output.push_back(::CommandLevelStr(_appHeaders[args[0]].permissionLevel)); return true; });
    addParameterToLastCommand(VType::str, "app");
  registerCommand(VType::flag, "app/isloaded/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { if (!_doesAppExist(args[0])) { output.push_back(APP_NOT_FOUND); return false; }; output.push_back(_appHeaders[args[0]].isLoaded ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "app");
    
  registerCommand(VType::flag, "apps/fullscreen/get",      "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->isFullScreen() ? CMD_TRUE : CMD_FALSE); return true; });
  registerCommand(VType::flag, "apps/fullscreen/set",      "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->enableFullScreen((args[0] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::flag, PSTR_ENAB);
  registerCommand(VType::str,  "apps/name/list/get",       "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, app] : _appHeaders) { output.push_back(name); }; return true; });
  registerCommand(VType::str,  "apps/creator/list/get",    "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, app] : _appHeaders) { output.push_back(app.creator); }; return true; });
  registerCommand(VType::str,  "apps/version/list/get",    "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, app] : _appHeaders) { output.push_back(app.version); }; return true; });
  registerCommand(VType::str,  "apps/permission/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, app] : _appHeaders) { output.push_back(::CommandLevelStr(app.permissionLevel)); }; return true; });
  registerCommand(VType::flag, "apps/isloaded/list/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, app] : _appHeaders) { output.push_back(app.isLoaded ? CMD_TRUE : CMD_FALSE); }; return true; });


  registerCommand(VType::flag, "dobj/create", "Creates a new display object in the given container", [this](const std::vector<String>& args, std::vector<String>& output) { 
    DOType type = ::StrToDOType(args[3]);
    if (type == DOType::NotSet) { output.push_back("Invalid DisplayObject given"); return false; };
    if (type == DOType::AppContainer) { output.push_back("App containers can not be nested in other App containers"); return false; };
    output.push_back(createDisplayObject(args[0], args[1], args[2], type) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "containerpath");
    addParameterToLastCommand(VType::str, "containername");
    addParameterToLastCommand(VType::str, "name");
    addParameterToLastCommand(VType::str,  PSTR_DOTypes);
  registerCommand(VType::flag, "dobj/pointer/set", "Sets the pointer that all dobj commands reference", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_setWorkingDisplayObject(args[0], args[1]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "path");
    addParameterToLastCommand(VType::str, "name");
  registerDObjCommand(VType::str,  "dobj/renderable/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->isRenderable() ? CMD_TRUE : CMD_FALSE); return true; });
  registerDObjCommand(VType::str,  "dobj/drawmode/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(::DrawModeStr(_workingwithdobj->getDrawMode())); return true; });
  registerDObjCommand(VType::flag, "dobj/drawmode/set",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setDrawMode(StrToDrawMode(args[0])) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_DrawModes);
  registerDObjCommand(VType::str,  "dobj/type/get",       "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(::DOTypeStr(_workingwithdobj->getType())); return true; });
  registerDObjCommand(VType::str,  "dobj/name/get",       "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->getName()); return true; });
  registerDObjCommand(VType::flag, "dobj/name/set",       "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setName(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
  registerDObjCommand(VType::str,  "dobj/str/get",        "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->getStr()); return true; });
  registerDObjCommand(VType::flag, "dobj/str/set",        "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setStr(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "str");
  registerDObjCommand(VType::str,  "dobj/str/cmd/get",        "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->getStrCommand()); return true; });
  registerDObjCommand(VType::flag, "dobj/str/cmd/set",        "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setStrCommand(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "command");
  registerDObjCommand(VType::u16,  "dobj/pageindex/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getPageIndex())); return true; });
  registerDObjCommand(VType::flag, "dobj/pageindex/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setPageIndex(uint16_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::u16, "pageindex");
  registerDObjCommand(VType::flag, "dobj/border/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->hasBorder() ? CMD_TRUE : CMD_FALSE); return true; });
  registerDObjCommand(VType::flag, "dobj/border/set",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->enableBorder((args[0] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::flag, PSTR_ENAB);
  registerDObjCommand(VType::i16,  "dobj/left/get",      "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getLeft())); return true; });
  registerDObjCommand(VType::i16,  "dobj/top/get",       "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getTop())); return true; });
  registerDObjCommand(VType::i16,  "dobj/x/get",         "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getX())); return true; });
  registerDObjCommand(VType::i16,  "dobj/y/get",         "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getY())); return true; });
  registerDObjCommand(VType::flag, "dobj/position/set",  "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setPosition(int16_t(args[0].toInt()), int16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::i16, "left"); 
    addParameterToLastCommand(VType::i16, "top");
  registerDObjCommand(VType::u16,  "dobj/width/get",     "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getWidth())); return true; });
  registerDObjCommand(VType::u16,  "dobj/height/get",    "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getHeight())); return true; });
  registerDObjCommand(VType::flag, "dobj/size/set",      "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setSize(uint16_t(args[0].toInt()), uint16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::u16, "width"); 
    addParameterToLastCommand(VType::u16, "height");
  registerDObjCommand(VType::i16,  "dobj/pad/x/get",     "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getPaddingX())); return true; });
  registerDObjCommand(VType::i16,  "dobj/pad/y/get",     "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getPaddingY())); return true; });
  registerDObjCommand(VType::flag, "dobj/pad/set",      "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setPadding(int16_t(args[0].toInt()), int16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::i16, "x"); 
    addParameterToLastCommand(VType::i16, "y");
  registerDObjCommand(VType::str,  "dobj/str/align/x/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(TextAlignStr(_workingwithdobj->getTextAlignX())); return true; });
  registerDObjCommand(VType::str,  "dobj/str/align/y/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(TextAlignStr(_workingwithdobj->getTextAlignY())); return true; });
  registerDObjCommand(VType::flag, "dobj/str/align/set",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setTextAlign(StrToTextAlign(args[0]), StrToTextAlign(args[1])) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_TextAlignX);
    addParameterToLastCommand(VType::str, PSTR_TextAlignY);
  registerDObjCommand(VType::i16,  "dobj/round/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getCornerRound())); return true; });
  registerDObjCommand(VType::flag, "dobj/round/set",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setCornerRound(int16_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::i16, "round");
  registerDObjCommand(VType::u8,   "dobj/underline/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getUnderlineHeight())); return true; });
  registerDObjCommand(VType::flag, "dobj/underline/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setUnderlineHeight(uint8_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::u8, "height");
  registerDObjCommand(VType::i16,  "dobj/pad/underline/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getUnderlineTop())); return true; });
  registerDObjCommand(VType::flag, "dobj/pad/underline/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setUnderlineTop(int16_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::i16, "pad");
  registerDObjCommand(VType::flag, "dobj/z/move", "", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if      (args[0].equalsIgnoreCase("Up"))     { output.push_back(_workingwithdobj->moveUp() ? CMD_TRUE : CMD_FALSE); }
    else if (args[0].equalsIgnoreCase("Down"))   { output.push_back(_workingwithdobj->moveDown() ? CMD_TRUE : CMD_FALSE); }
    else { output.push_back("Invalid move direction"); return false; };
    return true; });
    addParameterToLastCommand(VType::str, "dir (Up, Down)");
  registerDObjCommand(VType::flag, "dobj/z/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if      (args[0].equalsIgnoreCase("Top"))    { output.push_back(_workingwithdobj->moveToTop() ? CMD_TRUE : CMD_FALSE); }
    else if (args[0].equalsIgnoreCase("Bottom")) { output.push_back(_workingwithdobj->moveToBottom() ? CMD_TRUE : CMD_FALSE); }
    else { output.push_back("Invalid move position"); return false; };
    return true; });
    addParameterToLastCommand(VType::str, "position (Top, Bottom)");
    
  registerDObjCommand(VType::str, "dobj/event/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->getEventCommand(::StrToEventType(args[0]))); return true; });
    addParameterToLastCommand(VType::str, PSTR_EventTypes);
  registerDObjCommand(VType::flag, "dobj/event/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setEventCommand(::StrToEventType(args[0]), args[1]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_EventTypes);
    addParameterToLastCommand(VType::str, "command");

  #ifdef TPC_HW_RA8875 
    registerDObjCommand(VType::flag, "dobj/color/back/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setBackColor(color565(uint8_t(args[0].toInt()), uint8_t(args[1].toInt()), uint8_t(args[2].toInt()))) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u8, "red"); 
      addParameterToLastCommand(VType::u8, "green");
      addParameterToLastCommand(VType::u8, "blue");
    registerDObjCommand(VType::flag, "dobj/color/fore/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setForeColor(color565(uint8_t(args[0].toInt()), uint8_t(args[1].toInt()), uint8_t(args[2].toInt()))) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u8, "red"); 
      addParameterToLastCommand(VType::u8, "green");
      addParameterToLastCommand(VType::u8, "blue");
    registerDObjCommand(VType::u8,   "dobj/font/size/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getFontSize())); return true; });
    registerDObjCommand(VType::flag, "dobj/font/size/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setFontSize(uint8_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u8, "size");
    registerDObjCommand(VType::flag, "dobj/font/size/default/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingwithdobj->getFontSize())); return true; });
    registerDObjCommand(VType::flag, "dobj/font/size/default/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setFontSize(uint8_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::flag, "usedefault");
  
  #elif defined(TPC_HW_RA6963)
    registerDObjCommand(VType::flag, "dobj/invert/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->isInverted() ? CMD_TRUE : CMD_FALSE); return true; });
    registerDObjCommand(VType::flag, "dobj/invert/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingwithdobj->setInvert((args[0] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::flag, "invert");
    // registerDObjCommand(VType::str,  "dobj/font/get",        "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(""); return true; });
    // registerDObjCommand(VType::u8,   "dobj/font/height/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back("0"); return true; });
    // registerDObjCommand(VType::u8,   "dobj/font/width/get",  "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back("0"); return true; });
    // registerDObjCommand(VType::u8,   "dobj/str/width/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back("0"); return true; });
    registerDObjCommand(VType::flag, "dobj/font/set",        "", [this](const std::vector<String>& args, std::vector<String>& output) { 
      const uint8_t* nfont;
      uint8_t fsize = uint8_t(args[1].toInt());

      if (args[0].equalsIgnoreCase("profont")) {
        if      (fsize == 10) { nfont = u8g2_font_profont10_tf; }
        else if (fsize == 11) { nfont = u8g2_font_profont11_tf; }
        else if (fsize == 15) { nfont = u8g2_font_profont15_tf; }
        else if (fsize == 17) { nfont = u8g2_font_profont17_tf; }
        else if (fsize == 22) { nfont = u8g2_font_profont22_tf; }
        else if (fsize == 29) { nfont = u8g2_font_profont29_tf; }
        else { fsize = 0; };
      }
      else if (args[0].equalsIgnoreCase("cour")) {
        if      (fsize == 8)  { nfont = u8g2_font_courR08_tr; }
        else if (fsize == 10) { nfont = u8g2_font_courR10_tr; }
        else if (fsize == 14) { nfont = u8g2_font_courR14_tr; }
        else if (fsize == 18) { nfont = u8g2_font_courR18_tr; }
        else if (fsize == 24) { nfont = u8g2_font_courR24_tr; }
        else { fsize = 0; };
      }
      else if (args[0].equalsIgnoreCase("helv")) {
        if      (fsize == 8)  { nfont = u8g2_font_helvR08_tr; }
        else if (fsize == 10) { nfont = u8g2_font_helvR10_tr; }
        else if (fsize == 14) { nfont = u8g2_font_helvR14_tr; }
        else if (fsize == 18) { nfont = u8g2_font_helvR18_tr; }
        else if (fsize == 24) { nfont = u8g2_font_helvR24_tr; }
        else { fsize = 0; };
      }      
      else if (args[0].equalsIgnoreCase("tnp")) { nfont = u8g2_font_TimesNewPixel_tr; }
      else if (args[0].equalsIgnoreCase("lubi")) {
        if      (fsize == 8)  { nfont = u8g2_font_lubI08_tr; }
        else if (fsize == 10) { nfont = u8g2_font_lubI10_tr; }
        else if (fsize == 12) { nfont = u8g2_font_lubI12_tr; }
        else if (fsize == 14) { nfont = u8g2_font_lubI14_tr; }
        else if (fsize == 18) { nfont = u8g2_font_lubI18_tr; }
        else if (fsize == 19) { nfont = u8g2_font_lubI19_tr; }
        else if (fsize == 24) { nfont = u8g2_font_lubI24_tr; }
        else { fsize = 0; };
      }
      else if (args[0].equalsIgnoreCase("lubr")) {
        if      (fsize == 8)  { nfont = u8g2_font_lubR08_tr; }
        else if (fsize == 10) { nfont = u8g2_font_lubR10_tr; }
        else if (fsize == 12) { nfont = u8g2_font_lubR12_tr; }
        else if (fsize == 14) { nfont = u8g2_font_lubR14_tr; }
        else if (fsize == 18) { nfont = u8g2_font_lubR18_tr; }
        else if (fsize == 19) { nfont = u8g2_font_lubR19_tr; }
        else if (fsize == 24) { nfont = u8g2_font_lubR24_tr; }
        else { fsize = 0; };
      }
      else if (args[0].equalsIgnoreCase("lurs")) {
        if      (fsize == 8)  { nfont = u8g2_font_luRS08_tr; }
        else if (fsize == 10) { nfont = u8g2_font_luRS10_tr; }
        else if (fsize == 12) { nfont = u8g2_font_luRS12_tr; }
        else if (fsize == 14) { nfont = u8g2_font_luRS14_tr; }
        else if (fsize == 18) { nfont = u8g2_font_luRS18_tr; }
        else if (fsize == 24) { nfont = u8g2_font_luRS24_tr; }
        else { fsize = 0; };
      }
      else if (args[0].equalsIgnoreCase("timr")) {
        if      (fsize == 8)  { nfont = u8g2_font_timR08_tr; }
        else if (fsize == 10) { nfont = u8g2_font_timR10_tr; }
        else if (fsize == 12) { nfont = u8g2_font_timR12_tr; }
        else if (fsize == 14) { nfont = u8g2_font_timR14_tr; }
        else if (fsize == 18) { nfont = u8g2_font_timR18_tr; }
        else if (fsize == 24) { nfont = u8g2_font_timR24_tr; }
        else { fsize = 0; };
      }
      else { output.push_back("Invalid font provided"); return false; };
      if (fsize == 0) { output.push_back("Invalid font size provided"); return false; };
      output.push_back(_workingwithdobj->setFont(nfont) ? CMD_TRUE : CMD_FALSE); return true; });
        addParameterToLastCommand(VType::str, "font (ProFont, Cour, Helv, LubI, LubR, LuRS, TimR)");
        addParameterToLastCommand(VType::u8,  "size");
  #endif

  registerDObjsCommand(VType::str, "dobjs/name/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) {
    auto* container = static_cast<TCF_Container*>(_workingwithdobj);
    for (const auto& c : container->getChildContainers()) { output.push_back(c->getName()); };
    for (const auto& c : container->getChildDisplayObjects()) { output.push_back(c->getName()); };
    return true; });
  registerDObjsCommand(VType::str, "dobjs/type/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) {
    auto* container = static_cast<TCF_Container*>(_workingwithdobj);
    for (const auto& c : container->getChildContainers()) { output.push_back(::DOTypeStr(c->getType())); };
    for (const auto& c : container->getChildDisplayObjects()) { output.push_back(::DOTypeStr(c->getType())); };
    return true; });
  registerDObjsCommand(VType::u16, "dobjs/pageindex/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) {
    auto* container = static_cast<TCF_Container*>(_workingwithdobj);
    for (const auto& c : container->getChildContainers()) { output.push_back(String(c->getPageIndex())); };
    for (const auto& c : container->getChildDisplayObjects()) { output.push_back(String(c->getPageIndex())); };
    return true; });
  registerDObjsCommand(VType::flag, "dobjs/renderable/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) {
    auto* container = static_cast<TCF_Container*>(_workingwithdobj);
    for (const auto& c : container->getChildContainers()) { output.push_back(c->isRenderable() ? CMD_TRUE : CMD_FALSE); };
    for (const auto& c : container->getChildDisplayObjects()) { output.push_back(c->isRenderable() ? CMD_TRUE : CMD_FALSE); };
    return true; });
  registerDObjsCommand(VType::flag, "dobjs/visible/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) {
    auto* container = static_cast<TCF_Container*>(_workingwithdobj);
    for (const auto& c : container->getChildContainers()) { output.push_back(c->isVisible() ? CMD_TRUE : CMD_FALSE); };
    for (const auto& c : container->getChildDisplayObjects()) { output.push_back(c->isVisible() ? CMD_TRUE : CMD_FALSE); };
    return true; });
  registerDObjsCommand(VType::flag, "dobjs/enabled/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) {
    auto* container = static_cast<TCF_Container*>(_workingwithdobj);
    for (const auto& c : container->getChildContainers()) { output.push_back(c->isEnabled() ? CMD_TRUE : CMD_FALSE); };
    for (const auto& c : container->getChildDisplayObjects()) { output.push_back(c->isEnabled() ? CMD_TRUE : CMD_FALSE); };
    return true; });
  registerDObjsCommand(VType::flag, "dobjs/drawmode/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) {
    auto* container = static_cast<TCF_Container*>(_workingwithdobj);
    for (const auto& c : container->getChildContainers()) { output.push_back(DrawModeStr(c->getDrawMode())); };
    for (const auto& c : container->getChildDisplayObjects()) { output.push_back(DrawModeStr(c->getDrawMode())); };
    return true; });

  
  registerCommand(VType::u16, "threads/count/get",         "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(this->_thrd.size())); return true; });
  registerCommand(VType::dbl, "threads/usage/get",         "Total CPU usage %", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(this->_totalCPUUsage)); return true; });
  registerCommand(VType::str, "threads/parent/list/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [path, thrd] : _thrd) { output.push_back(thrd.parent); }; return true; });
  registerCommand(VType::str, "threads/name/list/get",     "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [path, thrd] : _thrd) { output.push_back(thrd.t.getName()); }; return true; });
  registerCommand(VType::u32, "threads/calls/list/get",    "Number of successful runs since last CPU usage recalc", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [path, thrd] : _thrd) { output.push_back(String(thrd.t.getCalls())); }; return true; });
  registerCommand(VType::dbl, "threads/usage/list/get",    "CPU usage % per thread", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [path, thrd] : _thrd) { output.push_back(String(thrd.t.getCPUUsage())); }; return true; });
  registerCommand(VType::u32, "threads/interval/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [path, thrd] : _thrd) { output.push_back(String(thrd.t.getInterval())); }; return true; });
  
  registerCommand(VType::u32,  "threads/runtime/list/get", "CPU millis used since last CPU usage recalc", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [path, thrd] : _thrd) { output.push_back(String(thrd.t.getRunTime())); }; return true; });
  registerCommand(VType::str,  "threads/status/list/get",  "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [path, thrd] : _thrd) { output.push_back(String(thrd.t.getStatus())); }; return true; });
  registerCommand(VType::flag, "threads/reset",            "Resets all threads to default setup", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->defaultThreads() ? CMD_TRUE : CMD_FALSE); return true; });
  registerCommand(VType::flag, "threads/run",              "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->runThreads() ? CMD_TRUE : CMD_FALSE); return true; });

  registerCommand(VType::flag, "thread/reset", "Reset to default setup", [this](const std::vector<String>& args, std::vector<String>& output)
    { if (!doesThreadExist(args[0])) { output.push_back(THREAD_NOT_FOUND); return false; }; output.push_back(this->defaultThread(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_THREAD);
  registerCommand(VType::flag, "thread/run", "", [this](const std::vector<String>& args, std::vector<String>& output)
    { if (!doesThreadExist(args[0])) { output.push_back(THREAD_NOT_FOUND); return false; }; output.push_back(this->_thrd[args[0]].t.run((args[1] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_THREAD);
    addParameterToLastCommand(VType::flag, "withforce");
  registerCommand(VType::flag, "thread/pause/get", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (!doesThreadExist(args[0])) { output.push_back(THREAD_NOT_FOUND); return false; }; output.push_back(this->_thrd[args[0]].t.getPaused() ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_THREAD);
  registerCommand(VType::flag, "thread/pause/set", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (!doesThreadExist(args[0])) { output.push_back(THREAD_NOT_FOUND); return false; }; output.push_back(this->_thrd[args[0]].t.setPaused((args[1] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_THREAD);
    addParameterToLastCommand(VType::flag, PSTR_ENAB);
  registerCommand(VType::u32, "thread/interval/get", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (!doesThreadExist(args[0])) { output.push_back(THREAD_NOT_FOUND); return false; }; output.push_back(String(this->_thrd[args[0]].t.getInterval())); return true; });
    addParameterToLastCommand(VType::str, PSTR_THREAD);
  registerCommand(VType::flag, "thread/interval/set", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (!doesThreadExist(args[0])) { output.push_back(THREAD_NOT_FOUND); return false; }; output.push_back(this->_thrd[args[0]].t.setInterval(uint32_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, PSTR_THREAD);
    addParameterToLastCommand(VType::u32, "interval");
  registerCommand(VType::str, "thread/status/get", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (!doesThreadExist(args[0])) { output.push_back(THREAD_NOT_FOUND); return false; }; output.push_back(String(this->_thrd[args[0]].t.getStatus())); return true; });
    addParameterToLastCommand(VType::str, PSTR_THREAD);

    
  registerCommand(VType::flag, "fram/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_framfound ? CMD_TRUE : CMD_FALSE); return true; });
    registerCommand(VType::u16, "fram/version/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(FRAM_FW_VERSION)); return true; });
    registerDeviceCommand(VType::u32, "fram/size/get", "", _framfound, [this](const std::vector<String>& args) { return String(this->framSize()); });
    registerDeviceCommand(VType::flag, "fram/writeenable/get", "", _framfound, [this](const std::vector<String>& args) { return this->_framwriteenabled ? CMD_TRUE : CMD_FALSE; });
    registerDeviceCommand(VType::flag, "fram/writeenable/set", "", _framfound, [this](const std::vector<String>& args) { return this->framWriteEnable((args[0] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::flag, PSTR_ENAB);
    registerDeviceCommand(VType::u8, "fram/u8/get",  "", _framfound, [this](const std::vector<String>& args) { return String(this->framReadU8(uint32_t(args[0].toInt()))); });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
    registerDeviceCommand(VType::u16, "fram/u16/get", "", _framfound, [this](const std::vector<String>& args) { return String(this->framReadU16(uint32_t(args[0].toInt()))); });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
    registerDeviceCommand(VType::u32, "fram/u32/get", "", _framfound, [this](const std::vector<String>& args) { return String(this->framReadU32(uint32_t(args[0].toInt()))); });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
    registerDeviceCommand(VType::i16, "fram/i16/get", "", _framfound, [this](const std::vector<String>& args) { return String(this->framReadI16(uint32_t(args[0].toInt()))); });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
    registerDeviceCommand(VType::i32, "fram/i32/get", "", _framfound, [this](const std::vector<String>& args) { return String(this->framReadI32(uint32_t(args[0].toInt()))); });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
    registerDeviceCommand(VType::dbl, "fram/dbl/get", "", _framfound, [this](const std::vector<String>& args) { return String(this->framReadDBL(uint32_t(args[0].toInt()))); });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
    registerDeviceCommand(VType::str, "fram/str/get", "", _framfound, [this](const std::vector<String>& args) { return this->framReadStr(uint32_t(args[0].toInt()), uint8_t(args[1].toInt())); });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::u8, "length");
    registerDeviceCommand(VType::flag, "fram/u8/set",  "", _framfound, [this](const std::vector<String>& args) { return this->framWriteU8(uint32_t(args[0].toInt()), uint8_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::u8, PSTR_VAL);
    registerDeviceCommand(VType::flag, "fram/u16/set", "", _framfound, [this](const std::vector<String>& args) { return this->framWriteU16(uint32_t(args[0].toInt()), uint16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::u16, PSTR_VAL);
    registerDeviceCommand(VType::flag, "fram/u32/set", "", _framfound, [this](const std::vector<String>& args) { return this->framWriteU32(uint32_t(args[0].toInt()), uint32_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::u32, PSTR_VAL);
    registerDeviceCommand(VType::flag, "fram/i16/set", "", _framfound, [this](const std::vector<String>& args) { return this->framWriteI16(uint32_t(args[0].toInt()), int16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::i16, PSTR_VAL);
    registerDeviceCommand(VType::flag, "fram/i32/set", "", _framfound, [this](const std::vector<String>& args) { return this->framWriteI32(uint32_t(args[0].toInt()), int32_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::i32, PSTR_VAL);
    registerDeviceCommand(VType::flag, "fram/dbl/set", "", _framfound, [this](const std::vector<String>& args) { return this->framWriteDBL(uint32_t(args[0].toInt()), args[1].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::dbl, PSTR_VAL);
    registerDeviceCommand(VType::flag, "fram/str/set", "", _framfound, [this](const std::vector<String>& args) { return this->framWriteStr(uint32_t(args[0].toInt()), args[1]) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::u32, PSTR_ADDR);
      addParameterToLastCommand(VType::str, PSTR_VAL);

  #ifdef TPC_HW_FRAM2
    registerCommand(VType::flag, "fram2/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_fram2found ? CMD_TRUE : CMD_FALSE); return true; });
      registerCommand(VType::u16, "fram2/version/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(FRAM2_FW_VERSION)); return true; });
      registerDeviceCommand(VType::u32, "fram2/size/get", "", _fram2found, [this](const std::vector<String>& args) { return String(this->fram2Size()); });
      registerDeviceCommand(VType::flag, "fram2/writeenable/get", "", _fram2found, [this](const std::vector<String>& args) { return this->_fram2writeenabled ? CMD_TRUE : CMD_FALSE; });
      registerDeviceCommand(VType::flag, "fram2/writeenable/set", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteEnable((args[0] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::flag, PSTR_ENAB);
      registerDeviceCommand(VType::u8, "fram2/u8/get",  "", _fram2found, [this](const std::vector<String>& args) { return String(this->fram2ReadU8(uint32_t(args[0].toInt()))); });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
      registerDeviceCommand(VType::u16, "fram2/u16/get", "", _fram2found, [this](const std::vector<String>& args) { return String(this->fram2ReadU16(uint32_t(args[0].toInt()))); });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
      registerDeviceCommand(VType::u32, "fram2/u32/get", "", _fram2found, [this](const std::vector<String>& args) { return String(this->fram2ReadU32(uint32_t(args[0].toInt()))); });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
      registerDeviceCommand(VType::i16, "fram2/i16/get", "", _fram2found, [this](const std::vector<String>& args) { return String(this->fram2ReadI16(uint32_t(args[0].toInt()))); });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
      registerDeviceCommand(VType::i32, "fram2/i32/get", "", _fram2found, [this](const std::vector<String>& args) { return String(this->fram2ReadI32(uint32_t(args[0].toInt()))); });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
      registerDeviceCommand(VType::dbl, "fram2/dbl/get", "", _fram2found, [this](const std::vector<String>& args) { return String(this->fram2ReadDBL(uint32_t(args[0].toInt()))); });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
      registerDeviceCommand(VType::str, "fram2/str/get", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2ReadStr(uint32_t(args[0].toInt()), uint8_t(args[1].toInt())); });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::u8, "length");
      registerDeviceCommand(VType::flag, "fram2/u8/set",  "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteU8(uint32_t(args[0].toInt()), uint8_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::u8, PSTR_VAL);
      registerDeviceCommand(VType::flag, "fram2/u16/set", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteU16(uint32_t(args[0].toInt()), uint16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::u16, PSTR_VAL);
      registerDeviceCommand(VType::flag, "fram2/u32/set", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteU32(uint32_t(args[0].toInt()), uint32_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::u32, PSTR_VAL);
      registerDeviceCommand(VType::flag, "fram2/i16/set", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteI16(uint32_t(args[0].toInt()), int16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::i16, PSTR_VAL);
      registerDeviceCommand(VType::flag, "fram2/i32/set", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteI32(uint32_t(args[0].toInt()), int32_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::i32, PSTR_VAL);
      registerDeviceCommand(VType::flag, "fram2/dbl/set", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteDBL(uint32_t(args[0].toInt()), args[1].toDouble()) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::dbl, PSTR_VAL);
      registerDeviceCommand(VType::flag, "fram2/str/set", "", _fram2found, [this](const std::vector<String>& args) { return this->fram2WriteStr(uint32_t(args[0].toInt()), args[1]) ? CMD_TRUE : CMD_FALSE; });
        addParameterToLastCommand(VType::u32, PSTR_ADDR);
        addParameterToLastCommand(VType::str, PSTR_VAL);
  #endif



  #ifdef TPC_HW_SD
    registerCommand(VType::flag, "sd/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_sd1.found ? CMD_TRUE : CMD_FALSE); return true; });
    registerCommand(VType::flag, "sd/connected/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_sd1.connected ? CMD_TRUE : CMD_FALSE); return true; });
    _registerSDCommand(VType::flag, "sd/init", "Attempt to reconnect to connected SD card", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->sdInit() ? CMD_TRUE : CMD_FALSE); return true; });
    _registerSDPathCommand(VType::flag, "sd/format/start", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->sdFormat() ? CMD_TRUE : CMD_FALSE); return true; });
    _registerSDPathCommand(VType::u8, "sd/speed/get", "Clock speed (MHz) of the connected SD card", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(this->sdSpeed())); return true; });
    _registerSDPathCommand(VType::u32, "sd/size/get",  "Size in mb of the connected SD card", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(this->sdSize())); return true; });
    
    _registerSDPathCommand(VType::str,  "sd/path/get",  "Currently loaded path",        [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_sd1.loadedpath); return true; });
    _registerSDPathCommand(VType::flag, "sd/path/load", "Load the items within a path", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->sdLoadPathItems(0, args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::str, "path");
    _registerSDLPathCommand(VType::flag, "sd/path/unload", "Unload the currently loaded path items", [this](const std::vector<String>& args, std::vector<String>& output) { _sd1.pathitems.clear(); _sd1.loadedpath = ""; output.push_back(CMD_TRUE); return true; });
    _registerSDLPathCommand(VType::u32, "sd/path/item/count/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_sd1.pathitems.size())); return true; });
    _registerSDLPathCommand(VType::flag, "sd/path/name/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { for (const auto& item : _sd1.pathitems) { output.push_back(item.name); }; return true; });
    _registerSDLPathCommand(VType::flag, "sd/path/size/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { for (const auto& item : _sd1.pathitems) { output.push_back(String(item.size)); }; return true; });
  #endif
  
  registerCommand(VType::str, "lib/name/list/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, lib] : _libMap) { output.push_back(name); }; return true; });
  registerCommand(VType::str, "lib/ver/list/get",    "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, lib] : _libMap) { output.push_back(lib.version->getVersionStr()); }; return true; });
  registerCommand(VType::u8, "lib/status/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, lib] : _libMap) { output.push_back(::ItemExistenceStr(lib.status)); }; return true; });
  registerCommand(VType::u8, "lib/major/get", "", [this](const std::vector<String>& args, std::vector<String>& output)
    { if (!_doesLibraryExist(args[0])) { output.push_back("Library not found"); return false; }; output.push_back(String(_libMap[args[0]].version->getMajor())); return true; });
    addParameterToLastCommand(VType::str, "library");
  registerCommand(VType::u8, "lib/minor/get", "", [this](const std::vector<String>& args, std::vector<String>& output)
    { if (!_doesLibraryExist(args[0])) { output.push_back("Library not found"); return false; }; output.push_back(String(_libMap[args[0]].version->getMinor())); return true; });
    addParameterToLastCommand(VType::str, "library");
  registerCommand(VType::u8, "lib/patch/get", "", [this](const std::vector<String>& args, std::vector<String>& output)
    { if (!_doesLibraryExist(args[0])) { output.push_back("Library not found"); return false; }; output.push_back(String(_libMap[args[0]].version->getPatch())); return true; });
    addParameterToLastCommand(VType::str, "library");
  registerCommand(VType::str, "lib/status/get", "", [this](const std::vector<String>& args, std::vector<String>& output)
    { if (!_doesLibraryExist(args[0])) { output.push_back("Library not found"); return false; }; output.push_back(::ItemExistenceStr(_libMap[args[0]].status)); return true; });
    addParameterToLastCommand(VType::str, "library");
  registerCommand(VType::str, "lib/ver/get", "", [this](const std::vector<String>& args, std::vector<String>& output)
    { if (!_doesLibraryExist(args[0])) { output.push_back("Library not found"); return false; }; output.push_back(_libMap[args[0]].version->getVersionStr()); return true; });
    addParameterToLastCommand(VType::str, "library");

  registerCommand(VType::flag, "rtc/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_rtcfound ? CMD_TRUE : CMD_FALSE); return true; });
    registerDeviceCommand(VType::flag, "rtc/lostpower/get", "Dead battery flag", _rtcfound, [this](const std::vector<String>& args) { return (this->_rtcfound && this->_rtclostpower) ? CMD_TRUE : CMD_FALSE; });
    
  registerDeviceCommand(VType::str, "now/time/get", "", _rtcfound, [this](const std::vector<String>& args) { return this->now.getTime(); });
  registerDeviceCommand(VType::flag,   "now/time/set", "", _rtcfound, [this](const std::vector<String>& args) { if (!this->now.setTime(uint8_t(args[0].toInt()), uint8_t(args[1].toInt()), uint8_t(args[2].toInt()))) { return CMD_FALSE; }; this->syncRTC(); return CMD_TRUE; });
    addParameterToLastCommand(VType::u8, PSTR_HOUR);
    addParameterToLastCommand(VType::u8, PSTR_MIN);
    addParameterToLastCommand(VType::u8, PSTR_SEC);
  registerDeviceCommand(VType::flag, "now/time/add", "", _rtcfound, [this](const std::vector<String>& args) { if (!this->now.addTime(uint8_t(args[0].toInt()), uint8_t(args[1].toInt()), uint8_t(args[2].toInt()), (args[3] == CMD_TRUE))) { return CMD_FALSE; }; this->syncRTC(); return CMD_TRUE; });
    addParameterToLastCommand(VType::u8, PSTR_HOUR);
    addParameterToLastCommand(VType::u8, PSTR_MIN);
    addParameterToLastCommand(VType::u8, PSTR_SEC);
    addParameterToLastCommand(VType::flag, "affectdate");
  registerDeviceCommand(VType::flag, "now/time/sub", "", _rtcfound, [this](const std::vector<String>& args) { if (!this->now.subtractTime(uint8_t(args[0].toInt()), uint8_t(args[1].toInt()), uint8_t(args[2].toInt()), (args[3] == CMD_TRUE))) { return CMD_FALSE; }; this->syncRTC(); return CMD_TRUE; });
    addParameterToLastCommand(VType::u8, PSTR_HOUR);
    addParameterToLastCommand(VType::u8, PSTR_MIN);
    addParameterToLastCommand(VType::u8, PSTR_SEC);
    addParameterToLastCommand(VType::flag, "affectdate");
  registerDeviceCommand(VType::str, "now/date/get", "", _rtcfound, [this](const std::vector<String>& args) { return this->now.getDate(); });
  registerDeviceCommand(VType::flag,   "now/date/set", "", _rtcfound, [this](const std::vector<String>& args) { if (!this->now.setDate(uint16_t(args[0].toInt()), uint8_t(args[1].toInt()), uint8_t(args[2].toInt()))) { return CMD_FALSE; }; this->syncRTC(); return CMD_TRUE; });
    addParameterToLastCommand(VType::u16, PSTR_YEAR);
    addParameterToLastCommand(VType::u8, PSTR_MON);
    addParameterToLastCommand(VType::u8, PSTR_DAY);
  registerDeviceCommand(VType::flag, "now/date/add", "", _rtcfound, [this](const std::vector<String>& args) { if (!this->now.addDate(uint16_t(args[0].toInt()), uint16_t(args[1].toInt()), uint16_t(args[2].toInt()))) { return CMD_FALSE; }; this->syncRTC(); return CMD_TRUE; });
    addParameterToLastCommand(VType::u16, PSTR_YEAR);
    addParameterToLastCommand(VType::u16, PSTR_MON);
    addParameterToLastCommand(VType::u16, PSTR_DAY);
  registerDeviceCommand(VType::flag, "now/date/sub", "", _rtcfound, [this](const std::vector<String>& args) { if (!this->now.subtractDate(uint16_t(args[0].toInt()), uint16_t(args[1].toInt()), uint16_t(args[2].toInt()))) { return CMD_FALSE; }; this->syncRTC(); return CMD_TRUE; });
    addParameterToLastCommand(VType::u16, PSTR_YEAR);
    addParameterToLastCommand(VType::u16, PSTR_MON);
    addParameterToLastCommand(VType::u16, PSTR_DAY);
  registerDeviceCommand(VType::u8,  "now/hour/get", "", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getHour()); });
  registerDeviceCommand(VType::u8,  "now/min/get",  "", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getMin()); });
  registerDeviceCommand(VType::u8,  "now/sec/get",  "", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getSec()); });
  registerDeviceCommand(VType::u16, "now/year/get", "", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getYear()); });
  registerDeviceCommand(VType::u8,  "now/mon/get",  "", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getMon()); });
  registerDeviceCommand(VType::u8,  "now/day/get",  "", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getDay()); });
  // registerDeviceCommand(VType::u16, "now/week/get",    "Week of the year",               _rtcfound, [this](const std::vector<String>& args) {  });
  registerDeviceCommand(VType::u8, "now/week/day/get", "Day of the week (Sunday starts at 1)", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getDayOfWeek()); });
  registerDeviceCommand(VType::flag, "now/dst/get",    "Daylight savings time status",         _rtcfound, [this](const std::vector<String>& args) { return this->now.isDST() ? CMD_TRUE : CMD_FALSE; });
  // registerDeviceCommand(VType::str, "now/sunrise/str/get", "",          _rtcfound, [this](const std::vector<String>& args) {  });
  registerDeviceCommand(VType::u16, "now/sunrise/minutes/get", "",            _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getSunriseMinutes()); });
  // registerDeviceCommand(VType::str, "now/sunset/str/get", "",              _rtcfound, [this](const std::vector<String>& args) {  });
  registerDeviceCommand(VType::u16, "now/sunset/minutes/get",  "",            _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getSunsetMinutes()); });
  registerDeviceCommand(VType::u8,  "now/tod/get",             "Time of day", _rtcfound, [this](const std::vector<String>& args) { return String(this->now.getTimeOfDay()); });
  
  registerCommand(VType::u16, "dt/mod/get", "", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(getTotalMinutes(uint8_t(args[0].toInt()), uint8_t(args[1].toInt())))); return true; });
    addParameterToLastCommand(VType::u8, PSTR_HOUR);
    addParameterToLastCommand(VType::u8, PSTR_MIN);
  registerCommand(VType::u16, "dt/doy/get", "", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(getDayOfYear(uint16_t(args[0].toInt()), uint8_t(args[1].toInt()), uint8_t(args[1].toInt())))); return true; });
    addParameterToLastCommand(VType::u16, PSTR_YEAR);
    addParameterToLastCommand(VType::u8, PSTR_MON);
    addParameterToLastCommand(VType::u8, PSTR_DAY);
  registerCommand(VType::u8, "dt/mon/days/get", "", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(getDaysInMonth(uint16_t(args[0].toInt()), uint8_t(args[1].toInt())))); return true; });
    addParameterToLastCommand(VType::u16, PSTR_YEAR);
    addParameterToLastCommand(VType::u8, PSTR_MON);
  registerCommand(VType::u16, "dt/year/days/get", "", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(getDaysInYear(uint16_t(args[0].toInt())))); return true; });
    addParameterToLastCommand(VType::u16, PSTR_YEAR);
  registerCommand(VType::str, "dt/day/str/get", "Day of week", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(getDayStr(uint8_t(args[0].toInt()))); return true; });
    addParameterToLastCommand(VType::u8, "dow");
  registerCommand(VType::str, "dt/mon/str/get", "Month", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(getMonthStr(uint8_t(args[0].toInt()))); return true; });
    addParameterToLastCommand(VType::u8, "mon");
  registerCommand(VType::str, "dt/season/str/get", "", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(getSeasonStr(uint8_t(args[0].toInt()))); return true; });
    addParameterToLastCommand(VType::u8, "season");
  registerCommand(VType::str, "dt/tod/str/get", "Time of day", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(getTimeOfDayStr(uint8_t(args[0].toInt()))); return true; });
    addParameterToLastCommand(VType::u8, "tod");
  registerCommand(VType::flag, "dt/leapyear/get", "", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(isLeapYear(uint16_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::u16, "year");
  registerCommand(VType::dbl, "dt/jday/get", "Julian date", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(getJulianDate(uint16_t(args[0].toInt()), uint8_t(args[1].toInt()) ,uint8_t(args[2].toInt())))); return true; });
    addParameterToLastCommand(VType::u16, PSTR_YEAR);
    addParameterToLastCommand(VType::u8,  PSTR_MON);
    addParameterToLastCommand(VType::u8,  PSTR_DAY);
  registerCommand(VType::u8, "dt/moonphase/get", "Moon phase (0-7)", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(getMoonPhase(args[0].toDouble()))); return true; });
    addParameterToLastCommand(VType::dbl, "jday");
  registerCommand(VType::u8, "dt/moonphase/percent/get", "Moon phase %", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(getMoonPhasePercent(args[0].toDouble()))); return true; });
    addParameterToLastCommand(VType::dbl, "jday");
  registerCommand(VType::str, "dt/moonphase/str/get", "Moon phase phrase", [](const std::vector<String>& args, std::vector<String>& output) { output.push_back(getMoonPhaseStr(uint8_t(args[0].toInt()))); return true; });
    addParameterToLastCommand(VType::u8, "moonphase");

      
  registerCommand(VType::flag, "bme/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_bmefound ? CMD_TRUE : CMD_FALSE); return true; });
  registerDeviceCommand(VType::dbl, "bme/temp/get", "Temperature", _bmefound, [this](const std::vector<String>& args) { return String(this->_bmetemp); });
  registerDeviceCommand(VType::flag, "bme/temp/set", "Adjust temperature by value", _bmefound, [this](const std::vector<String>& args) { return this->setBMETemperatureOffset(args[0].toDouble() - this->_bmetemp + this->_bmetempoffset) ? CMD_TRUE : CMD_FALSE; });
    addParameterToLastCommand(VType::dbl, "temp");
  registerDeviceCommand(VType::flag, "bme/temp/step", "Adjust temperature by increments", _bmefound, [this](const std::vector<String>& args) { return this->setBMETemperatureOffset(this->_bmetempoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
    addParameterToLastCommand(VType::dbl, "step");
  registerDeviceCommand(VType::dbl, "bme/humid/get", "Humidity %", _bmefound, [this](const std::vector<String>& args) { return String(this->_bmehumid); });
  registerDeviceCommand(VType::flag, "bme/humid/set", "Adjust humidity % by value", _bmefound, [this](const std::vector<String>& args) { return this->setBMEHumidityOffset(args[0].toDouble() - this->_bmehumid + this->_bmehumidoffset) ? CMD_TRUE : CMD_FALSE; });
    addParameterToLastCommand(VType::dbl, "humidity");
  registerDeviceCommand(VType::flag, "bme/humid/step", "Adjust humidity % by increments", _bmefound, [this](const std::vector<String>& args) { return this->setBMEHumidityOffset(this->_bmehumidoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
    addParameterToLastCommand(VType::dbl, "step");
  registerDeviceCommand(VType::dbl, "bme/pressure/get", "Air pressure (hPa)", _bmefound, [this](const std::vector<String>& args) { return String(this->_bmehpa); });
  registerDeviceCommand(VType::flag, "bme/pressure/set", "Adjust pressure (hPa) by value", _bmefound, [this](const std::vector<String>& args) { return this->setBMEhPaOffset(args[0].toDouble() - this->_bmehpa + this->_bmehpaoffset) ? CMD_TRUE : CMD_FALSE; });
    addParameterToLastCommand(VType::dbl, "pressure");
  registerDeviceCommand(VType::flag, "bme/pressure/step", "Adjust pressure (hPa) by increments", _bmefound, [this](const std::vector<String>& args) { return this->setBMEhPaOffset(this->_bmehpaoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
    addParameterToLastCommand(VType::dbl, "step");
  registerDeviceCommand(VType::i16, "bme/altitude/get", "", _bmefound, [this](const std::vector<String>& args) { return String(this->_bmealtitude); });
    
  #ifdef TPC_HW_BMP3XX
    registerCommand(VType::flag, "bmp/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_bmpfound ? CMD_TRUE : CMD_FALSE); return true; });
    registerDeviceCommand(VType::dbl, "bmp/temp/get", "Temperature", _bmpfound, [this](const std::vector<String>& args) { return String(this->_bmptemp); });
    registerDeviceCommand(VType::flag, "bmp/temp/set", "Adjust temperature by value", _bmpfound, [this](const std::vector<String>& args) { return this->setBMPTemperatureOffset(args[0].toDouble() - this->_bmptemp + this->_bmptempoffset) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "temp");
    registerDeviceCommand(VType::flag, "bmp/temp/step", "Adjust temperature by increments", _bmpfound, [this](const std::vector<String>& args) { return this->setBMPTemperatureOffset(this->_bmptempoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "step");
    registerDeviceCommand(VType::dbl, "bmp/pressure/get", "Air pressure (hPa)", _bmpfound, [this](const std::vector<String>& args) { return String(this->_bmphpa); });
    registerDeviceCommand(VType::flag, "bmp/pressure/set", "Adjust pressure (hPa) by value", _bmpfound, [this](const std::vector<String>& args) { return this->setBMPhPaOffset(args[0].toDouble() - this->_bmphpa + this->_bmphpaoffset) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "pressure");
    registerDeviceCommand(VType::flag, "bmp/pressure/step", "Adjust pressure (hPa) by increments", _bmpfound, [this](const std::vector<String>& args) { return this->setBMPhPaOffset(this->_bmphpaoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "step");
    registerDeviceCommand(VType::i16, "bmp/altitude/get", "", _bmpfound, [this](const std::vector<String>& args) { return String(this->_bmpaltitude); });
  #endif
    
  #ifdef TPC_HW_CCS811
    registerCommand(VType::flag, "ccs/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_ccsfound ? CMD_TRUE : CMD_FALSE); return true; });
    registerDeviceCommand(VType::u16, "ccs/co2/get", "eCO2 ppm", _ccsfound, [this](const std::vector<String>& args) { return String(this->_co2); });
    registerDeviceCommand(VType::u16, "ccs/voc/get", "tVOC ppb", _ccsfound, [this](const std::vector<String>& args) { return String(this->_voc); });
  #endif
    
  #ifdef TPC_HW_ICM20948
    registerCommand(VType::flag, "icm/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_icmfound ? CMD_TRUE : CMD_FALSE); return true; });
    registerDeviceCommand(VType::dbl, "icm/mag/calibration/set", "", _icmfound, [this](const std::vector<String>& args) { return String(this->enableMagCalibration((args[0] == CMD_TRUE)) ? CMD_TRUE : CMD_FALSE); });
      addParameterToLastCommand(VType::flag, PSTR_ENAB);
    registerDeviceCommand(VType::dbl,  "icm/mag/x/get",  "Raw",    _icmfound, [this](const std::vector<String>& args) { return String(this->_magevent.magnetic.x); });
    registerDeviceCommand(VType::dbl,  "icm/mag/y/get",  "Raw",    _icmfound, [this](const std::vector<String>& args) { return String(this->_magevent.magnetic.y); });
    registerDeviceCommand(VType::dbl,  "icm/mag/z/get",  "Raw",    _icmfound, [this](const std::vector<String>& args) { return String(this->_magevent.magnetic.z); });
    registerDeviceCommand(VType::dbl,  "icm/accl/x/get", "m/s^2",  _icmfound, [this](const std::vector<String>& args) { return String(this->_acclevent.acceleration.x); });
    registerDeviceCommand(VType::dbl,  "icm/accl/y/get", "m/s^2",  _icmfound, [this](const std::vector<String>& args) { return String(this->_acclevent.acceleration.y); });
    registerDeviceCommand(VType::dbl,  "icm/accl/z/get", "m/s^2",  _icmfound, [this](const std::vector<String>& args) { return String(this->_acclevent.acceleration.z); });
    registerDeviceCommand(VType::dbl,  "icm/gforce/x/get", "",     _icmfound, [this](const std::vector<String>& args) { return String(this->_gforcexyz[0]); });
    registerDeviceCommand(VType::dbl,  "icm/gforce/y/get", "",     _icmfound, [this](const std::vector<String>& args) { return String(this->_gforcexyz[1]); });
    registerDeviceCommand(VType::dbl,  "icm/gforce/z/get", "",     _icmfound, [this](const std::vector<String>& args) { return String(this->_gforcexyz[2]); });
    registerDeviceCommand(VType::flag, "icm/gyro/calibrated/get",    "True if the gyro has been calibrated recently enough to provide good data", _icmfound, [this](const std::vector<String>& args) { return (this->_gyroiscalibrated ? CMD_TRUE : CMD_FALSE); });
    registerDeviceCommand(VType::flag, "icm/gyro/calibrating/get",   "Returns true if the gyro is currently calibrating", _icmfound, [this](const std::vector<String>& args) { return (_gyrocalibrating ? CMD_TRUE : CMD_FALSE); });
    registerDeviceCommand(VType::flag, "icm/gyro/calibration/start", "Starts calibrating for gyro drift",                 _icmfound, [this](const std::vector<String>& args) { return (this->_gyroStartCalibration() ? CMD_TRUE : CMD_FALSE); });
    registerDeviceCommand(VType::flag, "icm/gyro/calibration/auto/get", "", _icmfound, [this](const std::vector<String>& args) { _gyroautocalibrate = (args[0] == CMD_TRUE); return (_gyroautocalibrate ? CMD_TRUE : CMD_FALSE); });
    registerDeviceCommand(VType::flag, "icm/gyro/calibration/auto/set", "When true, the gyro will calibrate when the device is still", _icmfound, [this](const std::vector<String>& args) { _gyroautocalibrate = (args[0] == CMD_TRUE); return CMD_TRUE; });
      addParameterToLastCommand(VType::flag, PSTR_ENAB);
    registerDeviceCommand(VType::dbl,  "icm/gyro/steadiness/get", "Steadiness % calculated with the gyro", _icmfound, [this](const std::vector<String>& args) { return String(this->_steadiness); });
    registerDeviceCommand(VType::dbl,  "icm/pitch/get", "Degrees",               _icmfound, [this](const std::vector<String>& args) { return String(this->getPitch()); });
    registerDeviceCommand(VType::flag, "icm/pitch/set", "Adjust pitch by value", _icmfound, [this](const std::vector<String>& args) { return this->setPitchOffset(args[0].toDouble() - this->getPitch() + this->_pitchoffset) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "pitch");
    registerDeviceCommand(VType::flag, "icm/pitch/step", "Adjust pitch by increments", _icmfound, [this](const std::vector<String>& args) { return this->setPitchOffset(this->_pitchoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "step");
    registerDeviceCommand(VType::dbl, "icm/roll/get", "Degrees",               _icmfound, [this](const std::vector<String>& args) { return String(this->getRoll()); });
    registerDeviceCommand(VType::flag, "icm/roll/set", "Adjust roll by value", _icmfound, [this](const std::vector<String>& args) { return this->setRollOffset(args[0].toDouble() - this->getRoll() + this->_rolloffset) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "roll");
    registerDeviceCommand(VType::flag, "icm/roll/step", "Adjust roll by increments", _icmfound, [this](const std::vector<String>& args) { return this->setRollOffset(this->_rolloffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "step");
    registerDeviceCommand(VType::dbl, "icm/heading/get",     "Degrees",                 _icmfound, [this](const std::vector<String>& args) { return String(this->getHeading()); });
    registerDeviceCommand(VType::str, "icm/heading/str/get", "Heading phrase",          _icmfound, [this](const std::vector<String>& args) { return this->getHeadingStr((args[0] == CMD_TRUE)); });
      addParameterToLastCommand(VType::flag, "short");
    registerDeviceCommand(VType::flag, "icm/heading/set", "Adjust heading by value", _icmfound, [this](const std::vector<String>& args) { return this->setHeadingOffset(args[0].toDouble() - this->getHeading() + this->_headingoffset) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "heading");
    registerDeviceCommand(VType::flag, "icm/heading/step", "Adjust heading by increments", _icmfound, [this](const std::vector<String>& args) { return this->setHeadingOffset(this->_headingoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "step");
  #endif
    
  #ifdef TPC_HW_VCNL4040
    registerCommand(VType::flag, "vcnl/found/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_vcnlfound ? CMD_TRUE : CMD_FALSE); return true; });
    registerDeviceCommand(VType::dbl, "vcnl/light/get", "", _vcnlfound, [this](const std::vector<String>& args) { return String(this->getVCNLLight()); });
    registerDeviceCommand(VType::flag, "vcnl/light/set", "Adjust light by value", _vcnlfound, [this](const std::vector<String>& args) { return this->setVCNLLightOffset(args[0].toDouble() - this->getVCNLLight() + this->_vcnllightoffset) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "light");
    registerDeviceCommand(VType::flag, "vcnl/light/step", "Adjust light by increments", _vcnlfound, [this](const std::vector<String>& args) { return this->setVCNLLightOffset(this->_vcnllightoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "step");
    registerDeviceCommand(VType::dbl, "vcnl/prox/get", "Proximity", _vcnlfound, [this](const std::vector<String>& args) { return String(this->getProximity()); });
    registerDeviceCommand(VType::flag, "vcnl/prox/set", "Adjust proximity by value", _vcnlfound, [this](const std::vector<String>& args) { return this->setProximityOffset(args[0].toDouble() - this->getProximity() + this->_proxoffset) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "proximity");
    registerDeviceCommand(VType::flag, "vcnl/prox/step", "Adjust proximity by increments", _vcnlfound, [this](const std::vector<String>& args) { return this->setProximityOffset(this->_proxoffset + args[0].toDouble()) ? CMD_TRUE : CMD_FALSE; });
      addParameterToLastCommand(VType::dbl, "step");
  #endif

  #ifdef TPC_HW_CANBUS
    registerCommand(VType::flag, "can/found/get",         "CANBUS hardware initialized",                   [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_canfound     ? CMD_TRUE : CMD_FALSE); return true; });
    registerCommand(VType::flag, "can/connected/get",     "Has data been received via the CANBUS network", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->_canconnected ? CMD_TRUE : CMD_FALSE); return true; });
    registerCommand(VType::u32,  "can/filter/list/get",   "", [this](const std::vector<String>& args, std::vector<String>& output) { if (_canfilterids.empty()) { output.push_back(""); return true; }; for (auto& f : _canfilterids) { output.push_back(String(f)); }; return true; });
    registerCommand(VType::u32,  "can/filter/list/clear", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->canFiltersClear() ? CMD_TRUE : CMD_FALSE); return true; });
    registerCommand(VType::flag, "can/filter/add",        "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->canFilterAdd(uint32_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u32, "message_id");
    registerCommand(VType::flag, "can/filter/remove",   "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->canFilterRemove(uint32_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u32, "message_id");
    registerCommand(VType::str,  "can/filter/mode/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(FMethStr(this->_canfiltermeth)); return true; });
    registerCommand(VType::flag, "can/filter/mode/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { 
      FMeth updateto = ::StrToFMeth(args[0]);
      if (updateto == FMeth::Count) { output.push_back("Invalid filter method given"); return false; };
      this->_canfiltermeth = updateto; output.push_back(CMD_TRUE); return true; });
      addParameterToLastCommand(VType::str, PSTR_FMeths);
    _registerCANCommand(VType::u32, "can/speed/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(TPC_HW_CANBUS_SPEED)); return true; });
    _registerCANCommand(VType::u32, "can/msg/list/get", "List all message IDs received", [this](const std::vector<String>& args, std::vector<String>& output) { 
      if (_candata.empty()) { output.push_back(""); return true; };
      for (auto& [msgid, darr] : _candata) { output.push_back(String(msgid)); };
      return true; });
    _registerCANCommand(VType::u8, "can/msg/data/list/get", "Get the last received data for a message ID", [this](const std::vector<String>& args, std::vector<String>& output) { 
      uint32_t msgid = uint32_t(args[0].toInt());
      if (_candata.find(msgid) == _candata.end()) { output.push_back("No data for message ID"); return false; };
      for (uint8_t data : _candata[msgid]) { output.push_back(String(data)); };
      return true; });
      addParameterToLastCommand(VType::u32, "message_id");
    _registerCANCommand(VType::u8, "can/msg/data/get", "Get the last received data for a message ID at a position", [this](const std::vector<String>& args, std::vector<String>& output) { 
      uint32_t msgid = uint32_t(args[0].toInt());
      uint8_t datapos = uint8_t(args[1].toInt());
      if (datapos >= 12) { output.push_back("Data position requested is out of range"); return false; };
      if (_candata.find(msgid) == _candata.end()) { output.push_back("No data for message ID"); return false; };
      output.push_back(String(_candata[msgid][datapos]));
      return true; });
      addParameterToLastCommand(VType::u32, "message_id");
      addParameterToLastCommand(VType::u8,  "data_pos");
  #endif
    
  #ifdef TPC_HW_BEEPER
    registerCommand(VType::flag, "beeper/mute/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->beeper.mute ? CMD_TRUE : CMD_FALSE); return true; });
    registerCommand(VType::flag, "beeper/mute/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { this->beeper.mute = (args[0] == CMD_TRUE); output.push_back(CMD_TRUE); return true; });
      addParameterToLastCommand(VType::flag, PSTR_ENAB);
    registerCommand(VType::flag, "beeper/beep/start", "Play tone for duration", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->beeper.beep(uint16_t(args[0].toInt()), uint16_t(args[1].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u16, "note");
      addParameterToLastCommand(VType::u16, "duration");
    registerCommand(VType::flag, "beeper/beepd/start", "Play tone for duration & delay", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->beeper.beep(uint16_t(args[0].toInt()), uint16_t(args[1].toInt()), uint16_t(args[2].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u16, "note");
      addParameterToLastCommand(VType::u16, "duration");
      addParameterToLastCommand(VType::u16, "delay");
    registerCommand(VType::flag, "beeper/chime/start", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->beeper.chime(uint8_t(args[0].toInt())) ? CMD_TRUE : CMD_FALSE); return true; });
      addParameterToLastCommand(VType::u8, "chime");
    registerCommand(VType::flag, "beeper/tone/start", "Play asynch tone for duration", [](const std::vector<String>& args, std::vector<String>& output) { tone(TPC_HW_BEEPER_PIN, args[0].toInt(), args[1].toInt()); output.push_back(CMD_TRUE); return true; });
      addParameterToLastCommand(VType::u16, "note");
      addParameterToLastCommand(VType::u16, "duration");
    registerCommand(VType::flag, "beeper/tone/stop", "End asynch tone", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(this->beeper.silence() ? CMD_TRUE : CMD_FALSE); return true; });
  #endif
  
  registerCommand(VType::str,  "scripts/name/list/get",    "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, si] : _scriptMap) { output.push_back(name); };       return true; });
  registerCommand(VType::str,  "scripts/count/get",        "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_scriptMap.size())); return true; });
  registerCommand(VType::str,  "scripts/creator/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, si] : _scriptMap) { output.push_back(si.creator); }; return true; });
  registerCommand(VType::str,  "scripts/ver/list/get",     "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, si] : _scriptMap) { output.push_back(si.version); }; return true; });
  registerCommand(VType::u16,  "scripts/size/get", "Size in bytes of all scripts", [this](const std::vector<String>& args, std::vector<String>& output) { uint16_t ssize = 0; for (auto& [name, si] : _scriptMap) { ssize+=si.framsize; }; output.push_back(String(ssize)); return true; });
  registerCommand(VType::u16,  "scripts/size/list/get", "Size in bytes of each script", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, si] : _scriptMap) { output.push_back(String(si.framsize)); }; return true; });
  registerCommand(VType::u32,  "scripts/pos/list/get",  "FRAM position of each script", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& [name, si] : _scriptMap) { output.push_back(String(si.frampos));  }; return true; });
  registerCommand(VType::flag, "scripts/create",        "Create a new script header",   [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_scriptCreate(args[0], args[1], args[2]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "name");
    addParameterToLastCommand(VType::str, "creator");
    addParameterToLastCommand(VType::str, "version");
  registerCommand(VType::flag, "scripts/run", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (!_doesScriptExist(args[0])) { output.push_back("Script does not exist"); return false; }; _framScriptRun(_scriptMap[args[0]]); return true; });
    addParameterToLastCommand(VType::str, "name");
    
  registerCommand(VType::flag, "script/pointer/set", "Set a pointer to a script header to work with", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_scriptInfoPointerSet(args[0]) ? CMD_TRUE : CMD_FALSE); return true; });
    addParameterToLastCommand(VType::str, "name");
  _registerScriptCommand(VType::str, "script/name/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingscriptinfo->name); return true; });
  _registerScriptCommand(VType::flag, "script/name/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if (args[0].length() > ScriptInfo_MaxStrLength) { output.push_back("New name exceeds max length of " + String(ScriptInfo_MaxStrLength)); return false; }; 
    ScriptInfo si = *_workingscriptinfo;
    _scriptMap.erase(si.name);
    si.name = args[0];
    _scriptMap[si.name] = si;
    _workingscriptinfo = &_scriptMap[si.name];
    output.push_back(CMD_TRUE); 
    return true; });
    addParameterToLastCommand(VType::str, "newname");
  _registerScriptCommand(VType::str, "script/creator/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingscriptinfo->creator); return true; });
  _registerScriptCommand(VType::flag, "script/creator/set", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (args[0].length() > ScriptInfo_MaxStrLength) { output.push_back("New creator exceeds max length of " + String(ScriptInfo_MaxStrLength)); return false; }; _workingscriptinfo->creator = args[0]; output.push_back(CMD_TRUE); return true; });
    addParameterToLastCommand(VType::str, "newcreator");
  _registerScriptCommand(VType::u32,  "script/pos/get", "FRAM position of the script", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingscriptinfo->frampos)); return true; });
  _registerScriptCommand(VType::u16,  "script/size/get", "Size in bytes of the script", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingscriptinfo->framsize)); return true; });
  _registerScriptCommand(VType::str,  "script/ver/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingscriptinfo->version); return true; });
  _registerScriptCommand(VType::flag, "script/ver/set", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (args[0].length() > ScriptInfo_MaxVerLength) { output.push_back("New version exceeds max length of '" + String(ScriptInfo_MaxVerLength) + "'"); return false; }; _workingscriptinfo->version = args[0]; output.push_back(CMD_TRUE); return true; });
    addParameterToLastCommand(VType::str, "newversion");
  _registerScriptCommand(VType::flag, "script/header/store", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_framScriptInfoStore(*_workingscriptinfo) ? CMD_TRUE : CMD_FALSE); return true; });
  
  _registerScriptCommand(VType::flag, "script/lines/load", "Load the script from FRAM for editing", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_framScriptLoadLinesToEdit(*_workingscriptinfo) ? CMD_TRUE : CMD_FALSE); return true; });
  _registerScriptLSCommand(VType::str, "script/lines/list/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { for (auto& line : _workingscript) { output.push_back(line); }; return true; });
  _registerScriptLSCommand(VType::u16, "script/lines/count/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(String(_workingscript.size())); return true; });
  _registerScriptLSCommand(VType::flag, "script/lines/delete", "", [this](const std::vector<String>& args, std::vector<String>& output) { _workingscript.clear(); output.push_back(CMD_TRUE); return true; });
  _registerScriptLSCommand(VType::flag, "script/lines/run", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (_workingscript.empty()) { output.push_back("There are no lines in the current script"); return false; }; runScript(_workingscript); return true; });
  _registerScriptLSCommand(VType::flag, "script/lines/store", "Overwrite the existing script with the lines in ram", [this](const std::vector<String>& args, std::vector<String>& output) 
    { output.push_back(_framScriptStoreLines(*_workingscriptinfo, _workingscript) ? CMD_TRUE : CMD_FALSE); return true; });

  _registerScriptLSCommand(VType::flag, "script/line/pointer/set", "", [this](const std::vector<String>& args, std::vector<String>& output) 
    { uint16_t i = args[0].toInt(); if (i < 0 || (i >= _workingscript.size() && i > 0)) { output.push_back("Index is out of bounds"); return false; }; _workingscriptlindex = i; output.push_back(CMD_TRUE); return true; });
    addParameterToLastCommand(VType::u16, "index");
  _registerScriptLCommand(VType::str, "script/line/get", "", [this](const std::vector<String>& args, std::vector<String>& output) { output.push_back(_workingscript.size() == 0 ? "" : _workingscript[_workingscriptlindex]); return true; });
  _registerScriptLCommand(VType::flag, "script/line/set", "", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if (args[0].length() >= 255) { output.push_back("Command is too long"); return false; };
    if (_workingscript.size() == 0) { _workingscript.push_back(args[1]); } else { _workingscript[_workingscriptlindex] = args[0]; }; 
    output.push_back(CMD_TRUE); return true; });
    addParameterToLastCommand(VType::str, "cmd");
  _registerScriptLCommand(VType::flag, "script/line/delete", "", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if (_workingscript.size() == 0) { output.push_back("There are no lines to delete"); return false; }; 
    _workingscript.erase(_workingscript.begin() + _workingscriptlindex);
    if (_workingscriptlindex >= _workingscript.size()) { _workingscriptlindex = _workingscript.size(); if (_workingscriptlindex > 0) { _workingscriptlindex--; }; }; 
    output.push_back(CMD_TRUE); return true; });
  _registerScriptLCommand(VType::flag, "script/line/add", "Add a new command below the current index & move the pointer", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if (args[0].length() >= 255) { output.push_back("Command is too long"); return false; };
    if (_workingscript.empty()) { _workingscript.push_back(args[0]); _workingscriptlindex = 0; } 
    else                        { auto insert_pos = _workingscript.begin() + _workingscriptlindex + 1; _workingscript.insert(insert_pos, args[0]); _workingscriptlindex++; };
    output.push_back(CMD_TRUE);
    return true; });
    addParameterToLastCommand(VType::str, "cmd");
  _registerScriptLCommand(VType::flag, "script/line/insert", "Insert a new command below at current index", [this](const std::vector<String>& args, std::vector<String>& output) { 
    if (args[0].length() >= 255) { output.push_back("Command is too long"); return false; };
    if (_workingscript.empty()) { _workingscript.push_back(args[0]); _workingscriptlindex = 0; } 
    else                        { auto insert_pos = _workingscript.begin() + _workingscriptlindex; _workingscript.insert(insert_pos, args[0]); };
    output.push_back(CMD_TRUE);
    return true; });
    addParameterToLastCommand(VType::str, "cmd");
  _registerScriptLCommand(VType::flag, "script/line/run", "Run the currently indexed command only", [this](const std::vector<String>& args, std::vector<String>& output) 
    { if (_workingscript.empty()) { output.push_back("There are no lines in the current script"); return false; }; runScriptStr(_workingscript[_workingscriptlindex]); return true; });
    




  registerLibrary("TTime",   TTime_Version);
  registerLibrary("TThread", TThread_Version);
  registerLibrary("TBeeper", TBeeper_Version);
  registerLibrary("TDS3231", TDS3231_Version);



  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  setBoardRGB(true,false,false);

  _setupcomplete = false;

  _commandlevel = CommandLevel::User;

  _serialconnected = false;

  _framprefssaved = true;
  defaultPreferences();

  _bootcount     = 0;
  _bootednewos   = false;
  _bootednewfram = false;

  _totalCPUUsage = 0;

  _rtcfound = false;
  _rtclostpower = false;
  _rtctemp = 0;

  _framfound        = false;
  _framwriteenabled = false;
  _framsize         = 0;

  #ifdef TPC_HW_FRAM2
    _fram2found = false;
    _bootednewfram2 = false;
    _fram2writeenabled = false;
    _fram2size = 0;
  #endif
  
  #ifdef TPC_HW_SD
    pinMode(TPC_HW_SD1_DETPIN, INPUT_PULLUP);
    _sd1.cspin  = TPC_HW_SD1_CSPIN;
    _sd1.detpin = TPC_HW_SD1_DETPIN;
    #ifdef TPC_HW_SD2
      pinMode(TPC_HW_SD2_DETPIN, INPUT_PULLUP);
      _sd2.cspin  = TPC_HW_SD2_CSPIN;
      _sd2.detpin = TPC_HW_SD2_DETPIN;
    #endif
  #endif

  _sealevelinhg   = 29.92;
  _bmefound       = false;
  _bmetemp        = 0;
  _bmetempoffset  = 0;
  _bmehumid       = 0;
  _bmehumidoffset = 0;
  _bmehpa         = 0;
  _bmehpaoffset   = 0;
  _bmealtitude    = 0;
  _bmeinhg        = 0;
  _bmehpa         = 0;
  #ifdef TPC_HW_BMP3XX
    _bmpfound      = false;
    _bmptemp       = 0;
    _bmptempoffset = 0;
    _bmphpa        = 0;
    _bmphpaoffset  = 0;
    _bmpaltitude   = 0;
    _bmpinhg       = 0;
    _bmphpa        = 0;
  #endif
    
  #ifdef TPC_HW_CCS811
    _ccsfound = false;
    _co2      = 0;
    _voc      = 0;
  #endif
  #ifdef TPC_HW_ICM20948
    _icmfound = false;

    for (uint8_t rl = 0; rl < 3; rl++) { _acclxyz[rl] = 0; _gforcexyz[rl] = 0; _magxyz[rl] = 0; };

    _roll    = 0;
    _pitch   = 0;
    _heading = 0;
    
    _steadiness = 0;
    
    _magsaved     = true;
    _magcalibrate = false;
    _magResetCalibration();

    _gyroiscalibrated       = false;
    _gyroautocalibrate   = true;
    _gyrocalibrating     = false;
    _gyrolastcalibration = 0;
    _gyroResetCalibration();
    
    _rolloffset    = 0;
    _pitchoffset   = 0;
    _headingoffset = 0;
  #endif
  #ifdef TPC_HW_VCNL4040
    _vcnlfound       = false;
    _vcnllight       = 0;
    _vcnllightoffset = 0;
    _prox            = 0;
    _proxoffset      = 0;
  #endif
  #ifdef TPC_HW_VEML7700
    _vemlfound = false;
    _lux       = 0;
    _luxoffset = 0;
  #endif
  
  #ifdef TPC_HW_CANBUS
    _canfound      = false;
    _canconnected  = false;
    _canfiltermeth = FMeth::None;
    _framcansaved  = true;
  #endif

  _wifienabled = false;
  _autowifienabled = false;

  _btenabled = false;
  _btconnected = false;
  
  _serialecho = false;
  
  _lastCommandRegistered = "";
  
  _workingscriptinfo = nullptr; 
  _workingscriptloaded = false;
  _workingscriptlindex = 0;
  
  _workingwithdobj = nullptr;
  
  _fullscreen      = false;
  _statusbar       = true;
  _statusbarheight = 16;
  
  #ifdef TPC_HW_DISPLAY
    _dspfound = false;
    _dspbrightness = 0;

    #ifdef TPC_HW_RA8875
      _dspgraphicsmode = false;
      _dspfontsize     = 0;
      _dspfontdefault  = 0;
    #elif defined(TPC_HW_RA6963)
      _dspci = 1;
      _dspfont = 0;
    #endif
    
    registerThread(GLT_DRAW, true, 50,  50, 50);   _thrd[GLT_DRAW].t.init(this, &TCF::_thread_Draw); _thrd[GLT_DRAW].t.setTrigType(tt_BOOLR);
    registerThread(GLT_SCMD, true, 100, 20, 1000); _thrd[GLT_SCMD].t.init(this, &TCF::_thread_StrCommand);
  #endif

  _framthreadsaved = true;
  registerThread(FWT_USAGE,     true,  5000,   1000,  60000); _thrd[FWT_USAGE].t.init(this, &TCF::_thread_Usage);
  registerThread(FWT_ADAPT,     true,  5000,   200,   60000); _thrd[FWT_ADAPT].t.init(this, &TCF::_thread_Adaptation);
  registerThread(FWT_TIME,      false, 500,    250,   1000);  _thrd[FWT_TIME].t.init(this, &TCF::_thread_Time);
  registerThread(FWT_SERIAL,    false, 5000,   250,   10000); _thrd[FWT_SERIAL].t.init(this, &TCF::_thread_Serial); // *** this needs to be set to allowpause = true at some point once we have a method via the ui to enable/disable serial, but otherwise we dont wanna do it by accident with a command and lock ourselves out lol
  registerThread(FWT_DEVICES,   true,  300000, 5000,  60000); _thrd[FWT_DEVICES].t.init(this, &TCF::_thread_Devices);
  registerThread(FWT_FRAM,      true,  20000,  10000, 60000); _thrd[FWT_FRAM].t.init(this, &TCF::_thread_FRAM);
  registerThread(FWT_WIFI,      true,  10000,  1000,  60000); _thrd[FWT_WIFI].t.init(this, &TCF::_thread_WiFi);
  registerThread(FWT_BLUETOOTH, true,  10000,  1000,  60000); _thrd[FWT_BLUETOOTH].t.init(this, &TCF::_thread_Bluetooth);
  registerThread(FWT_AIRQ,      true,  5000,   2000,  60000); _thrd[FWT_AIRQ].t.init(this, &TCF::_thread_AirQuality);
  registerThread(FWT_ALTITUDE,  true,  2000,   500,   60000); _thrd[FWT_ALTITUDE].t.init(this, &TCF::_thread_Altitude);
  #ifdef TPC_HW_SD
    registerThread(FWT_SD, true, 1000,  500, 2000); _thrd[FWT_SD].t.init(this, &TCF::_thread_SD);
  #endif
  #if defined(TPC_HW_VCNL4040) || defined(TPC_HW_VEML7700)
    registerThread(FWT_LIGHT, true, 2500,  250, 60000); _thrd[FWT_LIGHT].t.init(this, &TCF::_thread_Light);
  #endif
  #ifdef TPC_HW_VCNL4040
    registerThread(FWT_PROXIMITY, true, 10000, 250, 60000); _thrd[FWT_PROXIMITY].t.init(this, &TCF::_thread_Proximity);
  #endif
  #ifdef TPC_HW_ICM20948
    registerThread(FWT_ICM,      true, 25,   1,   200);   _thrd[FWT_ICM].t.init(this, &TCF::_thread_ICM);
    registerThread(FWT_GYROACCL, true, 25,   1,   200);   _thrd[FWT_GYROACCL].t.init(this, &TCF::_thread_GyroAccl); _thrd[FWT_GYROACCL].t.setTrigType(tt_BOOLR);
    registerThread(FWT_MAG,      true, 2500, 250, 60000); _thrd[FWT_MAG].t.init(this, &TCF::_thread_Mag);
  #endif
  #ifdef TPC_HW_CANBUS
    registerThread(FWT_CANBUS, true, 5, 2, 60000); _thrd[FWT_CANBUS].t.init(this, &TCF::_thread_CANBUS);
  #endif

}

TCF::~TCF() {  }



bool TCF::begin() {
  if (_setupcomplete) { return true; };

  CommandLevel cl = _commandlevel;
  _commandlevel = CommandLevel::Developer;

  uint32_t start = millis();
  setBoardRGB(false,false,true);
  
  Serial.begin(115200);
  Wire.begin();
  _connectI2cDevices();

  #ifdef TPC_HW_DISPLAY
    setBoardRGB(false,true,false);
    _dspBegin();
    _dspDrawBoot();
    #ifdef TPC_HW_RA6963
      _dsp.sendBuffer();
    #endif
    setDisplayBrightness(100,4);
  #endif

  _connectSPIDevices();

  runThreads();
  
  _loadBuiltInAppHeaders();

  setBoardRGB(false,true,true);
  _createSysContainer(SYS_SBAR); _sbar = _getSysContainer(SYS_SBAR); _loadStatusBar();
  
  beeper.chime(CHIME_STARTUP);

  #ifdef TPC_HW_DISPLAY
    if (_dspfound) {
      if ((millis()-start) < 2450) { delay(2500-(millis()-start)); };
      setDisplayBrightness(0,4);
      dspRefresh();
    };
  #endif

  setBoardRGB(true,false,true);
  setAppFocus(BIA_LOCK);
  enableFullScreen(true);

  runThreads();

  _commandlevel = cl;
  _setupcomplete = true;
  setBoardRGB(false,false,false);
  
  #ifdef TPC_HW_DISPLAY
    if (_dspfound) { setDisplayBrightness(100,4); };
  #endif

  return true;
}



#ifdef TPC_HW_DISPLAY
  bool TCF::_dspBegin() {
    if (_dspfound) { return true; };

    #ifdef TPC_HW_RA6963
      _dsp.begin();
      _dsp.setColorIndex(1);                _dspci   = 1;
      _dsp.setFont(u8g2_font_profont10_tr); _dspfont = u8g2_font_profont10_tr;
      _dsp.clearBuffer();
      _dspfound = true;
    #else
      _dspfound = _dsp.begin(RA8875_800x480);
      if (_dspfound) {
        _dsp.displayOn(true);
        _dsp.touchEnable(false);
        _dsp.GPIOX(true);
        _dsp.PWM1config(true, RA8875_PWM_CLK_DIV1024); _dsp.PWM1out(0);
        _dsp.fillScreen(0);
      };
    #endif

    return _dspfound;
  }
#endif


bool TCF::_recalcRamUsage() {
  mbed_stats_heap_t heapStats;
  mbed_stats_stack_t stackStats;

  mbed_stats_heap_get(&heapStats);
  mbed_stats_stack_get(&stackStats);

  _ramused = uint32_t(heapStats.current_size + stackStats.max_size);
  _ramfree = (SAFE_AMOUNT_OF_FREE_RAM * 1024) - _ramused;

  return true;
}

uint32_t TCF::getFreeRam() { return _ramfree; }
uint32_t TCF::getUsedRam() { return _ramused; }


bool TCF::setBoardRGB(bool r, bool g, bool b) { digitalWrite(LEDR, (r ? LOW : HIGH)); digitalWrite(LEDG, (g ? LOW : HIGH)); digitalWrite(LEDB, (b ? LOW : HIGH)); return true; }


uint8_t TCF::getDateFormat()     { return _dateformat; }
uint8_t TCF::getTimeFormat()     { return _timeformat; }
uint8_t TCF::getTempFormat()     { return _tempformat; }
uint8_t TCF::getDistanceFormat() { return _distformat; }
bool    TCF::getShowSeconds()    { return _showseconds; }
bool    TCF::getShowCC()         { return _showcc; }
SunEventRegion TCF::getRegion()  { return _region; }
TimeZone TCF::getTimeZone()      { return _timezone; }

bool    TCF::setDateFormat(uint8_t dateformat)     { if (dateformat != FORMAT_DATE_US && dateformat != FORMAT_DATE_UK) { return false; }; if (!now.setDateFormat(dateformat)) { return false; }; _dateformat = dateformat; _framprefssaved = false; return true; }
bool    TCF::setTimeFormat(uint8_t timeformat)     { if (timeformat != FORMAT_TIME_12 && timeformat != FORMAT_TIME_24) { return false; }; if (!now.setTimeFormat(timeformat)) { return false; }; _timeformat = timeformat; _framprefssaved = false; return true; }
bool    TCF::setTempFormat(uint8_t tempformat)     { if (tempformat != FORMAT_TEMP_F  && tempformat != FORMAT_TEMP_C)  { return false; }; _tempformat = tempformat; _framprefssaved = false; return true; }
bool    TCF::setDistanceFormat(uint8_t distformat) { if (distformat != FORMAT_DISTANCE_IMPERIAL && distformat != FORMAT_DISTANCE_METRIC) { return false; }; _distformat = distformat; _framprefssaved = false; return true; }
bool    TCF::setShowSeconds(bool show)             { _showseconds = show; now.showSeconds(show); _framprefssaved = false; return true; }
bool    TCF::setShowCC(bool show)                  { _showcc = show; now.showCentury(show); _framprefssaved = false; return true; }
bool    TCF::setRegion(SunEventRegion region)      { if (region > SER_COUNT) { return false; }; _region = region; now.setRegion(region); return true; }
bool    TCF::setTimeZone(TimeZone timezone)        { if (timezone > TZ_COUNT) { return false; }; _timezone = timezone; return true; }




uint32_t TCF::getBootCount()     { return _bootcount; }
bool     TCF::getBootedNewFW()   { return (_framfound && _bootednewos); }
bool     TCF::getBootedNewFRAM() { return (_framfound && _bootednewfram); }




bool TCF::syncRTC() {
  if (!_rtcfound) { return false; };
  _rtc.set(now);
  return true;
}




inline bool TCF::doesThreadExist(const String& path) { return (_thrd.find(path) != _thrd.end()); }
bool TCF::defaultThreads() { for (auto& [path, thrd] : _thrd) { defaultThread(path); }; return true; }
bool TCF::defaultThread(const String& path) {
  if (!doesThreadExist(path)) { return false; };

  _thrd[path].t.setInterval(_thrd[path].defaultinterval);
  _thrd[path].t.setPaused(false);

  _framthreadsaved = false;
  return true;
}

bool TCF::runThreads() { for (auto& [path, thrd] : _thrd) { thrd.t.run(false); }; return true; }
bool TCF::runThread(const String& path, bool withforce) { if (!doesThreadExist(path)) { return false; }; _thrd[path].t.run(withforce); return true; }

bool TCF::setThreadInterval(const String& path, uint32_t interval) {
  if (!doesThreadExist(path)) { return false; };
  if (interval < _thrd[path].mininterval || interval > _thrd[path].maxinterval) { return false; };
  _framthreadsaved = false;
  return _thrd[path].t.setInterval(interval);
}

bool TCF::setThreadPaused(const String& path, bool pause) {
  if (!doesThreadExist(path)) { return false; };
  if (!_thrd[path].t.getPauseAllowed()) { return false; };
  _framthreadsaved = false;
  return _thrd[path].t.setPaused(pause);
}
bool TCF::getThreadPaused(const String& path) { if (!doesThreadExist(path)) { return false; }; return _thrd[path].t.getPaused(); }

bool TCF::setThreadTriggered(const String& path)                 { return setThreadTriggered(path, true); }
bool TCF::setThreadTriggered(const String& path, bool triggered) { if (!doesThreadExist(path)) { return false; }; return _thrd[path].t.setTriggered(triggered); }

bool TCF::_isThreadValid(const String& path) {
  if (!doesThreadExist(path)) { return false; };
  if (_thrd[path].t.getInterval() < _thrd[path].mininterval || _thrd[path].t.getInterval() > _thrd[path].maxinterval) { return false; };
  return true;
}

bool TCF::_fixBadThreads() {
  bool foundabadone = false;
  for (auto& [path, t] : _thrd) { if (!_isThreadValid(path)) { foundabadone = true; defaultThread(path); }; }
  return foundabadone;
}











void TCF::_thread_Usage() {  _totalCPUUsage = 0; for (auto& [path, thrd] : _thrd) { _totalCPUUsage += thrd.t.getCPUUsage(true); }; _recalcRamUsage(); }


void TCF::_thread_Adaptation() {

}


void TCF::_thread_Time() {
  if (_rtcfound) {
    now = _rtc.getNow();
  };
}


void TCF::_thread_AirQuality() {
  if (_bmefound) { _bmetemp = double(_bme.readTemperature()); if (_tempformat == FORMAT_TEMP_F) { _bmetemp = (_bmetemp * 1.8) + 32; }; _bmehumid = double(_bme.readHumidity()); };
  #ifdef TPC_HW_BMP3XX
    if (_bmpfound) { _bmptemp = double(_bmp.readTemperature()); if (_tempformat == FORMAT_TEMP_F) { _bmptemp = (_bmptemp * 1.8) + 32; }; };
  #endif  
  #ifdef TPC_HW_CCS811
    if (_ccsfound) {  };
  #endif
}

#if defined(TPC_HW_VCNL4040) || defined(TPC_HW_VEML7700)
  void TCF::_thread_Light() {
    #ifdef TPC_HW_VCNL4040
      if (_vcnlfound) { _vcnllight = double(_vcnl.getLux()); };
    #endif
    #ifdef TPC_HW_VEML7700
      if (_vemlfound) {  };
    #endif
  }
#endif




void TCF::_thread_Altitude() {
  int16_t palt = _bmealtitude;
  _bmealtitude = 0;
  _bmeinhg = 0;
  _bmehpa = 0;
  

  if (_bmefound) {
    _bmealtitude = int16_t(_bme.readAltitude(float(_sealevelinhg*33.86389)));
    _bmehpa = _bme.readPressure() / 100;

    if (_distformat == FORMAT_DISTANCE_IMPERIAL) { _bmealtitude = int16_t(double(_bmealtitude) * 3.28084); };
    _bmealtitude = _bmealtitude > 25000 ? 25000 : _bmealtitude < -1000 ? -1000 : palt != 0 ? (palt + _bmealtitude)/2 : _bmealtitude;
    _bmeinhg = _bmehpa * 0.02953;
  };
  
  #ifdef TPC_HW_BMP3XX
    palt = _bmpaltitude;
    _bmpaltitude = 0;
    _bmpinhg = 0;
    _bmphpa = 0;

    if (_bmpfound) {
      _bmpaltitude = int16_t(_bmp.readAltitude(float(_sealevelinhg*33.86389)));
      _bmphpa = _bmp.readPressure() / 100;

      if (_distformat == FORMAT_DISTANCE_IMPERIAL) { _bmpaltitude = int16_t(double(_bmpaltitude) * 3.28084); };
      _bmpaltitude = _bmpaltitude > 25000 ? 25000 : _bmpaltitude < -1000 ? -1000 : palt != 0 ? (palt + _bmpaltitude)/2 : _bmpaltitude;
      _bmpinhg = _bmphpa * 0.02953;
    };
  #endif
}

#ifdef TPC_HW_ICM20948
  void TCF::_thread_ICM() {
    if (!_icmfound) { return; };
    _icm.getEvent(&_acclevent, &_gyroevent, &_tempevent, &_magevent, false);

    _acclxyz[0] = double(_acclevent.acceleration.x);
    _acclxyz[1] = double(_acclevent.acceleration.y);
    _acclxyz[2] = double(_acclevent.acceleration.z);

    double norm = sqrt(_acclxyz[0]*_acclxyz[0] + _acclxyz[1]*_acclxyz[1] + _acclxyz[2]*_acclxyz[2]);
    if (norm == 0.0) { return; };
    _acclxyz[0] /= norm;
    _acclxyz[1] /= norm;
    _acclxyz[2] /= norm;

    _thrd[FWT_GYROACCL].t.setTriggered(true);
  }

  void TCF::_thread_GyroAccl() {
    if (!_icmfound) { return; };

    static uint32_t lastTime = millis();
    uint32_t now = millis();
    double dt = (now - lastTime) / 1000.0;
    lastTime = now;

    double gx = _gyroevent.gyro.x - _gyrobias[0];
    double gy = _gyroevent.gyro.y - _gyrobias[1];
    double gz = _gyroevent.gyro.z - _gyrobias[2];

    double rotMag = sqrt(gx*gx + gy*gy + gz*gz);
    if (rotMag < 0.01) { rotMag = 0.0; };
    double rawMovement = constrain(rotMag, 0.0, MAXRADS);
    _steadiness = 100.0 - (rawMovement / MAXRADS) * 100.0;
    _steadiness = constrain(_steadiness, 0.0, 100.0);

    if (_gyrocalibrating) {
      _gyroiscalibrated = false;
      _gyroaccum[0] += _gyroevent.gyro.x;
      _gyroaccum[1] += _gyroevent.gyro.y;
      _gyroaccum[2] += _gyroevent.gyro.z;
      _gyroaccumcount++;
      if (_gyroaccumcount >= (3000 / _thrd[FWT_GYROACCL].t.getInterval())) {
        for (uint8_t i = 0; i < 3; i++) { _gyrobias[i] = _gyroaccum[i] / _gyroaccumcount; _gyroaccum[i] = 0.0; };
        _gyroaccumcount = 0;
        _gyrocalibrating = false;
        _gyroiscalibrated = true;
        _gyrolastcalibration = millis();
      };
      return;
    };

    Quaternion q = _orientationQuat;
    Quaternion omega = {0.0, gx, gy, gz};
    Quaternion dq = quatMultiply(q, omega);
    dq.w *= 0.5 * dt;
    dq.x *= 0.5 * dt;
    dq.y *= 0.5 * dt;
    dq.z *= 0.5 * dt;
    q.w += dq.w;
    q.x += dq.x;
    q.y += dq.y;
    q.z += dq.z;
    _orientationQuat = quatNormalize(q);

    std::array<double, 3> gravity = quatRotateVector(_orientationQuat, {0.0, 0.0, 1.0});
    std::array<double, 3> accel = {_acclxyz[0], _acclxyz[1], _acclxyz[2]};
    double acclMag = sqrt(accel[0]*accel[0] + accel[1]*accel[1] + accel[2]*accel[2]);

    double scaledStrength = 0.0;
    if (_steadiness > 30.0 && acclMag >= 0.85 && acclMag <= 1.15) { scaledStrength = 0.05 * (_steadiness / 100.0); };

    std::array<double, 3> correction = {
      accel[1]*gravity[2] - accel[2]*gravity[1],
      accel[2]*gravity[0] - accel[0]*gravity[2],
      accel[0]*gravity[1] - accel[1]*gravity[0]
    };
    double correctionMag = sqrt(correction[0]*correction[0] + correction[1]*correction[1] + correction[2]*correction[2]);
    if (correctionMag > 0.0001 && scaledStrength > 0.0) {
      for (int i = 0; i < 3; i++) { correction[i] /= correctionMag; };
      double angle = correctionMag * scaledStrength;
      double s = sin(angle / 2.0);
      Quaternion corrQuat = {cos(angle / 2.0), correction[0]*s, correction[1]*s, correction[2]*s};
      _orientationQuat = quatNormalize(quatMultiply(corrQuat, _orientationQuat));
    };

    q = _orientationQuat;
    _pitch = -atan2(2.0*(q.w*q.x + q.y*q.z), 1.0 - 2.0*(q.x*q.x + q.y*q.y));
    _roll  = -asin(2.0*(q.w*q.y - q.z*q.x));
    _heading = atan2(2.0*(q.w*q.z + q.x*q.y), 1.0 - 2.0*(q.y*q.y + q.z*q.z)) * 180.0 / PI;
    _heading = fmod((_heading - _headingoffset + 360.0), 360.0);

    const double gAlpha = 0.9;
    _gforcexyz[0] = gAlpha * _gforcexyz[0] + (1.0 - gAlpha) * ((accel[0] - gravity[0]) * 9.80665);
    _gforcexyz[1] = gAlpha * _gforcexyz[1] + (1.0 - gAlpha) * ((accel[1] - gravity[1]) * 9.80665);
    _gforcexyz[2] = gAlpha * _gforcexyz[2] + (1.0 - gAlpha) * ((accel[2] - gravity[2]) * 9.80665);
}


  void TCF::_thread_Mag() {
    if (_icmfound) {
      _icm.readMagZ(true);
      _magxyz[0] = double(_magevent.magnetic.x);
      _magxyz[1] = double(_magevent.magnetic.y);
      _magxyz[2] = double(_magevent.magnetic.z);

      if (_magcalibrate) {
        _magmin[0] = min(_magmin[0], _magxyz[0]);
        _magmin[1] = min(_magmin[1], _magxyz[1]);
        _magmin[2] = min(_magmin[2], _magxyz[2]);
        
        _magmax[0] = max(_magmax[0], _magxyz[0]);
        _magmax[1] = max(_magmax[1], _magxyz[1]);
        _magmax[2] = max(_magmax[2], _magxyz[2]);
        
        // Update offsets and scale
        for (uint8_t i = 0; i < 3; i++) {
          _magoffset[i] = (_magmax[i] + _magmin[i]) / 2.0;
          double _magrange = (_magmax[i] - _magmin[i]) / 2.0;
          _magscale[i] = (_magrange == 0) ? 1.0 : (1.0 / _magrange);
        };
      }
      else {
        _magxyz[0] = (_magxyz[0] - _magoffset[0]) * _magscale[0];
        _magxyz[1] = (_magxyz[1] - _magoffset[1]) * _magscale[1];
        _magxyz[2] = (_magxyz[2] - _magoffset[2]) * _magscale[2];

        // Tilt compensation using roll & pitch
        double magX = _magxyz[0] * cos(_pitch) + _magxyz[2] * sin(_pitch);
        double magY = _magxyz[0] * sin(_roll) * sin(_pitch) + _magxyz[1] * cos(_roll) - _magxyz[2] * sin(_roll) * cos(_pitch);

        // Compute heading (0-359 degrees)
        _heading = atan2(magY, magX) * (180.0 / M_PI);
        if (_heading < 0) { _heading += 360; }; // Ensure 0-359 range
      };
    };
  }
#endif



#ifdef TPC_HW_MCP23008
  bool TCF::_registerMCP8(uint8_t i2caddr) {
    for (auto& m : _mcp8List) { if (m.i2caddr == i2caddr) { return true; }; };    
    TCF_MCP8 nm;
    nm.connected = false;
    nm.i2caddr = i2caddr;
    _mcp8List.emplace_back(nm);
    return true;
  }
  bool TCF::_mcp8Found(uint8_t i2caddr) { TCF_MCP8* m = _mcp8Get(i2caddr); if (!m) { return false; }; return m->connected; }
#endif

#ifdef TPC_HW_MCP23017
  bool TCF::_registerMCP17(uint8_t i2caddr) {
    for (auto& m : _mcp17List) { if (m.i2caddr == i2caddr) { return true; }; };    
    TCF_MCP17 nm;
    nm.connected = false;
    nm.i2caddr = i2caddr;
    _mcp17List.emplace_back(nm);
    return true;
  }
  bool TCF::_mcp17Found(uint8_t i2caddr) { TCF_MCP17* m = _mcp17Get(i2caddr); if (!m) { return false; }; return m->connected; }
#endif



#ifdef TPC_HW_VCNL4040
  void TCF::_thread_Proximity() {
    if (_vcnlfound) { _prox = double(_vcnl.getProximity()); };
  }
#endif


#ifdef TPC_HW_CANBUS
  void TCF::_thread_CANBUS() {
    if (!CAN.available()) { return; };
    _msg = CAN.read();

    if (_canfiltermeth != FMeth::None) {
      bool found = canFilterExists(_msg.id);
      if ((_canfiltermeth == FMeth::Include && !found) || (_canfiltermeth == FMeth::Exclude && found)) { return; };
    };

    uint8_t dl;
    for (dl = 0; dl < _msg.data_length;  dl++) { _candata[_msg.id][dl] = _msg.data[dl]; };
    for (dl = _msg.data_length; dl < 12; dl++) { _candata[_msg.id][dl] = 0; };
  }
#endif


#ifdef TPC_HW_SD
  void TCF::_thread_SD() {
    bool wasfound = _sd1.found;
    _sd1.found = (digitalRead(TPC_HW_SD1_DETPIN) == HIGH);

    if (!_sd1.found) { 
      _sd1.connected = false; 
      if (wasfound) { 
        _sd1.speed = 0;
        _sd1.size = 0;
        _sd1.loadedpath = "";
        _sd1.pathitems.clear();
        beeper.chime(CHIME_ITEMOFF); 
      };
      return; 
    };

    if (!wasfound) { beeper.chime(CHIME_ITEMON); sdInit(); };
  }
#endif


void TCF::_thread_Serial() {
  if (Serial) {
    if (!_serialconnected) { _serialconnected = true; _thrd[FWT_SERIAL].t.setInterval(_thrd[FWT_SERIAL].mininterval); };
    if (Serial.available() != 0) {
      String sinput = Serial.readString();
      sinput.trim();
      runScriptSerial(sinput);
    };
  }
  else if (_serialconnected) { _serialconnected = false; _thrd[FWT_SERIAL].t.setInterval(_thrd[FWT_SERIAL].defaultinterval); };
}


void TCF::_thread_Devices() { 
  _connectI2cDevices();
  _connectSPIDevices(); 
  #ifdef TPC_HW_CANBUS
    if (!_canfound) { _canBegin(); };
  #endif
}


void TCF::_thread_FRAM() {
  if (!_framfound) { return; };

  if (!_framprefssaved)  { _framSavePreferences(); };
  if (!_framthreadsaved) { _framSaveThreads(); };
  #ifdef TPC_HW_ICM20948
    if (!_magsaved) { _magSaveCalibration(); };
  #endif
  #ifdef TPC_HW_CANBUS
    if(!_framcansaved) { _canFiltersSave(); };
  #endif

  if (_framwriteenabled) { _framWriteEnable(false); }; // just double checking, can't hurt

  
  #ifdef TPC_HW_FRAM2
    if (!_fram2found) { return; };
  #endif
}


void TCF::_thread_WiFi() {
  if (!_wifienabled || !_autowifienabled) { return; };
  if (WiFi.status() == WL_CONNECTED) { return; };
  WiFi.begin("WiFiName", "WiFiPassword");
}


void TCF::_thread_Bluetooth() {
  if (!_btenabled) { return; };

  if (_btconnected) { _btconnected = _central.connected(); };
  if (!_btconnected) { _central = BLE.central(); _btconnected = (_central); };
}





bool TCF::registerStrCommandObject(TCF_DisplayObject* obj) {
  if (!obj) { return false; };
  for (auto& o : _strCommands) { if (o == obj) { return true; }; };
  _strCommands.push_back(obj);
  return true;
}
bool TCF::unregisterStrCommandObject(TCF_DisplayObject* obj) {
  if (!obj) { return false; };
  if (_strCommands.empty()) { return true; };
  _strCommands.erase(std::remove(_strCommands.begin(), _strCommands.end(), obj), _strCommands.end());
  return true;
}

bool TCF::registerEventSubscriber(EventType event, TCF_DisplayObject* obj) {
  if (!obj) { return false; };
  auto& list = _eventDObjs[event].subscribers;
  if (std::find(list.begin(), list.end(), obj) != list.end()) { return true; };
  list.push_back(obj);
  return true;
}

bool TCF::unregisterEventSubscriber(EventType event, TCF_DisplayObject* obj) {
  if (!obj) { return false; };
  auto& list = _eventDObjs[event].subscribers;
  list.erase(std::remove(list.begin(), list.end(), obj), list.end());
  return true;
}


#ifdef TPC_HW_DISPLAY
  void TCF::_thread_Draw() {
    if (!_dspfound || _appContainers.empty()) { return; };
    for (auto it = _appContainers.rbegin(); it != _appContainers.rend(); ++it) { TCF_AppContainer* app = it->get(); app->draw(); };
    for (auto it = _sysContainers.rbegin(); it != _sysContainers.rend(); ++it) { TCF_AppContainer* sys = it->get(); sys->draw(); };
    #ifdef TPC_HW_RA6963 
      _dsp.sendBuffer();
    #endif
  }
  
  void TCF::_thread_StrCommand() {
    for (auto* obj : _strCommands) {
      if (!obj) { continue; };
      if (!obj->isRenderable()) { continue; };
      if (!_runCommand(obj->getStrCommand()) || _lastCommandOutput.empty()) { obj->setStr("ERROR"); };
      obj->setStr(_lastCommandOutput[0]);
    };
  }

  
  uint8_t TCF::getDisplayBrightness()                   { return _dspbrightness; }
  bool    TCF::setDisplayBrightness(uint8_t brightness) { return setDisplayBrightness(brightness, 0); }
  bool    TCF::setDisplayBrightness(uint8_t brightness, uint8_t interval) {
    if (!_dspfound) { return false; };

    brightness = uint8_t(double((brightness > 100 ? 100 : brightness)) * 2.55);
    if (_dspbrightness == brightness) { return true; }
    
    #ifdef TPC_HW_RA8875
      interval = interval > 10 ? 10 : interval < 0 ? 0 : interval;
      uint8_t dbdir = brightness > _dspbrightness ? 1 : -1;
      if (interval > 0) { for (uint8_t i=_dspbrightness; i!=brightness; i+=dbdir) { _dsp.PWM1out(i); delay(interval); }; };
      _dsp.PWM1out(brightness);
    
    #elif defined(TPC_HW_RA6963)
      return false;
    #endif

    _dspbrightness = brightness;
    return true;
  }


  bool TCF::_dspDrawBoot() {
    if (!_dspfound) { return false; };

    #ifdef TPC_HW_RA8875
      _dsp.textMode(); dspSetFontSize(3); 
      dspDrawString((int16_t(dspWidth()/2) - ((int16_t(dspFontWidth()) * 3)/2)), (int16_t(dspHeight()/2) - (int16_t(dspFontHeight())/2)), ::color565(255,255,255), "TCF");
      dspSetFontSize(1); 
      dspDrawString(2, (dspHeight() - 3 - dspFontHeight()), color565(255,255,255), "www.TristanCooper.com");
      dspDrawString((dspWidth() - 3 - (dspFontWidth() * version.getVersionStr().length())), (dspHeight() - 3 - dspFontHeight()), color565(255,255,255), version.getVersionStr());

    #elif defined(TPC_HW_RA6963)
      dspSetFont(u8g2_font_osb35_tr);
        int16_t xp = (int16_t(dspWidth()/2) - int16_t(_dsp.getStrWidth("TCF")/2));
        int16_t yp = int16_t((dspHeight()/2) - (dspFontAscent()/2)) - 3;
        dspDrawString(xp, yp, "TCF");
        _dsp.drawHLine((xp-1), (yp + int16_t(dspFontAscent()) + 4), (_dsp.getStrWidth("TCF") + 2));

      dspSetFont(u8g2_font_profont10_tr);
        xp = ((dspWidth()/2) - uint16_t(_dsp.getStrWidth("www.TristanCooper.com")/2));
        dspDrawString(xp, int16_t(dspHeight() - dspFontHeight()), "www.TristanCooper.com");
        dspDrawString(int16_t(dspWidth() - uint16_t(_dsp.getStrWidth(version.getVersionStr().c_str()))), (dspHeight() - dspFontHeight()), version.getVersionStr());
    #endif

    return true;
  }

  bool TCF::dspRefresh() {
    if (!_dspfound) { return false; };

    for (auto& sys : _sysContainers) { sys->recalcPosition(); sys->setDrawMode(DrawMode::Full); };
    for (auto& app : _appContainers) { app->recalcPosition(); app->setDrawMode(DrawMode::Full); };

    #ifdef TPC_HW_RA8875
      dspSetGraphicsMode();
      _dsp.fillScreen(0);
    #elif defined(TPC_HW_RA6963)
      _dsp.clearBuffer();
    #endif
    
    _thrd[GLT_DRAW].t.run(true);
    _thrd[GLT_SCMD].t.run(true); // try swapping this back around, cuz it would be better, but i think it was causing an issue before?
    return true;
  }
  
  bool TCF::dspDrawBitmap(int16_t x, int16_t y, const TCF_Bitmap_Struct& tbmp, bool transparent, bool invert, uint8_t rotate90, bool mirror) {
    if (!_dspfound || !tbmp.data || tbmp.width <= 0 || tbmp.height <= 0 || rotate90 > 3) { return false; };

    #ifdef TPC_HW_RA6963
      if (tbmp.bpp != 1) { return false; };
      uint8_t currcolorindex = dspGetColorIndex();
      uint16_t byteWidth = (tbmp.width + 7) / 8;

      uint16_t srcCol;
      int16_t  drawX;
      int16_t  drawY;
      uint16_t byteIndex;
      uint8_t  bitMask;
      uint8_t  byteVal;
      bool     pixelOn;

      for (uint16_t row = 0; row < tbmp.height; row++) {
        for (uint16_t col = 0; col < tbmp.width; col++) {
          srcCol = mirror ? (tbmp.width - 1 - col) : col;
          byteIndex = row * byteWidth + (srcCol >> 3);
          bitMask   = 0x80 >> (srcCol & 7);

          byteVal = tbmp.fromProgmem ? pgm_read_byte(&tbmp.data[byteIndex]) : tbmp.data[byteIndex];

          pixelOn = (byteVal & bitMask);
          if (invert) { pixelOn = !pixelOn; };
          if (!pixelOn && transparent) { continue; };

          if      (rotate90 == 0) { drawX = x + col;                   drawY = y + row; }
          else if (rotate90 == 1) { drawX = x + tbmp.height - 1 - row; drawY = y + col; }
          else if (rotate90 == 2) { drawX = x + tbmp.width - 1 - col;  drawY = y + tbmp.height - 1 - row; }
          else                    { drawX = x + row;                   drawY = y + tbmp.width - 1 - col; };

          dspSetColorIndex((pixelOn ? 1 : 0));
          _dsp.drawPixel(drawX, drawY);
        };
      };
      
      dspSetColorIndex(currcolorindex);
      return true;

    #elif defined(TPC_HW_RA8875)
      if (tbmp.bpp == 1) { 

      } 
      else if (tbmp.bpp == 16) {

      };
    #endif
    return false;
  }

  #ifdef TPC_HW_RA6963
    uint16_t TCF::dspWidth()  { return uint16_t(_dsp.getDisplayWidth()); }
    uint16_t TCF::dspHeight() { return uint16_t(_dsp.getDisplayHeight()); }
    
    uint16_t TCF::dspFontAscent()  { return uint16_t(abs(_dsp.getAscent())); }
    uint16_t TCF::dspFontDescent() { return uint16_t(abs(_dsp.getDescent())); }

    uint16_t TCF::dspFontWidth()                     { return uint16_t(_dsp.getStrWidth(" ")); }
    uint16_t TCF::dspFontWidth(const uint8_t* font)  { const uint8_t* cf = dspGetFont(); dspSetFont(font); uint16_t r = uint16_t(_dsp.getStrWidth(" ")); dspSetFont(cf); return r; }
    uint16_t TCF::dspFontHeight()                    { return dspFontAscent() + dspFontDescent(); }
    uint16_t TCF::dspFontHeight(const uint8_t* font) { const uint8_t* cf = dspGetFont(); dspSetFont(font); uint16_t r = dspFontHeight(); dspSetFont(cf); return r; }
    
    uint16_t TCF::dspStringWidth(const String& str) { return uint16_t(_dsp.getStrWidth(str.c_str())); }
    uint16_t TCF::dspStringWidth(const String& str, const uint8_t* font)  { const uint8_t* cf = dspGetFont(); dspSetFont(font); uint16_t r = uint16_t(_dsp.getStrWidth(str.c_str())); dspSetFont(cf); return r; }

    bool TCF::dspSetClipWindow(int16_t x, int16_t y, int16_t w, int16_t h) {
      if (w <= 0 || h <= 0) { _dsp.setMaxClipWindow(); return true; };
      _dsp.setClipWindow(x,y,(x+w),(y+h));
      return true;
    }

    bool    TCF::dspSetColorIndex(uint8_t ci) { if (ci > 1) { return false; }; if (_dspci == ci) { return true; }; _dspci = ci; _dsp.setColorIndex(ci); return true; }
    uint8_t TCF::dspGetColorIndex()           { return _dspci; }

    bool TCF::dspSetFont(const uint8_t* f) { if (!f) { return false; }; if (_dspfont == f) { return true; }; _dspfont = f; _dsp.setFont(f); return true; }
    const uint8_t* TCF::dspGetFont()       { return _dspfont; }

    bool TCF::dspDrawString(int16_t x, int16_t y, String str) { _dsp.setCursor(x, (y + int16_t(dspFontAscent()))); _dsp.print(str); return true; }

    bool TCF::dspDrawLine(int16_t x, int16_t y, uint16_t l, uint8_t h)  { for (uint16_t dflh = 0; dflh < uint16_t(h); dflh++) { _dsp.drawLine(x, (y+dflh), (x+l), (y+dflh)); }; return true; } // this isn't right, it should be x1,y1 and x2,y2
    bool TCF::dspDrawHLine(int16_t x, int16_t y, uint16_t l, uint8_t h) { 
      if (h <= 0) { return false; };
      if (h == 1) { _dsp.drawHLine(x, y, l); }
      else        { _dsp.drawBox(x,y,l,uint16_t(h)); };
      return true;
    }
    bool TCF::dspDrawVLine(int16_t x, int16_t y, uint16_t l, uint8_t w) { 
      if (w <= 0) { return false; };
      if (w == 1) { _dsp.drawVLine(x, y, l); }
      else        { _dsp.drawBox(x,y,uint16_t(w),l); };
      return true;
    }
    
    
    // { for (int16_t dflw = 0; dflw < int16_t(w); dflw++) { _dsp.drawVLine((x+dflw), y, l); }; return true; }

    bool TCF::dspDrawRect     (int16_t x, int16_t y, int16_t w, int16_t h)            { if (w < 2 || h < 2) { return false; }; _dsp.drawFrame(x, y, w, h); return true; }
    bool TCF::dspFillRect     (int16_t x, int16_t y, int16_t w, int16_t h)            { if (w < 2 || h < 2) { return false; }; _dsp.drawBox(x, y, w, h); return true; }
    bool TCF::dspDrawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r) { if (w < 2 || h < 2) { return false; }; _dsp.drawRFrame(x, y, w, h, r); return true; }
    bool TCF::dspFillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r) { if (w < 2 || h < 2) { return false; }; _dsp.drawRBox(x, y, w, h, r); return true; }
  #else
    uint16_t TCF::dspWidth()  { return _dsp.width(); }
    uint16_t TCF::dspHeight() { return _dsp.height(); }    
    uint16_t TCF::dspFontWidth(uint8_t s)  { if (s > 3) { s = _dspfontsize; }; return 8*(s+1); }
    uint16_t TCF::dspFontHeight(uint8_t s) { if (s > 3) { s = _dspfontsize; }; return 16*(s+1); }

    bool TCF::dspSetGraphicsMode() { _dsp.graphicsMode(); _dspgraphicsmode = true;  return true; } //if (_dspgraphicsmode)  { return true; }; _dsp.graphicsMode(); _dspgraphicsmode = true;  return true; }
    bool TCF::dspSetTextMode()     { _dsp.textMode();     _dspgraphicsmode = false; return true; } //if (!_dspgraphicsmode) { return true; }; _dsp.textMode();     _dspgraphicsmode = false; return true; }

    bool TCF::dspSetScrollWindow(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode) { if (!_dspfound) { return false; }; _dsp.setScrollWindow(x, y, w, h, mode); return true; }

    bool    TCF::dspSetFontSize(uint8_t s)                  { if (s > 3) { return false; }; _dspfontsize = s; _dsp.textEnlarge(s); return true; }
    uint8_t TCF::dspGetFontSize()                           { return _dspfontsize; }    
    bool    TCF::dspSetDefaultFontSize(uint8_t defaultfont) { if (defaultfont > 1) { return false; }; _dspfontdefault = defaultfont; return true; }
    uint8_t TCF::dspGetDefaultFontSize() const              { return _dspfontdefault; }

    bool TCF::dspDrawString (int16_t x, int16_t y, uint16_t clr, String dstr)                { _dsp.textSetCursor(x,y); _dsp.textTransparent(clr); _dsp.textWrite(dstr.c_str()); return true; } // drawFLine(x, (y + fSize(fs,false)), (fSize(fs,true)*dstr.length()), u, clr); }
    bool TCF::dspDrawSString(int16_t x, int16_t y, uint16_t bclr, uint16_t clr, String dstr) { _dsp.textSetCursor(x,y); _dsp.textColor(clr, bclr); _dsp.textWrite(dstr.c_str()); return true; } // drawFLine(x, (y + fSize(fs,false)), (fSize(fs,true)*dstr.length()), u, clr); }

    bool TCF::dspDrawLine(int16_t x, int16_t y, uint16_t l, uint8_t h, uint16_t clr) { for (uint16_t dflh = 0; dflh < uint16_t(h); dflh++) { _dsp.drawLine(x, (y+dflh), (x+l), (y+dflh), clr); }; return true; } // h must be at least 1, otherwise nothing will draw

    bool TCF::dspDrawRect     (int16_t x, int16_t y, int16_t w, int16_t h, uint16_t clr)            { if (w < 2 || h < 2) { return false; };           _dsp.drawRect(x, y, w, h, clr); return true; }
    bool TCF::dspFillRect     (int16_t x, int16_t y, int16_t w, int16_t h, uint16_t clr)            { if (w < 2 || h < 2) { return false; };           _dsp.fillRect(x, y, w, h, clr); return true; }
    bool TCF::dspDrawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t clr) { if (w < 2 || h < 2) { return false; }; w--; h--; _dsp.drawRoundRect(x, y, w, h, r, clr); return true; }
    bool TCF::dspFillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t clr) { if (w < 2 || h < 2) { return false; }; w--; h--; _dsp.fillRoundRect(x, y, w, h, r, clr); return true; }
  #endif
#endif







bool TCF::_validateI2cConnections() {
  if (_rtcfound) { Wire.beginTransmission(0x68); _rtcfound = (Wire.endTransmission() == 0); };

  #ifndef TPC_HW_BME280_SPI
    if (_bmefound) { Wire.beginTransmission(0x76); _bmefound = (Wire.endTransmission() == 0); }; // default is 0x77, but we use 0x76 because the bmp
  #endif
  #if defined(TPC_HW_BMP3XX) && !defined(TPC_HW_BMP3XX_SPI)
    if (_bmpfound) { Wire.beginTransmission(0x77); _bmpfound = (Wire.endTransmission() == 0); };
  #endif
  #ifdef TPC_HW_CCS811
    if (_ccsfound) { Wire.beginTransmission(0x5B); _ccsfound = (Wire.endTransmission() == 0); }; // could also be 0x5A, but B seems to be default
  #endif
  #if defined(TPC_HW_ICM20948) && !defined(TPC_HW_ICM20948_SPI)
    if (_icmfound) { Wire.beginTransmission(0x69); _icmfound = (Wire.endTransmission() == 0); };
  #endif  
  #ifdef TPC_HW_MCP23008
    for (auto& m : _mcp8List) { if (m.connected) { Wire.beginTransmission(m.i2caddr); m.connected = (Wire.endTransmission() == 0); }; };
  #endif
  #ifdef TPC_HW_MCP23017
    for (auto& m : _mcp17List) { if (m.connected) { Wire.beginTransmission(m.i2caddr); m.connected = (Wire.endTransmission() == 0); }; };
  #endif
  #ifdef TPC_HW_VCNL4040
    if (_vcnlfound) { Wire.beginTransmission(0x60); _vcnlfound = (Wire.endTransmission() == 0); };
  #endif  
  #ifdef TPC_HW_VEML7700
    if (_vemlfound) { Wire.beginTransmission(0x10); _vemlfound = (Wire.endTransmission() == 0); };
  #endif

  return true;
}


bool TCF::_connectI2cDevices() {
  if (!_rtcfound) { _rtcfound = _rtc.begin(); if (_rtcfound) { _rtclostpower = _rtc.lostPower(); }; };

  #ifndef TPC_HW_BME280_SPI
    if (!_bmefound) { _bmefound = _bme.begin(0x76); };
  #endif
  #if defined(TPC_HW_BMP3XX) && !defined(TPC_HW_BMP3XX_SPI)
    if (!_bmpfound) { if (_bmp.begin_I2C()) { _bmpfound = true; _bmp.setTemperatureOversampling(BMP3_OVERSAMPLING_8X); _bmp.setPressureOversampling(BMP3_OVERSAMPLING_4X); _bmp.setIIRFilterCoeff(BMP3_IIR_FILTER_COEFF_3); _bmp.setOutputDataRate(BMP3_ODR_50_HZ); }; };
  #endif
  #ifdef TPC_HW_CCS811
    if (!_ccsfound) { _ccsfound = _ccs.begin(); };
  #endif
  #if defined(TPC_HW_ICM20948) && !defined(TPC_HW_ICM20948_SPI)
    if (!_icmfound) { if (_icm.begin_I2C()) { _icmfound = true; _icm.setAccelRange(ICM20948_ACCEL_RANGE_8_G); _icm.setGyroRange(ICM20948_GYRO_RANGE_250_DPS); }; }
  #endif
  #ifdef TPC_HW_MCP23008
    for (auto& m : _mcp8List) { if (!m.connected && m.mcp.begin_I2C(m.i2caddr)) { m.connected = true; _runMCP8Init(m); }; };
  #endif
  #ifdef TPC_HW_MCP23017
    for (auto& m : _mcp17List) { if (!m.connected && m.mcp.begin_I2C(m.i2caddr)) { m.connected = true; _runMCP17Init(m); }; };
  #endif
  #ifdef TPC_HW_VCNL4040
    if (!_vcnlfound) { _vcnlfound = _vcnl.begin(); };
  #endif  
  #ifdef TPC_HW_VEML7700
    if (!_vemlfound) { _vemlfound = _veml.begin(); };
  #endif

  return true;
}


bool TCF::_connectSPIDevices() {
  #ifdef TPC_HW_BME280_SPI
    if (!_bmefound) { _bmefound = _bme.begin(); };
  #endif
  #ifdef TPC_HW_BMP3XX_SPI
    if (!_bmpfound) { if (_bmp.begin_SPI(TPC_HW_BMP3XX_CSPIN)) { _bmpfound = true; _bmp.setTemperatureOversampling(BMP3_OVERSAMPLING_8X); _bmp.setPressureOversampling(BMP3_OVERSAMPLING_4X); _bmp.setIIRFilterCoeff(BMP3_IIR_FILTER_COEFF_3); _bmp.setOutputDataRate(BMP3_ODR_50_HZ); }; };
  #endif
  #ifdef TPC_HW_ICM20948_SPI
    if (!_icmfound) { if (_icm.begin_SPI(TPC_HW_ICM20948_CSPIN)) { _icmfound = true; _icm.setAccelRange(ICM20948_ACCEL_RANGE_8_G); _icm.setGyroRange(ICM20948_GYRO_RANGE_250_DPS); }; }
  #endif

  if (!_framfound) {
    _framfound = _fram.begin();
    if (_framfound) {
      if (_framReadDBL(FP_CHECK) != FP_CHECK_VAL) {
        _framWriteEnable(true);
          _framZeroFill(0,FP_APPINFO_START);
          _framWriteU32(0,15);
          _fram.write8(FP_CAN_FILTER_METH,0);
          _framWriteU32(FP_CAN_FILTER_START,0);
          _fram.write8(FP_APPINFO_START,0);
          _fram.write8(FP_SCRIPTINFO_START,0);
          _fram.write8(FP_USER_START,0);
        _framWriteEnable(false);

        _framsize = 0; 
        while (_framReadBack(_framsize, _framsize) == _framsize) { _framsize += 256; };
        
        _framWriteEnable(true);
          _framWriteDBL(FP_CHECK, FP_CHECK_VAL);
          _framWriteU32(FP_FRAM_SIZE, _framsize);
        _framWriteEnable(false);

        _framSavePreferences();
        _framSaveThreads();
        _magSaveCalibration();
      }
      else { 
        _framsize = _framReadU32(FP_FRAM_SIZE); 
        _framLoadPreferences();
        _framLoadThreads();
        #ifdef TPC_HW_ICM20948
          _magLoadCalibration();
        #endif
        #ifdef TPC_HW_CANBUS
          _canFiltersLoad();
        #endif
      };

      _bootcount = _framReadU32(FP_BOOT_COUNT) + 1;

      if (_fram.read8(FP_VER_MAJOR) != version.getMajor() || _fram.read8(FP_VER_MINOR) != version.getMinor() || _fram.read8(FP_VER_PATCH) != version.getPatch()) {
        _bootednewos = true;
        _framWriteEnable(true);
          _fram.write8(FP_VER_MAJOR, version.getMajor());
          _fram.write8(FP_VER_MINOR, version.getMinor());
          _fram.write8(FP_VER_PATCH, version.getPatch());
        _framWriteEnable(false);
      };
      
      if (_fram.read8(FP_VER_FRAM) != FRAM_FW_VERSION) { 
        _bootednewfram = true;
        _framWriteEnable(true);
          _fram.write8(FP_VER_FRAM, FRAM_FW_VERSION); 
        _framWriteEnable(false);

        defaultPreferences();
        defaultThreads();
        _magResetCalibration();
      };

      _framUpdateLibraries();
      _framLoadScriptInfo();

      _framWriteEnable(true);
        _framWriteU32(FP_BOOT_COUNT, _bootcount);
      _framWriteEnable(false);
    };
  };

  #ifdef TPC_HW_FRAM2
  if (!_fram2found) {
    _fram2found = _fram2.begin();
    if (_fram2found) {
      if (_fram2.read8(FP2_CHECK) != 57) {
        _fram2WriteEnable(true);
          _fram2ZeroFill(0,FRAM2LEN_TCF);
          _fram2WriteU32(0,15);
        _fram2WriteEnable(false);

        _fram2size = 0;
        while (_fram2ReadBack(_fram2size, _fram2size) == _fram2size) { _fram2size += 256; };
        
        _fram2WriteEnable(true);
          _fram2.write8(FP2_CHECK,57);
          _fram2WriteU32(FP2_FRAM_SIZE, _fram2size);
        _fram2WriteEnable(false);
      }
      else { 
        _fram2size = _fram2ReadU32(FP2_FRAM_SIZE); 
      };
      
      if (_fram2.read8(FP2_VER_FRAM) != FRAM2_FW_VERSION) { 
        _bootednewfram2 = true;
        _fram2WriteEnable(true);
          _fram2.write8(FP2_VER_FRAM, FRAM2_FW_VERSION); 
        _fram2WriteEnable(false);
      };
    };
  };
  #endif
  
  return true;
}





#ifdef TPC_HW_ICM20948
  bool TCF::_magResetCalibration()  { for (uint8_t i = 0; i < 3; i++) { _magmin[i] = 9999; _magmax[i] = -9999; _magoffset[i] = 0; _magscale[i] = 1; }; _magsaved = false; }
  bool TCF::_gyroResetCalibration() { for (uint8_t i = 0; i < 3; i++) { _gyroaccum[i] = 0; _gyrobias[i] = 0; }; _gyroaccumcount = 0; _gyroiscalibrated = false; return true; }
  bool TCF::_gyroStartCalibration() { _gyrocalibrating = true; return _gyroResetCalibration(); }
  bool TCF::_magSaveCalibration() {
    if (!_framfound) { return false; };

    _framWriteEnable(true);
      for (uint32_t i = 0; i < 3; i++) {
        _framWriteDBL(FP_ICM_MIN+(i*sizeof(_magmin[i])), _magmin[i]);
        _framWriteDBL(FP_ICM_MAX+(i*sizeof(_magmax[i])), _magmax[i]);
        _framWriteDBL(FP_ICM_OFFSET+(i*sizeof(_magoffset[i])), _magoffset[i]);
        _framWriteDBL(FP_ICM_SCALE+(i*sizeof(_magscale[i])), _magscale[i]);
      };
    _framWriteEnable(false);

    _magsaved = true;
    return true;
  }
  bool TCF::_magLoadCalibration() {
    if (!_framfound) { return false; };
    
    for (uint32_t i = 0; i < 3; i++) {
      _magmin[i] = _framReadDBL(FP_ICM_MIN+(i*sizeof(_magmin[i])));
      _magmax[i] = _framReadDBL(FP_ICM_MAX+(i*sizeof(_magmax[i])));
      _magoffset[i] = _framReadDBL(FP_ICM_OFFSET+(i*sizeof(_magoffset[i])));
      _magscale[i] = _framReadDBL(FP_ICM_SCALE+(i*sizeof(_magscale[i])));
    };
    
    _magsaved = true;
    return true;
  }
#endif




bool TCF::defaultPreferences() {  
  _dateformat  = FORMAT_DATE_US;
  _timeformat  = FORMAT_TIME_24;
  _tempformat  = FORMAT_TEMP_F;
  _distformat  = FORMAT_DISTANCE_IMPERIAL;
  _showseconds = true;
  _showcc      = true;
  _region      = SER_SOUTH_CENTRAL;
  _timezone    = TZ_CENTRAL;
  
  _sealevelinhg = 29.92;
  
  _wifienabled = false;
  _autowifienabled = false;
  
  _btenabled = false;

  _framprefssaved = false;

  return true;
}

bool TCF::_applyPreferences() {
  now.setDateFormat(_dateformat);
  now.setTimeFormat(_timeformat);
  now.showSeconds(_showseconds);
  now.showCentury(_showcc);
  now.setRegion(_region);
  return true;
}

bool TCF::_framSavePreferences() {
  _framWriteEnable(true);
    _framWriteDBL(FP_SEALEVEL, _sealevelinhg);
    _fram.write8(FP_FORMAT_DATE, _dateformat);
    _fram.write8(FP_FORMAT_TIME, _timeformat);
    _fram.write8(FP_FORMAT_TEMP, _tempformat);
    _fram.write8(FP_FORMAT_DIST, _distformat);
    _fram.write8(FP_SHOW_SECS,   uint8_t(_showseconds));
    _fram.write8(FP_SHOW_CC,     uint8_t(_showcc));
    _fram.write8(FP_SEREGION,    uint8_t(_region));
    _fram.write8(FP_TIMEZONE,    uint8_t(_timezone));
  _framWriteEnable(false);

  _framprefssaved = true;
  return true;
}
bool TCF::_framLoadPreferences() {
  _sealevelinhg = _framReadDBL(FP_SEALEVEL);
  _dateformat   = _fram.read8(FP_FORMAT_DATE);
  _timeformat   = _fram.read8(FP_FORMAT_TIME);
  _tempformat   = _fram.read8(FP_FORMAT_TEMP);
  _showseconds  = bool(_fram.read8(FP_SHOW_SECS));
  _showcc       = bool(_fram.read8(FP_SHOW_CC));
  _region       = SunEventRegion(_fram.read8(FP_SEREGION));
  _timezone     = TimeZone(_fram.read8(FP_TIMEZONE));

  _framprefssaved = true;

  _applyPreferences();

  return true;
}



inline bool     TCF::_doesScriptExist(const String& script)                                              { return (_scriptMap.find(script) != _scriptMap.end()); }
inline uint32_t TCF::_scriptHeaderSize(const String& name, const String& creator, const String& version) { return (ScriptInfo_BaseSize + name.length() + creator.length() + version.length()); }
inline uint32_t TCF::_scriptHeaderSize(const ScriptInfo& si)                                             { return _scriptHeaderSize(si.name, si.creator, si.version); }
bool            TCF::_scriptHeaderPositionIsValid(const uint32_t& p) {
  if (!_framfound || p == 0) { return false; };
  if (p == FP_SCRIPTINFO_START) { return true; };
  for (auto& [name, si] : _scriptMap) { if (p == si.headerpos) { return true; }; };
  if (p == _scriptInfoNextFRAMPosition()) { return true; };
  return false;
}

ScriptInfo TCF::_framScriptInfoRead(const uint32_t& headerpos) {
  ScriptInfo si; si.headerpos = 0;
  if (!_framfound) { return si; };
  
  uint32_t headersize = uint32_t(_fram.read8(headerpos));
  if (headersize < ScriptInfo_MinHeaderSize || headersize > ScriptInfo_MaxHeaderSize) { return si; };

  si.headerpos  = headerpos;
  si.headersize = headersize;

  uint32_t cp = headerpos + 1; // +1 because headersize is at headerpos and we already read that
  uint8_t len;

  len = _fram.read8(cp); cp++; si.name    = _framReadStr(cp,len); cp+=uint32_t(len);
  len = _fram.read8(cp); cp++; si.creator = _framReadStr(cp,len); cp+=uint32_t(len);
  len = _fram.read8(cp); cp++; si.version = _framReadStr(cp,len); cp+=uint32_t(len);
  si.frampos  = _framReadU32(cp); cp+=4;
  si.framsize = _framReadU16(cp); cp+=2;

  if (cp != (headerpos + headersize)) { si.headerpos = 0; }; // headers corrupt
  return si;
}

bool TCF::_framScriptInfoStore(ScriptInfo& si) {
  if (!_framfound) { return false; };
  if (si.name.length()    < 1 || si.name.length()    > ScriptInfo_MaxStrLength) { return false; };
  if (si.creator.length() < 1 || si.creator.length() > ScriptInfo_MaxStrLength) { return false; };
  if (si.version.length() < 1 || si.version.length() > ScriptInfo_MaxVerLength) { return false; };

  uint32_t nhp = _scriptInfoNextFRAMPosition();
  if (si.headerpos == 0) { if (nhp == 0) { return false; }; si.headerpos = nhp; } 
  else { if (!_scriptHeaderPositionIsValid(si.headerpos)) { return false; }; };
  
  uint32_t oldheadersize = uint32_t(_fram.read8(si.headerpos));
  if (si.headerpos != nhp && (oldheadersize < ScriptInfo_MinHeaderSize || oldheadersize > ScriptInfo_MaxHeaderSize)) { return false; };
  si.headersize = _scriptHeaderSize(si);
  if (si.headerpos + si.headersize > FP_SCRIPTINFO_END) { return false; };

  bool _writewasenabled = _framwriteenabled;

  if ((si.headerpos + oldheadersize) < nhp) { // only if there is another script header after us (so this excludes instances where there's only 1 script (us), and when this is the last script)
    uint32_t copystart  = si.headerpos + oldheadersize;
    uint32_t pastestart = si.headerpos + si.headersize;
    int32_t offset = int32_t(pastestart) - int32_t(copystart);
    if (offset != 0) {
      if (!_framwriteenabled) { _framWriteEnable(true); };
      _framCopyData(copystart, nhp, pastestart);
      for (auto& [name, s] : _scriptMap) { if (s.headerpos > si.headerpos) { s.headerpos = uint32_t(int32_t(s.headerpos) + offset); }; };
      nhp = uint32_t(int32_t(nhp) + offset);
    };
  };

  uint32_t cp = si.headerpos;

  if (!_framwriteenabled) { _framWriteEnable(true); };
    _fram.write8(cp,  uint8_t(si.headersize)); cp++;
    _fram.write8(cp,  si.name.length());       cp++;
    _framWriteStr(cp, si.name);                cp+=si.name.length();
    _fram.write8(cp,  si.creator.length());    cp++;
    _framWriteStr(cp, si.creator);             cp+=si.creator.length();
    _fram.write8(cp,  si.version.length());    cp++;
    _framWriteStr(cp, si.version);             cp+=si.version.length();
    _framWriteU32(cp, si.frampos);             cp+=4;
    _framWriteU16(cp, si.framsize);            cp+=2;
    if (cp >= nhp) { _fram.write8(cp,0); }; // if we're the last scriptinfo, end it off with a 0 to signify the end of headers
  if (!_writewasenabled) { _framWriteEnable(false); };

  return true;
}

bool TCF::_scriptCreate(const String& name, const String& creator, const String& version) {
  if (!_framfound) { return false; };
  if (_doesScriptExist(name)) { return false; };
  if (name.length()    < 1 || name.length()    > ScriptInfo_MaxStrLength) { return false; };
  if (creator.length() < 1 || creator.length() > ScriptInfo_MaxStrLength) { return false; };
  if (version.length() < 1 || version.length() > ScriptInfo_MaxVerLength) { return false; };

  ScriptInfo nsi;
  nsi.headerpos  = 0;
  nsi.headersize = _scriptHeaderSize(name,creator,version);
  nsi.name       = name;
  nsi.creator    = creator;
  nsi.version    = version;
  nsi.frampos    = 0;
  nsi.framsize   = 0;
  
  bool _writewasenabled = _framwriteenabled;
  if (!_framwriteenabled) { _framWriteEnable(true); };
    bool result = _framScriptInfoStore(nsi);
  if (!_writewasenabled) { _framWriteEnable(false); };

  if (!result) { return false; };

  _scriptMap[name] = nsi;
  return true;
}

inline uint32_t TCF::_scriptInfoNextFRAMPosition() {
  if (!_framfound) { return 0; };
  uint32_t cp = FP_SCRIPTINFO_START;
  uint32_t np;
  for (auto& [name, si] : _scriptMap) { np = si.headerpos + si.headersize; if (np > cp) { cp = np; }; };
  return cp;
}

inline uint32_t TCF::_scriptNextFRAMPosition() {
  if (!_framfound) { return 0; };
  uint32_t cp = _framsize-10;
  for (auto& [name, si] : _scriptMap) { if (si.frampos <= cp && si.frampos > FP_USER_START && si.framsize > 0) { cp = si.frampos - uint32_t(si.framsize); }; };
  return cp;
}

inline bool TCF::_framLoadScriptInfo() {
  _scriptMap.clear();
  if (!_framfound) { return false; };

  uint32_t cp = FP_SCRIPTINFO_START;
  ScriptInfo si;

  while (cp < FP_SCRIPTINFO_END) {
    si = _framScriptInfoRead(cp);
    if (si.headerpos == 0) { break; };
    cp+=_scriptHeaderSize(si);
    if (!_doesScriptExist(si.name)) { _scriptMap[si.name] = si; };
  };
  
  return true;
}

std::vector<String> TCF::_framScriptLoadLines(const ScriptInfo& script) {
  std::vector<String> _returnlines;
  if (_framfound && script.frampos > FP_USER_START && script.framsize > 2 && _framReadU16(script.frampos-1) == script.framsize) 
    { _returnlines = _framLoadToStrVector((script.frampos-uint32_t(script.framsize)+1), uint32_t(script.framsize-2)); };
  return _returnlines;
}
bool TCF::_framScriptLoadLinesToEdit(const ScriptInfo& script) {
  _workingscriptloaded = false;
  _workingscriptlindex = 0;
  _workingscript.clear();
  if (!_framfound) { return false; };
  
  _workingscriptloaded = true;
  _workingscript = _framScriptLoadLines(script);
  return true;
}

bool TCF::_framScriptStoreLines(ScriptInfo& si, const std::vector<String>& lines) {
  if (!_framfound) { return false; };

  uint32_t nlp = _scriptNextFRAMPosition();
  if (nlp <= FP_USER_START) { return false; };
  if (si.frampos == 0) { si.frampos = nlp; };

  uint16_t totalsize = 2;
  uint16_t len;
  for (auto& line : lines) { len = uint16_t(line.length()); if (len >= 255) { return false; }; totalsize+=len+1; };

  uint32_t wp = (si.frampos - uint32_t(totalsize)) + 1;
  if (wp < FP_USER_START) { return false; }; 

  si.framsize = totalsize;

  uint32_t nextframpos = nlp;
  for (auto& [name, s] : _scriptMap) { if (s.frampos < si.frampos && s.frampos > nextframpos) { nextframpos = s.frampos; }; };

  bool _writewasenabled = _framwriteenabled;

  if (nextframpos < si.frampos && nextframpos != nlp) {
    uint32_t copystart = nlp;
    int32_t  offset = (int32_t(si.frampos) - int32_t(si.framsize)) - int32_t(nextframpos);
    uint32_t pastestart = uint32_t(int32_t(copystart) + offset);

    if (offset != 0) { 
      if (!_framwriteenabled) { _framWriteEnable(true); };
      _framCopyData(copystart, nextframpos, pastestart);
      for (auto& [name, s] : _scriptMap) { if (s.frampos < si.frampos && s.frampos > FP_USER_START) { s.frampos = uint32_t(int32_t(s.frampos) + offset); _framScriptInfoStore(s); }; };
    };
  };

  if (!_framwriteenabled) { _framWriteEnable(true); };
    bool result = _framStoreStrVector(wp, lines);
    if (!result) { si.frampos = 0; si.framsize = 0; } else { _framWriteU16((si.frampos-1), si.framsize); };
    _framScriptInfoStore(si);
  if (!_writewasenabled) { _framWriteEnable(false); };

  return result;
}

bool TCF::_scriptCopy(const ScriptInfo& script, const String& newname, const String& creator, const String& version) {
  if (script.framsize < 1 || script.frampos < FP_USER_START || _doesScriptExist(newname)) { return false; };

  std::vector<String> linestocopy = _framScriptLoadLines(script);
  if (linestocopy.empty()) { return false; };

  if (!_scriptCreate(newname,creator,version)) { return false; };
  _framScriptStoreLines(_scriptMap[newname], linestocopy);
  return true; // return true at this point even if for some reason the line store fails, so the caller knows at least a new header has been made
}

bool TCF::_scriptDelete(const ScriptInfo& script) {
  if (!_framfound || script.headerpos < 1 || script.headersize < 1) { return false; };
  if (uint32_t(_fram.read8(script.headerpos)) != script.headersize) { return false; };

  uint32_t nhp = _scriptInfoNextFRAMPosition(); // could return a 0 if FRAM is full

  bool _writewasenabled = _framwriteenabled;
  if (!_framwriteenabled) { _framWriteEnable(true); };

  if ((script.headerpos + script.headersize) < nhp && nhp >= FP_SCRIPTINFO_START) { // means we aren't the last scriptinfo
    _framCopyData((script.headerpos + script.headersize), nhp, script.headerpos);
    for (auto& [name, s] : _scriptMap) { if (s.headerpos > script.headerpos) { s.headerpos-=script.headersize; }; };
  }
  else { _fram.write8(script.headerpos,0); };

  if (script.frampos > FP_USER_START && script.framsize > 0) {
    uint32_t nlp = _scriptNextFRAMPosition();
    if ((script.frampos - uint32_t(script.framsize)) > nlp) { // there are script lines before us we need to shift up to take our spot
      _framCopyData(nlp, (script.frampos - uint32_t(script.framsize)), (nlp + uint32_t(script.framsize)));
      for (auto& [name, s] : _scriptMap) { if (s.frampos < script.frampos) { s.frampos+=uint32_t(script.framsize); }; };
    };
  };

  if (!_writewasenabled) { _framWriteEnable(false); };
  return true;
}

bool TCF::_framScriptRun(const ScriptInfo& script) {
  if (!_framfound || script.frampos == 0 || script.framsize == 0) { return false; };
  std::vector<String> lines = _framScriptLoadLines(script);
  if (lines.empty()) { return false; };
  return runScript(lines);
}
bool TCF::_scriptInfoPointerSet(const String& script) { _workingscriptinfo = nullptr; _workingscriptloaded = false; _workingscriptlindex = 0; _workingscript.clear(); if (!_doesScriptExist(script)) { return false; }; _workingscriptinfo = &_scriptMap[script]; return true; }




inline bool TCF::_doesLibraryExist(const String& lib) { return (_libMap.find(lib) != _libMap.end()); }
inline bool TCF::_framUpdateLibraries() {
  if (!_framfound) { return false; };
  if (_libMap.empty()) { return false; };

  std::map<String, FWLibrary> framLibMap;

  FWLibrary flib;
  uint32_t cpos = FP_LIBRARIES_START;
  uint8_t strlen;
  while (cpos <= FP_LIBRARIES_END) {
    strlen = _fram.read8(cpos); cpos++;
    if (strlen == 0) { break; };
    flib.name = _framReadStr(cpos, strlen); cpos+=strlen;
    flib.version = new TSoftwareVersion(_fram.read8(cpos), _fram.read8(cpos+1), _fram.read8(cpos+2)); cpos+=3;
    framLibMap[flib.name] = flib;
  };

  for (auto& [name, flib] : framLibMap) {
    if (!_doesLibraryExist(name)) { _libMap[name].status = ItemExistence::Deleted; continue; }; // add the library to liblist but with a deleted status so that it can be reported on
    FWLibrary& clib = _libMap[name];
    if (clib.version->getMajor() != flib.version->getMajor() || clib.version->getMinor() != flib.version->getMinor() || clib.version->getPatch() != flib.version->getPatch()) {
      clib.status = ItemExistence::Updated;
      continue;
    };
    clib.status = ItemExistence::Unchanged;
  };

  for (auto& [name, flib] : framLibMap) { delete flib.version; }; // cleanup all the new TSoftwareVersion junk you did earlier less you leak out your memory holes

  for (auto& [name, lib] : _libMap) { if (lib.status != ItemExistence::Unchanged) { _framSaveLibraries(); break; }; };

  return true;
}
inline bool TCF::_framSaveLibraries() {
  if (!_framfound) { return false; };
  if (_libMap.empty()) { return false; };

  _fram.writeEnable(true);
    uint32_t cpos = FP_LIBRARIES_START;
    for (auto& [name, lib] : _libMap) {
      if (lib.status == ItemExistence::Deleted) { continue; };
      _fram.write8(cpos, name.length());           cpos++;
      _framWriteStr(cpos, name);                   cpos+=name.length();
      _fram.write8(cpos, lib.version->getMajor()); cpos++;
      _fram.write8(cpos, lib.version->getMinor()); cpos++;
      _fram.write8(cpos, lib.version->getPatch()); cpos++;
    };
    _fram.write8(cpos, 0);
    // _framZeroFill(cpos, FP_LIBRARIES_END); // you could 0 it all out, but that's wasteful, cuz the way we read we would just stop loading when we see a 0 for name len like we do in the previous statement
  _fram.writeEnable(false);

  return true;
}

bool TCF::_framSaveThreads() {
  _fixBadThreads();
  _framWriteEnable(true);
  uint32_t ct = 0;
    for (auto& [path, thrd] : _thrd) {
      if (thrd.parent == DEFAULT_THREAD_PARENT) { continue; };
      _framWriteU32((FP_FWT_INTERVALS + (ct * 4)), thrd.t.getInterval());
      _fram.write8((FP_FWT_PAUSED + ct), uint8_t(thrd.t.getPaused()));
      ct+=1;
    };
  _framWriteEnable(false);
  _framthreadsaved = true;
  return true;
}

bool TCF::_framLoadThreads() {
  uint32_t ct = 0;
  for (auto& [path, thrd] : _thrd) {
    thrd.t.setInterval(_framReadU32(FP_FWT_INTERVALS + (ct * 4)));
    thrd.t.setPaused(bool(_fram.read8(FP_FWT_PAUSED + ct)));
    ct+=1;
  };
  _framthreadsaved = true;
  _fixBadThreads();
  return true;
}

int32_t TCF::_framReadBack(uint32_t addr, int32_t datar) {
  int32_t checkr = !datar;
  int32_t wrapCheck, backup;
  _fram.read(addr, (uint8_t*)&backup, sizeof(int32_t));
  _framWriteEnable(true);
    _fram.write(addr, (uint8_t*)&datar, sizeof(int32_t));
  _framWriteEnable(false);
  _fram.read(addr, (uint8_t*)&checkr, sizeof(int32_t));
  _fram.read(0, (uint8_t*)&wrapCheck, sizeof(int32_t));
  _framWriteEnable(true);
    _fram.write(addr, (uint8_t*)&backup, sizeof(int32_t));
  _framWriteEnable(false);
  
  if (wrapCheck==checkr) { checkr = 0; }; // Check for warparound, address 0 will work anyway
  return checkr;
}


bool     TCF::_framWriteEnable(bool enable)                   { _fram.writeEnable(enable); _framwriteenabled = enable; return true; }
bool     TCF::_framZeroFill(uint32_t start, uint32_t end)     { if (!_framfound || start > end) { return false; }; uint8_t buf[64] = {0}; uint32_t len; while (start <= end) { len = min(64, end - start + 1); _fram.write(start, buf, len); start += len; }; return true; }
double   TCF::_framReadDBL (uint32_t addr)                    { double   val; _fram.read(addr, (uint8_t*)&val, sizeof(double));   return val; }
int16_t  TCF::_framReadI16 (uint32_t addr)                    { int16_t  val; _fram.read(addr, (uint8_t*)&val, sizeof(int16_t));  return val; }
uint16_t TCF::_framReadU16 (uint32_t addr)                    { uint16_t val; _fram.read(addr, (uint8_t*)&val, sizeof(uint16_t)); return val; }
int32_t  TCF::_framReadI32 (uint32_t addr)                    { int32_t  val; _fram.read(addr, (uint8_t*)&val, sizeof(int32_t));  return val; }
uint32_t TCF::_framReadU32 (uint32_t addr)                    { uint32_t val; _fram.read(addr, (uint8_t*)&val, sizeof(uint32_t)); return val; }
String   TCF::_framReadStr (uint32_t addr, uint8_t  len)      { char buf[len + 1]; _fram.read(addr, (uint8_t*)buf, len); buf[len] = '\0'; return String(buf); }
bool     TCF::_framWriteDBL(uint32_t addr, double   val)      { return _fram.write(addr, (const uint8_t*)&val, sizeof(double)); }
bool     TCF::_framWriteI16(uint32_t addr, int16_t  val)      { return _fram.write(addr, (const uint8_t*)&val, sizeof(int16_t)); }
bool     TCF::_framWriteU16(uint32_t addr, uint16_t val)      { return _fram.write(addr, (const uint8_t*)&val, sizeof(uint16_t)); }
bool     TCF::_framWriteI32(uint32_t addr, int32_t  val)      { return _fram.write(addr, (const uint8_t*)&val, sizeof(int32_t)); }
bool     TCF::_framWriteU32(uint32_t addr, uint32_t val)      { return _fram.write(addr, (const uint8_t*)&val, sizeof(uint32_t)); }
bool     TCF::_framWriteStr(uint32_t addr, const String& val) { return _fram.write(addr, (const uint8_t*)val.c_str(), val.length()); }
bool     TCF::_framCopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart) {
  if (copyend <= copystart || pastestart == copystart) { return false; };
  bool fronttoback = (pastestart < copystart);
  for (uint32_t cp = (fronttoback ? copystart : copyend); (fronttoback ? (cp <= copyend) : (cp >= copystart)); (fronttoback ? cp++ : cp--)) { _fram.write8(pastestart + (cp - copystart), _fram.read8(cp)); };
  return true;
}
bool TCF::_framStoreStrVector(const uint32_t& frampos, const std::vector<String>& sv) {
  if (!_framfound || frampos == 0 || sv.size() == 0) { return false; };
  for (auto& line : sv) { if (line.length() >= 255) { return false; }; };

  uint32_t cp = frampos;
  uint32_t len;

  for (auto& line : sv) {
    len = line.length();
    _fram.write8(cp, uint8_t(len)); cp++;
    _framWriteStr(cp, line); cp+=len;
  };

  return true;
}
std::vector<String> TCF::_framLoadToStrVector(const uint32_t& frampos, const uint32_t& size) {
  std::vector<String> returnlines;
  if (!_framfound || frampos == 0 || size == 0) { return returnlines; };

  uint32_t cp = frampos;
  uint32_t ep = frampos + size;
  uint32_t len;

  while (cp < ep) {
    len = uint32_t(_fram.read8(cp));
    if (len == 0 || cp+len > ep) { returnlines.clear(); return returnlines; }; // this shouldn't be happening and if it does, the data has been corrupted, so we dont wanna return anything at all cuz it might all be bad or incomplete
    cp++; returnlines.push_back(_framReadStr(cp,len)); cp+=len;
  };

  return returnlines;
}


#ifdef TPC_HW_FRAM2
  bool    TCF::_fram2WriteEnable(bool enable)               { _fram2.writeEnable(enable); _fram2writeenabled = enable; return true; }
  bool    TCF::_fram2ZeroFill(uint32_t start, uint32_t end) { if (!_fram2found || start > end) { return false; }; uint8_t buf[64] = {0}; uint32_t len; while (start <= end) { len = min(64, end - start + 1); _fram2.write(start, buf, len); start += len; }; return true; }
  int32_t TCF::_fram2ReadBack(uint32_t addr, int32_t datar) {
    int32_t checkr = !datar;
    int32_t wrapCheck, backup;
    _fram2.read(addr, (uint8_t*)&backup, sizeof(int32_t));
    _fram2WriteEnable(true);
      _fram2.write(addr, (uint8_t*)&datar, sizeof(int32_t));
    _fram2WriteEnable(false);
    _fram2.read(addr, (uint8_t*)&checkr, sizeof(int32_t));
    _fram2.read(0, (uint8_t*)&wrapCheck, sizeof(int32_t));
    _fram2WriteEnable(true);
      _fram2.write(addr, (uint8_t*)&backup, sizeof(int32_t));
    _fram2WriteEnable(false);
    
    if (wrapCheck==checkr) { checkr = 0; }; // Check for warparound, address 0 will work anyway
    return checkr;
  }

  double   TCF::_fram2ReadDBL (uint32_t addr)                    { double   val; _fram2.read(addr, (uint8_t*)&val, sizeof(double));   return val; }
  int16_t  TCF::_fram2ReadI16 (uint32_t addr)                    { int16_t  val; _fram2.read(addr, (uint8_t*)&val, sizeof(int16_t));  return val; }
  uint16_t TCF::_fram2ReadU16 (uint32_t addr)                    { uint16_t val; _fram2.read(addr, (uint8_t*)&val, sizeof(uint16_t)); return val; }
  int32_t  TCF::_fram2ReadI32 (uint32_t addr)                    { int32_t  val; _fram2.read(addr, (uint8_t*)&val, sizeof(int32_t));  return val; }
  uint32_t TCF::_fram2ReadU32 (uint32_t addr)                    { uint32_t val; _fram2.read(addr, (uint8_t*)&val, sizeof(uint32_t)); return val; }
  String   TCF::_fram2ReadStr (uint32_t addr, uint8_t  len)      { char buf[len + 1]; _fram2.read(addr, (uint8_t*)buf, len); buf[len] = '\0'; return String(buf); }
  bool     TCF::_fram2WriteDBL(uint32_t addr, double   val)      { return _fram2.write(addr, (const uint8_t*)&val, sizeof(double)); }
  bool     TCF::_fram2WriteI16(uint32_t addr, int16_t  val)      { return _fram2.write(addr, (const uint8_t*)&val, sizeof(int16_t)); }
  bool     TCF::_fram2WriteU16(uint32_t addr, uint16_t val)      { return _fram2.write(addr, (const uint8_t*)&val, sizeof(uint16_t)); }
  bool     TCF::_fram2WriteI32(uint32_t addr, int32_t  val)      { return _fram2.write(addr, (const uint8_t*)&val, sizeof(int32_t)); }
  bool     TCF::_fram2WriteU32(uint32_t addr, uint32_t val)      { return _fram2.write(addr, (const uint8_t*)&val, sizeof(uint32_t)); }
  bool     TCF::_fram2WriteStr(uint32_t addr, const String& val) { return _fram2.write(addr, (const uint8_t*)val.c_str(), val.length()); }
  bool     TCF::_fram2CopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart) {
    if (copyend <= copystart || pastestart == copystart) { return false; };
    bool fronttoback = (pastestart < copystart);
    for (uint32_t cp = (fronttoback ? copystart : copyend); (fronttoback ? (cp <= copyend) : (cp >= copystart)); (fronttoback ? cp++ : cp--)) { _fram2.write8(pastestart + (cp - copystart), _fram2.read8(cp)); };
    return true;
  }
#endif

uint8_t  TCF::framVersion()                                  { return FRAM_FW_VERSION; }
bool     TCF::framFound()                                    { return _framfound; }
uint32_t TCF::framSize()                                     { return _framfound ? _framsize : 0; }
bool     TCF::framWriteEnable(bool enable)                   { if (!_framfound) { return false; }; return _framWriteEnable(enable); }
uint8_t  TCF::framReadU8  (uint32_t addr)                    { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return 0; };     return _fram.read8(addr); }
double   TCF::framReadDBL (uint32_t addr)                    { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return 0; };     return _framReadDBL(addr); }
int16_t  TCF::framReadI16 (uint32_t addr)                    { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return 0; };     return _framReadI16(addr); }
uint16_t TCF::framReadU16 (uint32_t addr)                    { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return 0; };     return _framReadU16(addr); }
int32_t  TCF::framReadI32 (uint32_t addr)                    { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return 0; };     return _framReadI32(addr); }
uint32_t TCF::framReadU32 (uint32_t addr)                    { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return 0; };     return _framReadU32(addr); }
String   TCF::framReadStr (uint32_t addr, uint8_t  len)      { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return ""; };    return _framReadStr(addr, len); }
bool     TCF::framWriteU8 (uint32_t addr, uint8_t  val)      { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return false; }; return _fram.write8(addr, val); }
bool     TCF::framWriteDBL(uint32_t addr, double   val)      { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return false; }; return _framWriteDBL(addr, val); }
bool     TCF::framWriteI16(uint32_t addr, int16_t  val)      { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return false; }; return _framWriteI16(addr, val); }
bool     TCF::framWriteU16(uint32_t addr, uint16_t val)      { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return false; }; return _framWriteU16(addr, val); }
bool     TCF::framWriteI32(uint32_t addr, int32_t  val)      { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return false; }; return _framWriteI32(addr, val); }
bool     TCF::framWriteU32(uint32_t addr, uint32_t val)      { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return false; }; return _framWriteU32(addr, val); }
bool     TCF::framWriteStr(uint32_t addr, const String& val) { if (!_framfound || (_commandlevel != CommandLevel::Developer && addr < FRAMLEN_TCF)) { return false; }; return _framWriteStr(addr, val); }
bool     TCF::framCopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart) 
  { if (!_framfound || (_commandlevel != CommandLevel::Developer && (copystart < FRAMLEN_TCF || copyend < FRAMLEN_TCF || pastestart < FRAMLEN_TCF))) { return false; }; return _framCopyData(copystart, copyend, pastestart); }


#ifdef TPC_HW_FRAM2
  uint8_t  TCF::fram2Version()                                  { return FRAM2_FW_VERSION; }
  bool     TCF::fram2Found()                                    { return _fram2found; }
  uint32_t TCF::fram2Size()                                     { return _fram2found ? _fram2size : 0; }
  bool     TCF::fram2WriteEnable(bool enable)                   { if (!_fram2found) { return false; }; return _fram2WriteEnable(enable); }
  uint8_t  TCF::fram2ReadU8  (uint32_t addr)                    { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return 0; };     return _fram2.read8(addr); }
  double   TCF::fram2ReadDBL (uint32_t addr)                    { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return 0; };     return _fram2ReadDBL(addr); }
  int16_t  TCF::fram2ReadI16 (uint32_t addr)                    { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return 0; };     return _fram2ReadI16(addr); }
  uint16_t TCF::fram2ReadU16 (uint32_t addr)                    { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return 0; };     return _fram2ReadU16(addr); }
  int32_t  TCF::fram2ReadI32 (uint32_t addr)                    { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return 0; };     return _fram2ReadI32(addr); }
  uint32_t TCF::fram2ReadU32 (uint32_t addr)                    { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return 0; };     return _fram2ReadU32(addr); }
  String   TCF::fram2ReadStr (uint32_t addr, uint8_t  len)      { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return ""; };    return _fram2ReadStr(addr, len); }
  bool     TCF::fram2WriteU8 (uint32_t addr, uint8_t  val)      { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return false; }; return _fram2.write8(addr, val); }
  bool     TCF::fram2WriteDBL(uint32_t addr, double   val)      { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return false; }; return _fram2WriteDBL(addr, val); }
  bool     TCF::fram2WriteI16(uint32_t addr, int16_t  val)      { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return false; }; return _fram2WriteI16(addr, val); }
  bool     TCF::fram2WriteU16(uint32_t addr, uint16_t val)      { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return false; }; return _fram2WriteU16(addr, val); }
  bool     TCF::fram2WriteI32(uint32_t addr, int32_t  val)      { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return false; }; return _fram2WriteI32(addr, val); }
  bool     TCF::fram2WriteU32(uint32_t addr, uint32_t val)      { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return false; }; return _fram2WriteU32(addr, val); }
  bool     TCF::fram2WriteStr(uint32_t addr, const String& val) { if (!_fram2found || (_commandlevel != CommandLevel::Developer && addr < FRAM2LEN_TCF)) { return false; }; return _fram2WriteStr(addr, val); }
  bool     TCF::fram2CopyData(uint32_t copystart, uint32_t copyend, uint32_t pastestart) 
    { if (!_fram2found || (_commandlevel != CommandLevel::Developer && (copystart < FRAM2LEN_TCF || copyend < FRAM2LEN_TCF || pastestart < FRAM2LEN_TCF))) { return false; }; return _fram2CopyData(copystart, copyend, pastestart); }
#endif





#ifdef TPC_HW_SD
  TCF_SD_Struct* TCF::_sdGet(uint8_t c) {
    if (c == 0) { return &_sd1; };
    #ifdef TPC_HW_SD2
      if (c == 1) { return &_sd2; };
    #endif
    return nullptr;
  }
  bool     TCF::sdFound(uint8_t c)     { TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; }; return sd->found; }
  bool     TCF::sdConnected(uint8_t c) { TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; }; return sd->found ? sd->connected : false; }
  uint8_t  TCF::sdSpeed(uint8_t c)     { TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return 0; };     return sd->found ? sd->speed     : 0; }
  uint32_t TCF::sdSize(uint8_t c)      { TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return 0; };     return sd->found ? sd->size      : 0; }
  bool     TCF::sdInit(uint8_t c) {
    TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; };    
    sd->loadedpath = "";
    sd->size = 0;
    sd->connected = false;
    if (!sd->found) { return false; };
    for (sd->speed = 50; sd->speed > 0; sd->speed--) { 
      sd->connected = sd->card.begin(SdSpiConfig(sd->cspin, SHARED_SPI, SD_SCK_MHZ(sd->speed))); 
      if (sd->connected) {
        if (sd->card.card() && sd->card.card()->readCSD(&sd->csd)) { sd->size = 0.000512 * sd->csd.capacity(); };
        if (sd->size > 0) { break; };
        sd->connected = false;
      }; 
    };
    beeper.chime(sd->connected ? CHIME_CONFIRM : CHIME_DENY);
    return sd->connected;
  }
  bool TCF::sdEnd(uint8_t c) { return false; }
  bool TCF::sdFormat(uint8_t c) {
    return false;
    // if (!_sd1.connected) { return false; };
    // SdCard* card = _sd1.card.card(); if (!card || !card->begin(SdSpiConfig(TPC_HW_SD1_CSPIN, SHARED_SPI, SD_SCK_MHZ(_sd1.speed)))) { return false; };
    // FsFormatter formatter; if (!formatter.format(*card)) { return false; };
    // return sdInit();
  }
  bool TCF::sdRename(uint8_t c, const String& path, const String& newpath) { TCF_SD_Struct* sd = _sdGet(c); return !sd ? false : (!sd->connected ? false : sd->card.rename(path.c_str(), newpath.c_str())); }
  bool TCF::sdMove(uint8_t c, const String& path, const String& newpath) {
    TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; };
    if (!sd->connected) { return false; };
    return sd->card.rename(path.c_str(), newpath.c_str());
  }
  bool TCF::sdCopy(uint8_t c, const String& path, const String& newpath) {
    TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; };
    if (!sd->connected) { return false; };
    
    FsFile fin  = sd->card.open(path.c_str(), O_RDONLY);                       if (!fin)  { return false; };
    FsFile fout = sd->card.open(newpath.c_str(), O_CREAT | O_TRUNC | O_WRITE); if (!fout) { fin.close(); return false; };

    uint8_t buf[256]; int n = 0;
    while ((n = fin.read(buf, sizeof(buf))) > 0) { if (fout.write(buf, n) != n) { fin.close(); fout.close(); return false; }; };

    fin.close(); fout.close();
    return true;
  }
  bool TCF::sdDelete(uint8_t c, const String& path) {
    TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; };
    if (!sd->connected) { return false; };
    if (sd->card.remove(path.c_str())) { return true; };
    if (sd->card.rmdir(path.c_str()))  { return true; };
    return false;
  }
  bool TCF::sdFolderExists(uint8_t c, const String& path) { 
    TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; };    
    FsFile dir = sd->card.open(path.c_str());
    if (!dir) { return false; };
    bool ok = dir.isDirectory();
    dir.close();
    return ok;
  }
  bool TCF::sdLoadPathItems(uint8_t c, const String& path) { 
    TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return false; };
    sd->loadedpath = ""; sd->pathitems.clear();
    if (!sd->connected || !sdFolderExists(c, path)) { return false; }; 
    sd->pathitems = sdPathItems(c, path); sd->loadedpath = path; 
    return true; 
  }
  std::vector<SDFileInfo> TCF::sdLoadedPathItems(uint8_t c) { TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return std::vector<SDFileInfo>(); }; return sd->pathitems; }
  std::vector<SDFileInfo> TCF::sdPathItems(uint8_t c, const String& path) {
    std::vector<SDFileInfo> entries;
    TCF_SD_Struct* sd = _sdGet(c); if (!sd) { return entries; };

    FsFile dir = sd->card.open(path.c_str());
    if (!dir) { return entries; };
    if (!dir.isDirectory()) { dir.close(); return entries; };

    FsFile file;
    while (file.openNext(&dir, O_RDONLY)) {
      SDFileInfo info;

      char nameBuffer[128];
      file.getName(nameBuffer, sizeof(nameBuffer));
      info.name = String(nameBuffer);

      info.size = file.fileSize();
      info.isDirectory = file.isDir();

      uint16_t cdate, ctime, mdate, mtime;
      if (file.getCreateDateTime(&cdate, &ctime)) { info.created.setFromFatDateTime(cdate, ctime); } else { info.created.reset(); };
      if (file.getModifyDateTime(&mdate, &mtime)) { info.modified.setFromFatDateTime(mdate, mtime); } else { info.modified.reset(); };

      entries.push_back(info);
      file.close();
    };
    dir.close();
    return entries;
  }
#endif




bool    TCF::getRTCFound()       { return _rtcfound; }
bool    TCF::getRTCLostPower()   { return (_rtcfound && _rtclostpower); }
double  TCF::getRTCTemperature() { return _rtcfound ? _rtctemp : 0; }




bool   TCF::setSeaLevelinHg(double sealevelinhg) { if (sealevelinhg < 28 || sealevelinhg > 31) { return false; }; _sealevelinhg = sealevelinhg; return true; }
double TCF::getSeaLevelinHg()                    { return _sealevelinhg; }

bool    TCF::getBMEFound()                          { return _bmefound; }
double  TCF::getBMETemperature()                    { return _bmefound ? _bmetemp  : 0; }
double  TCF::getBMETemperatureOffset()              { return _bmetempoffset; }
bool    TCF::setBMETemperatureOffset(double offset) { if (offset < -20 || offset > 20) { return false; }; _bmetempoffset = offset; _framprefssaved = false; return true; }
double  TCF::getBMEHumidity()                       { return _bmefound ? _bmehumid : 0; }
double  TCF::getBMEHumidityOffset()                 { return _bmehumidoffset; }
bool    TCF::setBMEHumidityOffset(double offset)    { if (offset < -20 || offset > 20) { return false; }; _bmehumidoffset = offset; _framprefssaved = false; return true; }
double  TCF::getBMEhPa()                            { return _bmefound ? _bmehpa : 0; }
double  TCF::getBMEhPaOffset()                      { return _bmehpaoffset; }
bool    TCF::setBMEhPaOffset(double offset)         { if (offset < -20 || offset > 20) { return false; }; _bmehpaoffset = offset; _framprefssaved = false; return true; }
int16_t TCF::getBMEAltitude()                       { return _bmefound ? _bmealtitude : 0; }
double  TCF::getBMEinHg()                           { return _bmefound ? _bmeinhg : 0; }

#ifdef TPC_HW_BMP3XX
  bool    TCF::getBMPFound()                          { return _bmpfound; }
  double  TCF::getBMPTemperature()                    { return _bmpfound ? _bmptemp : 0; }
  double  TCF::getBMPTemperatureOffset()              { return _bmptempoffset; }
  bool    TCF::setBMPTemperatureOffset(double offset) { if (offset < -20 || offset > 20) { return false; }; _bmptempoffset = offset; _framprefssaved = false; return true; }
  double  TCF::getBMPhPa()                            { return _bmpfound ? _bmphpa : 0; }
  double  TCF::getBMPhPaOffset()                      { return _bmphpaoffset; }
  bool    TCF::setBMPhPaOffset(double offset)         { if (offset < -20 || offset > 20) { return false; }; _bmphpaoffset = offset; _framprefssaved = false; return true; }
  int16_t TCF::getBMPAltitude()                       { return _bmpfound ? _bmpaltitude : 0; }
  double  TCF::getBMPinHg()                           { return _bmpfound ? _bmpinhg : 0; }
#endif



#ifdef TPC_HW_CCS811
  bool     TCF::getCCSFound() { return _ccsfound; }
  uint16_t TCF::getCO2()      { return _ccsfound ? _co2 : 0; }
  uint16_t TCF::getTOC()      { return _ccsfound ? _voc : 0; }
#endif


#ifdef TPC_HW_ICM20948
  bool TCF::getICMFound()      { return _icmfound; }
  bool TCF::isMagCalibrating() { return (_icmfound && _magcalibrate); }
  bool TCF::enableMagCalibration(bool enable) { 
    if (!_icmfound) { return false; }; 
    if (enable) { _magResetCalibration(); } else if (_magcalibrate) { _magsaved = false; };
    _magcalibrate = enable; 
    return true; 
  }
  bool     TCF::getGyroAutoCalibrate()            { return _gyroautocalibrate; }
  bool     TCF::setGyroAutoCalibrate(bool enable) { _gyroautocalibrate = enable; return true; }
  uint32_t TCF::getGyroLastCalibrate()            { return _gyrolastcalibration; }
  bool     TCF::isGyroCalibrated()                { return _gyroiscalibrated; }
  double   TCF::getMPS2(uint8_t xyz)              { if (!_icmfound || xyz > 2) { return 0; }; return _acclxyz[xyz]; }
  double   TCF::getGForce(uint8_t xyz)            { if (!_icmfound || xyz > 2) { return 0; }; return _gforcexyz[xyz]; }
  double   TCF::getRoll()                         { if (!_icmfound) { return 0; }; return _roll; }
  double   TCF::getRollOffset()                   { return _rolloffset; }
  bool     TCF::setRollOffset(double offset)      { if (offset < -20 || offset > 20) { return false; }; _rolloffset = offset; _framprefssaved = false; return true; }
  double   TCF::getPitch()                        { if (!_icmfound) { return 0; }; return _pitch; }
  double   TCF::getPitchOffset()                  { return _pitchoffset; }
  bool     TCF::setPitchOffset(double offset)     { if (offset < -20 || offset > 20) { return false; }; _pitchoffset = offset; _framprefssaved = false; return true; }
  double   TCF::getHeading()                      { if (!_icmfound) { return 0; }; return _heading; }
  double   TCF::getHeadingOffset()                { return _headingoffset; }
  bool     TCF::setHeadingOffset(double offset)   { if (offset < -20 || offset > 20) { return false; }; _headingoffset = offset; _framprefssaved = false; return true; }
  String   TCF::getHeadingStr(bool shorthand)     {
    if      (_heading >= 60  && _heading <= 120) { return shorthand ? "E " : "East"; }
    else if (_heading >= 150 && _heading <= 210) { return shorthand ? "S " : "South"; }
    else if (_heading >= 240 && _heading <= 300) { return shorthand ? "W " : "West"; }
    else if (_heading >  30  && _heading <  60)  { return shorthand ? "NE" : "North East"; }
    else if (_heading >  120 && _heading <  150) { return shorthand ? "SE" : "South East"; }
    else if (_heading >  210 && _heading <  240) { return shorthand ? "SW" : "South West"; }
    else if (_heading >  300 && _heading <  330) { return shorthand ? "NW" : "North West"; };
    return shorthand ? "N " : "North";
  }
#endif


//

      
#ifdef TPC_HW_VCNL4040
  bool   TCF::getVCNLFound()                    { return _vcnlfound; }
  double TCF::getVCNLLight()                    { return _vcnlfound ? _vcnllight : 0; }
  double TCF::getVCNLLightOffset()              { return _vcnllightoffset; }
  bool   TCF::setVCNLLightOffset(double offset) { if (offset < -20 || offset > 20) { return false; }; _vcnllightoffset = offset; return true; }
  double TCF::getProximity()                    { return _vcnlfound ? _prox : 0; }
  double TCF::getProximityOffset()              { return _proxoffset; }
  bool   TCF::setProximityOffset(double offset) { if (offset < -20 || offset > 20) { return false; }; _proxoffset = offset; return true; }
#endif

#ifdef TPC_HW_VEML7700
  bool   TCF::getVEMLFound() { return _vemlfound; }
  double TCF::getLUX()       { return _vemlfound ? _lux : 0; }
#endif


#ifdef TPC_HW_CANBUS
  bool TCF::_canBegin() {
    if (_canfound && _canconnected) { return true; };
    _canconnected = false;
    CanBitRate sp = TPC_HW_CANBUS_SPEED == 125000 ? CanBitRate::BR_125k : 
                    TPC_HW_CANBUS_SPEED == 250000 ? CanBitRate::BR_250k :
                    TPC_HW_CANBUS_SPEED == 500000 ? CanBitRate::BR_500k : CanBitRate::BR_1000k;
    if (!CAN.begin(sp)) { _canfound = false; return false; };
    _canfound = true;
    return true;
  }

  bool TCF::canFound()     { return _canfound; }
  bool TCF::canConnected() { return _canconnected; }

  bool TCF::canFilterExists(const uint32_t& msgid) { return (std::find(_canfilterids.begin(), _canfilterids.end(), msgid) != _canfilterids.end()); }
  bool TCF::canFilterAdd(const uint32_t& id) { if (_canfilterids.size() >= CANBUS_FILTER_MAX) { return false; }; if (!canFilterExists(id)) { _canfilterids.push_back(id); }; _framcansaved = false; return true; }

  bool TCF::canFilterRemove(const uint32_t& id) { 
    auto cfi = std::find(_canfilterids.begin(), _canfilterids.end(), id);
    if (cfi != _canfilterids.end()) { _canfilterids.erase(cfi); };
    _framcansaved = false; return true;
  }
  bool TCF::canFiltersClear() { _canfilterids.clear(); _framcansaved = false; return true; }

  bool TCF::canGetData(const uint32_t& id, uint8_t* buf, uint8_t* len) {
    auto it = _candata.find(id);
    if (it == _candata.end()) { return false; };
    std::copy(it->second.begin(), it->second.end(), buf);
    *len = it->second.size();
    return true;
  }

  bool TCF::_canFiltersSave() {
    if (!_framfound) { return false; };
    uint32_t cp = FP_CAN_FILTER_START;
      framWriteEnable(true);
        _fram.write8(FP_CAN_FILTER_METH, static_cast<uint8_t>(_canfiltermeth));
        for (auto& cfi : _canfilterids) { _framWriteU32(cp, cfi); cp+=4; if (cp >= FP_CAN_FILTER_END) { break; }; };
        if (cp < FP_CAN_FILTER_END) { _framWriteU32(cp, 0); };
      framWriteEnable(false);
    _framcansaved = true; return true;
  }

  bool TCF::_canFiltersLoad() {
    if (!_framfound) { return false; };
      _canfiltermeth = static_cast<FMeth>(_fram.read8(FP_CAN_FILTER_METH));
      _canfilterids.clear();
      uint32_t cv; for (uint32_t cp = FP_CAN_FILTER_START; cp < FP_CAN_FILTER_END; cp+=4) { cv = _framReadU32(cp); if (cv == 0) { break; }; _canfilterids.push_back(cv); };
    _framcansaved = true; return true;
  }
#endif







bool TCF::getWiFiEnabled() { return _wifienabled; }
bool TCF::setWiFiEnabled(bool enable) { 
  if (enable) {
    if (WiFi.status() == WL_NO_MODULE) { return false; };
    _wifienabled = true;
    return true;
  };
  if (_wifienabled) { WiFi.disconnect(); };
  _wifienabled = false; 
  return true;
}
bool    TCF::getAutoWiFiEnabled()            { return _autowifienabled; }
bool    TCF::setAutoWiFiEnabled(bool enable) { _autowifienabled = enable; return true; }
uint8_t TCF::getWiFiStatus()                 { return !_wifienabled ? WL_DISCONNECTED : WiFi.status(); }
long    TCF::getWiFiSignal()                 { return (WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0); }


  

bool TCF::getBluetoothEnabled() { return _btenabled; }
bool TCF::enableBluetooth() {
  _btconnected = false;
  if (!_btenabled) { if (!BLE.begin()) { return false; }; };
  
  _btenabled = true;
  BLE.setDeviceName("TCF Device");
  BLE.setLocalName("TCF Device");
  BLE.advertise();
  _central = BLE.central();
}
bool TCF::disableBluetooth() {
  if (_btenabled) { BLE.end(); };
  _btenabled = false;
  _btconnected = false;
  return true;
}
bool TCF::getBluetoothConnected() { return _btconnected; }









TCF_AppContainer* TCF::_createSysContainer(const String& name) {
  for (auto& sys : _sysContainers) { if (sys && sys->getName() == name) { return sys.get(); }; };
  _sysContainers.push_back(std::make_unique<TCF_AppContainer>());

  TCF_AppContainer* newSys = _sysContainers.back().get();
  newSys->setTCFInstance(this);
  newSys->setName(name);
  newSys->setSysApp(true);
  
  return newSys;
}


inline bool TCF::_doesAppExist(String app) { return (_appHeaders.find(app) != _appHeaders.end()); }
TCF_AppContainer* TCF::_initApp(const String& name) {
  if (!_doesAppExist(name)) { return nullptr; };

  for (auto& app : _appContainers) { if (app && app->getName() == name) { return app.get(); }; };

  _appContainers.push_back(std::make_unique<TCF_AppContainer>());
  _appHeaders[name].isLoaded = true;

  TCF_AppContainer* newApp = _appContainers.back().get();
  newApp->setTCFInstance(this);
  newApp->setName(name);

  if (_appHeaders[name].frampos == 0) {
    if      (name == BIA_LOCK) { _loadLockApp(); }
    else if (name == BIA_HOME) { _loadHomeApp(); }
    else                       { _loadBuiltInApp(name); };
  }
  else {
    // ** This is where you would load an app from either fram or an sd card or something
  };

  return newApp;
}


bool TCF::closeApp(const String& appname) { for (auto it = _appContainers.begin(); it != _appContainers.end(); ++it) { if ((*it)->getName() == appname) { _appContainers.erase(it); return true; }; }; return false; }




bool TCF::createDisplayObject(const String& containerpath, const String& containername, const String& newname, DOType type) {
  if (type == DOType::AppContainer) {return false; };

  if (!_setWorkingDisplayObject(containerpath, containername)) { return false; };
  if (_workingwithdobj->getType() != DOType::AppContainer && _workingwithdobj->getType() != DOType::Container) { return false; };

  TCF_Container* container = static_cast<TCF_Container*>(_workingwithdobj);
  if (!container) { return false; };

  if (container->getChildContainer(newname) || container->getDisplayObject(newname)) { return false; };

  if (type == DOType::Container)   { auto newo = std::make_unique<TCF_Container>();   newo->setName(newname); return container->addChildContainer(std::move(newo)); };
  if (type == DOType::Label)       { auto newo = std::make_unique<TCF_Label>();       newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  if (type == DOType::HLine)       { auto newo = std::make_unique<TCF_HLine>();       newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  if (type == DOType::Button)      { auto newo = std::make_unique<TCF_Button>();      newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  if (type == DOType::CheckBox)    { auto newo = std::make_unique<TCF_CheckBox>();    newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  if (type == DOType::Toggle)      { auto newo = std::make_unique<TCF_Toggle>();      newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  // if (type == DOType::TextBox)     { auto newo = std::make_unique<TCF_TextBox>();     newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  // if (type == DOType::ComboBox)    { auto newo = std::make_unique<TCF_ComboBox>();    newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  // if (type == DOType::TabStrip)    { auto newo = std::make_unique<TCF_TabStrip>();    newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  // if (type == DOType::SpinButton)  { auto newo = std::make_unique<TCF_SpinButton>();  newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  // if (type == DOType::ProgressBar) { auto newo = std::make_unique<TCF_ProgressBar>(); newo->setName(newname); return container->addDisplayObject(std::move(newo)); };
  // if (type == DOType::ListView)    { auto newo = std::make_unique<TCF_ListView>();    newo->setName(newname); return container->addDisplayObject(std::move(newo)); };

  return false;
}


bool TCF::_setWorkingDisplayObject(const String& path, const String& name) {
  _workingwithdobj = nullptr;

  std::vector<String> parts; uint16_t start = 0;
  for (uint16_t i = 0; i <= path.length(); i++) { if (i == path.length() || path[i] == '/') { parts.push_back(path.substring(start, i)); start = i + 1; }; };
  if (parts.size() < 1) { return false; };

  TCF_Container* current = nullptr;
  for (auto& app : _appContainers) { if (app && app->getName() == parts[0]) { current = app.get(); break; }; };
  if (!current) { return false; };

  if (parts.size() == 1 && parts[0] == name) { _workingwithdobj = current; return true; };

  for (uint8_t i = 1; i < parts.size(); i++) { current = current->getChildContainer(parts[i]); if (!current) { return false; }; };

  _workingwithdobj = current->getChildContainer(name); if (_workingwithdobj) { return true; };
  _workingwithdobj = current->getDisplayObject(name);  if (_workingwithdobj) { return true; };
  return false;
}




bool TCF::_loadBuiltInAppHeaders() {
  registerAppInfo(0, BIA_LOCK, "Tristan Cooper", "0.0.1", CommandLevel::Developer);
  registerAppInfo(0, BIA_HOME, "Tristan Cooper", "0.0.1", CommandLevel::Developer);
  return true;
}

TCF_AppContainer* TCF::_getSysContainer(const String& name) {
  TCF_AppContainer* sysc = nullptr;
  for (auto& sys : _sysContainers) { if (sys && sys->getName() == name) { sysc = sys.get(); break; }; }; 
  return sysc;
}

TCF_AppContainer* TCF::_getAppContainer(const String& name) {
  TCF_AppContainer* appc = nullptr;
  for (auto& app : _appContainers) { if (app && app->getName() == name) { appc = app.get(); break; }; }; 
  return appc;
}




bool TCF::_loadStatusBar() {
  if (!_sbar) { return false; };
  if (_sbar->getDisplayObject("Date")) { return true; };

  #ifdef TPC_HW_RA8875
    dspSetFontSize(dspGetDefaultFontSize());
    _statusbarheight = uint16_t(dspFontHeight() + 7);
  #elif defined (TPC_HW_RA6963)
    dspSetFont(u8g2_font_profont10_tr);
    _statusbarheight = dspFontHeight()+2;
  #endif

// Statusbar itself
  #ifdef TPC_HW_RA8875
    uint16_t bclr = color565(125,125,125);
    uint16_t fclr = color565(0,0,0);
    _sbar->setBackColor(bclr);
    _sbar->setForeColor(color565(255,255,255));
  
  #elif defined(TPC_HW_RA6963)
    _sbar->setInvert(true);
  #endif  
  _sbar->setPosition(0,0);
  _sbar->setSize(dspWidth(), _statusbarheight);
  _sbar->enableBorder(false);


// corner square left
  auto sbd_hclr = std::make_unique<TCF_Label>();
    sbd_hclr->setName("CornerSquareLeft");
    #ifdef TPC_HW_RA8875
      sbd_hclr->setBackColor(bclr);
    #elif defined(TPC_HW_RA6963)
      sbd_hclr->setInvert(true);
    #endif
    sbd_hclr->setSize(25, (_sbar->getHeight()/2));
    sbd_hclr->setPosition(0,(_sbar->getHeight() - sbd_hclr->getHeight()));
    _sbar->addDisplayObject(std::move(sbd_hclr));
// corner square right
  auto sbd_hclr2 = std::make_unique<TCF_Label>();
    sbd_hclr2->setName("CornerSquareRight");
    #ifdef TPC_HW_RA8875
      sbd_hclr2->setBackColor(bclr);
    #elif defined(TPC_HW_RA6963)
      sbd_hclr2->setInvert(true);
    #endif
    sbd_hclr2->setSize(25, (_sbar->getHeight()/2));
    sbd_hclr2->setPosition((_sbar->getWidth() - sbd_hclr2->getWidth()),(_sbar->getHeight() - sbd_hclr2->getHeight()));
    _sbar->addDisplayObject(std::move(sbd_hclr2));


// Date
  auto sbd_date = std::make_unique<TCF_Label>();
  uint16_t dlen = 0;
    sbd_date->setName("Date");
    #ifdef TPC_HW_RA8875
      sbd_date->setBackColor(bclr);
      sbd_date->setForeColor(fclr);
      dlen = (dspFontWidth()*10);
    #elif defined(TPC_HW_RA6963)
      sbd_date->setInvert(true);
      sbd_date->setFont(u8g2_font_profont10_tr);
      dlen = dspStringWidth("00/00/0000") + 5;
    #endif    
    sbd_date->setPosition(4, 1);
    sbd_date->setSize(dlen, (dspFontHeight() + 2));
    sbd_date->setStrCommand("now/date/get");
    sbd_date->setTextAlign(TextAlign::Left, TextAlign::Center);
    _sbar->addDisplayObject(std::move(sbd_date));
  
    #ifdef TPC_HW_RA6963 // slash fix
    auto sbd_sfix = std::make_unique<TCF_HLine>();
      sbd_sfix->setName("SlashFix");
      sbd_sfix->setSize(dlen, 2);
      sbd_sfix->setPosition(4,(_sbar->getHeight()-2));
      _sbar->addDisplayObject(std::move(sbd_sfix));
    #endif


// Time
  auto sbd_time = std::make_unique<TCF_Label>();
    sbd_time->setName("Time");
    #ifdef TPC_HW_RA8875
      sbd_time->setBackColor(bclr);
      sbd_time->setForeColor(fclr);
      sbd_time->setSize((dspFontWidth()*11), (dspFontHeight() + 2));
    #elif defined(TPC_HW_RA6963)
      sbd_time->setInvert(true);
      sbd_time->setFont(u8g2_font_profont10_tr);
      sbd_time->setSize(dspStringWidth("00:00:00xx"), (dspFontHeight() + 2));
    #endif
    sbd_time->setPosition((_sbar->getWidth() - sbd_time->getWidth() - 4), 1);
    sbd_time->setStrCommand("now/time/get");
    sbd_time->setTextAlign(TextAlign::Right, TextAlign::Center);
    _sbar->addDisplayObject(std::move(sbd_time));

// Focused app
  auto sbd_af = std::make_unique<TCF_Label>();
    sbd_af->setName("FocusedApp");
    #ifdef TPC_HW_RA8875
      sbd_af->setBackColor(bclr);
      sbd_af->setForeColor(fclr);
      sbd_af->setSize((dspFontWidth()*20), (dspFontHeight() + 2));
    #elif defined(TPC_HW_RA6963)
      sbd_af->setInvert(true);
      sbd_af->setFont(u8g2_font_profont10_tr);
      sbd_af->setSize(dspStringWidth("MMMMMMMMMMMM"), (dspFontHeight() + 2));
    #endif
    sbd_af->setPosition(((_sbar->getWidth()/2) - (sbd_af->getWidth()/2)), 1);
    sbd_af->setStrCommand("app/focus/get");
    sbd_af->setTextAlign(TextAlign::Center, TextAlign::Center);
    _sbar->addDisplayObject(std::move(sbd_af));

  return true;
}
  
bool TCF::_loadLockApp() {
  return true;
}

bool TCF::_loadHomeApp() {
  return true;
}

bool TCF::_loadBuiltInApp(const String& name) {
  return true;
}

bool TCF::isFullScreen() const { return _fullscreen; }
bool TCF::enableFullScreen(bool enable) { 
  if (_appContainers.empty()) { return false; };
  if (_fullscreen == enable) { return true; };

  if (enable) { if (!_appContainers[0]->enableFullScreen(true)) { return false; }; _fullscreen = true; }
  else        { _fullscreen = false; for (auto& app : _appContainers) { app->enableFullScreen(false); }; };

  dspRefresh();
  return true; 
}

bool TCF::hasStatusBar() const { return _statusbar; }
bool TCF::enableStatusBar(bool enable) {
  if (!_sbar) { _statusbar = false; return false; };
  _statusbar = enable;
  _sbar->setVisible(enable);
  dspRefresh();
  return true;
}
uint16_t TCF::getStatusBarHeight() const { return !_statusbar ? 0 : _statusbarheight; }


bool TCF::setAppFocus(const String& appname) {
  TCF_AppContainer* app = _initApp(appname);
  if (!app) { return false; };

  bool wastopapp = true;

  for (uint16_t i = 0; i < _appContainers.size(); i++) { 
    if (_appContainers[i].get() != app) { wastopapp = false; continue; }; 
    auto moveApp = std::move(_appContainers[i]);
    _appContainers.erase(_appContainers.begin() + i); 
    _appContainers.insert(_appContainers.begin(), std::move(moveApp));
    break;
  };

  for (auto& capp : _appContainers) { if (capp) { capp->setFocus(false); }; };

  app->setVisible(true);
  app->setFocus(true);
  if (!wastopapp) { app->setDrawMode(DrawMode::Full); };
  if (app->isFullScreen() != _fullscreen) { app->enableFullScreen(_fullscreen); }
  else                                    { app->recalcPosition(); };

  app->recalcOcclusions();
  app->recalcRenderable();
  app->updateChildren();

  return true;
}



bool TCF::minimizeApp(const String& appname) {

}










bool TCF::registerAppInfo(uint32_t frampos, const String& name, const String& creator, const String& version, CommandLevel permissionLevel) {
  if (frampos < FP_USER_START && frampos != 0) { return false; };
  if (name.length() < 1 || name.length() > AppInfo_MaxStrLength || creator.length() < 1 || creator.length() > AppInfo_MaxStrLength || version.length() < 1 || version.length() > 10) { return false; };
  
  AppInfo newAppInfo;
  newAppInfo.frampos = frampos;
  newAppInfo.name = name;
  newAppInfo.creator = creator;
  newAppInfo.version = version;
  newAppInfo.permissionLevel = permissionLevel;
  newAppInfo.isLoaded = false;
  if (_doesAppExist(name)) { newAppInfo.isLoaded = _appHeaders[name].isLoaded; };
  _appHeaders[name] = newAppInfo;
  return true;
}





bool TCF::registerThread(const String& path, const bool& allowpause, const uint32_t& defaultinterval, const uint32_t& mininterval, const uint32_t& maxinterval) {
  if (path == "") { return false; };
  if (doesThreadExist(path)) { return false; };

  TCFTThread newthread;
  String name = path;
  String parent = DEFAULT_THREAD_PARENT;
  int16_t slashindex = path.indexOf('/');
  if (slashindex > -1 && slashindex < path.length()) { parent = path.substring(0,slashindex); name = path.substring(slashindex+1); };
  
  newthread.t.setName(name);
  newthread.t.setPauseAllowed(allowpause);
  newthread.t.setTrigType(tt_INTBOOLR);
  newthread.t.setInterval(defaultinterval);
  newthread.parent = parent;
  newthread.defaultinterval = defaultinterval;
  newthread.mininterval = mininterval;
  newthread.maxinterval = maxinterval;

  _thrd[path] = newthread;
  return true;
}




void TCF::registerLibrary(const String& name, const TSoftwareVersion& version) {
  if (name == "") { return; };
  FWLibrary lib;
  lib.name = name;
  lib.version = &version;
  lib.status = ItemExistence::New;
  _libMap[name] = lib;
}





void TCF::registerCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>&, std::vector<String>&)> callback) {
  OSCommand cmd;
  cmd.type = type;
  cmd.path = path;
  cmd.description = description;
  cmd.callback = callback;
  _commandMap[path] = cmd;
  _lastCommandRegistered = path;
}
void TCF::registerDeviceCommand(const VType& type, const String& path, const String& description, bool& sensorfound, std::function<String(const std::vector<String>& args)> callback) {
  registerCommand(type, path, description, [this, &sensorfound, callback](const std::vector<String>& args, std::vector<String>& output) -> bool {
    if (!sensorfound) { output.push_back(DEVICE_NOT_FOUND); return false; };
    output.push_back(callback(args));
    return true;
  });
}
void TCF::registerDObjCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
  registerCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool {
    if (_workingwithdobj == nullptr) { output.push_back(POINTER_NOT_SET); return false; };
    return callback(args, output); 
    });
}
void TCF::registerDObjsCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
  registerCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool {
    if (!_setWorkingDisplayObject(args[0], args[1]) || !_workingwithdobj) { output.push_back("DisplayObject does not exist"); return false; };
    DOType type = _workingwithdobj->getType();
    if (type != DOType::AppContainer && type != DOType::Container) { output.push_back("DisplayObject is not a Container type"); return false; };
    return callback(args, output);
    });
  addParameterToLastCommand(VType::str, "path");
  addParameterToLastCommand(VType::str, "name");
}
void TCF::_registerScriptCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
  registerCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool { if (_workingscriptinfo == nullptr) { output.push_back(POINTER_NOT_SET); return false; }; return callback(args, output); });
}
void TCF::_registerScriptLSCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
  _registerScriptCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool { 
    if (_workingscriptinfo == nullptr) { output.push_back(POINTER_NOT_SET); return false; }; 
    if (!_workingscriptloaded) { output.push_back("Script lines are not currently loaded"); return false; };
    return callback(args, output); 
    });
}
void TCF::_registerScriptLCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
  _registerScriptLSCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool {
    if (_workingscriptlindex >= _workingscript.size() && _workingscriptlindex > 0) { output.push_back("Line index is out of bounds"); return false; };
    return callback(args, output);
    });
}
#ifdef TPC_HW_SD
  void TCF::_registerSDCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
    registerCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool { if (!_sd1.found) { output.push_back("SD card not inserted"); return false; }; return callback(args, output); });
  }
  void TCF::_registerSDPathCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
    _registerSDCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool { if (!_sd1.connected) { output.push_back("SD card not initialized"); return false; }; return callback(args, output); });
  }
  void TCF::_registerSDLPathCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
    _registerSDPathCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool { if (_sd1.loadedpath == "") { output.push_back("No path is currently loaded"); return false; }; return callback(args, output); });
  }
#endif

#ifdef TPC_HW_CANBUS
  void TCF::_registerCANCommand(const VType& type, const String& path, const String& description, std::function<bool(const std::vector<String>& args, std::vector<String>& output)> callback) {
    registerCommand(type, path, description, [this, callback](const std::vector<String>& args, std::vector<String>& output) -> bool { 
      if (!_canfound) { output.push_back(DEVICE_NOT_FOUND); return false; };
      if (!_canconnected) { output.push_back("CANBUS network not connected"); return false; };
      return callback(args, output);
    });
  }
#endif

void TCF::addParameterToLastCommand(const VType& type, const String& name) {
  if (_commandMap.find(_lastCommandRegistered) != _commandMap.end()) {
    _commandMap[_lastCommandRegistered].paramTypes.push_back(type);
    _commandMap[_lastCommandRegistered].paramNames.push_back(name);
  };
}








bool TCF::_resolveCommand(const String& fullCommand, String& resolvedCommand) {
  resolvedCommand = fullCommand;

  int16_t npos = fullCommand.lastIndexOf("$o"); // we start from the back so that we are in the deepest nested output to resolve and work our way back out
  if (npos == -1) { return true; };

  String resolvedWorking = fullCommand;

  String  currentCommand; currentCommand.reserve(200);
  char    currentChar;
  bool    inBrackets;
  bool    currentCommandCompleted; // found the trailing ] (only if found after inBrackets == true)
  uint8_t currentCommandOutputIndex;

  while (npos != -1) {
    currentCommand = ""; currentCommandCompleted = false; inBrackets = false;
    for (uint16_t s = npos+2; s < resolvedWorking.length(); s++) {
      currentChar = resolvedWorking[s];

      if (!inBrackets) { 
        inBrackets = (currentChar == '[');
        if (!inBrackets) { 
          if (!isDigit(currentChar)) { _lastCommandOutput.push_back("Index for resolving command output contains non-integer values"); return false; };
          currentCommand += currentChar;
          continue; 
        };
        currentCommandOutputIndex = currentCommand.toInt();
        currentCommand = "";
        continue;
      };

      if (currentChar == ']') { currentCommandCompleted = true; break; };
      currentCommand += currentChar;
    };

    if (!currentCommandCompleted) { _lastCommandOutput.push_back("Bracketing incomplete; unable to resolve"); return false; };

    if (!_runCommand(currentCommand)) { return false; }; // shouldn't need to do anything else because run command should be putting out the issue into _lastCommandOutput

    if (_lastCommandOutput.size() <= currentCommandOutputIndex) { 
      _lastCommandOutput.clear();
      _lastCommandOutput.push_back("Index is out of bounds for resolving command output: " + currentCommand);
      return false;
    };
    
    bool wrapInQuotes = (_lastCommandOutput[currentCommandOutputIndex].indexOf(' ') != -1); // this way, if a string type command outputs stuff with spaces, it behaves correctly during param parsing
    currentCommand = "$o" + String(currentCommandOutputIndex) + "[" + currentCommand + "]";

    resolvedWorking.replace(currentCommand, (wrapInQuotes ? "\"" + _lastCommandOutput[currentCommandOutputIndex] + "\"" : _lastCommandOutput[currentCommandOutputIndex])); // resolving done
    _lastCommandOutput.clear();

    npos = resolvedWorking.lastIndexOf("$o");
  };

  resolvedCommand = resolvedWorking;
  return true;
}



inline std::vector<String> TCF::_parseCommandParameters(const String& paramString) {
  std::vector<String> params;

  bool inQuotes = false;
  bool isString = false;
  char c;
  char nc;
  String current = "";

  for (uint16_t i = 0; i < paramString.length(); i++) {
    c = paramString[i];

    if (c == '"') {
      isString = true;
      if (inQuotes && i < paramString.length()-2) {
        nc = paramString[i+1];
        if (nc == '"') { i++; current+=c; continue; };
      };
      inQuotes = !inQuotes;
      continue;
    };

    if (c == ' ' && !inQuotes) { if (current.length() > 0 || isString) { params.push_back(current); current = ""; } isString = false; continue; };

    current += c;
  };

  if (current.length() > 0 || isString) { params.push_back(current); };

  return params;
}



bool TCF::_runCommand(const String& fullCommand) {
  _lastCommandOutput.clear();

  // Resolve nested command outputs (recursive)
    String resolvedCommand;
    if (!_resolveCommand(fullCommand, resolvedCommand)) { if (_lastCommandOutput.empty()) { _lastCommandOutput.push_back("Error resolving command"); }; return false; };

  // Parameter collection & parsing
    int16_t spaceIndex = resolvedCommand.indexOf(' ');
    String path = resolvedCommand;
    String paramString = "";
      if (spaceIndex != -1) {
        path        = resolvedCommand.substring(0, spaceIndex);
        paramString = resolvedCommand.substring(spaceIndex + 1);
      };
    std::vector<String> params = _parseCommandParameters(paramString);

  // Confirm command exists & check for help requests
    bool askedforhelp = (params.size() > 0 && params[0] == "?");
    if (_commandMap.find(path) == _commandMap.end()) { 
      bool listallcommands = (resolvedCommand == "?");

      if (!listallcommands && !askedforhelp) { 
        _lastCommandOutput.push_back("Invalid command; use ? for a list of commands"); 
        return false; 
      };

      _lastCommandOutput.push_back(OUT_HELP);
      _lastCommandOutput.push_back("Possible commands:");
      uint16_t osbo = _lastCommandOutput.size();
      for (const auto& [cmdpath, cmd] : _commandMap) { 
        if (listallcommands || cmdpath.startsWith(path)) { _lastCommandOutput.push_back(cmdpath); };
      };
      if (_lastCommandOutput.size() == osbo) { _lastCommandOutput.push_back("None"); };
      return false;
    };

  // Validating selected command now that we know it exists, also handles command help via '?'
    OSCommand& cmd = _commandMap[path];

    bool wrongnumofparams = (cmd.paramNames.size() != params.size());
    bool invalidparams = false;
    if (!wrongnumofparams && !askedforhelp) { for (uint16_t cp = 0; cp < cmd.paramTypes.size(); cp++) { if (!VTypeIsValid(cmd.paramTypes[cp], params[cp], true, true)) { invalidparams = true; break; }; }; };

    if (askedforhelp || wrongnumofparams || invalidparams) {
      if (askedforhelp) { 
        _lastCommandOutput.push_back(OUT_HELP);
        _lastCommandOutput.push_back("Returns: " + VTypeStr(cmd.type));
        if (cmd.description.length() > 0) { _lastCommandOutput.push_back("Description: " + cmd.description); };
      };
      if (!cmd.paramNames.empty()) {
        if (wrongnumofparams && !askedforhelp) { _lastCommandOutput.push_back("Incorrect number of parameters"); };
        _lastCommandOutput.push_back(OUT_PARAMS);
        for (uint8_t lp = 0; lp < cmd.paramNames.size(); lp++) { _lastCommandOutput.push_back(::VTypeStr(cmd.paramTypes[lp]) + ": " + cmd.paramNames[lp]); };
      } 
      else { _lastCommandOutput.push_back("This command does not take any parameters"); };
      return false;
    };

  return cmd.callback(params, _lastCommandOutput);
}



inline bool TCF::runScriptSerial(const String& input) { _serialecho = true; std::vector<String> s = ::parseStringToVector(input,CMD_DELIM); bool result = runScript(s); _serialecho = false; return result; }
inline bool TCF::runScriptStr(const String& input) { std::vector<String> s = ::parseStringToVector(input,CMD_DELIM); return runScript(s); }
bool TCF::runScript(const std::vector<String>& input) {
  if (input.empty()) { return false; };
  
  bool cmdresult;
  for (const auto& cmd : input) {
    if (cmd.length() < 1) { continue; };
    if (_serialecho) { Serial.println(cmd); };
    cmdresult = _runCommand(cmd);
    if (_serialecho) { 
      if (!cmdresult) { if (_lastCommandOutput.size() > 0 && _lastCommandOutput[0] == OUT_HELP) { _lastCommandOutput.erase(_lastCommandOutput.begin()); } else { Serial.println("  >ERROR!"); }; };
      bool listingparams = false;
      for (const auto& line : _lastCommandOutput) { 
        if (!listingparams) { listingparams = (line == OUT_PARAMS); Serial.print("  >"); } else { Serial.print("    >"); };
        Serial.println(line);
      };
    };
    if (!cmdresult) { return false; };
  };

  return true;
}