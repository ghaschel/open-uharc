/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00413ea0 | FUN_00413ea0 | verified
 * Choose and emit the next literal class and decision-block boundary.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00413ea0 @ 00413ea0
// Responsibility: Choose and emit the next literal class and decision-block boundary.
// Module: alz_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:17270: Uses remaining-length threshold
// 0x4b00 and block 0x3200, compares class costs with 0x414630, finds boundary with 0x414c20 and
// predictor-class costs with 0x415100, emits class/reset and stores next boundary. src/alz_block.c
// and alz_parse_score.c mirror the selector.
// [/UHARC function map]

void alz_select_block_literal_class(void)

{
  byte in_AL;
  byte bVar1;
  uint uVar2;
  int iVar3;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  uint extraout_EDX;
  uint uVar4;
  uint uVar5;
  undefined4 *puVar6;
  int iVar7;
  uint uVar8;
  undefined4 *puVar9;
  uint local_48 [5];
  uint local_34;
  int local_30;
  byte local_2c;
  char local_28;
  byte local_24;
  byte local_20;
  byte local_1c;
  
  local_20 = (&DAT_004378de)[DAT_0045ecc0];
  uVar4 = DAT_0045dc88 - DAT_0045dc9c;
  local_28 = DAT_0045ecc8;
  local_24 = in_AL;
  local_1c = local_20;
  if (uVar4 < 0x4b00) {
    if (0x100 < uVar4) goto LAB_00413eea;
  }
  else {
    uVar4 = 0x3200;
LAB_00413eea:
    codec_ensure_input_lookahead();
  }
  local_30 = DAT_00483fc8 + DAT_0043e4b8;
  if (DAT_00439712 == '\0') {
    _DAT_0045cb68 = DAT_0045dcac;
    DAT_0045cb5c = uVar4;
    alz_estimate_class_cost(0,uVar4);
    puVar6 = DAT_0045cb60;
    puVar9 = DAT_0045cb7c;
    for (uVar2 = uVar4 & 0x3fffffff; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar9 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar9 = puVar9 + 1;
    }
    for (iVar3 = 0; iVar3 != 0; iVar3 = iVar3 + -1) {
      *(undefined1 *)puVar9 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar9 = (undefined4 *)((int)puVar9 + 1);
    }
LAB_00414538:
    if (local_1c != 10) {
      DAT_0045ecc8 = 0;
      goto LAB_0041418e;
    }
  }
  else {
    puVar6 = (undefined4 *)&DAT_0045cba0;
    puVar9 = (undefined4 *)&DAT_0045cbb4;
    for (iVar3 = 0; iVar3 != 0; iVar3 = iVar3 + -1) {
      *(undefined1 *)puVar9 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar9 = (undefined4 *)((int)puVar9 + 1);
    }
    for (iVar3 = 5; iVar3 != 0; iVar3 = iVar3 + -1) {
      *puVar9 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar9 = puVar9 + 1;
    }
    for (iVar3 = 0; iVar3 != 0; iVar3 = iVar3 + -1) {
      *(undefined1 *)puVar9 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar9 = (undefined4 *)((int)puVar9 + 1);
    }
    if (0x100 < uVar4) {
      uVar4 = alz_find_class_block_boundary(0,uVar4 - 0x100);
    }
    uVar5 = (uint)local_1c;
    _DAT_0045cb68 = DAT_0045dcac;
    DAT_0045dc94 = 0;
    DAT_0045ecc8 = 0;
    DAT_0045cb5c = uVar4;
    uVar2 = alz_estimate_class_cost(local_1c,uVar4);
    local_48[uVar5] = uVar2;
    puVar6 = DAT_0045cb60;
    puVar9 = DAT_0045cb7c;
    for (uVar2 = uVar4 & 0x3fffffff; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar9 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar9 = puVar9 + 1;
    }
    for (iVar3 = 0; iVar3 != 0; iVar3 = iVar3 + -1) {
      *(undefined1 *)puVar9 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar9 = (undefined4 *)((int)puVar9 + 1);
    }
    local_2c = 0;
    local_34 = uVar4 * 4;
    do {
      if (local_2c != local_20) {
        uVar8 = (uint)local_1c;
        uVar5 = (uint)local_2c;
        uVar2 = alz_estimate_class_cost(local_2c,uVar4);
        local_48[uVar5] = uVar2;
        if (uVar2 < local_48[uVar8]) {
          local_1c = local_2c;
          puVar6 = DAT_0045cb60;
          puVar9 = DAT_0045cb7c;
          for (uVar2 = local_34 >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
            *puVar9 = *puVar6;
            puVar6 = puVar6 + 1;
            puVar9 = puVar9 + 1;
          }
          for (uVar2 = local_34 & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
            *(undefined1 *)puVar9 = *(undefined1 *)puVar6;
            puVar6 = (undefined4 *)((int)puVar6 + 1);
            puVar9 = (undefined4 *)((int)puVar9 + 1);
          }
        }
      }
      local_2c = local_2c + 1;
    } while (local_2c < 5);
    uVar5 = (uint)(((ulonglong)local_48[local_1c] / (ulonglong)uVar4) / 0x249);
    uVar2 = uVar5;
    if (9 < uVar5) {
      uVar2 = 10;
    }
    if (local_1c == 1) {
      iVar3 = 0x50;
    }
    else {
      iVar3 = 0x4b;
    }
    bVar1 = 0;
    DAT_0045cb80 = 0;
    if (((local_1c == 0) || (local_1c == 3)) ||
       ((iVar3 + (10 - uVar2) * -4) * *(int *)(&DAT_0045cbb4 + (uint)local_1c * 4) <=
        (uint)(_DAT_0045cbb4 * 0x40))) {
      iVar3 = 1;
      if (DAT_0045cbb8 < DAT_0045cbbc) {
        iVar3 = 2;
      }
      if (*(uint *)(&DAT_0045cbb4 + iVar3 * 4) < DAT_0045cbc0) {
        iVar3 = 3;
      }
      if (*(uint *)(&DAT_0045cbb4 + iVar3 * 4) < DAT_0045cbc4) {
        iVar3 = 4;
LAB_00414477:
        if (9 < uVar5) {
          uVar5 = 10;
        }
        if (uVar4 < 0x800) {
          iVar7 = 0x41;
        }
        else {
          iVar7 = 0x50;
        }
        if (((10 - uVar5) * 4 + iVar7) * _DAT_0045cbb4 <
            (uint)(*(int *)(&DAT_0045cbb4 + iVar3 * 4) * 0x40)) {
          bVar1 = (byte)iVar3;
          goto LAB_004140c0;
        }
      }
      else if (iVar3 != 3) goto LAB_00414477;
    }
    else {
      bVar1 = local_1c;
LAB_004140c0:
      DAT_0045cb88 = uVar4;
      iVar3 = alz_estimate_predictor_class_cost(bVar1,uVar4);
      bVar1 = (byte)iVar3;
    }
    if (bVar1 == 0) {
      DAT_0045cb80 = 0;
      DAT_0045cb88 = 0;
    }
    else {
      DAT_0045cb80 = 0;
      puVar6 = DAT_0045cb60;
      puVar9 = DAT_0045cb7c;
      DAT_0045cb88 = uVar4;
      for (uVar2 = uVar4 & 0x3fffffff; uVar2 != 0; uVar2 = uVar2 - 1) {
        *puVar9 = *puVar6;
        puVar6 = puVar6 + 1;
        puVar9 = puVar9 + 1;
      }
      for (iVar3 = 0; local_1c = bVar1, iVar3 != 0; iVar3 = iVar3 + -1) {
        *(undefined1 *)puVar9 = *(undefined1 *)puVar6;
        puVar6 = (undefined4 *)((int)puVar6 + 1);
        puVar9 = (undefined4 *)((int)puVar9 + 1);
      }
    }
    if (((1 < local_1c) || (uVar4 < 0x800)) || (DAT_0045dc94 >> 2 <= uVar4)) goto LAB_00414538;
    uVar5 = (uint)local_1c;
    DAT_0045ecc8 = 1;
    uVar2 = alz_estimate_class_cost(0,uVar4);
    local_48[2] = uVar2 + uVar4 * 0x40 + (local_48[0] >> 6);
    if (local_48[uVar5] <= local_48[2]) goto LAB_00414538;
    local_1c = 10;
    puVar6 = DAT_0045cb60;
    puVar9 = DAT_0045cb7c;
    for (uVar2 = uVar4 & 0x3fffffff; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar9 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar9 = puVar9 + 1;
    }
    for (iVar3 = 0; iVar3 != 0; iVar3 = iVar3 + -1) {
      *(undefined1 *)puVar9 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar9 = (undefined4 *)((int)puVar9 + 1);
    }
  }
  DAT_0045ecc8 = 1;
LAB_0041418e:
  if (((local_24 == 0xff) || (local_1c != DAT_0045ecc0)) || (local_28 != '\0')) {
    if (local_24 != 0xff) {
      iVar3 = (uint)local_24 * 0x10;
      DAT_0045dc7c = (uint)*(ushort *)(&DAT_0045c312 + iVar3);
      DAT_0045dc80 = (uint)*(ushort *)(&DAT_0045c308 + (uint)local_24 * 4);
      DAT_0045dc84 = (uint)*(ushort *)((int)&DAT_0045c308 + iVar3 + 2);
      uVar2 = DAT_0045dc80 * (DAT_0048935c / DAT_0045dc7c);
      uVar5 = uVar2 + DAT_00489354;
      iVar3 = DAT_00489364 + (uint)CARRY4(uVar2,DAT_00489354);
      iVar7 = DAT_00489350;
      for (uVar2 = (DAT_0048935c / DAT_0045dc7c) * (DAT_0045dc84 - DAT_0045dc80); uVar2 < 0x1000000;
          uVar2 = uVar2 << 8) {
        if ((iVar3 != 0) || (uVar5 < 0xff000000)) {
          codec_write_byte();
          uVar5 = extraout_ECX;
          for (; iVar7 != 0; iVar7 = iVar7 + -1) {
            codec_write_byte();
            uVar5 = extraout_ECX_00;
          }
          iVar7 = -1;
          DAT_00489360 = uVar5 >> 0x18;
        }
        iVar7 = iVar7 + 1;
        uVar5 = uVar5 << 8;
        iVar3 = 0;
      }
      DAT_00489350 = iVar7;
      DAT_00489354 = uVar5;
      DAT_0048935c = uVar2;
      DAT_00489364 = iVar3;
    }
    DAT_0045dc80 = (uint)local_1c;
    DAT_0045dc84 = local_1c + 1;
    DAT_0045dc7c = 0xb;
    uVar2 = DAT_0045dc80 * (DAT_0048935c / 0xb);
    uVar5 = uVar2 + DAT_00489354;
    iVar3 = DAT_00489364 + (uint)CARRY4(uVar2,DAT_00489354);
    iVar7 = DAT_00489350;
    for (uVar2 = (DAT_0048935c / 0xb) * (DAT_0045dc84 - DAT_0045dc80); uVar2 < 0x1000000;
        uVar2 = uVar2 << 8) {
      if ((iVar3 != 0) || (uVar5 < 0xff000000)) {
        codec_write_byte();
        uVar5 = extraout_ECX_01;
        for (; iVar7 != 0; iVar7 = iVar7 + -1) {
          codec_write_byte();
          uVar5 = extraout_ECX_02;
        }
        iVar7 = -1;
        DAT_00489360 = uVar5 >> 0x18;
      }
      iVar7 = iVar7 + 1;
      uVar5 = uVar5 << 8;
      iVar3 = 0;
    }
    DAT_00489350 = iVar7;
    DAT_00489354 = uVar5;
    DAT_0048935c = uVar2;
    DAT_00489364 = iVar3;
    if (local_1c != DAT_0045ecc0) {
      if (local_1c == 10) {
        local_1c = 10;
        do {
          alz_rescale_literal_context();
        } while (extraout_EDX < 0x300);
        local_1c = 0;
      }
      uVar2 = (uint)local_1c;
      DAT_0045ecc0 = local_1c;
      DAT_0045cbc8 = (&DAT_00437884)[uVar2];
      DAT_0045cb9c = (&DAT_0043785c)[uVar2];
      DAT_0045ecc7 = (&DAT_004378d4)[uVar2];
      if ((local_1c == 5) || (local_1c == 6)) {
        DAT_0045ecc4 = 1;
      }
      else {
        DAT_0045ecc4 = 0;
      }
      DAT_0045ecc6 = 0;
      DAT_0045ecbf = 0;
      DAT_0045cb98 = 0;
      if (local_1c == 0) {
        DAT_0045cb58 = (code *)&LAB_00410490;
      }
      else {
        DAT_0045cb58 = alz_advance_literal_context;
      }
    }
  }
  DAT_0045cc84 = DAT_0045dc9c + uVar4;
  return;
}

