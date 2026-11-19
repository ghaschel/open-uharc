/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00423250 | FUN_00423250 | verified
 * Reset PPM predictor-history and adaptive filter state.
 */
// [UHARC function map]
// Original: FUN_00423250 @ 00423250
// Responsibility: Reset PPM predictor-history and adaptive filter state.
// Module: ppm_class_predictor
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:26878: Clears predictor arena,
// initializes distance at 0x462cd8 to 2 and per-phase history slots at stride 0x7c; structural
// counterpart of ALZ 0x4156b0.
// [/UHARC function map]

void ppm_reset_class_predictor(void)

{
  int iVar2;
  int iVar1;
  undefined4 extraout_ECX;
  
  crt_memset(0xffffffff,0);
  DAT_00462cd8 = 2;
  iVar2 = 0;
  do {
    iVar1 = iVar2 + 0x7c;
    *(undefined4 *)((int)&DAT_0046498c + iVar2) = extraout_ECX;
    *(undefined4 *)((int)&DAT_00464990 + iVar2) = extraout_ECX;
    *(undefined4 *)((int)&DAT_00464994 + iVar2) = extraout_ECX;
    iVar2 = iVar1;
  } while (iVar1 != 0x1f0);
  return;
}

/* 004232a0 | FUN_004232a0 | verified
 * Compute or replay next PPM predictor, sign and context row.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_004232a0 @ 004232a0
// Responsibility: Compute or replay next PPM predictor, sign and context row.
// Module: ppm_class_predictor
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:26902: Cached 8-byte records or six
// predictor taps, class-specific phase/row selection, then cache append; matches sel_step second
// half in ppm_blk_cost.c and PPM predictor logic.
// [/UHARC function map]

void ppm_predict_next_class_context(void)

{
  undefined4 uVar1;
  undefined1 uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int *piVar6;
  uint uVar7;
  
  iVar4 = DAT_00464924;
  if ((DAT_00483935 == '\0') && (DAT_004803b8 < DAT_00480388)) {
    iVar4 = DAT_004803b8 * 8;
    DAT_004803b8 = DAT_004803b8 + 1;
    DAT_004803c4 = *(int *)(iVar4 + DAT_0048038c);
    DAT_00483932 = *(undefined1 *)(iVar4 + 4 + DAT_0048038c);
    DAT_0048392f = *(char *)(iVar4 + 5 + DAT_0048038c);
  }
  else {
    if (DAT_00483934 < 7) {
      _DAT_004630ec = 0;
      DAT_004630f0 = DAT_00462cdc;
      DAT_004630f4 = DAT_00462cdc * 2 - DAT_00462ce0;
      uVar7 = DAT_004803c0 - DAT_00462cd4 & 0x7f;
      DAT_0046492c = *(int *)(&DAT_00462eec + uVar7 * 4);
      DAT_00464928 = DAT_00464924;
      DAT_00464924 = DAT_00464920;
      iVar3 = DAT_00464948 - DAT_0046491c;
      DAT_0046491c = DAT_00464948;
      iVar4 = DAT_00464940 * DAT_0046492c +
              DAT_00464930 * DAT_00464948 + DAT_00464944 * 0x10 + DAT_00464934 * iVar3 +
              DAT_00464938 * DAT_00464920 + DAT_0046493c * iVar4;
      iVar5 = iVar4 >> 0x1f;
      _DAT_004630f8 = (int)((iVar4 + iVar5 * -0x10) - (uint)(iVar5 << 3 < 0)) >> 4;
      DAT_004630fc = *(undefined4 *)(&DAT_00462eec + uVar7 * 4);
      DAT_00463100 = *(undefined4 *)(&DAT_00462eec + (DAT_004803c0 - DAT_00462cd8 & 0x7fU) * 4);
      DAT_0048392f = (&DAT_004630ec)[DAT_00462cd0 * 4];
      if (3 < DAT_00462cd0) {
        DAT_0048392f = DAT_0048392f + (char)DAT_00462cdc;
      }
      if (DAT_00483934 == 5) {
        DAT_0048392f = DAT_0048392f + -0x80;
        DAT_004803c4 = 0x2e9;
      }
      else {
        DAT_004803c4 = 0x2ed;
      }
      iVar4 = _DAT_004630ec;
      DAT_00464920 = iVar3;
      if (DAT_0046498c == 0) {
        DAT_004803c4 = DAT_004803c4 + 1;
      }
      else if (DAT_00464990 == 0) {
        DAT_004803c4 = DAT_004803c4 + 2;
      }
      else if (DAT_00464994 == 0) {
        DAT_004803c4 = DAT_004803c4 + 3;
      }
    }
    else {
      uVar1 = (&DAT_00464924)[DAT_004803d0 * 0x1f];
      (&DAT_00464924)[DAT_004803d0 * 0x1f] = (&DAT_00464920)[DAT_004803d0 * 0x1f];
      (&DAT_00464928)[DAT_004803d0 * 0x1f] = uVar1;
      (&DAT_00464920)[DAT_004803d0 * 0x1f] =
           (&DAT_00464948)[DAT_004803d0 * 0x1f] - (&DAT_0046491c)[DAT_004803d0 * 0x1f];
      (&DAT_0046491c)[DAT_004803d0 * 0x1f] = (&DAT_00464948)[DAT_004803d0 * 0x1f];
      iVar4 = (&DAT_00464940)[DAT_004803d0 * 0x1f] * DAT_00462ce4 +
              (&DAT_00464944)[DAT_004803d0 * 0x1f] * 0x10 +
              (&DAT_00464930)[DAT_004803d0 * 0x1f] * (&DAT_00464948)[DAT_004803d0 * 0x1f] +
              (&DAT_00464934)[DAT_004803d0 * 0x1f] * (&DAT_00464920)[DAT_004803d0 * 0x1f] +
              (&DAT_00464938)[DAT_004803d0 * 0x1f] * (&DAT_00464924)[DAT_004803d0 * 0x1f] +
              (&DAT_0046493c)[DAT_004803d0 * 0x1f] * (&DAT_00464928)[DAT_004803d0 * 0x1f];
      iVar3 = iVar4 >> 0x1f;
      iVar4 = (int)((iVar4 + iVar3 * -0x10) - (uint)(iVar3 << 3 < 0)) >> 4;
      if (*(uint *)(&DAT_0046497c + DAT_004803d0 * 0x7c) <
          *(uint *)(&DAT_00464978 + DAT_004803d0 * 0x7c)) {
        DAT_004630ec = *(char *)(&DAT_00464944 + DAT_004803d0 * 0x1f);
      }
      else {
        DAT_004630ec = (char)iVar4;
      }
      if (DAT_00483934 == 7) {
        DAT_0048392f = DAT_004630ec + -0x80;
        DAT_004803c4 = DAT_004803d0 + 0x2f1;
        if ((&DAT_0046498c)[DAT_004803d0 * 0x1f] == 0) {
          DAT_004803c4 = DAT_004803d0 + 0x2f3;
        }
        else if ((&DAT_00464990)[DAT_004803d0 * 0x1f] == 0) {
          DAT_004803c4 = DAT_004803d0 + 0x2f5;
        }
        else if ((&DAT_00464994)[DAT_004803d0 * 0x1f] == 0) {
          DAT_004803c4 = DAT_004803d0 + 0x2f7;
        }
        DAT_00483932 = (&DAT_00464b0c)[DAT_004803d0];
      }
      else {
        DAT_0048392f = DAT_004630ec;
        if (DAT_00483934 == 8) {
          if ((&DAT_0046498c)[DAT_004803d0 * 0x1f] == 0) {
            iVar3 = 2;
          }
          else {
            iVar3 = DAT_004803d0;
          }
          DAT_004803c4 = iVar3 + 0x2f9;
          DAT_00483932 = (&DAT_00464b0c)[DAT_004803d0];
        }
        else {
          if ((&DAT_0046498c)[DAT_004803d0 * 0x1f] == 0) {
            iVar3 = 4;
          }
          else {
            iVar3 = DAT_004803d0;
          }
          DAT_004803c4 = iVar3 + 0x2fc;
          DAT_00483932 = (&DAT_00464b0c)[DAT_004803d0];
        }
      }
    }
    _DAT_004630ec = iVar4;
    uVar2 = DAT_00483932;
    if (DAT_004803b8 < DAT_00480388) {
      piVar6 = (int *)(DAT_0048038c + DAT_004803b8 * 8);
      *piVar6 = DAT_004803c4;
      *(undefined1 *)(piVar6 + 1) = uVar2;
      DAT_004803b8 = DAT_004803b8 + 1;
      *(char *)((int)piVar6 + 5) = DAT_0048392f;
    }
  }
  return;
}

/* 00423650 | FUN_00423650 | verified
 * Train PPM class-specific adaptive predictors using the current symbol.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00423650 @ 00423650
// Responsibility: Train PPM class-specific adaptive predictors using the current symbol.
// Module: ppm_class_predictor
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27039: Updates eleven filter errors and
// picks every 16 events; scans 128-entry distance ring and six predictors, or higher-class phase
// histories. Matches sel_step first half in ppm_blk_cost.c; structural counterpart ALZ 0x415ab0.
// [/UHARC function map]

void __fastcall ppm_update_class_predictor(undefined4 param_1,byte param_2)

{
  char cVar1;
  char cVar2;
  byte bVar3;
  int iVar4;
  byte in_AL;
  uint uVar5;
  undefined *puVar6;
  int iVar7;
  undefined4 *puVar8;
  uint uVar9;
  int iVar10;
  int iVar11;
  uint uVar12;
  int iVar13;
  uint local_44 [4];
  int local_34;
  int local_30;
  int local_2c;
  int local_28;
  int local_24;
  int local_20;
  int local_1c;
  byte local_18;
  
  iVar11 = DAT_004803d0;
  local_18 = param_2;
  if ((DAT_00483935 == '\0') && (DAT_004803b8 < DAT_00480388)) {
    return;
  }
  if (DAT_00483934 < 7) {
    if (DAT_00483934 == 6) {
      local_20 = (int)(char)in_AL;
    }
    else {
      local_20 = in_AL - 0x80;
    }
    local_24 = local_20 - DAT_00462cdc;
    uVar5 = (char)(DAT_004630f8 - (char)local_20) * 0x10;
    uVar9 = DAT_0046494c + (&DAT_0045ecd0)[uVar5 & 0xfff];
    DAT_00464950 = DAT_00464950 + (&DAT_0045ecd0)[uVar5 - DAT_0046491c & 0xfff];
    DAT_00464954 = DAT_00464954 + (&DAT_0045ecd0)[DAT_0046491c + uVar5 & 0xfff];
    DAT_00464958 = DAT_00464958 + (&DAT_0045ecd0)[uVar5 - DAT_00464920 & 0xfff];
    DAT_0046495c = DAT_0046495c + (&DAT_0045ecd0)[DAT_00464920 + uVar5 & 0xfff];
    DAT_00464960 = DAT_00464960 + (&DAT_0045ecd0)[uVar5 - DAT_00464924 & 0xfff];
    DAT_00464964 = DAT_00464964 + (&DAT_0045ecd0)[DAT_00464924 + uVar5 & 0xfff];
    DAT_00464968 = DAT_00464968 + (&DAT_0045ecd0)[uVar5 - DAT_00464928 & 0xfff];
    DAT_0046496c = DAT_0046496c + (&DAT_0045ecd0)[DAT_00464928 + uVar5 & 0xfff];
    DAT_00464970 = DAT_00464970 + (&DAT_0045ecd0)[uVar5 - DAT_0046492c & 0xfff];
    DAT_00464974 = DAT_00464974 + (&DAT_0045ecd0)[uVar5 + DAT_0046492c & 0xfff];
    _DAT_00464988 = _DAT_00464988 + 1;
    DAT_00464948 = (int)(char)((char)local_20 - (char)DAT_00464944);
    DAT_00464944 = local_20;
    DAT_0046494c = uVar9;
    if ((_DAT_00464988 & 0xf) == 0) {
      iVar10 = 1;
      iVar11 = 0;
      DAT_0046494c = 0;
      puVar8 = &DAT_00464920;
      do {
        if ((uint)puVar8[0xc] < uVar9) {
          uVar9 = puVar8[0xc];
          iVar11 = iVar10;
        }
        iVar10 = iVar10 + 1;
        puVar8[0xc] = 0;
        puVar8 = puVar8 + 1;
      } while (iVar10 < 0xb);
      switch(iVar11) {
      case 1:
        if (-0x20 < DAT_00464930) {
          DAT_00464930 = DAT_00464930 + -1;
        }
        break;
      case 2:
        if (DAT_00464930 < 0x20) {
          DAT_00464930 = DAT_00464930 + 1;
        }
        break;
      case 3:
        if (-0x20 < DAT_00464934) {
          DAT_00464934 = DAT_00464934 + -1;
        }
        break;
      case 4:
        if (DAT_00464934 < 0x20) {
          DAT_00464934 = DAT_00464934 + 1;
        }
        break;
      case 5:
        if (-0x20 < DAT_00464938) {
          DAT_00464938 = DAT_00464938 + -1;
        }
        break;
      case 6:
        if (DAT_00464938 < 0x20) {
          DAT_00464938 = DAT_00464938 + 1;
        }
        break;
      case 7:
        if (-0x20 < DAT_0046493c) {
          DAT_0046493c = DAT_0046493c + -1;
        }
        break;
      case 8:
        if (DAT_0046493c < 0x20) {
          DAT_0046493c = DAT_0046493c + 1;
        }
        break;
      case 9:
        if (-0x20 < DAT_0046493c) {
          DAT_00464940 = DAT_00464940 + -1;
        }
        break;
      case 10:
        if (DAT_0046493c < 0x20) {
          DAT_00464940 = DAT_00464940 + 1;
        }
      }
    }
    *(int *)(&DAT_00462eec + (DAT_004803c0 & 0x7f) * 4) = local_24;
    if ((*(uint *)(&DAT_0043b8dc + DAT_00462cd0 * 4) & DAT_004803c0) == 0) {
      uVar9 = 0xffff;
      iVar11 = 8;
      DAT_00462cd4 = 2;
      DAT_00462cd8 = 2;
      uVar5 = 2;
      do {
        uVar12 = *(int *)(&DAT_00462eec + (DAT_004803c0 - 1 & 0x7f) * 4) -
                 *(int *)(&DAT_00462eec + ((DAT_004803c0 - 1) - uVar5 & 0x7f) * 4) & 0xfff;
        local_2c = uVar12 * 4;
        local_28 = (DAT_004803c0 - uVar5 & 0x7f) * 4;
        local_1c = (&DAT_0045ecd0)
                   [*(int *)(&DAT_00462eec + (DAT_004803c0 & 0x7f) * 4) -
                    *(int *)(&DAT_00462eec + local_28) & 0xfff] + (&DAT_0045ecd0)[uVar12];
        uVar12 = (&DAT_0045ecd0)
                 [*(int *)(&DAT_00462eec + (DAT_004803c0 & 0x7f) * 4) -
                  *(int *)(&DAT_00462eec + local_28) & 0xfff] + (&DAT_0045ecd0)[uVar12] +
                 (&DAT_0045ecd0)
                 [*(int *)(&DAT_00462eec + (DAT_004803c0 - 2 & 0x7f) * 4) -
                  *(int *)(&DAT_00462eec + ((DAT_004803c0 - 2) - uVar5 & 0x7f) * 4) & 0xfff];
        *(uint *)(iVar11 + 0x462cec) = ((uint)(*(int *)(iVar11 + 0x462cec) * 0xd) >> 4) + uVar12;
        if (*(uint *)(iVar11 + 0x462cec) < *(uint *)(DAT_00462cd4 * 4 + 0x462cec)) {
          DAT_00462cd4 = uVar5;
        }
        if (uVar12 < uVar9) {
          uVar9 = uVar12;
          DAT_00462cd8 = uVar5;
        }
        uVar5 = uVar5 + 1;
        iVar11 = iVar11 + 4;
      } while (uVar5 < 0x7c);
    }
    local_44[0] = local_20 - _DAT_004630ec;
    local_44[1] = local_20 - DAT_004630f0;
    local_44[2] = local_20 - DAT_004630f4;
    local_44[3] = local_20 - _DAT_004630f8;
    local_34 = local_24 - DAT_004630fc;
    DAT_00462cd0 = 0;
    iVar10 = 0;
    local_30 = local_24 - DAT_00463100;
    iVar11 = 0;
    puVar6 = &DAT_00463104;
    do {
      uVar9 = DAT_004803c0 & 0xff;
      *(int *)(puVar6 + 0x400) = *(int *)(puVar6 + 0x400) - *(int *)(puVar6 + uVar9 * 4);
      iVar13 = *(int *)(&DAT_0043b8f4 + (*(uint *)((int)local_44 + iVar10) & 0x1ff) * 4);
      *(int *)(puVar6 + uVar9 * 4) = iVar13;
      *(int *)(puVar6 + 0x400) = *(int *)(puVar6 + 0x400) + iVar13;
      if (*(int *)(puVar6 + 0x400) < (int)(&DAT_00463504)[DAT_00462cd0 * 0x101]) {
        DAT_00462cd0 = iVar11;
      }
      iVar10 = iVar10 + 4;
      iVar11 = iVar11 + 1;
      puVar6 = puVar6 + 0x404;
    } while (iVar11 < 6);
    DAT_00462ce0 = DAT_00462cdc;
    DAT_0046498c = DAT_0046498c * 0x100 + (uint)param_2;
    DAT_00464990 = DAT_00464990 * 0x100 + *(int *)(&DAT_0043c0f4 + (uint)param_2 * 4);
    DAT_00464994 = DAT_00464994 * 0x100 + *(int *)(&DAT_0043c8f4 + (uint)param_2 * 4);
    DAT_00462cdc = local_20;
  }
  else {
    iVar10 = DAT_004803d0 * 0x7c;
    iVar13 = DAT_004803d0 * 0x1f;
    (&DAT_00464b0c)[DAT_004803d0] = DAT_00483932;
    if (DAT_00483934 < 8) {
      iVar7 = in_AL - 0x80;
    }
    else {
      iVar7 = (int)(char)in_AL;
    }
    local_20._0_1_ = (char)iVar7;
    uVar9 = (char)(DAT_004630ec - (char)local_20) * 0x10;
    iVar4 = (&DAT_0046491c)[iVar13];
    (&DAT_0046494c)[iVar11 * 0x1f] = (&DAT_0046494c)[iVar11 * 0x1f] + (&DAT_0045ecd0)[uVar9 & 0xfff]
    ;
    iVar13 = (&DAT_0046491c)[iVar13];
    (&DAT_00464950)[iVar11 * 0x1f] =
         (&DAT_00464950)[iVar11 * 0x1f] + (&DAT_0045ecd0)[uVar9 - iVar4 & 0xfff];
    (&DAT_00464954)[iVar11 * 0x1f] =
         (&DAT_00464954)[iVar11 * 0x1f] + (&DAT_0045ecd0)[iVar13 + uVar9 & 0xfff];
    (&DAT_00464958)[iVar11 * 0x1f] =
         (&DAT_00464958)[iVar11 * 0x1f] +
         (&DAT_0045ecd0)[uVar9 - (&DAT_00464920)[iVar11 * 0x1f] & 0xfff];
    (&DAT_0046495c)[iVar11 * 0x1f] =
         (&DAT_0046495c)[iVar11 * 0x1f] +
         (&DAT_0045ecd0)[(&DAT_00464920)[iVar11 * 0x1f] + uVar9 & 0xfff];
    (&DAT_00464960)[iVar11 * 0x1f] =
         (&DAT_00464960)[iVar11 * 0x1f] +
         (&DAT_0045ecd0)[uVar9 - (&DAT_00464924)[iVar11 * 0x1f] & 0xfff];
    (&DAT_00464964)[iVar11 * 0x1f] =
         (&DAT_00464964)[iVar11 * 0x1f] +
         (&DAT_0045ecd0)[(&DAT_00464924)[iVar11 * 0x1f] + uVar9 & 0xfff];
    (&DAT_00464968)[iVar11 * 0x1f] =
         (&DAT_00464968)[iVar11 * 0x1f] +
         (&DAT_0045ecd0)[uVar9 - (&DAT_00464928)[iVar11 * 0x1f] & 0xfff];
    (&DAT_0046496c)[iVar11 * 0x1f] =
         (&DAT_0046496c)[iVar11 * 0x1f] +
         (&DAT_0045ecd0)[(&DAT_00464928)[iVar11 * 0x1f] + uVar9 & 0xfff];
    (&DAT_00464970)[iVar11 * 0x1f] =
         (&DAT_00464970)[iVar11 * 0x1f] + (&DAT_0045ecd0)[uVar9 - DAT_00462ce4 & 0xfff];
    (&DAT_00464974)[iVar11 * 0x1f] =
         (&DAT_00464974)[iVar11 * 0x1f] + (&DAT_0045ecd0)[uVar9 + DAT_00462ce4 & 0xfff];
    cVar1 = *(char *)(&DAT_00464944 + iVar11 * 0x1f);
    *(int *)(&DAT_00464978 + iVar10) =
         *(int *)(&DAT_00464978 + iVar10) +
         *(int *)(&DAT_0043d0f4 + (uint)(byte)(DAT_004630ec - (char)local_20) * 4);
    cVar2 = *(char *)(&DAT_00464944 + iVar11 * 0x1f);
    *(int *)(&DAT_0046497c + iVar10) =
         *(int *)(&DAT_0046497c + iVar10) +
         *(int *)(&DAT_0043d0f4 + (uint)(byte)(cVar1 - (char)local_20) * 4);
    DAT_00462ce4 = (int)(char)((char)local_20 - cVar2);
    iVar13 = *(int *)(&DAT_00464988 + iVar10);
    (&DAT_00464948)[iVar11 * 0x1f] = DAT_00462ce4;
    *(int *)(&DAT_00464988 + iVar10) = iVar13 + 1;
    bVar3 = (&DAT_00464988)[iVar10];
    (&DAT_00464944)[iVar11 * 0x1f] = iVar7;
    if ((bVar3 & 0xf) == 0) {
      iVar7 = 1;
      iVar13 = 0;
      uVar9 = (&DAT_0046494c)[iVar11 * 0x1f];
      (&DAT_0046494c)[iVar11 * 0x1f] = 0;
      puVar8 = &DAT_00464920 + iVar11 * 0x1f;
      do {
        if ((uint)puVar8[0xc] < uVar9) {
          uVar9 = puVar8[0xc];
          iVar13 = iVar7;
        }
        iVar7 = iVar7 + 1;
        puVar8[0xc] = 0;
        puVar8 = puVar8 + 1;
      } while (iVar7 < 0xb);
      switch(iVar13) {
      case 1:
        if (-0x20 < (&DAT_00464930)[iVar11 * 0x1f]) {
          (&DAT_00464930)[iVar11 * 0x1f] = (&DAT_00464930)[iVar11 * 0x1f] + -1;
        }
        break;
      case 2:
        if ((&DAT_00464930)[iVar11 * 0x1f] < 0x20) {
          (&DAT_00464930)[iVar11 * 0x1f] = (&DAT_00464930)[iVar11 * 0x1f] + 1;
        }
        break;
      case 3:
        if (-0x20 < (&DAT_00464934)[iVar11 * 0x1f]) {
          (&DAT_00464934)[iVar11 * 0x1f] = (&DAT_00464934)[iVar11 * 0x1f] + -1;
        }
        break;
      case 4:
        if ((&DAT_00464934)[iVar11 * 0x1f] < 0x20) {
          (&DAT_00464934)[iVar11 * 0x1f] = (&DAT_00464934)[iVar11 * 0x1f] + 1;
        }
        break;
      case 5:
        if (-0x20 < (&DAT_00464938)[iVar11 * 0x1f]) {
          (&DAT_00464938)[iVar11 * 0x1f] = (&DAT_00464938)[iVar11 * 0x1f] + -1;
        }
        break;
      case 6:
        if ((&DAT_00464938)[iVar11 * 0x1f] < 0x20) {
          (&DAT_00464938)[iVar11 * 0x1f] = (&DAT_00464938)[iVar11 * 0x1f] + 1;
        }
        break;
      case 7:
        if (-0x20 < (&DAT_0046493c)[iVar11 * 0x1f]) {
          (&DAT_0046493c)[iVar11 * 0x1f] = (&DAT_0046493c)[iVar11 * 0x1f] + -1;
        }
        break;
      case 8:
        if ((&DAT_0046493c)[iVar11 * 0x1f] < 0x20) {
          (&DAT_0046493c)[iVar11 * 0x1f] = (&DAT_0046493c)[iVar11 * 0x1f] + 1;
        }
        break;
      case 9:
        if (-0x20 < (&DAT_0046493c)[iVar11 * 0x1f]) {
          (&DAT_00464940)[iVar11 * 0x1f] = (&DAT_00464940)[iVar11 * 0x1f] + -1;
        }
        break;
      case 10:
        if ((&DAT_0046493c)[iVar11 * 0x1f] < 0x20) {
          (&DAT_00464940)[iVar11 * 0x1f] = (&DAT_00464940)[iVar11 * 0x1f] + 1;
        }
      }
      if ((&DAT_00464988)[iVar10] == '\0') {
        iVar13 = *(int *)(&DAT_00464978 + iVar10);
        *(int *)(&DAT_00464978 + iVar10) = iVar13 - *(int *)(&DAT_00464980 + iVar10);
        iVar7 = *(int *)(&DAT_0046497c + iVar10);
        *(int *)(&DAT_00464980 + iVar10) = iVar13 - *(int *)(&DAT_00464980 + iVar10);
        *(int *)(&DAT_0046497c + iVar10) = iVar7 - *(int *)(&DAT_00464984 + iVar10);
        *(int *)(&DAT_00464984 + iVar10) = iVar7 - *(int *)(&DAT_00464984 + iVar10);
      }
    }
    bVar3 = DAT_00483934;
    iVar10 = DAT_00462ce4;
    if (DAT_00483934 == 9) {
      DAT_00462ce4 = DAT_00462ce8;
      DAT_00462ce8 = iVar10;
    }
    (&DAT_0046498c)[iVar11 * 0x1f] = (&DAT_0046498c)[iVar11 * 0x1f] * 0x100 + (uint)param_2;
    if (bVar3 == 7) {
      (&DAT_00464990)[iVar11 * 0x1f] =
           (&DAT_00464990)[iVar11 * 0x1f] * 0x100 + *(int *)(&DAT_0043c4f4 + (uint)param_2 * 4);
      (&DAT_00464994)[iVar11 * 0x1f] =
           (&DAT_00464994)[iVar11 * 0x1f] * 0x100 + *(int *)(&DAT_0043ccf4 + (uint)param_2 * 4);
      return;
    }
  }
  return;
}
