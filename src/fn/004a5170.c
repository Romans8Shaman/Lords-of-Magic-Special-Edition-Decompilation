/* Rebuilt from lomse.exe FUN_004a5170 @ 0x004a5170 (80 bytes, __thiscall).
 * Source: Ghidra 12.2 decompilation, cleaned by tools/gen.py. Behaviour-match target, not byte-match. */
#include "lom.h"


#define LOM_SELF_004a5170 1
int __thiscall rb_004a5170(void *this,int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  
  iVar1 = *(int *)((int)this + 0x5c);
  /* PATCH v1.01h (original-game fix): sibling of 004a51c0. When the map failed to load,
   * width (+0x5c) or height (+0x60) is 0 and the modulo operations crash with an integer
   * division by zero. Return tile index 0 instead. */
  if (iVar1 <= 0 || *(int *)((int)this + 0x60) <= 0) {
    return 0;
  }
  if (param_1 < 0) {
    param_1 = param_1 % iVar1 + iVar1;
  }
  else if (iVar1 <= param_1) {
    param_1 = param_1 % iVar1;
  }
  iVar2 = *(int *)((int)this + 0x60);
  if (param_2 < 0) {
    return (param_2 % iVar2 + iVar2) * iVar1 + param_1;
  }
  if (iVar2 <= param_2) {
    param_2 = param_2 % iVar2;
  }
  return param_2 * iVar1 + param_1;
}