/* 00414590 | FUN_00414590 | verified
 * Halve working literal frequencies and rebuild a cost context's total.
 */
// [UHARC function map]
// Original: FUN_00414590 @ 00414590
// Responsibility: Halve working literal frequencies and rebuild a cost context's total.
// Module: alz_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:17585: Packed words are floor-halved
// using 0xfffefffe, escape counter becomes (counter>>2)+1, then total is rebuilt; matches
// src/alz_arena2d.c working-row rescale.
// [/UHARC function map]

void alz_rescale_cost_context(void)

{
  int iVar1;
  int in_EAX;
  uint uVar2;
  uint uVar3;
  short sVar4;
  uint *puVar5;
  uint *puVar6;
  uint *puVar7;
  ushort uVar8;
  uint uVar9;
  uint uVar10;
  int iVar11;
  
  puVar5 = (uint *)(in_EAX * 0x200 + DAT_004373d0);
  iVar11 = 0;
  puVar6 = puVar5;
  do {
    uVar2 = (*puVar6 & 0xfffefffe) >> 1;
    uVar9 = (puVar6[1] & 0xfffefffe) >> 1;
    puVar7 = puVar6 + 4;
    puVar6[1] = uVar9;
    *puVar6 = uVar2;
    uVar10 = (puVar6[3] & 0xfffefffe) >> 1;
    uVar3 = (puVar6[2] & 0xfffefffe) >> 1;
    puVar6[3] = uVar10;
    iVar11 = iVar11 + uVar2 + uVar9 + uVar3 + uVar10;
    puVar6[2] = uVar3;
    iVar1 = DAT_004373dc;
    puVar6 = puVar7;
  } while (puVar7 != puVar5 + 0x80);
  uVar8 = *(ushort *)(DAT_004373dc + in_EAX * 2) >> 2;
  *(ushort *)(DAT_004373dc + in_EAX * 2) = uVar8;
  sVar4 = uVar8 + 1;
  *(short *)(iVar1 + in_EAX * 2) = sVar4;
  *(short *)(DAT_004373d8 + in_EAX * 2) = (short)iVar11 + (short)((uint)iVar11 >> 0x10) + sVar4;
  return;
}

