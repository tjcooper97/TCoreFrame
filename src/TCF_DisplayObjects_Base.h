#ifndef TCF_DISPLAYOBJECTS_BASE_H
#define TCF_DISPLAYOBJECTS_BASE_H
  #include "Arduino.h"
  #include "TCF.h"

  #define DObj_MaxNameLength 30

  struct rectArea { int16_t x; int16_t y; int16_t w; int16_t h; };


  class TCF; // Forward declaration
  class TCF_Container; // Forward declaration
  class TCF_DisplayObject {
    protected:
      TCF* _osp; 

      TCF_Container* _parent;
      String _name;

      DOType _type;

      uint16_t _pageindex;

      int16_t _left;
      int16_t _top;
      int16_t _x;
      int16_t _y;
      struct rectArea _previousarea;

      uint16_t _width;
      uint16_t _height;
      uint16_t _clipw;
      uint16_t _cliph;

      TextAlign _tax;
      TextAlign _tay;

      int16_t _xpad;
      int16_t _ypad;

      String   _str;
      String   _strclipped;
      String   _strcommand; // if this is blank then just use str as is, otherwise str will be the (1st) output of whatever command is put here
      uint32_t _maxstrlen;

      // these two are relative to the dobjs position, so theyre offsetting from the dobjs left and top
      int16_t _strleft;
      int16_t _strtop;
      struct rectArea _strpreviousarea;
      bool _alignText();

      uint8_t _underline; // 0 is no underline, else this is the thickness of the underline
      int16_t _underlinetop; // this is an offsetting value, its relative to the default position of the underline
      struct rectArea _underlinepreviousarea;
      
      #ifdef TPC_HW_RA8875
        uint16_t _backclr;
        uint16_t _foreclr;
        uint8_t  _fontsize;
        bool     _usedefaultfontsize;
      #else
        bool _invert;
        const uint8_t* _font;
      #endif

      int16_t _cornerround;

      bool _border;

      bool _renderable;
        virtual bool _setRenderable(bool renderable);
      bool _visible;
      bool _enabled;
      bool _hasFocus;
      bool _focusable;

      DrawMode _drawmode;
        bool _postDrawEvent();

      std::map<EventType, String> _eventMap;

    public:
      TCF_DisplayObject();
      virtual ~TCF_DisplayObject();

      virtual bool reset();
      
      TCF*         getTCFInstance() const;
      virtual bool setTCFInstance(TCF* osp);
      
      TCF_Container* getParent() const;
      virtual bool setParent(TCF_Container* parent);
      bool    setName(const String& name);
      String  getName() const;

      DOType getType() const;

      bool     setPageIndex(uint16_t pageindex);
      uint16_t getPageIndex() const;

      virtual bool setPosition(int16_t left, int16_t top);
      bool     recalcXY();
      int16_t  getLeft() const;
      int16_t  getTop() const;
      int16_t  getX() const;
      int16_t  getY() const;

      const rectArea& getPreviousDrawArea();

      virtual bool setSize(uint16_t w, uint16_t h);
      bool     recalcClippedSize();
      uint16_t getWidth() const;
      uint16_t getHeight() const;

      virtual bool setTextAlign(TextAlign tax, TextAlign tay);
      TextAlign getTextAlignX() const;
      TextAlign getTextAlignY() const;

      virtual bool setPadding(int16_t xp, int16_t yp);
      int16_t getPaddingX() const;
      int16_t getPaddingY() const;

      virtual bool setStr(const String& str);
      String   getStr() const;
      bool     recalcClippedStr();
      virtual bool setMaxStrLen(uint32_t maxlen);
      uint32_t getMaxStrLen();
      virtual bool setStrCommand(const String& strcommand);
      String   getStrCommand() const;

      uint8_t getUnderlineHeight();
      virtual bool setUnderlineHeight(uint8_t thickness);
      int16_t getUnderlineTop();
      virtual bool setUnderlineTop(int16_t top);
      
      #ifdef TPC_HW_RA8875
        virtual bool setBackColor(uint16_t clr);
        virtual bool setForeColor(uint16_t clr);
        uint16_t     getBackColor();
        uint16_t     getForeColor();
        virtual bool setFontSize(uint8_t size);
        uint8_t      getFontSize();
        virtual bool useDefaultFontSize(bool enable);
        bool         isDefaultFontSize() const;
      #else
        virtual bool   setFont(const uint8_t* font);
        const uint8_t* getFont();
        bool           setInvert(bool invert);
        bool           isInverted();
      #endif

      virtual bool setCornerRound(int16_t radius);
      virtual int16_t getCornerRound();

      virtual bool enableBorder(bool enable);
      virtual bool hasBorder() const;

      bool moveUp();
      bool moveDown();
      bool moveToTop();
      bool moveToBottom();

      virtual bool recalcRenderable();
      bool coveredByArea(const rectArea& a) const;
      bool occludedByArea(const rectArea& a) const;
      bool isRenderable() const;
      virtual bool setVisible(bool visible);
      bool isVisible() const;
      virtual bool setEnabled(bool enabled);
      virtual bool isEnabled() const;
      virtual bool setFocusable(bool focusable);
      virtual bool isFocusable() const;
      virtual bool setFocus(bool hasfocus);
      bool hasFocus() const;

      bool     setDrawMode(DrawMode drawmode);
      bool     setDrawModeAtLeast(DrawMode drawmode);
      DrawMode getDrawMode() const;

      const std::map<EventType, String>& getEventCommands();
      virtual bool setEventCommand(EventType event, const String& command);
      String       getEventCommand(EventType event) const;

      virtual bool draw(bool force = false); // call this in every draw to test if you can draw or not, this will not do any drawing
  };
  



 // ****************** you have to offset your areas to clear for undrawing while scrolling to work right
  class TCF_Container : public TCF_DisplayObject {
    protected:
      std::vector<std::unique_ptr<TCF_Container>>     _containers;
      std::vector<std::unique_ptr<TCF_DisplayObject>> _dobjs;

      std::vector<struct rectArea> _areastoclear;

      std::vector<String> _pagenames;
      uint16_t _activepage;

      uint16_t _currscrollx;
      uint16_t _currscrolly;

      uint16_t _maxscrollx;
      uint16_t _maxscrolly;

      std::vector<struct rectArea> _occlusions;

      bool _childDrawReq;
      bool _drawChildren(bool force);

    public:
      TCF_Container();
      virtual ~TCF_Container();

      virtual bool reset() override;

      bool setTCFInstance(TCF* osp) override;

      bool setPosition(int16_t left, int16_t top) override;
      bool setSize(uint16_t w, uint16_t h) override;
      
      bool setVisible(bool visible) override;
      
      const std::vector<std::unique_ptr<TCF_Container>>&     getChildContainers();
      const std::vector<std::unique_ptr<TCF_DisplayObject>>& getChildDisplayObjects();

      bool clearChildren();

      bool addChildContainer(std::unique_ptr<TCF_Container> container);
      bool deleteChildContainer(TCF_Container* container);
      TCF_Container* getChildContainer(const String& name);

      bool addDisplayObject(std::unique_ptr<TCF_DisplayObject> obj);
      bool deleteDisplayObject(TCF_DisplayObject* obj);
      TCF_DisplayObject* getDisplayObject(const String& name);

      bool moveChildUp(const String& name);
      bool moveChildDown(const String& name);
      bool moveChildToTop(const String& name);
      bool moveChildToBottom(const String& name);

      const std::vector<struct rectArea>& getAreasToClear();

      const std::vector<String>& getPageNames();
      bool     setActivePage(uint16_t pageindex);
      uint16_t getActivePage() const;
      String   getActivePageName() const;

      bool     setScrollPosition(uint16_t x, uint16_t y);
      uint16_t getScrollPositionX() const;
      uint16_t getScrollPositionY() const;
      uint16_t getMaxScrollPositionX() const;
      uint16_t getMaxScrollPositionY() const;

      bool getShowScrollBarX() const;
      bool getShowScrollBarY() const;

      const std::vector<struct rectArea>& getOcclusions();
      virtual bool recalcOcclusions();
      
      bool recalcChildOcclusions();
      bool recalcChildRenderable();
      bool recalcChildXY();
      bool updateChildren();
      bool setChildDrawReq();
      bool getChildDrawReq() const;
      
      bool areaWasAffected(const rectArea& area, bool cleararea = true);

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  class TCF_AppContainer : public TCF_Container {
    protected:
      std::vector<struct rectArea> _extocclusions;

      struct rectArea _prefullscreen;
      bool _fullscreen;

      bool _sysapp;
      
      bool _setRenderable(bool renderable) override;
      
    public:
      TCF_AppContainer();
      virtual ~TCF_AppContainer();

      virtual bool reset() override;

      bool setParent(TCF_Container* parent) override;
      
      bool setSysApp(const bool& sysapp);
      bool isSysApp() const;

      bool setCornerRound(int16_t radius) override;
      
      bool setPosition(int16_t left, int16_t top) override;
      bool setSize(uint16_t w, uint16_t h) override;

      int16_t getCornerRound() override;

      bool enableBorder(bool enable) override;
      bool hasBorder() const override;

      bool recalcRenderable() override;

      bool setEnabled(bool enabled) override;
      bool isEnabled() const override;
      bool setFocusable(bool focusable) override;
      bool isFocusable() const override;
      bool setFocus(bool hasfocus) override;

      bool recalcPosition();
      bool enableFullScreen(bool enable);
      bool isFullScreen() const;

      const std::vector<struct rectArea>& getExternalOcclusions();
      bool clearExternalOcclusions();
      bool setExternalOcclusions(std::vector<struct rectArea> areas);
      bool addExternalOcclusion(struct rectArea area);
      
      virtual bool recalcOcclusions() override;

      bool setEventCommand(EventType event, const String& command) override;
      bool draw(bool force = false) override;
  };
  








  class TCF_Bitmap : public TCF_DisplayObject {
    protected:
      TCF_Bitmap_Struct _bmap;

      uint8_t _rotate90;
      bool    _mirror;
      bool    _transparent;

    public:
      TCF_Bitmap();
      virtual ~TCF_Bitmap();

      virtual bool reset() override;

      bool setSize(uint16_t w, uint16_t h) override;
      bool setTextAlign(TextAlign tax, TextAlign tay) override;
      bool setPadding(int16_t xp, int16_t yp) override;
      bool setStr(const String& str) override;
      bool setMaxStrLen(uint32_t maxlen) override;
      bool setStrCommand(const String& strcommand) override;
      bool setUnderlineHeight(uint8_t thickness) override;
      bool setUnderlineTop(int16_t top) override;

      #ifdef TPC_HW_RA8875
        bool setBackColor(uint16_t clr) override;
        bool setForeColor(uint16_t clr) override;
        bool setFontSize(uint8_t size) override;
        bool useDefaultFontSize(bool enable) override;
      #else
        bool setFont(const uint8_t* font) override;
      #endif

      bool setCornerRound(int16_t radius) override;
      bool enableBorder(bool enable) override;

      bool    setRotate90(uint8_t rotate90);
      uint8_t getRotate90() const;
      bool    setMirror(bool enable);
      bool    isMirrored() const;
      bool    setTransparent(bool enable);
      bool    isTransparent() const;

      bool setBitmap(const TCF_Bitmap_Struct& bitmap);

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };








  class TCF_HLine : public TCF_DisplayObject {
    public:
      TCF_HLine();
      virtual ~TCF_HLine();

      virtual bool reset() override;

      virtual bool setTextAlign(TextAlign tax, TextAlign tay) override;
      virtual bool setPadding(int16_t xp, int16_t yp) override;
      virtual bool setStr(const String& str) override;
      virtual bool setMaxStrLen(uint32_t maxlen) override;
      virtual bool setStrCommand(const String& strcommand) override;
      virtual bool setUnderlineHeight(uint8_t thickness) override;
      virtual bool setUnderlineTop(int16_t top) override;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };

  class TCF_VLine : public TCF_HLine {
    public:
      TCF_VLine();
      virtual ~TCF_VLine();

      virtual bool draw(bool force = false) override;
  };





  class TCF_Label : public TCF_DisplayObject {
    public:
      TCF_Label();
      virtual ~TCF_Label();

      virtual bool reset() override;
      
      bool setFocusable(bool focusable) override;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };

  class TCF_Button : public TCF_DisplayObject {
    public:
      TCF_Button();
      virtual ~TCF_Button();

      virtual bool reset() override;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  class TCF_TextBox: public TCF_DisplayObject {
    protected:
      bool _wordwrap;
      bool _wordwrapresize;
      bool _obscure;

      uint32_t _cursorposition;

    public:
      TCF_TextBox();
      virtual ~TCF_TextBox();

      virtual bool reset() override;

      bool setWordWrap(bool wordwrap, bool wordwrapresize);
      bool getWordWrap() const;
      bool getWordWrapResize() const;
      bool setObscure(bool obscure);
      bool getObscure() const;

      bool     setCursorPosition(uint32_t cursorposition);
      uint32_t getCursorPosition() const;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  class TCF_ComboBox : public TCF_TextBox {
    protected:
      uint32_t _lastinput;
      uint32_t _resetautocomplete;

      bool    _isexpanded;
      uint8_t _maxexpandedcount;

      bool _allowfreetext;

      /*
        _selectedstr is what should be showing on the display inside the combobox
        typing changes the value in _str
        if there is a matching item in the list, _selectedstr will be the first item to match whats been typed (autocomplete fashion)
        if there is no item that can be matched on
          if _allowfreetext == true then _selectedstr = _str
          else _selectedstr = the closest match (and if nothing is close, default to the 1st item)
        upon entering focus, if _allowfreetext == false, set _str to ""
        when a key is pressed, _lastinput = millis(). After _resetautocomplete millis has passed, if !_allowfreetext then clear value in _str
        when you clear _str, _selectedstr should not change from whatever it last was unless _allowfreetext == true (and if _allowfreetext == true we shouldn't be auto clearing _str like that)
      */
      String   _selectedstr;
      int16_t _selectedindex;

      std::vector<String> _listitems;

    public:
      TCF_ComboBox();
      virtual ~TCF_ComboBox();

      virtual bool reset() override;

      bool    addItem(const String& item);
      bool    removeItem(const String& item);
      bool    hasItem(const String& item) const;
      int16_t getItemIndex(const String& item) const;
      int16_t getItemCount() const;
      bool    clearItems();
      const std::vector<String>& getItems() const;

      bool fillFromCommand(const String& fwcommand);

      bool    selectItem(const String& item);
      bool    selectIndex(int16_t index);
      String  getSelectedItem() const;
      int16_t getSelectedIndex() const;

      void    setExpanded(bool expanded);
      bool    isExpanded() const;
      void    setAllowFreeText(bool allow);
      bool    allowsFreeText() const;
      void    setMaxVisibleItems(uint8_t count);
      uint8_t getMaxVisibleItems() const;

      void     setAutocompleteResetDelay(uint32_t ms);
      uint32_t getAutocompleteResetDelay() const;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  class TCF_CheckBox : public TCF_DisplayObject {
    protected:
      bool _checked;

    public:
      TCF_CheckBox();
      virtual ~TCF_CheckBox();

      virtual bool reset() override;

      bool setChecked(bool checked);
      bool getChecked();

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  class TCF_Toggle: public TCF_CheckBox {
    public:
      TCF_Toggle();
      virtual ~TCF_Toggle();

      virtual bool reset() override;

      bool setEventCommand(EventType event, const String& command) override;

      bool draw(bool force = false) override;
  };
  




  // NOT DONE
  class TCF_TabStrip : public TCF_DisplayObject {
    protected:
      bool _floating; // if true then tabs look like individual buttons, else they will look like a standard tab interface
      
      bool _allowwraping; // if true then create however many rows of tabs are needed and can fit on the display without moving the y position upwards

      uint16_t _fixedwidth; // if 0 then auto width, else use this defined width for each tab

    public:
      TCF_TabStrip();
      virtual ~TCF_TabStrip();

      virtual bool reset() override;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  class TCF_SpinButton : public TCF_DisplayObject {
    protected:
      double _val;
      double _irate;
      double _minval;
      double _maxval;

      bool _usemin;
      bool _usemax;

      bool _allownegative;
      bool _allowdecimal;

      bool _roundrobin;
      bool _showstr;

    public:
      TCF_SpinButton();
      virtual ~TCF_SpinButton();

      virtual bool reset() override;

      bool   setSpinValue(double value);
      bool   incrementSpinValue();
      bool   decrementSpinValue();
      double getSpinValue();
      bool   setStr(const String& str) override;
      bool   setStrCommand(const String& strcommand) override;

      bool enableRoundRobin(bool enable);
      bool roundRobinEnabled();

      bool enableShowStr(bool enable);
      bool showingStr();

      bool   setIncrementRate(double irate); // abs value
      double getIncrementRate();
      
      bool   setMinValue(double min);
      double getMinValue();
      bool   setMaxValue(double max);
      double getMaxValue();
      
      bool setUseMinValue(bool use);
      bool getUseMinValue();
      bool setUseMaxValue(bool use);
      bool getUseMaxValue();

      bool setAllowNegativeValues(bool allow);
      bool getAllowNegativeValues();
      bool setAllowDecimalValues(bool allow);
      bool getAllowDecimalValues();

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  // NOT DONE
  class TCF_ProgressBar : public TCF_DisplayObject {
    public:
      TCF_ProgressBar();
      virtual ~TCF_ProgressBar();

      virtual bool reset() override;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
  




  class TCF_ListView : public TCF_DisplayObject {
    protected:
      std::vector<TCF_Listview_Item_Struct> _list;

      bool _showCheckbox;
      bool _showArrow;

    public:
      TCF_ListView();
      virtual ~TCF_ListView();

      uint16_t getItemCount();
      uint16_t getColumnCount();

      String addItem(const String& newstr);
      String getItem(const uint16_t itempos);
      String setItem(const uint16_t itempos, const String& newstr);
      String removeItem(const uint16_t itempos);

      String getSubItem(const uint16_t itempos, const uint8_t subitempos);
      String setSubItem(const uint16_t itempos, const uint8_t subitempos, const String& newstr);

      bool setBitmap(const uint16_t itempos, const TCF_Bitmap_Struct& bitmap);

      virtual bool reset() override;

      bool setEventCommand(EventType event, const String& command) override;

      virtual bool draw(bool force = false) override;
  };
#endif