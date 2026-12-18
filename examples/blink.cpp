#include <TCF.h>

TCF tcf;

void setup() {
  tcf.begin();
  tcf.registerThread("blink", true, 500, 0, 5000);
  tcf.initThread("blink", &thread_blink);
}

void loop() { tcf.runThreads(); }


bool LEDISON = false;
void thread_blink() { tcf.setBoardRGB(false,false,(LEDISON)); LEDISON = !LEDISON; }