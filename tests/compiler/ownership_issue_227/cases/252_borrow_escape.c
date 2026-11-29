/* Issue #252 dangling reference (negative): borrow of a local resource escapes. */
#include <stdio.h>
#include "cplus/cplus.h"
resource struct File { FILE *h; };
void File_drop(File *f){ if(f->h){fclose(f->h); f->h=0;} }
FILE *bad(void){
  File f; f.h=fopen("/tmp/cplus_borrow_probe.txt","w");
  FILE *b = f.h;
  return b;
}
int main(void){ (void)bad(); return 0; }
