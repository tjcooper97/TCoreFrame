#include "TCF.h"
#include "TCF_DisplayObjects_Base.h"







TCF_DisplayObject::TCF_DisplayObject() { _type = DOType::NotSet; reset(); }
TCF_DisplayObject::~TCF_DisplayObject() { 
  if (!_osp) { return; };
  if (_strcommand != "") { _osp->unregisterStrCommandObject(this); };
  for (const auto& [event, cmd] : _eventMap) { _osp->unregisterEventSubscriber(event, this); };
}

bool TCF_DisplayObject::reset() {
  _osp = nullptr;

  _parent = nullptr;
  _name   = "";

  _pageindex = 0;

  _left = 0;
  _top  = 0;
  _x    = 0;
  _y    = 0;
  _previousarea.x = 0; _previousarea.y = 0; _previousarea.w = 0; _previousarea.h = 0;

  _width  = 50;
  _height = 30;
  _clipw  = _width;
  _cliph  = _height;

  _tax = TextAlign::Left;
  _tay = TextAlign::Center;

  _xpad = 0;
  _ypad = 0;

  _str        = "";
  _strclipped = "";
  _strcommand = "";
  _maxstrlen  = 255;
  _strleft    = 0;
  _strtop     = 0;
  _strpreviousarea.x = 0; _strpreviousarea.y = 0; _strpreviousarea.w = 0; _strpreviousarea.h = 0;
  
  _underline    = 0;
  _underlinetop = 0;
  _underlinepreviousarea.x = 0; _underlinepreviousarea.y = 0; _underlinepreviousarea.w = 0; _underlinepreviousarea.h = 0;
  
  #ifdef TPC_HW_RA8875
    _backclr = 0;
    _foreclr = color565(255,255,255);
    _fontsize = 0;
    _usedefaultfontsize = true;
    _cornerround = 10;
  #elif defined(TPC_HW_RA6963)
    _invert = false;
    _font = u8g2_font_profont10_tr;
    _cornerround = 3;
  #endif

  _border = false;

  _renderable = false;
  _visible    = true;
  _enabled    = true;
  _focusable  = true;
  _hasFocus   = false;

  _drawmode = DrawMode::Full;

  return true;
}


TCF* TCF_DisplayObject::getTCFInstance() const { return _osp; }
bool TCF_DisplayObject::setTCFInstance(TCF* osp) {
  if (!osp) { return false; };
  if (_osp == osp) { return true; };

  _osp = osp;
  if (_strcommand != "") { _osp->registerStrCommandObject(this); };
  if (_parent) { _parent->setTCFInstance(osp); };

  for (auto& [event, cmd] : _eventMap) { if (cmd != "") { _osp->registerEventSubscriber(event, this); }; };

  if (_drawmode != DrawMode::None) {
    if (_parent) { _parent->setChildDrawReq(); };
    if (_osp)    { _osp->setThreadTriggered(GLT_DRAW); };
  };

  return true;
}



TCF_Container* TCF_DisplayObject::getParent() const { return _parent; }
bool TCF_DisplayObject::setParent(TCF_Container* parent) { 
  if (parent && (parent->getChildContainer(_name) || parent->getDisplayObject(_name))) { return false; };
  _parent = parent;
  if (_drawmode != DrawMode::None) { 
    if (_parent) { _parent->setChildDrawReq(); };
    if (_osp) { _osp->setThreadTriggered(GLT_DRAW); };
  };
  recalcXY();
  return true;
}

String TCF_DisplayObject::getName() const { return _name; }
bool TCF_DisplayObject::setName(const String& name) {
  if (name.length() < 1 || name.length() > DObj_MaxNameLength) { return false; };
  if (_parent && (_parent->getChildContainer(name) || _parent->getDisplayObject(name))) { return false; };  
  _name = name;
  setDrawMode(DrawMode::Full);
  return true;
}

DOType TCF_DisplayObject::getType() const { return _type; }

bool     TCF_DisplayObject::setPageIndex(uint16_t pageindex) { bool pchanged = (_pageindex != pageindex); if (pchanged) { _pageindex = pageindex; recalcRenderable(); setDrawMode(DrawMode::Full); }; return true; }
uint16_t TCF_DisplayObject::getPageIndex() const             { return _pageindex; }
    
bool TCF_DisplayObject::setPosition(int16_t left, int16_t top) {
  if (_left == left && _top == top) { return true; };
  _left = left; _top = top;
  recalcXY();
  return true;
}


bool TCF_DisplayObject::recalcXY() { 
int16_t ox = _x; int16_t oy = _y;
  _x = _left; _y = _top;
  if (_parent) {
    _x += _parent->getX() - _parent->getScrollPositionX();
    _y += _parent->getY() - _parent->getScrollPositionY();
  };
  if (ox != _x || oy != _y) { 
    setDrawMode(DrawMode::Full);
    recalcRenderable(); 
  };
  recalcClippedSize();
  return true;
}
int16_t TCF_DisplayObject::getLeft() const { return _left; }
int16_t TCF_DisplayObject::getTop()  const { return _top; }
int16_t TCF_DisplayObject::getX()    const { return _x; }
int16_t TCF_DisplayObject::getY()    const { return _y; }

const rectArea& TCF_DisplayObject::getPreviousDrawArea() { return _previousarea; }

bool TCF_DisplayObject::setSize(uint16_t w, uint16_t h) { 
  if (_width == w && _height == h) { return true; };

  _width = w; _height = h;

  bool wasr = _renderable;
  recalcRenderable();

  _alignText();
  setDrawMode(DrawMode::Full);
  recalcClippedSize();
  return true;
}
bool TCF_DisplayObject::recalcClippedSize() {
  if (!_parent) {
    _clipw = _width;
    _cliph = _height;
    return true;
  };

  int16_t maxRight  = _parent->getX() + int16_t(_parent->getWidth());
  int16_t maxBottom = _parent->getY() + int16_t(_parent->getHeight());

  int16_t myRight  = _x + int16_t(_width);
  int16_t myBottom = _y + int16_t(_height);

  _clipw = min(myRight, maxRight) - _x;
  _cliph = min(myBottom, maxBottom) - _y;

  if (_clipw < 1 || _cliph < 1) { _clipw = 0; _cliph = 0; };

  recalcClippedStr();
  _alignText();
  return true;
}
uint16_t TCF_DisplayObject::getWidth()  const { return _width; }
uint16_t TCF_DisplayObject::getHeight() const { return _height; }



bool      TCF_DisplayObject::setTextAlign(TextAlign tax, TextAlign tay) { if (tax == TextAlign::Count || tay == TextAlign::Count) { return false; }; _tax = tax; _tay = tay; _alignText(); setDrawModeAtLeast(DrawMode::Partial); return true; }
TextAlign TCF_DisplayObject::getTextAlignX() const { return _tax; }
TextAlign TCF_DisplayObject::getTextAlignY() const { return _tay; }
bool TCF_DisplayObject::_alignText() {
  if (!_osp) { return false; };

  #ifdef TPC_HW_RA8875
    int16_t fw = int16_t(_osp->dspFontWidth(getFontSize())) * int16_t(_strclipped.length());
    int16_t fh = int16_t(_osp->dspFontHeight(getFontSize()));
  #elif defined(TPC_HW_RA6963)
    int16_t fw = int16_t(_osp->dspStringWidth(_strclipped, getFont()));
    int16_t fh = int16_t(_osp->dspFontHeight(getFont()));
  #endif

  _strleft = _xpad;
  _strtop  = _ypad;

  if      (_tax == TextAlign::Center) { _strleft += (int16_t(_width)/2) - (fw/2); }
  else if (_tax == TextAlign::Right)  { _strleft += int16_t(_width)     - fw - (hasBorder() ? 1 : 0); }
  else                                { if (hasBorder()) { _strleft++; }; };

  if (_tay == TextAlign::Center) { 
    #ifdef TPC_HW_RA8875
      _strtop += (int16_t(_height)/2) - (fh/2) - int16_t(getFontSize() > 2 ? 2 : getFontSize()); 
    #elif defined(TPC_HW_RA6963)
      _strtop += (int16_t(_height)/2) - (fh/2); 
    #endif    
  }
  else if (_tay == TextAlign::Bottom) { _strtop += int16_t(_height) - fh - (hasBorder() ? 1 : 0); }
  else                                { if (hasBorder()) { _strtop++; }; };
  
  return true;
}
    
