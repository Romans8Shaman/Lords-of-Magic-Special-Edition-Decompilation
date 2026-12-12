/* Rebuilt from lomse.exe FUN_004b23e0 @ 0x004b23e0 (91 bytes, __fastcall).
 * Source: Ghidra 12.2 decompilation, cleaned by tools/gen.py. Behaviour-match target, not byte-match. */
#include "lom.h"

#define DAT_0055ce54 (*(undefined *)0x0055ce54)
#define DAT_00584ae8 (*(undefined *)0x00584ae8)
#define FUN_00489b70 ((undefined4 (__thiscall *)(void *, int *))0x00489b70)
#define FUN_0048cc40 ((int (__fastcall *)(int))0x0048cc40)
#define FUN_0053a090 ((int (__cdecl *)(undefined1 *, ...))0x0053a090)

#define LOM_SELF_004b23e0 1
void __fastcall rb_004b23e0(int param_1)

{
  uchar _fr[0x110] __attribute__((aligned(8))); /* stack frame: locals at Ghidra offsets */
  typedef int _t_local_108;
  typedef undefined1 _t_local_104;
  typedef undefined4 _t_local_f3;
  typedef undefined4 _t_local_ef;
  typedef undefined1 _t_local_eb[235];
#define local_108 (*(_t_local_108 *)(_fr + 0x0))
#define local_104 (*(_t_local_104 *)(_fr + 0x4))
#define local_f3 (*(_t_local_f3 *)(_fr + 0x15))
#define local_ef (*(_t_local_ef *)(_fr + 0x19))
#define local_eb (*(_t_local_eb *)(_fr + 0x1d))
  
  FUN_0048cc40((int)&local_108);
  local_f3 = *(undefined4 *)(param_1 + 0x130);
  local_ef = *(undefined4 *)(param_1 + 0x134);
  local_104 = 0x53;
  /* original-game fix: bounded copy (234 chars + NUL) instead of sprintf("%s") into the 235-byte field. */
  {
    int r8_i;
    const char *r8_s = (const char *)(param_1 + 0x138);
    for (r8_i = 0; r8_i < 234 && r8_s[r8_i] != '\0'; r8_i++) ((char *)local_eb)[r8_i] = r8_s[r8_i];
    ((char *)local_eb)[r8_i] = '\0';
  }
  FUN_00489b70(&DAT_00584ae8,&local_108);
  return;
#undef local_108
#undef local_104
#undef local_f3
#undef local_ef
#undef local_eb
}
