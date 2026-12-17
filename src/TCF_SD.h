#ifndef TCF_SD_H
#define TCF_SD_H
  #include "TCF.h"

  struct SDFileInfo {
      String name;
      uint32_t size;    // in bytes
      bool isDirectory;
      
      TTime created;
      TTime modified;
  };
#endif