bool    TCF_DisplayObject::setPadding(int16_t xpad, int16_t ypad) { _xpad = xpad; _ypad = ypad; _alignText(); setDrawModeAtLeast(DrawMode::Partial); return true; }
int16_t TCF_DisplayObject::getPaddingX() const { return _xpad; }
int16_t TCF_DisplayObject::getPaddingY() const { return _ypad; }

bool   TCF_DisplayObject::setStr(const String& str) { if (_str == str) { return true; }; if (str.length() > _maxstrlen) { return false; }; _str = str; recalcClippedStr(); _alignText(); setDrawModeAtLeast(DrawMode::Partial); return true; }
String TCF_DisplayObject::getStr() const            { return _str; }
bool   TCF_DisplayObject::recalcClippedStr() {
  if (!_osp) { return false; };

  _strclipped = _str;
  int16_t availableWidth = _clipw - (_xpad*2);
  if (availableWidth < 1) { _strclipped = ""; return true; };

  #ifdef TPC_HW_RA8875
    int16_t fw = int16_t(_osp->dspFontWidth(getFontSize()));
    if (availableWidth <= (fw*3) || fw <= 1) { _strclipped = ""; return true; }

    int16_t maxChars = availableWidth / fw;
    if (maxChars < int16_t(_str.length())) { if (maxChars > 3) { _strclipped = _str.substring(0, maxChars - 3) + "..."; } else { _strclipped = "..."; }; };

  #elif defined(TPC_HW_RA6963)
    if (int16_t(_osp->dspStringWidth(_strclipped, getFont())) <= availableWidth) { return true; };
    int16_t dotdotlen = int16_t(_osp->dspStringWidth("...", getFont()));
    if (availableWidth <= dotdotlen) { _strclipped = ""; return true; };

    while ((int16_t(_osp->dspStringWidth(_strclipped, getFont())) + dotdotlen) > availableWidth) { if (_strclipped.length() <= 1) { _strclipped = ""; return true; }; _strclipped.remove(_strclipped.length() - 1); };
    _strclipped += "...";
  #endif

  return true;
}
bool     TCF_DisplayObject::setMaxStrLen(uint32_t maxlen)           { _maxstrlen = maxlen; return true; }
uint32_t TCF_DisplayObject::getMaxStrLen()                          { return _maxstrlen; }
bool     TCF_DisplayObject::setStrCommand(const String& strcommand) { 
  if (_strcommand == strcommand) { return true; };
  _strcommand = strcommand;
  if (_osp) {
    if (_strcommand == "") { _osp->unregisterStrCommandObject(this); return true; }
    _osp->registerStrCommandObject(this);
  };
  return true; 
}
String   TCF_DisplayObject::getStrCommand() const                   { return _strcommand; }


uint8_t TCF_DisplayObject::getUnderlineHeight()                  { return _underline; }
bool    TCF_DisplayObject::setUnderlineHeight(uint8_t thickness) { if (thickness == _underline) { return true; }; _underline = thickness; setDrawModeAtLeast(DrawMode::Partial); return true; }
int16_t TCF_DisplayObject::getUnderlineTop()                     { return _underlinetop; }
bool    TCF_DisplayObject::setUnderlineTop(int16_t top)          { if (top == _underlinetop) { return true; }; _underlinetop = top; setDrawModeAtLeast(DrawMode::Partial); return true; }

      
#ifdef TPC_HW_RA8875
  bool     TCF_DisplayObject::setBackColor(uint16_t clr)      { _backclr = clr; setDrawMode(DrawMode::Full); return true; }
  bool     TCF_DisplayObject::setForeColor(uint16_t clr)      { _foreclr = clr; setDrawMode(DrawMode::Full); return true; }
  uint16_t TCF_DisplayObject::getBackColor()                  { return _backclr; }
  uint16_t TCF_DisplayObject::getForeColor()                  { return _foreclr; }
  bool     TCF_DisplayObject::setFontSize(uint8_t size)       { if (_usedefaultfontsize && _osp && size != _osp->dspGetDefaultFontSize()) { _usedefaultfontsize = false; }; _fontsize = size; recalcClippedStr(); _alignText(); setDrawModeAtLeast(DrawMode::Partial); return true; }
  uint8_t  TCF_DisplayObject::getFontSize()                   { return (_usedefaultfontsize && _osp) ? _osp->dspGetDefaultFontSize() : _fontsize; }
  bool     TCF_DisplayObject::useDefaultFontSize(bool enable) { _usedefaultfontsize = enable; if (enable && _osp) { setFontSize(_osp->dspGetDefaultFontSize()); }; return true; }
  bool     TCF_DisplayObject::isDefaultFontSize() const       { return _usedefaultfontsize; }
#elif defined(TPC_HW_RA6963)
  bool    TCF_DisplayObject::setInvert(bool invert)       { _invert = invert; setDrawMode(DrawMode::Full); return true; }
  bool    TCF_DisplayObject::isInverted()                 { return _invert; }
  bool    TCF_DisplayObject::setFont(const uint8_t* font) { _font = font; recalcClippedStr(); _alignText(); setDrawModeAtLeast(DrawMode::Partial); return true; }
  const uint8_t* TCF_DisplayObject::getFont()             { return _font; }
#endif

bool    TCF_DisplayObject::setCornerRound(int16_t radius) { _cornerround = radius; setDrawMode(DrawMode::Full); return true; }
int16_t TCF_DisplayObject::getCornerRound()               { return _cornerround; }

bool TCF_DisplayObject::enableBorder(bool enable) { if (_border != enable) { _alignText(); setDrawMode(DrawMode::Full); _border = enable; }; return true; }
bool TCF_DisplayObject::hasBorder() const         { return _border; }

bool TCF_DisplayObject::moveUp()       { if (!_parent) { return false; }; return _parent->moveChildUp(_name); }
bool TCF_DisplayObject::moveDown()     { if (!_parent) { return false; }; return _parent->moveChildDown(_name); }
bool TCF_DisplayObject::moveToTop()    { if (!_parent) { return false; }; return _parent->moveChildToTop(_name); }
bool TCF_DisplayObject::moveToBottom() { if (!_parent) { return false; }; return _parent->moveChildToBottom(_name); }

