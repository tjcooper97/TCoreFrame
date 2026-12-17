#include "TCF.h"

TCF tcf;

// _framLoadThreads() needs to be fixed

void setup() { tcf.begin(); }
void loop()  { tcf.runThreads(); }