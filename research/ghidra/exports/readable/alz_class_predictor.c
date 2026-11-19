/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004156b0 | FUN_004156b0 | verified
 * Reset ALZ predictor-history and adaptive filter state.
 */
// [UHARC function map]
// Original: FUN_004156b0 @ 004156b0
// Responsibility: Reset ALZ predictor-history and adaptive filter state.
// Module: alz_class_predictor
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:18388: Clears predictor arena,
// initializes distance 0x44d4b8 to 2 and resets per-phase histories with 0x7c stride. Invoked at
// predictor-class changes and simulation start.
// [/UHARC function map]

void alz_reset_class_predictor(void)

{
  int iVar2;
  int iVar1;
  undefined4 extraout_ECX;
  
  crt_memset(0xffffffff,0);
  DAT_0044d4b8 = 2;
  iVar2 = 0;
  do {
    iVar1 = iVar2 + 0x7c;
    *(undefined4 *)((int)&DAT_0044f16c + iVar2) = extraout_ECX;
    *(undefined4 *)((int)&DAT_0044f170 + iVar2) = extraout_ECX;
    *(undefined4 *)((int)&DAT_0044f174 + iVar2) = extraout_ECX;
    iVar2 = iVar1;
  } while (iVar1 != 0x1f0);
  return;
}

