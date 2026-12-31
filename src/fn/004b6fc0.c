/* Rebuilt from lomse.exe FUN_004b6fc0 @ 0x004b6fc0 (947 bytes, __thiscall).
 * Source: Ghidra 12.2 decompilation, cleaned by tools/gen.py. Behaviour-match target, not byte-match. */
#include "lom.h"

#define DAT_00584410 (*(uint *)0x00584410)
#define DAT_00584414 (*(int * *)0x00584414)
#define DAT_005a7b78 (*(void * *)0x005a7b78)
#define DAT_005aa12c (*(undefined4 *)0x005aa12c)
#define DAT_005aa784 (*(int *)0x005aa784)
#define DAT_005aa788 (*(int *)0x005aa788)
#define DAT_005af194 (*(undefined *)0x005af194)
#define DAT_005b0770 (*(undefined4 *)0x005b0770)
#define DAT_005cc9d4 (*(int *)0x005cc9d4)
#define FUN_0045c7b0 ((undefined4 (__fastcall *)(int))0x0045c7b0)
#define FUN_00480f70 ((undefined4 (__thiscall *)(void *, int))0x00480f70)
#define FUN_00482a20 ((undefined4 (__thiscall *)(void *, int, int, int))0x00482a20)
#define FUN_00484aa0 ((undefined4 (__thiscall *)(void *, int, int))0x00484aa0)
#define FUN_0048a400 ((undefined4 (__fastcall *)(int))0x0048a400)
#define FUN_0048c4f0 ((undefined4 (__cdecl *)(byte))0x0048c4f0)
#define FUN_0048c6a0 ((undefined4 (__stdcall *)(void))0x0048c6a0)
#define FUN_0048cdf0 ((undefined4 (__stdcall *)(void))0x0048cdf0)
#define FUN_004b6030 ((undefined4 (__stdcall *)(int))0x004b6030)
#define FUN_004b64d0 ((undefined4 (__fastcall *)(int))0x004b64d0)
#define FUN_004b6be0 ((undefined4 (__thiscall *)(void *, int, int))0x004b6be0)
#define FUN_004b6f50 ((undefined4 (__stdcall *)(int))0x004b6f50)
#define FUN_004b7380 ((undefined4 (__thiscall *)(void *, int))0x004b7380)
#define FUN_004b7890 ((int (__thiscall *)(void *, int))0x004b7890)
#define FUN_004b7a20 ((undefined4 (__stdcall *)(void))0x004b7a20)
#define FUN_004b7dd0 ((undefined4 (__fastcall *)(int))0x004b7dd0)
#define FUN_004b7f90 ((undefined4 (__stdcall *)(void))0x004b7f90)
#define FUN_004d05e0 ((undefined4 (__thiscall *)(void *, uint, int *))0x004d05e0)
#define FUN_004d4550 ((undefined4 (__fastcall *)(void *))0x004d4550)
#define iRam000015dc (*(volatile int *)0x000015dc)

#define LOM_SELF_004b6fc0 1
void __thiscall rb_004b6fc0(void *this,int param_1)