/* 00414630 | FUN_00414630 | verified
 * Simulate cumulative coding cost for a candidate literal class.
 */
// [UHARC function map]
// Original: FUN_00414630 @ 00414630
// Responsibility: Simulate cumulative coding cost for a candidate literal class.
// Module: alz_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:17628: Copies live frequencies into
// working arena, uses class context maps and 0x43f154 probability costs, learns symbols and
// rescales through 0x414590. src/alz_est414630.c and alz_parse_score.c implement the corresponding
// estimator.
// [/UHARC function map]

uint __fastcall alz_estimate_class_cost(byte param_1,uint param_2)

{
  short *psVar1;
  byte bVar2;
  char cVar3;
  short sVar4;
  ushort uVar5;
  byte bVar6;
  char cVar7;
  int in_EAX;
  uint uVar8;
  uint uVar9;
  int iVar10;
  byte bVar11;
  undefined2 uVar12;
  undefined2 extraout_CX;
  uint uVar13;
  int iVar14;
  int extraout_ECX;
  int iVar15;
  uint extraout_EDX;
  ushort *puVar16;
  uint unaff_EBX;
  uint uVar17;
  uint uVar18;
  ushort uVar19;
  int iVar20;
  ushort *puVar21;
  undefined4 *puVar22;
  ushort *puVar23;
  undefined4 *puVar24;
  int local_5c;
  uint local_58;
  int local_38;
  int local_34;
  int local_2c;
  uint local_28;
  uint local_24;
  char local_18;
  
  uVar18 = DAT_0045dc9c;
  uVar17 = (uint)param_1;
  iVar10 = (&DAT_004378ac)[uVar17];
  iVar20 = (&DAT_00437884)[uVar17];
  bVar6 = DAT_0045ecbc & 0x1f;
  local_2c = uVar17 * 0x100 + 0x40200;
  local_24 = 0;
  local_38 = DAT_0045dcac;
  local_28 = 0;
  if ((param_1 == 0) || (param_1 != DAT_0045ecc0)) {
    uVar17 = 0;
  }
  else {
    uVar17 = DAT_0045cbc8 - iVar20;
  }
  local_18 = DAT_0045ecc6;
  bVar2 = (&DAT_004378d4)[param_1];
  if (param_1 == 0) {
    if (DAT_0045ecc8 == '\0') {
      uVar13 = -(int)DAT_004373d0 & 3;
      uVar8 = 0x40000 - uVar13;
      uVar9 = uVar8;
      puVar22 = DAT_004373cc;
      puVar24 = DAT_004373d0;
      if (uVar8 != 0 && uVar13 < 0x40001) {
        for (; uVar13 != 0; uVar13 = uVar13 - 1) {
          *(undefined1 *)puVar24 = *(undefined1 *)puVar22;
          puVar22 = (undefined4 *)((int)puVar22 + 1);
          puVar24 = (undefined4 *)((int)puVar24 + 1);
        }
        uVar9 = uVar8 & 3;
        for (uVar8 = uVar8 >> 2; uVar13 = 0, uVar8 != 0; uVar8 = uVar8 - 1) {
          *puVar24 = *puVar22;
          puVar22 = puVar22 + 1;
          puVar24 = puVar24 + 1;
        }
      }
      for (iVar10 = uVar13 + uVar9; iVar10 != 0; iVar10 = iVar10 + -1) {
        *(undefined1 *)puVar24 = *(undefined1 *)puVar22;
        puVar22 = (undefined4 *)((int)puVar22 + 1);
        puVar24 = (undefined4 *)((int)puVar24 + 1);
      }
      iVar20 = 0;
      iVar10 = 0;
      do {
        sVar4 = *(short *)(DAT_004373d4 + iVar10);
        *(short *)(DAT_004373dc + iVar10) = sVar4;
        psVar1 = (short *)(iVar20 + DAT_004373c8);
        iVar10 = iVar10 + 2;
        iVar20 = iVar20 + 0x200;
        *(short *)(DAT_004373d8 + -2 + iVar10) = *psVar1 + sVar4;
      } while (iVar10 != 0x400);
    }
    else {
      puVar22 = DAT_004373cc + 0x10000;
      uVar13 = -(int)DAT_004373d0 & 3;
      uVar8 = 0x20000 - uVar13;
      uVar9 = uVar8;
      puVar24 = DAT_004373d0;
      if (uVar8 != 0 && uVar13 < 0x20001) {
        for (; uVar13 != 0; uVar13 = uVar13 - 1) {
          *(undefined1 *)puVar24 = *(undefined1 *)puVar22;
          puVar22 = (undefined4 *)((int)puVar22 + 1);
          puVar24 = (undefined4 *)((int)puVar24 + 1);
        }
        uVar9 = uVar8 & 3;
        for (uVar8 = uVar8 >> 2; uVar13 = 0, uVar8 != 0; uVar8 = uVar8 - 1) {
          *puVar24 = *puVar22;
          puVar22 = puVar22 + 1;
          puVar24 = puVar24 + 1;
        }
      }
      for (iVar10 = uVar13 + uVar9; iVar10 != 0; iVar10 = iVar10 + -1) {
        *(undefined1 *)puVar24 = *(undefined1 *)puVar22;
        puVar22 = (undefined4 *)((int)puVar22 + 1);
        puVar24 = (undefined4 *)((int)puVar24 + 1);
      }
      iVar20 = 0;
      iVar10 = 0;
      do {
        sVar4 = *(short *)(DAT_004373d4 + iVar10 + 0x400);
        *(short *)(DAT_004373dc + iVar10) = sVar4;
        iVar15 = iVar20 + 0x40000;
        iVar20 = iVar20 + 0x200;
        *(short *)(DAT_004373d8 + iVar10) = *(short *)(iVar15 + DAT_004373c8) + sVar4;
        alz_rescale_cost_context();
        iVar10 = extraout_ECX;
      } while (extraout_EDX < 0x100);
    }
  }
  else {
    iVar15 = iVar10 * 0x200;
    puVar22 = DAT_004373cc + iVar20 * 0x80;
    uVar13 = -(int)DAT_004373d0 & 3;
    uVar8 = iVar15 - uVar13;
    uVar9 = uVar8;
    puVar24 = DAT_004373d0;
    if (uVar8 != 0 && (int)uVar13 <= iVar15) {
      for (; uVar13 != 0; uVar13 = uVar13 - 1) {
        *(undefined1 *)puVar24 = *(undefined1 *)puVar22;
        puVar22 = (undefined4 *)((int)puVar22 + 1);
        puVar24 = (undefined4 *)((int)puVar24 + 1);
      }
      uVar9 = uVar8 & 3;
      for (uVar8 = uVar8 >> 2; uVar13 = 0, uVar8 != 0; uVar8 = uVar8 - 1) {
        *puVar24 = *puVar22;
        puVar22 = puVar22 + 1;
        puVar24 = puVar24 + 1;
      }
    }
    for (iVar14 = uVar13 + uVar9; iVar14 != 0; iVar14 = iVar14 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar22;
      puVar22 = (undefined4 *)((int)puVar22 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + 1);
    }
    iVar15 = iVar20 * 0x200 + iVar15;
    iVar10 = iVar10 * 2;
    iVar20 = iVar20 * 2 + iVar10;
    while( true ) {
      iVar15 = iVar15 + -0x200;
      iVar10 = iVar10 + -2;
      iVar20 = iVar20 + -2;
      if (iVar10 == -2) break;
      sVar4 = *(short *)(DAT_004373d4 + iVar20);
      *(short *)(DAT_004373dc + iVar10) = sVar4;
      *(short *)(DAT_004373d8 + iVar10) = *(short *)(iVar15 + DAT_004373c8) + sVar4;
    }
  }
  local_58 = DAT_0045dca8;
  local_34 = 0;
  local_5c = in_EAX;
  do {
    if (local_24 < 0x100) {
      cVar3 = *(char *)(DAT_004373bc + local_38);
    }
    else {
      cVar3 = *(char *)(local_5c + -0x100);
    }
    if (param_1 == 0) {
      uVar13 = (uint)CONCAT11(cVar3,cVar3);
      uVar17 = local_58 & 0xff;
      local_2c = 0x40100;
      if (DAT_0045ecc8 == '\0') {
        DAT_0045dc94 = DAT_0045dc94 +
                       (0xc - *(int *)(&DAT_00439310 + (uint)(byte)((char)local_58 - cVar3) * 4));
        if ((local_58 & 0xc0) == (local_58 >> 8 & 0xc0)) {
          uVar17 = uVar17 + 0x100;
        }
        local_2c = ((local_58 & 0xe0) >> 5) * 0x100 + 0x3f900;
      }
    }
    else {
      cVar7 = (char)(local_58 >> (bVar2 & 0x1f));
      if (local_18 == '\0') {
        uVar13 = (uint)CONCAT11(cVar3,cVar3 - cVar7);
      }
      else {
        uVar13 = (uint)CONCAT11(cVar3,cVar7 - cVar3);
      }
    }
    uVar12 = (undefined2)uVar13;
    puVar21 = (ushort *)((int)DAT_004373d0 + (uVar17 * 0x100 + (uVar13 & 0xff)) * 2);
    uVar5 = *puVar21;
    puVar23 = (ushort *)(uVar17 * 2 + DAT_004373d8);
    uVar19 = *puVar23;
    uVar9 = 0;
    if (uVar5 == 0) {
      puVar16 = (ushort *)(DAT_004373dc + uVar17 * 2);
      uVar9 = (uint)(ushort)(&DAT_0043f154)
                            [(int)(((ulonglong)
                                    *(ushort *)
                                     ((int)DAT_004373cc + ((uVar13 & 0xff) + local_2c) * 2) << 0xe)
                                  / (ulonglong)*(ushort *)(DAT_004373c8 + local_2c * 2))];
      uVar5 = *puVar16;
      *puVar16 = uVar5 + 0x20;
      *puVar23 = *puVar23 + 0x20;
    }
    uVar19 = (&DAT_0043f154)[((uint)uVar5 << 0xe) / (uint)uVar19];
    *(uint *)(DAT_0045cb60 + local_34) = uVar9 + uVar19;
    iVar10 = DAT_004373d8;
    local_28 = local_28 + uVar9 + uVar19;
    if ((local_24 == 0x22b) && (unaff_EBX / ((param_2 >> bVar6) + 1) < local_28 >> 9)) {
      return 0xffffffff;
    }
    if (unaff_EBX < local_28) {
      return local_28;
    }
    *puVar21 = *puVar21 + 0x20;
    uVar19 = *(short *)(iVar10 + uVar17 * 2) + 0x20;
    *(ushort *)(iVar10 + uVar17 * 2) = uVar19;
    if (0x3fff < uVar19) {
      alz_rescale_cost_context();
      uVar12 = extraout_CX;
    }
    if (param_1 != 0) {
      bVar11 = (byte)uVar12;
      if (0x7f < bVar11) {
        local_18 = local_18 == '\0';
      }
      if (param_1 == 1) {
        iVar10 = (uint)(byte)(&DAT_004378e8)[uVar17 & 0xf] << 4;
        bVar11 = (&DAT_004378f8)[bVar11];
LAB_00414a43:
        uVar17 = (uint)bVar11 + iVar10;
      }
      else if (param_1 == 2) {
        uVar17 = (uVar18 & 1) * 0x10 + (uint)(byte)(&DAT_004378f8)[bVar11];
      }
      else {
        if (param_1 == 3) {
          bVar11 = (&DAT_004379f8)[bVar11];
          iVar10 = uVar18 % 3 << 5;
          goto LAB_00414a43;
        }
        uVar17 = (uint)(byte)(&DAT_004378f8)[bVar11] + (uVar18 & 3) * 0x10;
      }
    }
    uVar18 = uVar18 + 1;
    local_38 = local_38 + 1;
    local_58 = local_58 * 0x100 + (uint)(byte)((ushort)uVar12 >> 8);
    local_24 = local_24 + 1;
    local_5c = local_5c + 1;
    local_34 = local_34 + 4;
    if (param_2 <= local_24) {
      return local_28;
    }
  } while( true );
}