/* 00415700 | FUN_00415700 | verified
 * Compute or replay the next predictor value, sign and literal-context row.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00415700 @ 00415700
// Responsibility: Compute or replay the next predictor value, sign and literal-context row.
// Module: alz_class_predictor
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:18412: Either replays 8-byte cached
// states or computes six predictor taps, selects class-specific row and prediction, and appends
// cache entries. src/alz_cm.c reproduces predictor/history order.
// [/UHARC function map]

void alz_predict_next_class_context(void)

{
  undefined4 uVar1;
  undefined1 uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int *piVar6;
  uint uVar7;
  
  iVar4 = DAT_0044f104;
  if ((DAT_0045ecc1 == '\0') && (DAT_0045cb80 < DAT_0045cb88)) {
    iVar4 = DAT_0045cb80 * 8;
    DAT_0045cb80 = DAT_0045cb80 + 1;
    DAT_0045cbc8 = *(int *)(iVar4 + DAT_0045cb84);
    DAT_0045ecc6 = *(undefined1 *)(iVar4 + 4 + DAT_0045cb84);
    DAT_0045ecbf = *(char *)(iVar4 + 5 + DAT_0045cb84);
  }
  else {
    if (DAT_0045ecc0 < 7) {
      _DAT_0044d8cc = 0;
      DAT_0044d8d0 = DAT_0044d4bc;
      DAT_0044d8d4 = DAT_0044d4bc * 2 - DAT_0044d4c0;
      uVar7 = DAT_0045dc9c - DAT_0044d4b4 & 0x7f;
      DAT_0044f10c = *(int *)(&DAT_0044d6cc + uVar7 * 4);
      DAT_0044f108 = DAT_0044f104;
      DAT_0044f104 = DAT_0044f100;
      iVar3 = DAT_0044f128 - DAT_0044f0fc;
      DAT_0044f0fc = DAT_0044f128;
      iVar4 = DAT_0044f120 * DAT_0044f10c +
              DAT_0044f110 * DAT_0044f128 + DAT_0044f124 * 0x10 + DAT_0044f114 * iVar3 +
              DAT_0044f118 * DAT_0044f100 + DAT_0044f11c * iVar4;
      iVar5 = iVar4 >> 0x1f;
      _DAT_0044d8d8 = (int)((iVar4 + iVar5 * -0x10) - (uint)(iVar5 << 3 < 0)) >> 4;
      DAT_0044d8dc = *(undefined4 *)(&DAT_0044d6cc + uVar7 * 4);
      DAT_0044d8e0 = *(undefined4 *)(&DAT_0044d6cc + (DAT_0045dc9c - DAT_0044d4b8 & 0x7fU) * 4);
      DAT_0045ecbf = (&DAT_0044d8cc)[DAT_0044d4b0 * 4];
      if (3 < DAT_0044d4b0) {
        DAT_0045ecbf = DAT_0045ecbf + (char)DAT_0044d4bc;
      }
      if (DAT_0045ecc0 == 5) {
        DAT_0045ecbf = DAT_0045ecbf + -0x80;
        DAT_0045cbc8 = 0x3e1;
      }
      else {
        DAT_0045cbc8 = 0x3e5;
      }
      iVar4 = _DAT_0044d8cc;
      DAT_0044f100 = iVar3;
      if (DAT_0044f16c == 0) {
        DAT_0045cbc8 = DAT_0045cbc8 + 1;
      }
      else if (DAT_0044f170 == 0) {
        DAT_0045cbc8 = DAT_0045cbc8 + 2;
      }
      else if (DAT_0044f174 == 0) {
        DAT_0045cbc8 = DAT_0045cbc8 + 3;
      }
    }
    else {
      uVar1 = (&DAT_0044f104)[DAT_0045cb98 * 0x1f];
      (&DAT_0044f104)[DAT_0045cb98 * 0x1f] = (&DAT_0044f100)[DAT_0045cb98 * 0x1f];
      (&DAT_0044f108)[DAT_0045cb98 * 0x1f] = uVar1;
      (&DAT_0044f100)[DAT_0045cb98 * 0x1f] =
           (&DAT_0044f128)[DAT_0045cb98 * 0x1f] - (&DAT_0044f0fc)[DAT_0045cb98 * 0x1f];
      (&DAT_0044f0fc)[DAT_0045cb98 * 0x1f] = (&DAT_0044f128)[DAT_0045cb98 * 0x1f];
      iVar4 = (&DAT_0044f120)[DAT_0045cb98 * 0x1f] * DAT_0044d4c4 +
              (&DAT_0044f124)[DAT_0045cb98 * 0x1f] * 0x10 +
              (&DAT_0044f110)[DAT_0045cb98 * 0x1f] * (&DAT_0044f128)[DAT_0045cb98 * 0x1f] +
              (&DAT_0044f114)[DAT_0045cb98 * 0x1f] * (&DAT_0044f100)[DAT_0045cb98 * 0x1f] +
              (&DAT_0044f118)[DAT_0045cb98 * 0x1f] * (&DAT_0044f104)[DAT_0045cb98 * 0x1f] +
              (&DAT_0044f11c)[DAT_0045cb98 * 0x1f] * (&DAT_0044f108)[DAT_0045cb98 * 0x1f];
      iVar3 = iVar4 >> 0x1f;
      iVar4 = (int)((iVar4 + iVar3 * -0x10) - (uint)(iVar3 << 3 < 0)) >> 4;
      if (*(uint *)(&DAT_0044f15c + DAT_0045cb98 * 0x7c) <
          *(uint *)(&DAT_0044f158 + DAT_0045cb98 * 0x7c)) {
        DAT_0044d8cc = *(char *)(&DAT_0044f124 + DAT_0045cb98 * 0x1f);
      }
      else {
        DAT_0044d8cc = (char)iVar4;
      }
      if (DAT_0045ecc0 == 7) {
        DAT_0045ecbf = DAT_0044d8cc + -0x80;
        DAT_0045cbc8 = DAT_0045cb98 + 0x3e9;
        if ((&DAT_0044f16c)[DAT_0045cb98 * 0x1f] == 0) {
          DAT_0045cbc8 = DAT_0045cb98 + 0x3eb;
        }
        else if ((&DAT_0044f170)[DAT_0045cb98 * 0x1f] == 0) {
          DAT_0045cbc8 = DAT_0045cb98 + 0x3ed;
        }
        else if ((&DAT_0044f174)[DAT_0045cb98 * 0x1f] == 0) {
          DAT_0045cbc8 = DAT_0045cb98 + 0x3ef;
        }
        DAT_0045ecc6 = (&DAT_0044f2ec)[DAT_0045cb98];
      }
      else {
        DAT_0045ecbf = DAT_0044d8cc;
        if (DAT_0045ecc0 == 8) {
          if ((&DAT_0044f16c)[DAT_0045cb98 * 0x1f] == 0) {
            iVar3 = 2;
          }
          else {
            iVar3 = DAT_0045cb98;
          }
          DAT_0045cbc8 = iVar3 + 0x3f1;
          DAT_0045ecc6 = (&DAT_0044f2ec)[DAT_0045cb98];
        }
        else {
          if ((&DAT_0044f16c)[DAT_0045cb98 * 0x1f] == 0) {
            iVar3 = 4;
          }
          else {
            iVar3 = DAT_0045cb98;
          }
          DAT_0045cbc8 = iVar3 + 0x3f4;
          DAT_0045ecc6 = (&DAT_0044f2ec)[DAT_0045cb98];
        }
      }
    }
    _DAT_0044d8cc = iVar4;
    uVar2 = DAT_0045ecc6;
    if (DAT_0045cb80 < DAT_0045cb88) {
      piVar6 = (int *)(DAT_0045cb84 + DAT_0045cb80 * 8);
      *piVar6 = DAT_0045cbc8;
      *(undefined1 *)(piVar6 + 1) = uVar2;
      DAT_0045cb80 = DAT_0045cb80 + 1;
      *(char *)((int)piVar6 + 5) = DAT_0045ecbf;
    }
  }
  return;
}

/* 00415ab0 | FUN_00415ab0 | verified
 * Learn ALZ class-specific adaptive predictors from the current symbol.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00415ab0 @ 00415ab0
// Responsibility: Learn ALZ class-specific adaptive predictors from the current symbol.
// Module: alz_class_predictor
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:18549: Class 5/6 path updates eleven
// error accumulators, chooses filters every 16 events and distance candidates from a 128-entry
// ring; higher classes update per-phase histories. src/alz_cm.c alz_cm_learn_step ports this
// routine.
// [/UHARC function map]

void __fastcall alz_update_class_predictor(undefined4 param_1,byte param_2)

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
  
  iVar11 = DAT_0045cb98;
  local_18 = param_2;
  if ((DAT_0045ecc1 == '\0') && (DAT_0045cb80 < DAT_0045cb88)) {
    return;
  }
  if (DAT_0045ecc0 < 7) {
    if (DAT_0045ecc0 == 6) {
      local_20 = (int)(char)in_AL;
    }
    else {
      local_20 = in_AL - 0x80;
    }
    local_24 = local_20 - DAT_0044d4bc;
    uVar5 = (char)(DAT_0044d8d8 - (char)local_20) * 0x10;
    uVar9 = DAT_0044f12c + (&DAT_004494b0)[uVar5 & 0xfff];
    DAT_0044f130 = DAT_0044f130 + (&DAT_004494b0)[uVar5 - DAT_0044f0fc & 0xfff];
    DAT_0044f134 = DAT_0044f134 + (&DAT_004494b0)[DAT_0044f0fc + uVar5 & 0xfff];
    DAT_0044f138 = DAT_0044f138 + (&DAT_004494b0)[uVar5 - DAT_0044f100 & 0xfff];
    DAT_0044f13c = DAT_0044f13c + (&DAT_004494b0)[DAT_0044f100 + uVar5 & 0xfff];
    DAT_0044f140 = DAT_0044f140 + (&DAT_004494b0)[uVar5 - DAT_0044f104 & 0xfff];
    DAT_0044f144 = DAT_0044f144 + (&DAT_004494b0)[DAT_0044f104 + uVar5 & 0xfff];
    DAT_0044f148 = DAT_0044f148 + (&DAT_004494b0)[uVar5 - DAT_0044f108 & 0xfff];
    DAT_0044f14c = DAT_0044f14c + (&DAT_004494b0)[DAT_0044f108 + uVar5 & 0xfff];
    DAT_0044f150 = DAT_0044f150 + (&DAT_004494b0)[uVar5 - DAT_0044f10c & 0xfff];
    DAT_0044f154 = DAT_0044f154 + (&DAT_004494b0)[uVar5 + DAT_0044f10c & 0xfff];
    _DAT_0044f168 = _DAT_0044f168 + 1;
    DAT_0044f128 = (int)(char)((char)local_20 - (char)DAT_0044f124);
    DAT_0044f124 = local_20;
    DAT_0044f12c = uVar9;
    if ((_DAT_0044f168 & 0xf) == 0) {
      iVar10 = 1;
      iVar11 = 0;
      DAT_0044f12c = 0;
      puVar8 = &DAT_0044f100;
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
        if (-0x20 < DAT_0044f110) {
          DAT_0044f110 = DAT_0044f110 + -1;
        }
        break;
      case 2:
        if (DAT_0044f110 < 0x20) {
          DAT_0044f110 = DAT_0044f110 + 1;
        }
        break;
      case 3:
        if (-0x20 < DAT_0044f114) {
          DAT_0044f114 = DAT_0044f114 + -1;
        }
        break;
      case 4:
        if (DAT_0044f114 < 0x20) {
          DAT_0044f114 = DAT_0044f114 + 1;
        }
        break;
      case 5:
        if (-0x20 < DAT_0044f118) {
          DAT_0044f118 = DAT_0044f118 + -1;
        }
        break;
      case 6:
        if (DAT_0044f118 < 0x20) {
          DAT_0044f118 = DAT_0044f118 + 1;
        }
        break;
      case 7:
        if (-0x20 < DAT_0044f11c) {
          DAT_0044f11c = DAT_0044f11c + -1;
        }
        break;
      case 8:
        if (DAT_0044f11c < 0x20) {
          DAT_0044f11c = DAT_0044f11c + 1;
        }
        break;
      case 9:
        if (-0x20 < DAT_0044f11c) {
          DAT_0044f120 = DAT_0044f120 + -1;
        }
        break;
      case 10:
        if (DAT_0044f11c < 0x20) {
          DAT_0044f120 = DAT_0044f120 + 1;
        }
      }
    }
    *(int *)(&DAT_0044d6cc + (DAT_0045dc9c & 0x7f) * 4) = local_24;
    if ((*(uint *)(&DAT_00437af8 + DAT_0044d4b0 * 4) & DAT_0045dc9c) == 0) {
      uVar9 = 0xffff;
      iVar11 = 8;
      DAT_0044d4b4 = 2;
      DAT_0044d4b8 = 2;
      uVar5 = 2;
      do {
        uVar12 = *(int *)(&DAT_0044d6cc + (DAT_0045dc9c - 1 & 0x7f) * 4) -
                 *(int *)(&DAT_0044d6cc + ((DAT_0045dc9c - 1) - uVar5 & 0x7f) * 4) & 0xfff;
        local_2c = uVar12 * 4;
        local_28 = (DAT_0045dc9c - uVar5 & 0x7f) * 4;
        local_1c = (&DAT_004494b0)
                   [*(int *)(&DAT_0044d6cc + (DAT_0045dc9c & 0x7f) * 4) -
                    *(int *)(&DAT_0044d6cc + local_28) & 0xfff] + (&DAT_004494b0)[uVar12];
        uVar12 = (&DAT_004494b0)
                 [*(int *)(&DAT_0044d6cc + (DAT_0045dc9c & 0x7f) * 4) -
                  *(int *)(&DAT_0044d6cc + local_28) & 0xfff] + (&DAT_004494b0)[uVar12] +
                 (&DAT_004494b0)
                 [*(int *)(&DAT_0044d6cc + (DAT_0045dc9c - 2 & 0x7f) * 4) -
                  *(int *)(&DAT_0044d6cc + ((DAT_0045dc9c - 2) - uVar5 & 0x7f) * 4) & 0xfff];
        *(uint *)(iVar11 + 0x44d4cc) = ((uint)(*(int *)(iVar11 + 0x44d4cc) * 0xd) >> 4) + uVar12;
        if (*(uint *)(iVar11 + 0x44d4cc) < *(uint *)(DAT_0044d4b4 * 4 + 0x44d4cc)) {
          DAT_0044d4b4 = uVar5;
        }
        if (uVar12 < uVar9) {
          uVar9 = uVar12;
          DAT_0044d4b8 = uVar5;
        }
        uVar5 = uVar5 + 1;
        iVar11 = iVar11 + 4;
      } while (uVar5 < 0x7c);
    }
    local_44[0] = local_20 - _DAT_0044d8cc;
    local_44[1] = local_20 - DAT_0044d8d0;
    local_44[2] = local_20 - DAT_0044d8d4;
    local_44[3] = local_20 - _DAT_0044d8d8;
    local_34 = local_24 - DAT_0044d8dc;
    DAT_0044d4b0 = 0;
    iVar10 = 0;
    local_30 = local_24 - DAT_0044d8e0;
    iVar11 = 0;
    puVar6 = &DAT_0044d8e4;
    do {
      uVar9 = DAT_0045dc9c & 0xff;
      *(int *)(puVar6 + 0x400) = *(int *)(puVar6 + 0x400) - *(int *)(puVar6 + uVar9 * 4);
      iVar13 = *(int *)(&DAT_00437b10 + (*(uint *)((int)local_44 + iVar10) & 0x1ff) * 4);
      *(int *)(puVar6 + uVar9 * 4) = iVar13;
      *(int *)(puVar6 + 0x400) = *(int *)(puVar6 + 0x400) + iVar13;
      if (*(int *)(puVar6 + 0x400) < (int)(&DAT_0044dce4)[DAT_0044d4b0 * 0x101]) {
        DAT_0044d4b0 = iVar11;
      }
      iVar10 = iVar10 + 4;
      iVar11 = iVar11 + 1;
      puVar6 = puVar6 + 0x404;
    } while (iVar11 < 6);
    DAT_0044d4c0 = DAT_0044d4bc;
    DAT_0044f16c = DAT_0044f16c * 0x100 + (uint)param_2;
    DAT_0044f170 = DAT_0044f170 * 0x100 + *(int *)(&DAT_00438310 + (uint)param_2 * 4);
    DAT_0044f174 = DAT_0044f174 * 0x100 + *(int *)(&DAT_00438b10 + (uint)param_2 * 4);
    DAT_0044d4bc = local_20;
  }
  else {
    iVar10 = DAT_0045cb98 * 0x7c;
    iVar13 = DAT_0045cb98 * 0x1f;
    (&DAT_0044f2ec)[DAT_0045cb98] = DAT_0045ecc6;
    if (DAT_0045ecc0 < 8) {
      iVar7 = in_AL - 0x80;
    }
    else {
      iVar7 = (int)(char)in_AL;
    }
    local_20._0_1_ = (char)iVar7;
    uVar9 = (char)(DAT_0044d8cc - (char)local_20) * 0x10;
    iVar4 = (&DAT_0044f0fc)[iVar13];
    (&DAT_0044f12c)[iVar11 * 0x1f] = (&DAT_0044f12c)[iVar11 * 0x1f] + (&DAT_004494b0)[uVar9 & 0xfff]
    ;
    iVar13 = (&DAT_0044f0fc)[iVar13];
    (&DAT_0044f130)[iVar11 * 0x1f] =
         (&DAT_0044f130)[iVar11 * 0x1f] + (&DAT_004494b0)[uVar9 - iVar4 & 0xfff];
    (&DAT_0044f134)[iVar11 * 0x1f] =
         (&DAT_0044f134)[iVar11 * 0x1f] + (&DAT_004494b0)[iVar13 + uVar9 & 0xfff];
    (&DAT_0044f138)[iVar11 * 0x1f] =
         (&DAT_0044f138)[iVar11 * 0x1f] +
         (&DAT_004494b0)[uVar9 - (&DAT_0044f100)[iVar11 * 0x1f] & 0xfff];
    (&DAT_0044f13c)[iVar11 * 0x1f] =
         (&DAT_0044f13c)[iVar11 * 0x1f] +
         (&DAT_004494b0)[(&DAT_0044f100)[iVar11 * 0x1f] + uVar9 & 0xfff];
    (&DAT_0044f140)[iVar11 * 0x1f] =
         (&DAT_0044f140)[iVar11 * 0x1f] +
         (&DAT_004494b0)[uVar9 - (&DAT_0044f104)[iVar11 * 0x1f] & 0xfff];
    (&DAT_0044f144)[iVar11 * 0x1f] =
         (&DAT_0044f144)[iVar11 * 0x1f] +
         (&DAT_004494b0)[(&DAT_0044f104)[iVar11 * 0x1f] + uVar9 & 0xfff];
    (&DAT_0044f148)[iVar11 * 0x1f] =
         (&DAT_0044f148)[iVar11 * 0x1f] +
         (&DAT_004494b0)[uVar9 - (&DAT_0044f108)[iVar11 * 0x1f] & 0xfff];
    (&DAT_0044f14c)[iVar11 * 0x1f] =
         (&DAT_0044f14c)[iVar11 * 0x1f] +
         (&DAT_004494b0)[(&DAT_0044f108)[iVar11 * 0x1f] + uVar9 & 0xfff];
    (&DAT_0044f150)[iVar11 * 0x1f] =
         (&DAT_0044f150)[iVar11 * 0x1f] + (&DAT_004494b0)[uVar9 - DAT_0044d4c4 & 0xfff];
    (&DAT_0044f154)[iVar11 * 0x1f] =
         (&DAT_0044f154)[iVar11 * 0x1f] + (&DAT_004494b0)[uVar9 + DAT_0044d4c4 & 0xfff];
    cVar1 = *(char *)(&DAT_0044f124 + iVar11 * 0x1f);
    *(int *)(&DAT_0044f158 + iVar10) =
         *(int *)(&DAT_0044f158 + iVar10) +
         *(int *)(&DAT_00439310 + (uint)(byte)(DAT_0044d8cc - (char)local_20) * 4);
    cVar2 = *(char *)(&DAT_0044f124 + iVar11 * 0x1f);
    *(int *)(&DAT_0044f15c + iVar10) =
         *(int *)(&DAT_0044f15c + iVar10) +
         *(int *)(&DAT_00439310 + (uint)(byte)(cVar1 - (char)local_20) * 4);
    DAT_0044d4c4 = (int)(char)((char)local_20 - cVar2);
    iVar13 = *(int *)(&DAT_0044f168 + iVar10);
    (&DAT_0044f128)[iVar11 * 0x1f] = DAT_0044d4c4;
    *(int *)(&DAT_0044f168 + iVar10) = iVar13 + 1;
    bVar3 = (&DAT_0044f168)[iVar10];
    (&DAT_0044f124)[iVar11 * 0x1f] = iVar7;
    if ((bVar3 & 0xf) == 0) {
      iVar7 = 1;
      iVar13 = 0;
      uVar9 = (&DAT_0044f12c)[iVar11 * 0x1f];
      (&DAT_0044f12c)[iVar11 * 0x1f] = 0;
      puVar8 = &DAT_0044f100 + iVar11 * 0x1f;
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
        if (-0x20 < (&DAT_0044f110)[iVar11 * 0x1f]) {
          (&DAT_0044f110)[iVar11 * 0x1f] = (&DAT_0044f110)[iVar11 * 0x1f] + -1;
        }
        break;
      case 2:
        if ((&DAT_0044f110)[iVar11 * 0x1f] < 0x20) {
          (&DAT_0044f110)[iVar11 * 0x1f] = (&DAT_0044f110)[iVar11 * 0x1f] + 1;
        }
        break;
      case 3:
        if (-0x20 < (&DAT_0044f114)[iVar11 * 0x1f]) {
          (&DAT_0044f114)[iVar11 * 0x1f] = (&DAT_0044f114)[iVar11 * 0x1f] + -1;
        }
        break;
      case 4:
        if ((&DAT_0044f114)[iVar11 * 0x1f] < 0x20) {
          (&DAT_0044f114)[iVar11 * 0x1f] = (&DAT_0044f114)[iVar11 * 0x1f] + 1;
        }
        break;
      case 5:
        if (-0x20 < (&DAT_0044f118)[iVar11 * 0x1f]) {
          (&DAT_0044f118)[iVar11 * 0x1f] = (&DAT_0044f118)[iVar11 * 0x1f] + -1;
        }
        break;
      case 6:
        if ((&DAT_0044f118)[iVar11 * 0x1f] < 0x20) {
          (&DAT_0044f118)[iVar11 * 0x1f] = (&DAT_0044f118)[iVar11 * 0x1f] + 1;
        }
        break;
      case 7:
        if (-0x20 < (&DAT_0044f11c)[iVar11 * 0x1f]) {
          (&DAT_0044f11c)[iVar11 * 0x1f] = (&DAT_0044f11c)[iVar11 * 0x1f] + -1;
        }
        break;
      case 8:
        if ((&DAT_0044f11c)[iVar11 * 0x1f] < 0x20) {
          (&DAT_0044f11c)[iVar11 * 0x1f] = (&DAT_0044f11c)[iVar11 * 0x1f] + 1;
        }
        break;
      case 9:
        if (-0x20 < (&DAT_0044f11c)[iVar11 * 0x1f]) {
          (&DAT_0044f120)[iVar11 * 0x1f] = (&DAT_0044f120)[iVar11 * 0x1f] + -1;
        }
        break;
      case 10:
        if ((&DAT_0044f11c)[iVar11 * 0x1f] < 0x20) {
          (&DAT_0044f120)[iVar11 * 0x1f] = (&DAT_0044f120)[iVar11 * 0x1f] + 1;
        }
      }
      if ((&DAT_0044f168)[iVar10] == '\0') {
        iVar13 = *(int *)(&DAT_0044f158 + iVar10);
        *(int *)(&DAT_0044f158 + iVar10) = iVar13 - *(int *)(&DAT_0044f160 + iVar10);
        iVar7 = *(int *)(&DAT_0044f15c + iVar10);
        *(int *)(&DAT_0044f160 + iVar10) = iVar13 - *(int *)(&DAT_0044f160 + iVar10);
        *(int *)(&DAT_0044f15c + iVar10) = iVar7 - *(int *)(&DAT_0044f164 + iVar10);
        *(int *)(&DAT_0044f164 + iVar10) = iVar7 - *(int *)(&DAT_0044f164 + iVar10);
      }
    }
    bVar3 = DAT_0045ecc0;
    iVar10 = DAT_0044d4c4;
    if (DAT_0045ecc0 == 9) {
      DAT_0044d4c4 = DAT_0044d4c8;
      DAT_0044d4c8 = iVar10;
    }
    (&DAT_0044f16c)[iVar11 * 0x1f] = (&DAT_0044f16c)[iVar11 * 0x1f] * 0x100 + (uint)param_2;
    if (bVar3 == 7) {
      (&DAT_0044f170)[iVar11 * 0x1f] =
           (&DAT_0044f170)[iVar11 * 0x1f] * 0x100 + *(int *)(&DAT_00438710 + (uint)param_2 * 4);
      (&DAT_0044f174)[iVar11 * 0x1f] =
           (&DAT_0044f174)[iVar11 * 0x1f] * 0x100 + *(int *)(&DAT_00438f10 + (uint)param_2 * 4);
      return;
    }
  }
  return;
}
