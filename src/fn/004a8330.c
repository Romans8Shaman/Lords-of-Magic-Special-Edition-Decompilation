/* Rebuilt from lomse.exe FUN_004a8330 @ 0x004a8330 (35 bytes, __thiscall).
 * Source: Ghidra 12.2 decompilation, cleaned by tools/gen.py. Behaviour-match target, not byte-match. */
#include "lom.h"


#define LOM_SELF_004a8330 1
int __thiscall rb_004a8330(void *this,int param_1,int param_2)

{
  int iVar1;
  
  /* PATCH v1.01h (original-game fix): same missing-map case as 004a8300. Return
   * "nothing here" (0) instead of reading through the NULL tile object list at +0x64. */
  if (*(int *)((int)this + 100) == 0) {
    return 0;
  }
  iVar1 = *(int *)(*(int *)((int)this + 100) + param_1 * 8);
  while( true ) {
    if (iVar1 == 0) {
      return 0;
    }
    if (*(int *)(iVar1 + 4) == param_2) break;
    iVar1 = *(int *)(iVar1 + 0x3c);
  }
  return iVar1;
}