bool TCF_DisplayObject::recalcRenderable() {
  if (!_visible) { _setRenderable(false); return false; };

  bool imacontainer = (_type == DOType::Container || _type == DOType::AppContainer);

  if (imacontainer) {
    auto mecast = static_cast<TCF_Container*>(this);
    for (const auto& o : mecast->getOcclusions()) { if (coveredByArea(o)) { _setRenderable(false); return true; }; };
  };

  if (_parent) { 
    if (!_parent->isRenderable() || _parent->getActivePage() != _pageindex) { _setRenderable(false); return true; };
    
    if ((_x + int16_t(_width))  <= _parent->getX() || _x >= (_parent->getX() + int16_t(_parent->getWidth())) ||
        (_y + int16_t(_height)) <= _parent->getY() || _y >= (_parent->getY() + int16_t(_parent->getHeight()))) 
    { _setRenderable(false); return true; };
    
    if (!imacontainer) { for (const auto& o : _parent->getOcclusions()) { if (coveredByArea(o)) { _setRenderable(false); return true; }; }; };
    
    bool foundme = !imacontainer; // if we aren't a container, then we say we already found ourselves so that we force all containers to draw on top of us (and we wont find ourselves in there cuz we aren't one anyways if true lol)
    struct rectArea a;
    for (const auto& c : _parent->getChildContainers()) {
      if (!c->isRenderable() || !foundme) { if (!foundme && c.get() == this) { foundme = true; }; continue; };
      a.x = c->getX(); a.y = c->getY(); a.w = int16_t(c->getWidth()); a.h = int16_t(c->getHeight());
      if (coveredByArea(a)) { _setRenderable(false); return true; }; 
    };

    if (!imacontainer) {
      foundme = false;
      for (const auto& c : _parent->getChildDisplayObjects()) { 
        if (!c->isRenderable() || !foundme) { if (!foundme && c.get() == this) { foundme = true; }; continue; };
        a.x = c->getX(); a.y = c->getY(); a.w = int16_t(c->getWidth()); a.h = int16_t(c->getHeight());
        if (coveredByArea(a)) { _setRenderable(false); return true; };
      };
    };
  };

  _setRenderable(true);
  return true;
}
bool TCF_DisplayObject::coveredByArea(const rectArea& a)  const { if (a.x         <= _x && a.y <= _y                    && (a.x + a.w) >= (_x + int16_t(_width)) && (a.y + a.h) >= (_y + int16_t(_height))) { return true; };  return false; }
bool TCF_DisplayObject::occludedByArea(const rectArea& a) const { if ((a.x + a.w) <  _x || a.x > (_x + int16_t(_width)) || (a.y + a.h) <  _y                     || a.y         >  (_y + int16_t(_height))) { return false; }; return true; }
bool TCF_DisplayObject::_setRenderable(bool renderable) { bool rchanged = (renderable != _renderable); if (rchanged) { _renderable = renderable; setDrawMode(DrawMode::Full); }; return true; }
bool TCF_DisplayObject::isRenderable() const            { return _renderable; }
bool TCF_DisplayObject::setVisible(bool visible) { 
  bool vchanged = (visible != _visible); 
  if (vchanged) { 
    setDrawMode(DrawMode::Full); 
    _visible = visible;
    if (!_visible) { _setRenderable(false); } else { recalcRenderable(); };
  }; 
  return true;
}
bool TCF_DisplayObject::isVisible() const            { return _visible; }
bool TCF_DisplayObject::setEnabled(bool enabled)     { _enabled = enabled; return true; }
bool TCF_DisplayObject::isEnabled() const            { return _enabled; }
bool TCF_DisplayObject::setFocusable(bool focusable) { _focusable = focusable; return true; }
bool TCF_DisplayObject::isFocusable() const          { return _focusable; }
bool TCF_DisplayObject::setFocus(bool hasfocus)      { if (!_focusable && hasfocus) { return false; }; _hasFocus = hasfocus; return true; }
bool TCF_DisplayObject::hasFocus() const             { return _focusable ? _hasFocus : false; }

bool TCF_DisplayObject::setDrawMode(DrawMode drawmode) { 
  if (drawmode == DrawMode::Count) { return false; };
  bool dchanged = (_drawmode != drawmode); 
  if (!dchanged) { return true; };  
  _drawmode = drawmode;
  if (_drawmode != DrawMode::None) { 
    if (_parent) { 
      _parent->setChildDrawReq();

      struct rectArea a; a.x = _x; a.y = _y; a.w = int16_t(_width); a.h = int16_t(_height); 
      bool needsclearing = (_previousarea.x != a.x || _previousarea.y != a.y || _previousarea.w != a.w || _previousarea.h != a.h);
      _parent->areaWasAffected(a, false);
      if (needsclearing) { _parent->areaWasAffected(_previousarea, true); };

      _parent->updateChildren();
    }; 
    if (_osp)    { _osp->setThreadTriggered(GLT_DRAW); };
  };  
  return true; 
}
bool TCF_DisplayObject::setDrawModeAtLeast(DrawMode drawmode) { if (static_cast<uint8_t>(_drawmode) <= static_cast<uint8_t>(drawmode)) { return setDrawMode(drawmode); }; return false; }
DrawMode TCF_DisplayObject::getDrawMode() const { return _drawmode; }

const std::map<EventType, String>& TCF_DisplayObject::getEventCommands() { return _eventMap; }
bool TCF_DisplayObject::setEventCommand(EventType event, const String& command) {
  if (command == "") {
    if (_eventMap.count(event)) {
      _eventMap.erase(event);
      if (_osp) { _osp->unregisterEventSubscriber(event, this); };
    };
    return true;
  };

  _eventMap[event] = command;
  if (_osp) { _osp->registerEventSubscriber(event, this); };
  return true;
}
String TCF_DisplayObject::getEventCommand(EventType event) const { auto e = _eventMap.find(event); if (e == _eventMap.end()) { return ""; }; return e->second; }


bool TCF_DisplayObject::draw(bool force) {
  if (!_osp || _clipw < 1 || _cliph < 1 || !_renderable) { return false; };

  if (force || (_parent && _parent->getDrawMode() == DrawMode::Full)) { _drawmode = DrawMode::Full; }
  else if (_drawmode == DrawMode::None) { return false; };

  return true;
}

bool TCF_DisplayObject::_postDrawEvent() {
  _previousarea.x = _x; _previousarea.y = _y; _previousarea.w = int16_t(_clipw); _previousarea.h = int16_t(_cliph);
  
  _strpreviousarea.x = (_x + _strleft); _strpreviousarea.y = (_y + _strtop);
  #ifdef TPC_HW_RA8875
    _strpreviousarea.w = (int16_t(_osp->dspFontWidth(getFontSize())) * int16_t(_strclipped.length())); _strpreviousarea.h = int16_t(_osp->dspFontHeight(getFontSize()));
  #elif defined(TPC_HW_RA6963)
    _strpreviousarea.w = int16_t(_osp->dspStringWidth(_strclipped, getFont())); _strpreviousarea.h = int16_t(_osp->dspFontHeight(getFont()));
  #endif
  
  _drawmode = DrawMode::None;
  return true;
}

















TCF_Container::TCF_Container() { _type = DOType::Container; reset(); }
TCF_Container::~TCF_Container() {
  // All owned containers and objects are destroyed automatically by unique_ptr
}

bool TCF_Container::reset() {
  if (!TCF_DisplayObject::reset()) { return false; };  
  
  #ifdef TPC_HW_RA8875
    _foreclr = color565(255,255,255);
    _backclr = color565(0,0,25);
  #elif defined(TPC_HW_RA6963)
    _invert = false;
  #endif

  _containers.clear();
  _dobjs.clear();

  _activepage = 0; 

  _currscrollx = 0;
  _currscrolly = 0;

  _maxscrollx = 0; // this var needs to be calcd and set somewhere
  _maxscrolly = 0; // this var needs to be calcd and set somewhere

  _border = true;

  _occlusions.clear();

  _childDrawReq = false;

  return true;
}

bool TCF_Container::setTCFInstance(TCF* osp) {
  if (!TCF_DisplayObject::setTCFInstance(osp)) { return false; };
  for (auto& c : _containers) { c->setTCFInstance(osp); };
  for (auto& d : _dobjs)      { d->setTCFInstance(osp); };
  return true;
}
    
bool TCF_Container::setPosition(int16_t left, int16_t top) {
  if (_left == left && _top == top) { return true; };
  _left = left; _top = top;
  recalcXY();
  recalcOcclusions();
  recalcRenderable();
  updateChildren();
  return true;
}
bool TCF_Container::setSize(uint16_t w, uint16_t h) { if (!TCF_DisplayObject::setSize(w, h)) { return false; }; recalcOcclusions(); recalcRenderable(); updateChildren(); return true; }

bool TCF_Container::setVisible(bool visible) { if (!TCF_DisplayObject::setVisible(visible)) { return false; }; if (!_parent) { updateChildren(); }; return true; }

const std::vector<std::unique_ptr<TCF_Container>>&     TCF_Container::getChildContainers()     { return _containers; }
const std::vector<std::unique_ptr<TCF_DisplayObject>>& TCF_Container::getChildDisplayObjects() { return _dobjs; }

bool TCF_Container::clearChildren() { _containers.clear(); _dobjs.clear(); setDrawMode(DrawMode::Full); return true; }