/* 00414c20 | FUN_00414c20 | verified
 * Find a block boundary where adjacent-window byte/delta statistics prefer different classes.
 */
// [UHARC function map]
// Original: FUN_00414c20 @ 00414c20
// Responsibility: Find a block boundary where adjacent-window byte/delta statistics prefer
// different classes.
// Module: alz_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:17900: For inputs above 0x800 builds
// five-class histograms, compares overlapping windows with 4/3 hysteresis, and returns current
// offset minus 0x200 on divergence. Same structure as PPM boundary estimator 0x422890; native alz.c
// documents boundary queue.
// [/UHARC function map]

uint __fastcall alz_find_class_block_boundary(undefined4 param_1,uint param_2)

{
  byte *pbVar1;
  int *piVar2;
  char *in_EAX;
  char *pcVar3;
  int iVar4;
  int iVar5;
  byte bVar6;
  uint extraout_ECX;
  int extraout_ECX_00;
  uint uVar7;
  uint uVar8;
  char cVar9;
  uint uVar10;
  int iVar11;
  uint uVar12;
  char *pcVar13;
  uint local_74;
  uint local_64;
  int local_60;
  int local_5c;
  byte *local_58;
  int local_54;
  int local_50;
  uint local_4c;
  int local_48;
  int local_44;
  uint local_3c;
  uint local_38;
  uint local_24;
  byte local_20;
  byte local_1c;
  byte local_18;
  
  local_18 = DAT_0045ecbd;
  if (0x800 < param_2) {
    crt_memset(param_1,0);
    crt_memset(0,0);
    local_54 = 0x400;
    crt_memset(extraout_ECX,0);
    crt_memset(extraout_ECX_00,0);
    local_64 = extraout_ECX;
    local_5c = extraout_ECX_00;
    local_3c = extraout_ECX;
    do {
      uVar8 = 0;
      pcVar13 = in_EAX + -local_64;
      pcVar3 = in_EAX;
      uVar7 = local_3c;
      uVar10 = local_3c;
      uVar12 = local_3c;
      do {
        if ((local_64 == 0) || (uVar8 < local_64)) {
          (&DAT_0044f2f0)[uVar12] = *pcVar3;
        }
        else {
          (&DAT_0044f2f0)[uVar10] = *pcVar3 - *pcVar13;
        }
        uVar12 = uVar12 + 1;
        uVar10 = uVar10 + 1;
        pbVar1 = &DAT_0044f2f0 + uVar7;
        pcVar3 = pcVar3 + 1;
        pcVar13 = pcVar13 + 1;
        uVar7 = uVar7 + 1;
        uVar8 = uVar8 + 1;
        *(int *)(&DAT_00452f08 + local_64 * 0x400 + (uint)*pbVar1 * 4) =
             *(int *)(&DAT_00452f08 + local_64 * 0x400 + (uint)*pbVar1 * 4) + 1;
      } while (uVar8 < 0x400);
      iVar4 = local_64 << 10;
      do {
        piVar2 = (int *)(&DAT_00452f08 + iVar4);
        iVar4 = iVar4 + 4;
        *(int *)(&DAT_0045cbb4 + local_5c) = *(int *)(&DAT_0045cbb4 + local_5c) + *piVar2 * *piVar2;
      } while (iVar4 != local_54);
      local_3c = local_3c + 0x800;
      local_54 = local_54 + 0x400;
      local_5c = local_5c + 4;
      local_64 = local_64 + 1;
    } while (local_64 < 5);
    uVar7 = 0;
    local_44 = 0x800;
    local_50 = 0x400;
    local_48 = 0;
    local_60 = 0;
    do {
      pcVar13 = in_EAX + 0x400 + -uVar7;
      iVar5 = local_48 + 0x400;
      pcVar3 = in_EAX + 0x400;
      iVar4 = iVar5;
      do {
        if (uVar7 == 0) {
          cVar9 = *pcVar3;
        }
        else {
          cVar9 = *pcVar3 - *pcVar13;
        }
        (&DAT_0044f2f0)[iVar4] = cVar9;
        pbVar1 = &DAT_0044f2f0 + iVar5;
        iVar4 = iVar4 + 1;
        pcVar3 = pcVar3 + 1;
        iVar5 = iVar5 + 1;
        (&DAT_00451b08)[uVar7 * 0x100 + (uint)*pbVar1] =
             (&DAT_00451b08)[uVar7 * 0x100 + (uint)*pbVar1] + 1;
        pcVar13 = pcVar13 + 1;
      } while (iVar5 != local_44);
      iVar4 = uVar7 << 10;
      do {
        piVar2 = (int *)((int)&DAT_00451b08 + iVar4);
        iVar4 = iVar4 + 4;
        *(int *)(&DAT_0045cba0 + local_60) = *(int *)(&DAT_0045cba0 + local_60) + *piVar2 * *piVar2;
      } while (iVar4 != local_50);
      uVar7 = uVar7 + 1;
      local_44 = local_44 + 0x800;
      local_48 = local_48 + 0x800;
      local_50 = local_50 + 0x400;
      local_60 = local_60 + 4;
    } while (uVar7 < 5);
    local_38 = 0x800;
    if (0x800 < param_2) {
      local_58 = (byte *)(in_EAX + 0x800);
      local_4c = 0xc00;
      do {
        uVar7 = 0;
        local_20 = 0;
        local_1c = 0;
        uVar10 = local_38 & 0x7ff;
        local_74 = local_4c & 0x7ff;
        pcVar13 = in_EAX + local_38;
        iVar4 = 0;
        iVar5 = 0;
        local_24 = uVar10;
        do {
          bVar6 = (&DAT_0044f2f0)[local_24];
          iVar11 = *(int *)(&DAT_00452f08 + (uint)bVar6 * 4 + iVar5);
          *(int *)(&DAT_0045cbb4 + iVar4) = *(int *)(&DAT_0045cbb4 + iVar4) - iVar11;
          iVar11 = iVar11 + -1;
          *(int *)(&DAT_00452f08 + (uint)bVar6 * 4 + iVar5) = iVar11;
          *(int *)(&DAT_0045cbb4 + iVar4) = *(int *)(&DAT_0045cbb4 + iVar4) - iVar11;
          uVar12 = (uint)(byte)(&DAT_0044f2f0)[local_74];
          iVar11 = *(int *)(&DAT_00452f08 + uVar12 * 4 + iVar5);
          *(int *)(&DAT_0045cbb4 + iVar4) = *(int *)(&DAT_0045cbb4 + iVar4) + iVar11;
          iVar11 = iVar11 + 1;
          *(int *)(&DAT_00452f08 + uVar12 * 4 + iVar5) = iVar11;
          *(int *)(&DAT_0045cbb4 + iVar4) = *(int *)(&DAT_0045cbb4 + iVar4) + iVar11;
          iVar11 = *(int *)((int)&DAT_00451b08 + uVar12 * 4 + iVar5);
          *(int *)(&DAT_0045cba0 + iVar4) = *(int *)(&DAT_0045cba0 + iVar4) - iVar11;
          iVar11 = iVar11 + -1;
          *(int *)((int)&DAT_00451b08 + uVar12 * 4 + iVar5) = iVar11;
          *(int *)(&DAT_0045cba0 + iVar4) = *(int *)(&DAT_0045cba0 + iVar4) - iVar11;
          if (uVar7 == 0) {
            bVar6 = *local_58;
          }
          else {
            bVar6 = *local_58 - *pcVar13;
          }
          (&DAT_0044f2f0)[uVar10] = bVar6;
          pcVar13 = pcVar13 + -1;
          iVar11 = *(int *)((int)&DAT_00451b08 + (uint)bVar6 * 4 + iVar5);
          *(int *)(&DAT_0045cba0 + iVar4) = *(int *)(&DAT_0045cba0 + iVar4) + iVar11;
          iVar11 = iVar11 + 1;
          uVar10 = uVar10 + 0x800;
          *(int *)((int)&DAT_00451b08 + (uint)bVar6 * 4 + iVar5) = iVar11;
          uVar7 = uVar7 + 1;
          *(int *)(&DAT_0045cba0 + iVar4) = *(int *)(&DAT_0045cba0 + iVar4) + iVar11;
          local_74 = local_74 + 0x800;
          local_24 = local_24 + 0x800;
          iVar4 = iVar4 + 4;
          iVar5 = iVar5 + 0x400;
        } while (uVar7 < 5);
        uVar7 = 1;
        iVar4 = 4;
        do {
          if (*(uint *)(&DAT_0045cbb4 + (uint)local_20 * 4) < *(uint *)(&DAT_0045cbb4 + iVar4)) {
            local_20 = (byte)uVar7;
          }
          if (*(uint *)(&DAT_0045cba0 + (uint)local_1c * 4) < *(uint *)(&DAT_0045cba0 + iVar4)) {
            local_1c = (byte)uVar7;
          }
          uVar7 = uVar7 + 1;
          iVar4 = iVar4 + 4;
        } while (uVar7 < 5);
        if ((local_20 != local_18) &&
           ((uint)(*(int *)(&DAT_0045cbb4 + (uint)local_20 * 4) * 3) <
            (uint)(*(int *)(&DAT_0045cbb4 + (uint)local_18 * 4) << 2))) {
          local_20 = local_18;
        }
        if ((local_1c != local_18) &&
           ((uint)(*(int *)(&DAT_0045cba0 + (uint)local_1c * 4) * 3) <
            (uint)(*(int *)(&DAT_0045cba0 + (uint)local_18 * 4) << 2))) {
          local_1c = local_18;
        }
        if (local_20 != local_1c) {
          DAT_0045ecbd = local_20;
          return local_38 - 0x200;
        }
        local_18 = local_20;
        local_58 = local_58 + 1;
        local_38 = local_38 + 1;
        local_4c = local_4c + 1;
      } while (local_38 < param_2);
    }
  }
  DAT_0045ecbd = local_18;
  return param_2;
}