{
  void *pvVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined *puVar6;
  int iVar7;
  undefined *puVar8;
  bool bVar9;
  uchar _fr[0x10] __attribute__((aligned(8))); /* stack frame: locals at Ghidra offsets */
  typedef int _t_local_4;
#define local_4 (*(_t_local_4 *)(_fr + 0x4))
  
  if (*(void **)((int)this + 0x4b2c) == (void *)0x0) {
    iVar2 = 0;
  }
  else {
    iVar2 = FUN_004b7890(*(void **)((int)this + 0x4b2c),param_1);
  }
  if ((iVar2 != 0) && (*(int *)(iVar2 + 4) != 0)) {
    if (*(int *)((int)this + 0x4b2c) == 0) {
      iVar3 = 1;
    }
    else {
      iVar3 = FUN_004b7dd0(*(int *)((int)this + 0x4b2c));
    }
    if (param_1 == iVar3) {
      iVar2 = 1;
      while( true ) {
        iVar3 = *(int *)((int)this + 0x4b2c);
        if ((iVar3 == 0) || (iVar4 = *(int *)(iVar3 + 0x100), iVar4 < 1)) {
          iVar4 = 1;
        }
        if (iVar4 < iVar2) break;
        if (iVar3 == 0) {
          iVar3 = 1;
        }
        else {
          iVar3 = FUN_004b7dd0(iVar3);
        }
        if (iVar2 != iVar3) {
          FUN_004b6f50(iVar2);
        }
        iVar2 = iVar2 + 1;
      }
      FUN_004b64d0((int)this);
    }
    else {
      iVar3 = param_1 + -1;
      *(undefined4 *)(iVar2 + 0x21) = 1;
      *(undefined4 *)(iVar2 + 4) = 0;
      if (*(int *)((int)this + 0x4b2c) == 0) {
        bVar9 = true;
      }
      else {
        bVar9 = *(int *)(*(int *)((int)this + 0x4b2c) + 0x390) == param_1;
      }
      if (bVar9) {
        iVar2 = 0;
        iVar4 = 1;
        do {
          pvVar1 = *(void **)((int)this + 0x4b2c);
          if ((pvVar1 == (void *)0x0) || (iVar5 = *(int *)((int)pvVar1 + 0x100), iVar5 < 1)) {
            iVar5 = 1;
          }
          if (iVar5 < iVar4) break;
          if (pvVar1 == (void *)0x0) {
            iVar5 = 0;
          }
          else {
            iVar5 = FUN_004b7890(pvVar1,iVar4);
          }
          if (((iVar5 != 0) && (*(int *)(iVar5 + 0x21) == 0)) && (*(int *)(iVar5 + 4) != 0)) {
            iVar2 = iVar4;
          }
          iVar4 = iVar4 + 1;
        } while (iVar2 == 0);
        if (*(int *)((int)this + 0x4b2c) != 0) {
          *(int *)(*(int *)((int)this + 0x4b2c) + 0x390) = iVar2;
        }
      }
      iVar2 = FUN_0048a400(0x584ae8);
      if (iVar2 == 2) {
        if ((DAT_005aa784 < 0) || (0xf < DAT_005aa784)) {
          puVar8 = (undefined *)0x0;
        }
        else {
          puVar8 = &DAT_005af194 + DAT_005aa784 * 0x1d84;
        }
        /* PATCH v1.01i (original-game fix): guard NULL player pointers instead of reading NULL+0x15dc. */
        local_4 = (puVar8 != (undefined *)0x0) ? *(int *)(puVar8 + 0x15dc) : 0;
        if ((DAT_005aa788 < 0) || (0xf < DAT_005aa788)) {
          iVar2 = 0;
        }
        else {
          iVar2 = (&DAT_005b0770)[DAT_005aa788 * 0x761];
        }
      }
      else {
        iVar2 = param_1;
      }
      iVar4 = 0;
      puVar8 = &DAT_005af194;
      iVar5 = 0;
      do {
        if ((iVar5 < 0) || (0x1d83f < iVar5)) {
          puVar6 = (undefined *)0x0;
        }
        else {
          puVar6 = puVar8;
        }
        if (*(int *)(puVar6 + 0x15dc) == param_1) {
          FUN_00484aa0(&DAT_005aa12c,iVar4,1);
          if (*(int *)((int)this + 0x4b2c) == 0) {
            iVar7 = 1;
          }
          else {
            iVar7 = *(int *)(*(int *)((int)this + 0x4b2c) + 0x390);
          }
          FUN_00482a20(&DAT_005aa12c,iVar4,iVar7,0);
        }
        iVar5 = iVar5 + 0x1d84;
        iVar4 = iVar4 + 1;
        puVar8 = puVar8 + 0x1d84;
      } while (iVar5 < 0x1d840);
      iVar4 = FUN_0048a400(0x584ae8);
      if (iVar4 == 0) {
        iVar2 = *(int *)((int)this + 0x4b2c);
        if (iVar2 == 0) {
          bVar9 = true;
        }
        else {
          iVar4 = *(int *)(iVar2 + 0x390);
          iVar2 = FUN_004b7dd0(iVar2);
          bVar9 = iVar4 == iVar2;
        }
        if (bVar9) {
          iVar2 = FUN_004b6030(iVar3);
          if (-1 < iVar2) {
            FUN_004b6be0(this,iVar3,-1);
          }
          FUN_004b7a20();
        }
      }
      else {
        if (DAT_005cc9d4 == iVar3) {
          FUN_00480f70(&DAT_005aa12c,iVar3);
        }
        iVar4 = FUN_0048a400(0x584ae8);
        if ((iVar4 == 2) && ((local_4 == param_1 || (iVar2 == param_1)))) {
          iVar2 = *(int *)((int)this + 0x4b2c);
          if (iVar2 == 0) {
            bVar9 = true;
          }
          else {
            iVar4 = *(int *)(iVar2 + 0x390);
            iVar2 = FUN_004b7dd0(iVar2);
            bVar9 = iVar4 == iVar2;
          }
          if (bVar9) {
            FUN_0045c7b0(0x5aa12c);
          }
        }
      }
      FUN_004b7380(this,param_1);
      FUN_0048cdf0();
      FUN_0048c4f0((byte)param_1);
      FUN_0048c6a0();
      pvVar1 = DAT_005a7b78;
      if (((char)DAT_00584410 == '\x06') && ((DAT_00584410 & 0x100) == 0)) {
        if (*(int *)((int)DAT_005a7b78 + 0x54) == 0) {
          *(undefined4 *)((int)DAT_005a7b78 + 0x90) = 3;
          FUN_004d4550(pvVar1);
          *(undefined4 *)((int)pvVar1 + 0x90) = 0;
          *(undefined4 *)((int)pvVar1 + 0xa4) = 0;
        }
        else {
          iVar2 = *(int *)((int)DAT_005a7b78 + 0x50);
          iVar4 = *(int *)((int)DAT_005a7b78 + 0x54) + -1;
          *(int *)((int)DAT_005a7b78 + 0x54) = iVar4;
          *(undefined4 *)(iVar2 + iVar4 * 8) = 1;
          *(int *)(iVar2 + 4 + iVar4 * 8) = iVar3;
        }
        FUN_004d05e0(DAT_005a7b78,DAT_00584410,DAT_00584414);
      }
    }
  }
  if (*(int *)((int)this + 0x4b2c) != 0) {
    FUN_004b7f90();
  }
  return;
#undef local_4
}