bool TCF_Container::addChildContainer(std::unique_ptr<TCF_Container> container) { if (getChildContainer(container->getName())) { return false; }; container->setTCFInstance(_osp); container->setParent(this); _containers.push_back(std::move(container)); updateChildren(); return true; }
bool TCF_Container::deleteChildContainer(TCF_Container* container)              { for (auto it = _containers.begin(); it != _containers.end(); it++) { if (it->get() == container) { _containers.erase(it); updateChildren(); return true; }; }; return false; }
TCF_Container* TCF_Container::getChildContainer(const String& name)             { for (auto& c : _containers) { if (c->getName() == name) { return c.get(); }; }; return nullptr; }

bool TCF_Container::addDisplayObject(std::unique_ptr<TCF_DisplayObject> obj) { if (getDisplayObject(obj->getName())) { return false; }; obj->setTCFInstance(_osp); obj->setParent(this); _dobjs.push_back(std::move(obj)); updateChildren(); return true; }
bool TCF_Container::deleteDisplayObject(TCF_DisplayObject* obj)              { for (auto it = _dobjs.begin(); it != _dobjs.end(); it++) { if (it->get() == obj) { _dobjs.erase(it); updateChildren(); return true; }; }; return false; }
TCF_DisplayObject* TCF_Container::getDisplayObject(const String& name)       { for (auto& d : _dobjs) { if (d->getName() == name) { return d.get(); }; }; return nullptr; }