/* 00415100 | FUN_00415100 | verified
 * Simulate predictor classes and return a class only when cost is below the budget.
 */
// [UHARC function map]
// Original: FUN_00415100 @ 00415100
// Responsibility: Simulate predictor classes and return a class only when cost is below the budget.
// Module: alz_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:18110: Saves live
// class/phase/prediction state, marks simulation mode, evaluates biased/delta symbols with log-cost
// LUT, updates via 0x415ab0/0x415700, then restores state and compares cumulative cost. Native
// a3_clspick_decide in alz.c corresponds.
// [/UHARC function map]

int __fastcall alz_estimate_predictor_class_cost(char param_1,uint param_2)

{
  short sVar1;
  ushort uVar2;
  byte bVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  char cVar7;
  byte bVar8;
  char cVar9;
  byte *in_EAX;
  byte *pbVar10;
  uint uVar11;
  uint uVar12;
  uint3 uVar13;
  uint uVar14;
  uint uVar15;
  int iVar16;
  int extraout_ECX;
  int iVar17;
  int iVar18;
  ushort *puVar19;
  byte bVar20;
  uint unaff_EBX;
  int iVar21;
  int iVar22;
  uint uVar23;
  undefined4 *puVar24;
  ushort *puVar25;
  ushort uVar26;
  undefined4 *puVar27;
  ushort *puVar28;
  byte *local_60;
  int local_4c;
  int local_34;
  uint local_28;
  byte local_10;
  
  cVar9 = DAT_0045ecc6;
  bVar8 = DAT_0045ecc0;
  cVar7 = DAT_0045ecbf;
  uVar6 = DAT_0045dc9c;
  iVar5 = DAT_0045cbc8;
  uVar4 = DAT_0045cb98;
  bVar3 = DAT_0045ecbc & 0x1f;
  local_4c = DAT_0045dcac;
  uVar23 = 0;
  local_28 = 0;
  DAT_0045ecc1 = 1;
  if (param_1 == '\x01') {
    iVar17 = 0;
    pbVar10 = (byte *)(DAT_004373bc + DAT_0045dcac);
    uVar14 = 0x100;
    if (param_2 < 0x100) {
      uVar14 = param_2;
    }
    do {
      if ((*pbVar10 < 0x40) || (0xbf < *pbVar10)) {
        iVar21 = 1;
      }
      else {
        iVar21 = -1;
      }
      pbVar10 = pbVar10 + 1;
      iVar17 = iVar17 + iVar21;
      uVar14 = uVar14 - 1;
    } while (uVar14 != 0);
    if (0x100 < param_2) {
      iVar21 = param_2 - 0x100;
      pbVar10 = in_EAX;
      do {
        if ((*pbVar10 < 0x40) || (0xbf < *pbVar10)) {
          iVar22 = 1;
        }
        else {
          iVar22 = -1;
        }
        pbVar10 = pbVar10 + 1;
        iVar17 = iVar17 + iVar22;
        iVar21 = iVar21 + -1;
      } while (iVar21 != 0);
    }
    local_10 = (0 < iVar17) + 5;
    goto LAB_004151f5;
  }
  if (param_1 != '\x02') {
    local_10 = 9;
    goto LAB_004151f5;
  }
  iVar17 = 0;
  iVar21 = 0;
  pbVar10 = (byte *)(DAT_004373bc + DAT_0045dcac);
  uVar14 = 0x100;
  if (param_2 < 0x100) {
    uVar14 = param_2;
  }
  do {
    if ((*pbVar10 < 0x40) || (0xbf < *pbVar10)) {
      iVar22 = 1;
    }
    else {
      iVar22 = -1;
    }
    iVar17 = iVar17 + iVar22;
    if (uVar14 == 1) break;
    if ((pbVar10[1] < 0x40) || (0xbf < pbVar10[1])) {
      iVar22 = 1;
    }
    else {
      iVar22 = -1;
    }
    pbVar10 = pbVar10 + 2;
    iVar21 = iVar21 + iVar22;
    uVar14 = uVar14 - 2;
  } while (uVar14 != 0);
  if (param_2 < 0x101) {
LAB_00415370:
    if (iVar17 < 1) goto LAB_004153dc;
  }
  else {
    iVar22 = param_2 - 0x100;
    pbVar10 = in_EAX;
    do {
      if ((*pbVar10 < 0x40) || (0xbf < *pbVar10)) {
        iVar18 = 1;
      }
      else {
        iVar18 = -1;
      }
      iVar17 = iVar17 + iVar18;
      if (iVar22 == 1) goto LAB_00415370;
      if ((pbVar10[1] < 0x40) || (0xbf < pbVar10[1])) {
        iVar18 = 1;
      }
      else {
        iVar18 = -1;
      }
      pbVar10 = pbVar10 + 2;
      iVar21 = iVar21 + iVar18;
      iVar22 = iVar22 + -2;
    } while (iVar22 != 0);
    if (0 < iVar17) {
      local_10 = 8;
      goto LAB_004151f5;
    }
LAB_004153dc:
    if (iVar21 < 1) {
      local_10 = 7;
      goto LAB_004151f5;
    }
  }
  local_10 = 8;
LAB_004151f5:
  uVar15 = (uint)local_10;
  uVar14 = (&DAT_0043785c)[uVar15];
  iVar17 = (&DAT_004378ac)[uVar15];
  iVar21 = (&DAT_00437884)[uVar15];
  iVar22 = uVar15 * 0x100 + 0x40200;
  if (local_10 != DAT_0045ecc0) {
    DAT_0045ecc6 = '\0';
    DAT_0045ecbf = '\0';
    DAT_0045cb98 = 0;
    DAT_0045ecc0 = local_10;
    DAT_0045cbc8 = iVar21;
    alz_reset_class_predictor();
  }
  iVar18 = iVar17 * 0x200;
  puVar24 = (undefined4 *)(DAT_004373cc + iVar21 * 0x200);
  uVar15 = -(int)DAT_004373d0 & 3;
  uVar11 = iVar18 - uVar15;
  uVar12 = uVar11;
  puVar27 = DAT_004373d0;
  if (uVar11 != 0 && (int)uVar15 <= iVar18) {
    for (; uVar15 != 0; uVar15 = uVar15 - 1) {
      *(undefined1 *)puVar27 = *(undefined1 *)puVar24;
      puVar24 = (undefined4 *)((int)puVar24 + 1);
      puVar27 = (undefined4 *)((int)puVar27 + 1);
    }
    uVar12 = uVar11 & 3;
    for (uVar11 = uVar11 >> 2; uVar15 = 0, uVar11 != 0; uVar11 = uVar11 - 1) {
      *puVar27 = *puVar24;
      puVar24 = puVar24 + 1;
      puVar27 = puVar27 + 1;
    }
  }
  for (iVar16 = uVar15 + uVar12; iVar16 != 0; iVar16 = iVar16 + -1) {
    *(undefined1 *)puVar27 = *(undefined1 *)puVar24;
    puVar24 = (undefined4 *)((int)puVar24 + 1);
    puVar27 = (undefined4 *)((int)puVar27 + 1);
  }
  iVar18 = iVar18 + iVar21 * 0x200;
  iVar17 = iVar17 * 2;
  iVar16 = iVar17 + iVar21 * 2;
  while( true ) {
    iVar18 = iVar18 + -0x200;
    iVar17 = iVar17 + -2;
    iVar16 = iVar16 + -2;
    if (iVar17 == -2) break;
    sVar1 = *(short *)(iVar16 + DAT_004373d4);
    *(short *)(DAT_004373dc + iVar17) = sVar1;
    *(short *)(DAT_004373d8 + iVar17) = *(short *)(iVar18 + DAT_004373c8) + sVar1;
  }
  local_34 = 0;
  local_60 = in_EAX;
  do {
    if (uVar23 < 0x100) {
      bVar20 = *(byte *)(DAT_004373bc + local_4c);
    }
    else {
      bVar20 = local_60[-0x100];
    }
    bVar20 = bVar20 - DAT_0045ecbf;
    if (DAT_0045ecc6 != '\0') {
      bVar20 = -bVar20;
    }
    if (0x7f < bVar20) {
      DAT_0045ecc6 = DAT_0045ecc6 == '\0';
    }
    iVar17 = DAT_0045cbc8 - iVar21;
    puVar25 = (ushort *)((int)DAT_004373d0 + (iVar17 * 0x100 + (uint)bVar20) * 2);
    uVar2 = *puVar25;
    puVar28 = (ushort *)(iVar17 * 2 + DAT_004373d8);
    uVar26 = *puVar28;
    sVar1 = *(short *)(&DAT_0045e4c0 + DAT_0045cbc8 * 2);
    uVar15 = 0;
    if (uVar2 == 0) {
      puVar19 = (ushort *)(DAT_004373dc + iVar17 * 2);
      uVar15 = (uint)(ushort)(&DAT_0043f154)
                             [(int)(((ulonglong)
                                     *(ushort *)(DAT_004373cc + ((uint)bVar20 + iVar22) * 2) << 0xe)
                                   / (ulonglong)*(ushort *)(DAT_004373c8 + iVar22 * 2))];
      uVar2 = *puVar19;
      *puVar19 = sVar1 + uVar2;
      *puVar28 = *puVar28 + sVar1;
    }
    uVar26 = (&DAT_0043f154)[(int)(((ulonglong)uVar2 << 0xe) / (ulonglong)uVar26)];
    *(uint *)(DAT_0045cb60 + local_34) = uVar15 + uVar26;
    iVar18 = DAT_004373d8;
    local_28 = local_28 + uVar15 + uVar26;
    if ((uVar23 == 0x22b) && (unaff_EBX / ((param_2 >> bVar3) + 1) < local_28 >> 9)) {
      local_28 = 0xffffffff;
    }
    if (unaff_EBX < local_28) break;
    *puVar25 = *puVar25 + sVar1;
    puVar25 = (ushort *)(iVar18 + iVar17 * 2);
    uVar26 = *puVar25 + sVar1;
    *puVar25 = uVar26;
    if (0x3fff < uVar26) {
      alz_rescale_cost_context();
      iVar17 = extraout_ECX;
    }
    alz_update_class_predictor(iVar17,bVar20);
    DAT_0045dc9c = DAT_0045dc9c + 1;
    DAT_0045cb98 = DAT_0045dc9c % uVar14;
    uVar23 = uVar23 + 1;
    local_4c = local_4c + 1;
    local_60 = local_60 + 1;
    alz_predict_next_class_context();
    local_34 = local_34 + 4;
  } while (uVar23 < param_2);
  DAT_0045dc9c = uVar6;
  DAT_0045cb98 = uVar4;
  DAT_0045cbc8 = iVar5;
  DAT_0045ecc6 = cVar9;
  DAT_0045ecc0 = bVar8;
  DAT_0045ecbf = cVar7;
  DAT_0045ecc1 = 0;
  uVar13 = (uint3)(local_28 >> 8);
  if (local_28 < unaff_EBX) {
    return CONCAT31(uVar13,local_10);
  }
  return (uint)uVar13 << 8;
}