bool TCF_Container::moveChildUp(const String& name) {
  for (size_t i = 0; i < _dobjs.size(); i++) {
    if (_dobjs[i]->getName() == name) {
      if (i >= _dobjs.size()-1) { return true; };
      std::swap(_dobjs[i], _dobjs[i+1]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  for (size_t i = 0; i < _containers.size(); i++) {
    if (_containers[i]->getName() == name) {
      if (i >= _containers.size()-1) { return true; };
      std::swap(_containers[i], _containers[i+1]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  return false;
}
bool TCF_Container::moveChildDown(const String& name) {
  for (size_t i = 0; i < _dobjs.size(); i++) {
    if (_dobjs[i]->getName() == name) {
      if (i == 0) { return true; };
      std::swap(_dobjs[i], _dobjs[i - 1]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  for (size_t i = 0; i < _containers.size(); i++) {
    if (_containers[i]->getName() == name) {
      if (i == 0) { return true; };
      std::swap(_containers[i], _containers[i - 1]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  return false;
}
bool TCF_Container::moveChildToTop(const String& name) {
  for (size_t i = 0; i < _dobjs.size(); i++) {
    if (_dobjs[i]->getName() == name) {
      if (i == _dobjs.size()-1) { return true; };
      std::swap(_dobjs[i], _dobjs[_dobjs.size()-1]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  for (size_t i = 0; i < _containers.size(); i++) {
    if (_containers[i]->getName() == name) {
      if (i == _containers.size()-1) { return true; };
      std::swap(_containers[i], _containers[_containers.size()-1]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  return false;
}
bool TCF_Container::moveChildToBottom(const String& name) {
  for (size_t i = 0; i < _dobjs.size(); i++) {
    if (_dobjs[i]->getName() == name) {
      if (i == 0) { return true; };
      std::swap(_dobjs[i], _dobjs[0]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  for (size_t i = 0; i < _containers.size(); i++) {
    if (_containers[i]->getName() == name) {
      if (i == 0) { return true; };
      std::swap(_containers[i], _containers[0]);
      setChildDrawReq();
      updateChildren();
      return true;
    };
  };
  return false;
}

const    std::vector<String>& TCF_Container::getPageNames() { return _pagenames; }
bool     TCF_Container::setActivePage(uint16_t pageindex)   { bool achanged = (_activepage != pageindex); if (achanged) { _activepage = pageindex; updateChildren(); setDrawMode(DrawMode::Full); }; return true; }
uint16_t TCF_Container::getActivePage() const               { return _activepage; }

bool TCF_Container::setScrollPosition(uint16_t x, uint16_t y) { bool schanged = (_currscrollx != x || _currscrolly != y); if (schanged) { _currscrollx = x; _currscrolly = y; updateChildren(); }; return true; }
uint16_t TCF_Container::getScrollPositionX()    const { return _currscrollx; }
uint16_t TCF_Container::getScrollPositionY()    const { return _currscrolly; }
uint16_t TCF_Container::getMaxScrollPositionX() const { return _maxscrollx; }
uint16_t TCF_Container::getMaxScrollPositionY() const { return _maxscrolly; }

bool TCF_Container::getShowScrollBarX() const { return (_maxscrollx > 0); }
bool TCF_Container::getShowScrollBarY() const { return (_maxscrolly > 0); }


bool TCF_Container::recalcChildOcclusions() { if (!_containers.empty()) { for (auto& c : _containers) { c->recalcOcclusions(); c->recalcChildOcclusions(); }; }; return true; }
bool TCF_Container::recalcChildRenderable() {
  if (!_dobjs.empty())      { for (auto& c : _dobjs)      { c->recalcRenderable(); }; };
  if (!_containers.empty()) { for (auto& c : _containers) { c->recalcRenderable(); c->recalcChildRenderable(); }; };
  return true;
}
bool TCF_Container::recalcChildXY() {
  if (!_dobjs.empty())      { for (auto& c : _dobjs)      { c->recalcXY(); }; };
  if (!_containers.empty()) { for (auto& c : _containers) { c->recalcXY(); c->recalcChildXY(); }; };
  return true;
}
bool TCF_Container::updateChildren() { recalcChildXY(); recalcChildOcclusions(); recalcChildRenderable(); return true; }

bool TCF_Container::areaWasAffected(const rectArea& area, bool cleararea) {
  if (area.w == 0 || area.h == 0) { return false; };
  if (!_areastoclear.empty()) { for (const auto& a : _areastoclear) { if (area.x == a.x && area.y == a.y && area.w == a.w && area.h == a.h) { return true; }; }; }; // check even if we aren't clearing to reduce recalcing i suppose maybe
  if (cleararea) { _areastoclear.push_back(area); };
  setDrawModeAtLeast(DrawMode::Partial);

  for (const auto& c : _containers) { if (c->occludedByArea(area)) { c->recalcRenderable(); c->setDrawMode(DrawMode::Full); setChildDrawReq(); c->updateChildren(); }; };
  for (const auto& c : _dobjs)      { if (c->occludedByArea(area)) { c->recalcRenderable(); c->setDrawMode(DrawMode::Full); setChildDrawReq(); }; };

  if (_parent && (area.x < _x || (area.x + area.w) > (_x + int16_t(_width)) || area.y < _y || (area.y + area.h) > (_y+ int16_t(_height)))) { _parent->areaWasAffected(area); };

  return true;
}

bool TCF_Container::setChildDrawReq() { if (_childDrawReq) { return true; }; _childDrawReq = true; if (_parent) { _parent->setChildDrawReq(); }; return true; }
bool TCF_Container::getChildDrawReq() const { return _childDrawReq; }

const std::vector<struct rectArea>& TCF_Container::getOcclusions() { return _occlusions; }
bool TCF_Container::recalcOcclusions() {
  _occlusions.clear();
  if (_parent) {
    struct rectArea a;
    for (const auto& o : _parent->getOcclusions()) { if (occludedByArea(o)) { _occlusions.push_back(o); }; };
    bool foundme = false;
    for (const auto& c : _parent->getChildContainers()) { 
      if (!c->isRenderable() || !foundme) { if (!foundme && c->getName() == _name) { foundme = true; }; continue; };
      a.x = c->getX(); a.y = c->getY(); a.w = int16_t(c->getWidth()); a.h = int16_t(c->getHeight()); 
      if (occludedByArea(a)) { _occlusions.push_back(a); };
    };
  };
  return true;
}

bool TCF_Container::setEventCommand(EventType event, const String& command) { 
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_Container::draw(bool force) {
  bool fullredraw = (force || (_drawmode == DrawMode::Full));

  if (!TCF_DisplayObject::draw(force)) { if (fullredraw || _childDrawReq) { _drawChildren(fullredraw); }; return false; }; // stupid i know, but this is how we let children draw even if our drawmode is set to none, cuz the base dobj draw will return false if drawmode is none

  #ifdef TPC_HW_RA8875
    _osp->dspSetGraphicsMode();
    // _osp->dspSetScrollWindow(_x, _y, _clipw, _cliph, 0);
    if (!_areastoclear.empty()) { 
      if (_drawmode != DrawMode::Full) { for (const auto& a : _areastoclear) { _osp->dspFillRect(a.x, a.y, a.w, a.h, _backclr); }; };
      _areastoclear.clear(); 
    };

    if (_drawmode != DrawMode::Partial) {
      if (getCornerRound() > 0) { _osp->dspFillRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound(), _backclr); if (hasBorder()) { _osp->dspDrawRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound(), _foreclr); }; }
      else                      { _osp->dspFillRect(_x, _y, int16_t(_clipw), int16_t(_cliph), _backclr);                        if (hasBorder()) { _osp->dspDrawRect(_x, _y, int16_t(_clipw), int16_t(_cliph), _foreclr); }; };
    };
    // _osp->dspSetScrollWindow(0, 0, _osp->dspWidth(), _osp->dspHeight(), 0);

  #elif defined(TPC_HW_RA6963)
    // _osp->dspSetClipWindow(_x, _y, _clipw, _cliph);    
    _osp->dspSetColorIndex(0);
    if (!_areastoclear.empty()) { 
      if (_drawmode != DrawMode::Full) { for (const auto& a : _areastoclear) { _osp->dspFillRect(a.x, a.y, a.w, a.h); }; };
      _areastoclear.clear(); 
    };

    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetColorIndex((!_invert ? 0 : 1));
      if (getCornerRound() > 0) { _osp->dspFillRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound()); if (hasBorder()) { _osp->dspSetColorIndex((_invert ? 0 : 1)); _osp->dspDrawRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound()); }; }
      else                      { _osp->dspFillRect(_x, _y, int16_t(_clipw), int16_t(_cliph));                        if (hasBorder()) { _osp->dspSetColorIndex((_invert ? 0 : 1)); _osp->dspDrawRect(_x, _y, int16_t(_clipw), int16_t(_cliph)); }; };
    };  
    // _osp->dspSetClipWindow();
  #endif

  if (fullredraw || _childDrawReq) { _drawChildren(fullredraw); };
  
  return TCF_DisplayObject::_postDrawEvent();
}

bool TCF_Container::_drawChildren(bool force) { for (auto& c : _dobjs) { c->draw(force); }; for (auto& c : _containers) { c->draw(force); }; _childDrawReq = false; return true; }












TCF_AppContainer::TCF_AppContainer() { _sysapp = false; _type = DOType::AppContainer; reset(); }
TCF_AppContainer::~TCF_AppContainer() {  }

bool TCF_AppContainer::reset() { 
  if (!TCF_Container::reset()) { return false; };
  _width = 100; _height = 100;
  _extocclusions.clear();
  _prefullscreen.x = 0; _prefullscreen.y = 0; _prefullscreen.w = 0; _prefullscreen.h = 0;
  _fullscreen = false;
  return true;
}

bool TCF_AppContainer::setParent(TCF_Container* parent) { return false; }

bool TCF_AppContainer::setSysApp(const bool& sysapp) { _sysapp = sysapp; return true; }
bool TCF_AppContainer::isSysApp() const              { return _sysapp; }

bool TCF_AppContainer::setPosition(int16_t left, int16_t top)   { if (_fullscreen) { return false; }; if (_osp && !_sysapp) { top = max(top, int16_t(_osp->getStatusBarHeight()+1)); }; return TCF_Container::setPosition(left,top); }
bool TCF_AppContainer::setSize(uint16_t width, uint16_t height) { if (_fullscreen) { return false; }; return TCF_Container::setSize(width,height); }

bool TCF_AppContainer::setCornerRound(int16_t radius) { return !_sysapp ? false : TCF_Container::setCornerRound(radius); }
int16_t TCF_AppContainer::getCornerRound() { 
  if (_fullscreen) { return 0; };
  if (_sysapp) { return _cornerround; };
  #ifdef TPC_HW_RA8875
    return 10;
  #elif defined(TPC_HW_RA6963)
    return 2;
  #endif
}

bool TCF_AppContainer::enableBorder(bool enable) { return !_sysapp ? false : TCF_Container::enableBorder(enable); }
bool TCF_AppContainer::hasBorder() const         { return !_sysapp ? (_fullscreen ? false : true) : _border; }

bool TCF_AppContainer::recalcRenderable()              { if (_osp && _osp->isFullScreen() && !_hasFocus) { _setRenderable(false); return true; }; return TCF_DisplayObject::recalcRenderable(); }
bool TCF_AppContainer::_setRenderable(bool renderable) { bool rchanged = (renderable != _renderable); if (rchanged) { _renderable = renderable; setDrawMode(DrawMode::Full); updateChildren(); }; return true; }

bool TCF_AppContainer::setEnabled(bool enabled)     { return false; }
bool TCF_AppContainer::isEnabled() const            { return true; }
bool TCF_AppContainer::setFocusable(bool focusable) { return false; }
bool TCF_AppContainer::isFocusable() const          { return true; }
bool TCF_AppContainer::setFocus(bool hasfocus)      { bool hadfocus = _hasFocus; if (!TCF_DisplayObject::setFocus(hasfocus)) { return false; }; if (hadfocus != _hasFocus) { TCF_AppContainer::recalcRenderable(); }; return true; }

bool TCF_AppContainer::recalcPosition() {
  if (!_osp) { return false; };
  
  if (_fullscreen) {
    _fullscreen = false;
    setSize(_osp->dspWidth(), (_osp->dspHeight() - _osp->getStatusBarHeight() - 1)); setPosition(0,_osp->getStatusBarHeight()+1);
    _fullscreen = true;
  }
  else { setPosition(getLeft(), getTop()); };

  return true;
}

bool TCF_AppContainer::enableFullScreen(bool enable) { 
  if (!_osp) { return false; };
  if (_fullscreen == enable) { return true; };

  _fullscreen = enable;

  if (enable) {
    _prefullscreen = _previousarea;
    if (_prefullscreen.w == 0 || _prefullscreen.h == 0) { _prefullscreen.w = _osp->dspWidth()/2; _prefullscreen.h = _osp->dspHeight()/2; };
    recalcPosition();
  }
  else { setSize(uint16_t(_prefullscreen.w), uint16_t(_prefullscreen.h)); setPosition(_prefullscreen.x, _prefullscreen.y); };

  return true;
}
bool TCF_AppContainer::isFullScreen() const { return _fullscreen; }


const std::vector<struct rectArea>& TCF_AppContainer::getExternalOcclusions() { return _extocclusions; }
bool TCF_AppContainer::clearExternalOcclusions() { _extocclusions.clear(); recalcOcclusions(); recalcRenderable(); updateChildren(); return true; }
bool TCF_AppContainer::setExternalOcclusions(std::vector<struct rectArea> areas) {
  if (areas.empty()) { return false; }; // use the clear method instead
  _extocclusions.clear();
  for (auto& o : areas) { if (occludedByArea(o)) { _extocclusions.push_back(o); }; };
  recalcOcclusions();
  recalcRenderable();
  updateChildren();
  return true;
}
bool TCF_AppContainer::addExternalOcclusion(struct rectArea area) { if (occludedByArea(area)) { _extocclusions.push_back(area); recalcOcclusions(); recalcRenderable(); updateChildren(); }; return true; }

bool TCF_AppContainer::recalcOcclusions() {
  if (!TCF_Container::recalcOcclusions()) { return false; };
  if (_extocclusions.empty() || _fullscreen) { return true; };
  for (auto& o : _extocclusions) { _occlusions.push_back(o); };
  return true;
}


bool TCF_AppContainer::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_AppContainer::draw(bool force) { return TCF_Container::draw(force); }






















TCF_Bitmap::TCF_Bitmap() { _type = DOType::Bitmap; reset(); }
TCF_Bitmap::~TCF_Bitmap() {  }

bool TCF_Bitmap::reset() {
  if (!TCF_DisplayObject::reset()) { return false; }; 

  _width = 0;
  _height = 0;
  
  _rotate90 = 0;
  _mirror = false;
  _transparent = true;

  return true;
}

bool TCF_Bitmap::setSize(uint16_t w, uint16_t h)            { return false; }
bool TCF_Bitmap::setTextAlign(TextAlign tax, TextAlign tay) { return false; }
bool TCF_Bitmap::setPadding(int16_t xp, int16_t yp)         { return false; }
bool TCF_Bitmap::setStr(const String& str)                  { return false; }
bool TCF_Bitmap::setMaxStrLen(uint32_t maxlen)              { return false; }
bool TCF_Bitmap::setStrCommand(const String& strcommand)    { return false; }
bool TCF_Bitmap::setUnderlineHeight(uint8_t thickness)      { return false; }
bool TCF_Bitmap::setUnderlineTop(int16_t top)               { return false; }

#ifdef TPC_HW_RA8875
  bool TCF_Bitmap::setBackColor(uint16_t clr)      { return false; }
  bool TCF_Bitmap::setForeColor(uint16_t clr)      { return false; }
  bool TCF_Bitmap::setFontSize(uint8_t size)       { return false; }
  bool TCF_Bitmap::useDefaultFontSize(bool enable) { return false; }
#else
  bool TCF_Bitmap::setFont(const uint8_t* font) { return false; }
#endif

bool TCF_Bitmap::setCornerRound(int16_t radius) { return false; }
bool TCF_Bitmap::enableBorder(bool enable)      { return false; }

bool    TCF_Bitmap::setRotate90(uint8_t rotate90) { bool rchanged = (rotate90 != _rotate90); if (!rchanged) { return true; }; _rotate90 = rotate90; setDrawMode(DrawMode::Full); return true; }
uint8_t TCF_Bitmap::getRotate90() const           { return _rotate90; }
bool    TCF_Bitmap::setMirror(bool enable)        { bool mchanged = (enable != _mirror); if (!mchanged) { return true; }; _mirror = enable; setDrawMode(DrawMode::Full); return true; }
bool    TCF_Bitmap::isMirrored() const            { return _mirror; }
bool    TCF_Bitmap::setTransparent(bool enable)   { bool tchanged = (enable != _transparent); if (!tchanged) { return true; }; _transparent = enable; setDrawMode(DrawMode::Full); return true; }
bool    TCF_Bitmap::isTransparent() const         { return _transparent; }

bool TCF_Bitmap::setBitmap(const TCF_Bitmap_Struct& bitmap) { _bmap = bitmap; _width = _bmap.width; _height = _bmap.height; setDrawMode(DrawMode::Full); return true; }

bool TCF_Bitmap::setEventCommand(EventType event, const String& command) { return false; }

bool TCF_Bitmap::draw(bool force) {
  if (!TCF_DisplayObject::draw(force)) { return false; };

  #ifdef TPC_HW_RA8875
    return false;

  #elif defined(TPC_HW_RA6963)
    if (_drawmode != DrawMode::Partial) { _osp->dspDrawBitmap(_x, _y, _bmap, _transparent, _invert, _rotate90, _mirror); };
    
  #else
    return false;
  #endif
  
  return TCF_DisplayObject::_postDrawEvent();
}

















TCF_HLine::TCF_HLine() { _type = DOType::HLine; reset(); }
TCF_HLine::~TCF_HLine() {  }

bool TCF_HLine::reset() { 
  if (!TCF_DisplayObject::reset()) { return false; }; 
  
  _focusable = false;
  _cornerround = 0;

  return true;
}

bool TCF_HLine::setTextAlign(TextAlign tax, TextAlign tay) { return false; }
bool TCF_HLine::setPadding(int16_t xp, int16_t yp)         { return false; }
bool TCF_HLine::setStr(const String& str)                  { return false; }
bool TCF_HLine::setMaxStrLen(uint32_t maxlen)              { return false; }
bool TCF_HLine::setStrCommand(const String& strcommand)    { return false; }
bool TCF_HLine::setUnderlineHeight(uint8_t thickness)      { return false; }
bool TCF_HLine::setUnderlineTop(int16_t top)               { return false; }

bool TCF_HLine::setEventCommand(EventType event, const String& command) { return false; }

bool TCF_HLine::draw(bool force) {
  if (!TCF_DisplayObject::draw(force)) { return false; };

  #ifdef TPC_HW_RA8875
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetGraphicsMode();
      _osp->dspDrawLine(_x, _y, int16_t(_clipw), int16_t(_cliph), _backclr);
    };

  #elif defined(TPC_HW_RA6963)
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetColorIndex((_invert ? 0 : 1));
      _osp->dspDrawHLine(_x, _y, uint16_t(_clipw), uint8_t(_cliph));
    };
    
  #else
    return false;
  #endif
  
  return TCF_DisplayObject::_postDrawEvent();
}





TCF_VLine::TCF_VLine() { _type = DOType::VLine; reset(); }
TCF_VLine::~TCF_VLine() {  }

bool TCF_VLine::draw(bool force) {
  if (!TCF_DisplayObject::draw(force)) { return false; };

  #ifdef TPC_HW_RA8875
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetGraphicsMode();
      _osp->dspDrawLine(_x, _y, int16_t(_clipw), int16_t(_cliph), _backclr);
    };

  #elif defined(TPC_HW_RA6963)
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetColorIndex((_invert ? 0 : 1));
      _osp->dspDrawVLine(_x, _y, uint16_t(_clipw), uint8_t(_cliph));
    };

  #else
    return false;
  #endif
  
  return TCF_DisplayObject::_postDrawEvent();
}











TCF_Label::TCF_Label() { _type = DOType::Label; reset(); }
TCF_Label::~TCF_Label() {  }

bool TCF_Label::reset() { 
  if (!TCF_DisplayObject::reset()) { return false; }; 
  
  _focusable = false;

  _cornerround = 0;

  _border = false;

  return true;
}

bool TCF_Label::setFocusable(bool focusable) { return false; }

bool TCF_Label::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_Label::draw(bool force) {
  if (!TCF_DisplayObject::draw(force)) { return false; };

  #ifdef TPC_HW_RA8875
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetGraphicsMode();
      if (getCornerRound() > 0) { _osp->dspFillRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound(), _backclr); if (hasBorder()) { _osp->dspDrawRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound(), _foreclr); }; }
      else                      { _osp->dspFillRect(_x, _y, int16_t(_clipw), int16_t(_cliph), _backclr);                        if (hasBorder()) { _osp->dspDrawRect(_x, _y, int16_t(_clipw), int16_t(_cliph), _foreclr); }; };
    }
    else if (_strpreviousarea.w != 0 && _strpreviousarea.h != 0) { _osp->dspSetGraphicsMode(); _osp->dspFillRect(_strpreviousarea.x, _strpreviousarea.y, _strpreviousarea.w, _strpreviousarea.h, _backclr); };

    if (_strclipped.length() > 0 && ((_strtop + _osp->dspFontHeight(getFontSize())) <= (_top + _cliph))) {
      _osp->dspSetTextMode();
      _osp->dspSetFontSize(getFontSize());
      _osp->dspDrawString((_x + _strleft), (_y + _strtop), _foreclr, _strclipped);
    };
    
    _strpreviousarea.x = (_x + _strleft); _strpreviousarea.y = (_y + _strtop); _strpreviousarea.w = (int16_t(_osp->dspFontWidth(getFontSize())) * int16_t(_str.length())); _strpreviousarea.h = int16_t(_osp->dspFontHeight(getFontSize()));

  #elif defined(TPC_HW_RA6963)
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetColorIndex((!_invert ? 0 : 1));
      if (getCornerRound() > 0) { _osp->dspFillRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound()); if (hasBorder()) { _osp->dspSetColorIndex((_invert ? 0 : 1)); _osp->dspDrawRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound()); }; }
      else                      { _osp->dspFillRect(_x, _y, int16_t(_clipw), int16_t(_cliph));                        if (hasBorder()) { _osp->dspSetColorIndex((_invert ? 0 : 1)); _osp->dspDrawRect(_x, _y, int16_t(_clipw), int16_t(_cliph)); }; };
    }
    else { 
      if (_underlinepreviousarea.w != 0 && _underlinepreviousarea.h != 0) { _osp->dspSetColorIndex((!_invert ? 0 : 1)); _osp->dspDrawHLine(_underlinepreviousarea.x, _underlinepreviousarea.y, uint16_t(_underlinepreviousarea.w), uint8_t(_underlinepreviousarea.h)); };
      if (_strpreviousarea.w       != 0 && _strpreviousarea.h       != 0) { _osp->dspSetColorIndex((!_invert ? 0 : 1)); _osp->dspFillRect(_strpreviousarea.x, _strpreviousarea.y, _strpreviousarea.w, _strpreviousarea.h); };
    };

    if (_strclipped.length() > 0 && ((_strtop + _osp->dspFontHeight(getFont())) <= (_top + _cliph))) {
      _osp->dspSetColorIndex((_invert ? 0 : 1));
      _osp->dspSetFont(getFont());
      _osp->dspDrawString((_x + _strleft), (_y + _strtop), _strclipped);
      _strpreviousarea.x = (_x + _strleft); _strpreviousarea.y = (_y + _strtop); _strpreviousarea.w = int16_t(_osp->dspStringWidth(_strclipped, getFont())); _strpreviousarea.h = int16_t(_osp->dspFontHeight(getFont()));
      if (_underline > 0 && _strpreviousarea.w > 0) { 
        _underlinepreviousarea.x = _strpreviousarea.x;
        _underlinepreviousarea.y = (_strpreviousarea.y + int16_t(_osp->dspFontHeight(getFont())) + int16_t(_underlinetop));
        _underlinepreviousarea.w = _strpreviousarea.w;
        _underlinepreviousarea.h = int16_t(_underline);
        _osp->dspDrawHLine(_underlinepreviousarea.x, _underlinepreviousarea.y, uint16_t(_underlinepreviousarea.w), uint8_t(_underlinepreviousarea.h)); 
      };
    };
  #endif
  
  return TCF_DisplayObject::_postDrawEvent();
}











TCF_Button::TCF_Button() { _type = DOType::Button; reset(); }
TCF_Button::~TCF_Button() { }

bool TCF_Button::reset() { 
  if (!TCF_DisplayObject::reset()) { return false; };
  _border = true;
  return true;
}

bool TCF_Button::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_Button::draw(bool force) {
  if (!TCF_DisplayObject::draw(force)) { return false; };

  #ifdef TPC_HW_RA8875
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetGraphicsMode();
      if (getCornerRound() > 0) { _osp->dspFillRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound(), _backclr); if (hasBorder()) { _osp->dspDrawRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound(), _foreclr); }; }
      else                      { _osp->dspFillRect(_x, _y, int16_t(_clipw), int16_t(_cliph), _backclr);                        if (hasBorder()) { _osp->dspDrawRect(_x, _y, int16_t(_clipw), int16_t(_cliph), _foreclr); }; };
    }
    else if (_strpreviousarea.w != 0 && _strpreviousarea.h != 0) { _osp->dspSetGraphicsMode(); _osp->dspFillRect(_strpreviousarea.x, _strpreviousarea.y, _strpreviousarea.w, _strpreviousarea.h, _backclr); };

    if (_strclipped.length() > 0 && ((_strtop + _osp->dspFontHeight(getFontSize())) <= (_top + _cliph))) {
      _osp->dspSetTextMode();
      _osp->dspSetFontSize(getFontSize());
      _osp->dspDrawString((_x + _strleft), (_y + _strtop), _foreclr, _strclipped);
    };
    
    _strpreviousarea.x = (_x + _strleft); _strpreviousarea.y = (_y + _strtop); _strpreviousarea.w = (int16_t(_osp->dspFontWidth(getFontSize())) * int16_t(_str.length())); _strpreviousarea.h = int16_t(_osp->dspFontHeight(getFontSize()));

  #elif defined(TPC_HW_RA6963)
    if (_drawmode != DrawMode::Partial) {
      _osp->dspSetColorIndex((!_invert ? 0 : 1));
      if (getCornerRound() > 0) { _osp->dspFillRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound()); if (hasBorder()) { _osp->dspSetColorIndex((_invert ? 0 : 1)); _osp->dspDrawRoundRect(_x, _y, int16_t(_clipw), int16_t(_cliph), getCornerRound()); }; }
      else                      { _osp->dspFillRect(_x, _y, int16_t(_clipw), int16_t(_cliph));                        if (hasBorder()) { _osp->dspSetColorIndex((_invert ? 0 : 1)); _osp->dspDrawRect(_x, _y, int16_t(_clipw), int16_t(_cliph)); }; };
    }
    else { 
      if (_underlinepreviousarea.w != 0 && _underlinepreviousarea.h != 0) { _osp->dspSetColorIndex((!_invert ? 0 : 1)); _osp->dspDrawHLine(_underlinepreviousarea.x, _underlinepreviousarea.y, uint16_t(_underlinepreviousarea.w), uint8_t(_underlinepreviousarea.h)); };
      if (_strpreviousarea.w       != 0 && _strpreviousarea.h       != 0) { _osp->dspSetColorIndex((!_invert ? 0 : 1)); _osp->dspFillRect(_strpreviousarea.x, _strpreviousarea.y, _strpreviousarea.w, _strpreviousarea.h); };
    };

    if (_strclipped.length() > 0 && ((_strtop + _osp->dspFontHeight(getFont())) <= (_top + _cliph))) {
      _osp->dspSetColorIndex((_invert ? 0 : 1));
      _osp->dspSetFont(getFont());
      _osp->dspDrawString((_x + _strleft), (_y + _strtop), _strclipped);
      _strpreviousarea.x = (_x + _strleft); _strpreviousarea.y = (_y + _strtop); _strpreviousarea.w = int16_t(_osp->dspStringWidth(_strclipped, getFont())); _strpreviousarea.h = int16_t(_osp->dspFontHeight(getFont()));
      if (_underline > 0 && _strpreviousarea.w > 0) { 
        _underlinepreviousarea.x = _strpreviousarea.x;
        _underlinepreviousarea.y = (_strpreviousarea.y + int16_t(_osp->dspFontHeight(getFont())) + int16_t(_underlinetop));
        _underlinepreviousarea.w = _strpreviousarea.w;
        _underlinepreviousarea.h = int16_t(_underline);
        _osp->dspDrawHLine(_underlinepreviousarea.x, _underlinepreviousarea.y, uint16_t(_underlinepreviousarea.w), uint8_t(_underlinepreviousarea.h)); 
      };
    };
  #endif
  
  return TCF_DisplayObject::_postDrawEvent();
}
















TCF_TextBox::TCF_TextBox() { _type = DOType::TextBox; reset(); }
TCF_TextBox::~TCF_TextBox() { }

bool TCF_TextBox::reset() {
  if (!TCF_DisplayObject::reset()) { return false; }
  _wordwrap = false;
  _wordwrapresize = false;
  _obscure = false;
  _cursorposition = 0;
  return true;
}

bool TCF_TextBox::setWordWrap(bool wordwrap, bool wordwrapresize) {
  _wordwrap = wordwrap;
  _wordwrapresize = wordwrapresize;
  return true;
}

bool TCF_TextBox::getWordWrap() const { return _wordwrap; }
bool TCF_TextBox::getWordWrapResize() const { return _wordwrapresize; }

bool TCF_TextBox::setObscure(bool obscure) { _obscure = obscure; return true; }
bool TCF_TextBox::getObscure() const { return _obscure; }

bool TCF_TextBox::setCursorPosition(uint32_t cursorposition) { _cursorposition = cursorposition; return true; }
uint32_t TCF_TextBox::getCursorPosition() const { return _cursorposition; }

bool TCF_TextBox::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_TextBox::draw(bool force) { return false; }
















TCF_ComboBox::TCF_ComboBox() { _type = DOType::ComboBox; reset(); }
TCF_ComboBox::~TCF_ComboBox() { }

bool TCF_ComboBox::reset() {
  if (!TCF_TextBox::reset()) { return false; }
  _lastinput = 0;
  _resetautocomplete = 1000;
  _isexpanded = false;
  _maxexpandedcount = 6;
  _allowfreetext = false;
  _selectedstr = "";
  _selectedindex = -1;
  _listitems.clear();
  return true;
}

bool TCF_ComboBox::addItem(const String& item) { if (hasItem(item)) { return false; }; _listitems.push_back(item); return true; }

bool TCF_ComboBox::removeItem(const String& item) {
  auto it = std::find(_listitems.begin(), _listitems.end(), item);
  if (it == _listitems.end()) { return false; }
  _listitems.erase(it);
  return true;
}

bool TCF_ComboBox::hasItem(const String& item) const { return std::find(_listitems.begin(), _listitems.end(), item) != _listitems.end(); }

int16_t TCF_ComboBox::getItemIndex(const String& item) const { auto it = std::find(_listitems.begin(), _listitems.end(), item); return it != _listitems.end() ? std::distance(_listitems.begin(), it) : -1; }

int16_t TCF_ComboBox::getItemCount() const { return _listitems.size(); }

bool TCF_ComboBox::clearItems() { _listitems.clear(); return true; }

const std::vector<String>& TCF_ComboBox::getItems() const { return _listitems; }

bool TCF_ComboBox::fillFromCommand(const String& fwcommand) {
  // Placeholder
  return false;
}

bool TCF_ComboBox::selectItem(const String& item) {
  int16_t index = getItemIndex(item);
  if (index < 0 && !_allowfreetext) { return false; }
  _selectedstr = item;
  _selectedindex = index;
  _str = item;
  return true;
}

bool TCF_ComboBox::selectIndex(int16_t index) {
  if (index < 0 || index >= (int16_t)_listitems.size()) { return false; }
  _selectedindex = index;
  _selectedstr = _listitems[index];
  _str = _selectedstr;
  return true;
}

String TCF_ComboBox::getSelectedItem() const { return _selectedstr; }
int16_t TCF_ComboBox::getSelectedIndex() const { return _selectedindex; }

void TCF_ComboBox::setExpanded(bool expanded) { _isexpanded = expanded; }
bool TCF_ComboBox::isExpanded() const { return _isexpanded; }

void TCF_ComboBox::setAllowFreeText(bool allow) { _allowfreetext = allow; }
bool TCF_ComboBox::allowsFreeText() const { return _allowfreetext; }

void TCF_ComboBox::setMaxVisibleItems(uint8_t count) { _maxexpandedcount = count; }
uint8_t TCF_ComboBox::getMaxVisibleItems() const { return _maxexpandedcount; }

void TCF_ComboBox::setAutocompleteResetDelay(uint32_t ms) { _resetautocomplete = ms; }
uint32_t TCF_ComboBox::getAutocompleteResetDelay() const { return _resetautocomplete; }

bool TCF_ComboBox::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_ComboBox::draw(bool force) { return false; }














TCF_CheckBox::TCF_CheckBox() { _type = DOType::CheckBox; reset(); }
TCF_CheckBox::~TCF_CheckBox() { }

bool TCF_CheckBox::reset() {
  if (!TCF_DisplayObject::reset()) { return false; }
  _checked = false;
  return true;
}

bool TCF_CheckBox::setChecked(bool checked) { _checked = checked; return true; }
bool TCF_CheckBox::getChecked() { return _checked; }

bool TCF_CheckBox::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_CheckBox::draw(bool force) { return false; }











TCF_Toggle::TCF_Toggle() { _type = DOType::Toggle; reset(); }
TCF_Toggle::~TCF_Toggle() {  }

bool TCF_Toggle::reset() { if (!TCF_CheckBox::reset()) { return false; }; return true; }

bool TCF_Toggle::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_Toggle::draw(bool force) { return false; }













TCF_SpinButton::TCF_SpinButton() { _type = DOType::SpinButton; reset(); }
TCF_SpinButton::~TCF_SpinButton() { }

bool TCF_SpinButton::reset() {
  if (!TCF_DisplayObject::reset()) { return false; }

  _val    = 0.0;
  _irate  = 1.0;
  _minval = 0.0;
  _maxval = 100.0;

  _usemin = false;
  _usemax = false;

  _allownegative = true;
  _allowdecimal = true;
  
  _roundrobin = true;
  _showstr = true;

  _str = "0.00";

  return true;
}

bool TCF_SpinButton::setSpinValue(double value) {
  if (!_allownegative && value < 0) { value = abs(value); };
  if (!_allowdecimal) { value = double(int32_t(value)); };
  if (_usemin && value < _minval) { value = _roundrobin ? _maxval : _minval; };
  if (_usemax && value > _maxval) { value = _roundrobin ? _minval : _maxval; };

  if (_val == value) { return true; };

  _val = value;
  _str = _allowdecimal ? String(_val, 2) : String(int32_t(_val));

  if (_showstr) { setDrawMode(DrawMode::Full); };

  return true;
}

double TCF_SpinButton::getSpinValue()                          { return _val; }
bool   TCF_SpinButton::setStr(const String& str)               { return false; }
bool   TCF_SpinButton::setStrCommand(const String& strcommand) { return false; }

bool TCF_SpinButton::enableRoundRobin(bool enable) { _roundrobin = enable; return true; }
bool TCF_SpinButton::roundRobinEnabled()           { return _roundrobin; }

bool TCF_SpinButton::enableShowStr(bool enable) { if (enable == _showstr) { return true; }; _showstr = enable; setDrawMode(DrawMode::Full); return true; }
bool TCF_SpinButton::showingStr()               { return _showstr; }

bool TCF_SpinButton::incrementSpinValue() { return setSpinValue(_val + _irate); }
bool TCF_SpinButton::decrementSpinValue() { return setSpinValue(_val - _irate); }

bool TCF_SpinButton::setIncrementRate(double irate) { _irate = (irate < 0) ? -irate : irate; return true; }
double TCF_SpinButton::getIncrementRate()           { return _irate; }

bool TCF_SpinButton::setMinValue(double min) { _minval = min; setSpinValue(_val); return true; }
double TCF_SpinButton::getMinValue()         { return _minval; }

bool TCF_SpinButton::setMaxValue(double max) { _maxval = max; setSpinValue(_val); return true; }
double TCF_SpinButton::getMaxValue()         { return _maxval; }

bool TCF_SpinButton::setUseMinValue(bool use) { _usemin = use; setSpinValue(_val); return true; }
bool TCF_SpinButton::getUseMinValue()         { return _usemin; }

bool TCF_SpinButton::setUseMaxValue(bool use) { _usemax = use; setSpinValue(_val); return true; }
bool TCF_SpinButton::getUseMaxValue()         { return _usemax; }

bool TCF_SpinButton::setAllowNegativeValues(bool allow) { _allownegative = allow; setSpinValue(_val); return true; }
bool TCF_SpinButton::getAllowNegativeValues()           { return _allownegative; }

bool TCF_SpinButton::setAllowDecimalValues(bool allow) { _allowdecimal = allow; setSpinValue(_val); return true; }
bool TCF_SpinButton::getAllowDecimalValues()           { return _allowdecimal; }

bool TCF_SpinButton::setEventCommand(EventType event, const String& command) {
  return TCF_DisplayObject::setEventCommand(event, command);
}

bool TCF_SpinButton::draw(bool force) { return false; }