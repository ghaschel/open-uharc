/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00421be0 | FUN_00421be0 | verified
 * Choose and emit a class for the next PPM decision block.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00421be0 @ 00421be0
// Responsibility: Choose and emit a class for the next PPM decision block.
// Module: ppm_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:25845: Uses 0x4b00/0x3200 block
// geometry, class costs 0x4221c0, boundary finder 0x422890 and predictor simulation 0x422d00; emits
// class change and commits next boundary. Corresponds to class selection in ppm_encode.c.
// [/UHARC function map]

void ppm_select_block_class(void)

{
  byte in_AL;
  uint uVar1;
  byte bVar2;
  int iVar3;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  byte bVar4;
  uint uVar5;
  undefined4 *puVar6;
  uint uVar7;
  int iVar8;
  undefined4 *puVar9;
  uint uVar10;
  uint auStack_44 [5];
  uint local_30;
  int local_2c;
  byte local_28;
  byte local_24;
  byte local_20;
  byte local_1c;
  
  local_28 = (&DAT_0043b2c2)[DAT_00483934];
  uVar5 = DAT_004826d0 - DAT_004826ac;
  if (0x4aff < uVar5) {
    uVar5 = 0x3200;
  }
  local_24 = local_28;
  local_1c = in_AL;
  if (((DAT_0043d4f6 == '\0') || (local_24 = local_28, DAT_00483936 == '\0')) ||
     (local_24 = local_28, DAT_004826c8 <= DAT_004826ac)) goto LAB_00421dc0;
  local_24 = local_28;
  if (0x100 < uVar5) {
    codec_ensure_input_lookahead();
  }
  local_2c = DAT_00483fc8 + DAT_0043e4b8;
  puVar6 = (undefined4 *)&DAT_004803a4;
  puVar9 = (undefined4 *)&DAT_00480390;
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
  if (0x100 < uVar5) {
    uVar5 = ppm_find_class_block_boundary(0,uVar5 - 0x100);
  }
  uVar7 = (uint)local_24;
  uVar1 = ppm_estimate_class_cost(local_24,uVar5);
  auStack_44[uVar7] = uVar1;
  local_20 = 0;
  do {
    if (local_20 != local_28) {
      uVar10 = (uint)local_24;
      uVar7 = (uint)local_20;
      uVar1 = ppm_estimate_class_cost(local_20,uVar5);
      auStack_44[uVar7] = uVar1;
      if (uVar1 < auStack_44[uVar10]) {
        local_24 = local_20;
      }
    }
    local_20 = local_20 + 1;
  } while (local_20 < 5);
  uVar7 = (uint)(((ulonglong)auStack_44[local_24] / (ulonglong)uVar5) / 0x249);
  uVar1 = uVar7;
  if (9 < uVar7) {
    uVar1 = 10;
  }
  if (local_24 == 1) {
    iVar3 = 0x50;
  }
  else {
    iVar3 = 0x4b;
  }
  bVar4 = 0;
  DAT_004803b8 = 0;
  if (((local_24 == 0) || (local_24 == 3)) ||
     (bVar2 = local_24,
     (iVar3 + (10 - uVar1) * -4) * *(int *)(&DAT_00480390 + (uint)local_24 * 4) <=
     (uint)(_DAT_00480390 * 0x40))) {
    iVar3 = 1;
    if (DAT_00480394 < DAT_00480398) {
      iVar3 = 2;
    }
    if (*(uint *)(&DAT_00480390 + iVar3 * 4) < DAT_0048039c) {
      iVar3 = 3;
    }
    if (*(uint *)(&DAT_00480390 + iVar3 * 4) < DAT_004803a0) {
      iVar3 = 4;
LAB_0042205c:
      if (9 < uVar7) {
        uVar7 = 10;
      }
      if (uVar5 < 0x800) {
        iVar8 = 0x41;
      }
      else {
        iVar8 = 0x50;
      }
      if (((10 - uVar7) * 4 + iVar8) * _DAT_00480390 <
          (uint)(*(int *)(&DAT_00480390 + iVar3 * 4) * 0x40)) {
        bVar2 = (byte)iVar3;
        goto LAB_00421d9f;
      }
    }
    else if (iVar3 != 3) goto LAB_0042205c;
  }
  else {
LAB_00421d9f:
    DAT_00480388 = uVar5;
    iVar3 = ppm_estimate_predictor_class_cost(bVar2,uVar5);
    bVar4 = (byte)iVar3;
  }
  if (bVar4 == 0) {
    DAT_004803b8 = 0;
    DAT_00480388 = 0;
  }
  else {
    DAT_004803b8 = 0;
    DAT_00480388 = uVar5;
    local_24 = bVar4;
  }
LAB_00421dc0:
  if ((local_1c == 0xff) || (local_24 != DAT_00483934)) {
    if (local_1c != 0xff) {
      iVar3 = (uint)local_1c * 8;
      DAT_00481c20 = (uint)*(ushort *)(&DAT_0046b35e + iVar3);
      DAT_00481c24 = (uint)*(ushort *)(&DAT_0046b358 + iVar3);
      DAT_00481c28 = (uint)*(ushort *)((int)&DAT_0046b359 + iVar3 + 1);
      uVar1 = DAT_00481c24 * (DAT_0048935c / DAT_00481c20);
      uVar7 = uVar1 + DAT_00489354;
      iVar3 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
      iVar8 = DAT_00489350;
      for (uVar1 = (DAT_0048935c / DAT_00481c20) * (DAT_00481c28 - DAT_00481c24); uVar1 < 0x1000000;
          uVar1 = uVar1 << 8) {
        if ((iVar3 != 0) || (uVar7 < 0xff000000)) {
          codec_write_byte();
          uVar7 = extraout_ECX;
          for (; iVar8 != 0; iVar8 = iVar8 + -1) {
            codec_write_byte();
            uVar7 = extraout_ECX_00;
          }
          iVar8 = -1;
          DAT_00489360 = uVar7 >> 0x18;
        }
        iVar8 = iVar8 + 1;
        uVar7 = uVar7 << 8;
        iVar3 = 0;
      }
      DAT_00489350 = iVar8;
      DAT_00489354 = uVar7;
      DAT_0048935c = uVar1;
      DAT_00489364 = iVar3;
    }
    DAT_00481c24 = (uint)local_24;
    local_30 = (uint)local_24;
    DAT_00481c28 = local_30 + 1;
    DAT_00481c20 = 10;
    uVar1 = DAT_00481c24 * (DAT_0048935c / 10);
    uVar7 = uVar1 + DAT_00489354;
    iVar3 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
    iVar8 = DAT_00489350;
    for (uVar1 = (DAT_0048935c / 10) * (DAT_00481c28 - DAT_00481c24); uVar1 < 0x1000000;
        uVar1 = uVar1 << 8) {
      if ((iVar3 != 0) || (uVar7 < 0xff000000)) {
        codec_write_byte();
        uVar7 = extraout_ECX_01;
        for (; iVar8 != 0; iVar8 = iVar8 + -1) {
          codec_write_byte();
          uVar7 = extraout_ECX_02;
        }
        iVar8 = -1;
        DAT_00489360 = uVar7 >> 0x18;
      }
      iVar8 = iVar8 + 1;
      uVar7 = uVar7 << 8;
      iVar3 = 0;
    }
    DAT_00489350 = iVar8;
    DAT_00489354 = uVar7;
    DAT_0048935c = uVar1;
    DAT_00489364 = iVar3;
    if (local_24 != DAT_00483934) {
      DAT_004803c8 = *(undefined4 *)(&DAT_0043b240 + local_30 * 4);
      DAT_004803c4 = *(undefined4 *)(&DAT_0043b268 + local_30 * 4);
      DAT_00483930 = (&DAT_0043b2b8)[local_30];
      if ((local_24 == 5) || (local_24 == 6)) {
        DAT_00483931 = 1;
      }
      else {
        DAT_00483931 = 0;
      }
      DAT_004803d0 = 0;
      DAT_00483932 = 0;
      DAT_0048392f = 0;
      DAT_00483934 = local_24;
    }
  }
  DAT_004803d4 = DAT_004826ac + uVar5;
  return;
}

/* 00422100 | FUN_00422100 | verified
 * Rescale a working PPM cost context and rebuild total with escape mass.
 */
// [UHARC function map]
// Original: FUN_00422100 @ 00422100
// Responsibility: Rescale a working PPM cost context and rebuild total with escape mass.
// Module: ppm_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:26062: Round-halves packed frequency
// words, escape becomes (escape>>2)+1, total rebuilt in 0x43a26c. Matches ppm_cost_rescale in
// ppm_legacy_cost.c.
// [/UHARC function map]

void ppm_rescale_cost_context(void)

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
  
  puVar5 = (uint *)(in_EAX * 0x200 + DAT_0043a264);
  iVar11 = 0;
  puVar6 = puVar5;
  do {
    uVar2 = (*puVar6 + 0x10001 & 0xfffefffe) >> 1;
    uVar9 = (puVar6[1] + 0x10001 & 0xfffefffe) >> 1;
    puVar7 = puVar6 + 4;
    puVar6[1] = uVar9;
    *puVar6 = uVar2;
    uVar10 = (puVar6[3] + 0x10001 & 0xfffefffe) >> 1;
    uVar3 = (puVar6[2] + 0x10001 & 0xfffefffe) >> 1;
    puVar6[3] = uVar10;
    iVar11 = iVar11 + uVar2 + uVar9 + uVar3 + uVar10;
    puVar6[2] = uVar3;
    iVar1 = DAT_0043a270;
    puVar6 = puVar7;
  } while (puVar7 != puVar5 + 0x80);
  uVar8 = *(ushort *)(DAT_0043a270 + in_EAX * 2) >> 2;
  *(ushort *)(DAT_0043a270 + in_EAX * 2) = uVar8;
  sVar4 = uVar8 + 1;
  *(short *)(iVar1 + in_EAX * 2) = sVar4;
  *(short *)(DAT_0043a26c + in_EAX * 2) = (short)((uint)iVar11 >> 0x10) + (short)iVar11 + sVar4;
  return;
}

/* 004221c0 | FUN_004221c0 | verified
 * Simulate coding cost for a candidate PPM class with adaptive working models.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_004221c0 @ 004221c0
// Responsibility: Simulate coding cost for a candidate PPM class with adaptive working models.
// Module: ppm_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:26107: Loads live frequency/escape
// arena, copies distance model, accumulates probability LUT costs and learns/rescales; matches
// ppm_legacy_cost_gen/ppm_legacy_cost_live in ppm_legacy_cost.c.
// [/UHARC function map]

uint __fastcall ppm_estimate_class_cost(byte param_1,uint param_2)

{
  byte bVar1;
  short sVar2;
  ushort uVar3;
  char cVar4;
  int in_EAX;
  uint uVar5;
  uint uVar6;
  int iVar7;
  ushort uVar8;
  int iVar9;
  uint uVar10;
  int iVar11;
  ushort *puVar12;
  ushort *puVar13;
  byte bVar14;
  byte bVar16;
  byte bVar17;
  uint unaff_EBX;
  int iVar15;
  uint uVar18;
  undefined4 *puVar19;
  int iVar20;
  ushort *puVar21;
  undefined4 *puVar22;
  uint local_5c;
  uint local_50;
  uint local_44;
  int local_38;
  uint local_34;
  uint local_2c;
  uint local_28;
  int local_24;
  int local_20;
  char local_14;
  
  uVar18 = (uint)param_1;
  local_44 = 0;
  local_34 = 0;
  local_2c = 0;
  local_50 = 0;
  local_24 = 0;
  iVar7 = *(int *)(&DAT_0043b290 + uVar18 * 4);
  iVar20 = *(int *)(&DAT_0043b268 + uVar18 * 4);
  local_20 = DAT_004826b4;
  iVar9 = uVar18 * 0x100 + 0x30400;
  if (param_1 == DAT_00483934) {
    uVar18 = DAT_004803c4 - iVar20;
  }
  else {
    uVar18 = 0;
  }
  local_28 = DAT_004803c0;
  local_14 = DAT_00483932;
  bVar1 = (&DAT_0043b2b8)[param_1];
  if (param_1 == 0) {
    puVar19 = (undefined4 *)&DAT_0046ab50;
    puVar22 = (undefined4 *)&DAT_0046af50;
    for (iVar15 = 0; iVar15 != 0; iVar15 = iVar15 + -1) {
      *(undefined1 *)puVar22 = *(undefined1 *)puVar19;
      puVar19 = (undefined4 *)((int)puVar19 + 1);
      puVar22 = (undefined4 *)((int)puVar22 + 1);
    }
    for (iVar15 = 0x100; iVar15 != 0; iVar15 = iVar15 + -1) {
      *puVar22 = *puVar19;
      puVar19 = puVar19 + 1;
      puVar22 = puVar22 + 1;
    }
    for (iVar15 = 0; iVar15 != 0; iVar15 = iVar15 + -1) {
      *(undefined1 *)puVar22 = *(undefined1 *)puVar19;
      puVar19 = (undefined4 *)((int)puVar19 + 1);
      puVar22 = (undefined4 *)((int)puVar22 + 1);
    }
    puVar19 = &DAT_00469b48;
    puVar22 = (undefined4 *)&DAT_00469f48;
    for (iVar15 = 0; iVar15 != 0; iVar15 = iVar15 + -1) {
      *(undefined1 *)puVar22 = *(undefined1 *)puVar19;
      puVar19 = (undefined4 *)((int)puVar19 + 1);
      puVar22 = (undefined4 *)((int)puVar22 + 1);
    }
    for (iVar15 = 0x100; iVar15 != 0; iVar15 = iVar15 + -1) {
      *puVar22 = *puVar19;
      puVar19 = puVar19 + 1;
      puVar22 = puVar22 + 1;
    }
    for (iVar15 = 0; iVar15 != 0; iVar15 = iVar15 + -1) {
      *(undefined1 *)puVar22 = *(undefined1 *)puVar19;
      puVar19 = (undefined4 *)((int)puVar19 + 1);
      puVar22 = (undefined4 *)((int)puVar22 + 1);
    }
    DAT_00481c00 = DAT_00481c10;
    DAT_00481c08 = DAT_00481c18;
    DAT_00481c04 = DAT_00481c14;
  }
  iVar15 = iVar7 * 0x200;
  puVar19 = (undefined4 *)(DAT_0043a260 + iVar20 * 0x200);
  uVar10 = -(int)DAT_0043a264 & 3;
  uVar5 = iVar15 - uVar10;
  uVar6 = uVar5;
  puVar22 = DAT_0043a264;
  if (uVar5 != 0 && (int)uVar10 <= iVar15) {
    for (; uVar10 != 0; uVar10 = uVar10 - 1) {
      *(undefined1 *)puVar22 = *(undefined1 *)puVar19;
      puVar19 = (undefined4 *)((int)puVar19 + 1);
      puVar22 = (undefined4 *)((int)puVar22 + 1);
    }
    uVar6 = uVar5 & 3;
    for (uVar5 = uVar5 >> 2; uVar10 = 0, uVar5 != 0; uVar5 = uVar5 - 1) {
      *puVar22 = *puVar19;
      puVar19 = puVar19 + 1;
      puVar22 = puVar22 + 1;
    }
  }
  for (iVar11 = uVar10 + uVar6; iVar11 != 0; iVar11 = iVar11 + -1) {
    *(undefined1 *)puVar22 = *(undefined1 *)puVar19;
    puVar19 = (undefined4 *)((int)puVar19 + 1);
    puVar22 = (undefined4 *)((int)puVar22 + 1);
  }
  iVar15 = iVar20 * 0x200 + iVar15;
  iVar7 = iVar7 * 2;
  iVar20 = iVar7 + iVar20 * 2;
  while( true ) {
    iVar15 = iVar15 + -0x200;
    iVar7 = iVar7 + -2;
    iVar20 = iVar20 + -2;
    if (iVar7 == -2) break;
    sVar2 = *(short *)(DAT_0043a268 + iVar20);
    *(short *)(DAT_0043a270 + iVar7) = sVar2;
    *(short *)(DAT_0043a26c + iVar7) = *(short *)(iVar15 + DAT_0043a25c) + sVar2;
  }
  local_5c = _DAT_0048269c;
  local_38 = in_EAX;
  do {
    if (local_44 < 0x100) {
      bVar14 = *(byte *)(DAT_0043a21c + local_20);
    }
    else {
      bVar14 = ~*(byte *)(local_38 + -0x100);
    }
    if (param_1 == 0) {
      if ((int)(local_44 - DAT_00481c08) < 0) {
        bVar16 = *(byte *)(DAT_0043a21c + (local_20 - DAT_00481c08 & DAT_004826bc));
      }
      else {
        bVar16 = ~*(byte *)((local_44 - DAT_00481c08) + in_EAX);
      }
      iVar7 = local_44 + DAT_00481c08 * -2;
      if (iVar7 < 0) {
        bVar17 = *(byte *)(DAT_0043a21c + (local_20 + DAT_00481c08 * -2 & DAT_004826bc));
      }
      else {
        bVar17 = ~*(byte *)(iVar7 + in_EAX);
      }
      bVar17 = bVar16 - bVar17;
      local_24 = 0;
      if (3 < DAT_00481c08) {
        if (DAT_00481c08 == 4) {
          uVar18 = (int)(char)bVar17 >> 0x1f;
          local_2c = (((int)(char)bVar17 ^ uVar18) - uVar18) + local_2c >> 1;
          if (local_2c < 4) {
            local_24 = local_2c * 0x400 + 0x800;
          }
        }
        else {
          if (bVar17 == 0) {
            local_50 = local_50 + 3;
          }
          else {
            local_50 = local_50 >> 1;
          }
          if (5 < local_50) {
            local_24 = 0x800;
            uVar18 = *(uint *)(&DAT_0043b2cc + (uint)bVar17 * 4);
            bVar16 = bVar14 - bVar16;
            goto LAB_004223f1;
          }
        }
      }
      uVar18 = *(uint *)(&DAT_0043b2cc + (uint)bVar17 * 4);
      bVar16 = bVar14 - bVar16;
    }
    else {
      cVar4 = (char)(local_5c >> (bVar1 & 0x1f));
      if (local_14 == '\0') {
        bVar16 = bVar14 - cVar4;
      }
      else {
        bVar16 = cVar4 - bVar14;
      }
    }
LAB_004223f1:
    uVar10 = 0;
    puVar12 = (ushort *)(DAT_0043a26c + uVar18 * 2);
    puVar21 = (ushort *)((int)DAT_0043a264 + (uVar18 * 0x100 + (uint)bVar16) * 2);
    uVar8 = *puVar12;
    uVar3 = *puVar21;
    if (uVar3 == 0) {
      puVar13 = (ushort *)(DAT_0043a270 + uVar18 * 2);
      uVar10 = (uint)(ushort)(&DAT_0043f154)
                             [(int)(((ulonglong)
                                     *(ushort *)(DAT_0043a260 + (iVar9 + (uint)bVar16) * 2) << 0xe)
                                   / (ulonglong)*(ushort *)(DAT_0043a25c + iVar9 * 2))];
      uVar3 = *puVar13;
      *puVar13 = uVar3 + 0x20;
      *puVar12 = *puVar12 + 0x20;
    }
    iVar7 = DAT_0043a26c;
    iVar20 = uVar10 + (ushort)(&DAT_0043f154)[((uint)uVar3 << 0xe) / (uint)uVar8];
    if (local_24 != 0) {
      iVar20 = local_24;
    }
    local_34 = local_34 + iVar20;
    if (unaff_EBX < local_34) {
      return local_34;
    }
    *puVar21 = *puVar21 + 0x20;
    uVar8 = *(short *)(iVar7 + uVar18 * 2) + 0x20;
    *(ushort *)(iVar7 + uVar18 * 2) = uVar8;
    if (0x3fff < uVar8) {
      ppm_rescale_cost_context();
    }
    uVar10 = DAT_00481c08;
    if (param_1 == 0) {
      if ((bVar14 != 0) && (bVar14 != 0xff)) {
        uVar6 = local_20 - *(int *)(&DAT_0046af50 + (uint)bVar14 * 4) & DAT_004826bc;
        if ((0xff < uVar6) &&
           (uVar6 = local_20 - *(int *)(&DAT_0046af50 + (uint)(byte)(bVar14 - 1) * 4) & DAT_004826bc
           , 0xff < uVar6)) {
          uVar6 = local_20 - *(int *)(&DAT_0046af50 + (uint)(byte)(bVar14 + 1) * 4) & DAT_004826bc;
        }
        if (((uVar6 != 0) && (uVar6 < 0x100)) &&
           (*(int *)(&DAT_00469f48 + uVar6 * 4) = *(int *)(&DAT_00469f48 + uVar6 * 4) + 1,
           uVar6 != uVar10)) {
          if ((int)(local_44 - DAT_00481c08) < 0) {
            bVar16 = *(byte *)(DAT_0043a21c + (local_20 - DAT_00481c08 & DAT_004826bc));
          }
          else {
            bVar16 = ~*(byte *)((local_44 - DAT_00481c08) + in_EAX);
          }
          if (bVar16 == bVar14) {
            *(int *)(&DAT_00469f48 + DAT_00481c08 * 4) =
                 *(int *)(&DAT_00469f48 + DAT_00481c08 * 4) + 1;
          }
          else {
            DAT_00481c00 = DAT_00481c00 + 2;
          }
          if (uVar6 == DAT_00481c04) {
            if (*(uint *)(&DAT_00469f48 + DAT_00481c08 * 4) <=
                *(uint *)(&DAT_00469f48 + DAT_00481c04 * 4)) {
              DAT_00481c04 = DAT_00481c08;
              DAT_00481c08 = uVar6;
            }
          }
          else {
            DAT_00481c04 = uVar6;
          }
        }
        DAT_00481c00 = DAT_00481c00 + 1;
        if (0x27 < DAT_00481c00) {
          iVar7 = 0;
          do {
            iVar20 = iVar7 + 4;
            *(uint *)(&DAT_00469f48 + iVar7) = *(uint *)(&DAT_00469f48 + iVar7) >> 1;
            uVar10 = DAT_00481c08;
            iVar7 = iVar20;
          } while (iVar20 != 0x400);
          DAT_00481c00 = 0;
          *(int *)(&DAT_00469f48 + DAT_00481c08 * 4) =
               *(int *)(&DAT_00469f48 + DAT_00481c08 * 4) + 1;
          if ((uVar10 == 1) && (_DAT_00469f4c < 4)) {
            _DAT_00469f4c = _DAT_00469f4c + 1;
          }
        }
        *(int *)(&DAT_0046af50 + (uint)bVar14 * 4) = local_20;
      }
    }
    else {
      if (0x7f < bVar16) {
        local_14 = local_14 == '\0';
      }
      if (param_1 == 1) {
        iVar7 = (uint)(byte)(&DAT_0043b6cc)[uVar18 & 0xf] << 4;
        bVar16 = (&DAT_0043b6dc)[bVar16];
LAB_0042253a:
        uVar18 = (uint)bVar16 + iVar7;
      }
      else if (param_1 == 2) {
        uVar18 = (uint)(byte)(&DAT_0043b6dc)[bVar16] + (local_28 & 1) * 0x10;
      }
      else {
        if (param_1 == 3) {
          bVar16 = (&DAT_0043b7dc)[bVar16];
          iVar7 = local_28 % 3 << 5;
          goto LAB_0042253a;
        }
        uVar18 = (uint)(byte)(&DAT_0043b6dc)[bVar16] + (local_28 & 3) * 0x10;
      }
      local_28 = local_28 + 1;
    }
    local_38 = local_38 + 1;
    local_44 = local_44 + 1;
    local_5c = local_5c * 0x100 + (uint)bVar14;
    local_20 = local_20 + 1;
    if (param_2 <= local_44) {
      return local_34;
    }
  } while( true );
}

/* 00422890 | FUN_00422890 | verified
 * Detect where adjacent windows' byte/delta statistics prefer different classes.
 */
// [UHARC function map]
// Original: FUN_00422890 @ 00422890
// Responsibility: Detect where adjacent windows' byte/delta statistics prefer different classes.
// Module: ppm_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:26420: Above 0x800 bytes builds five
// residual histograms, uses 4/3 hysteresis and returns scan position minus 0x200 when class choices
// diverge. Exact transcription ppm_blocklen in ppm_blocklen.c.
// [/UHARC function map]

uint __fastcall ppm_find_class_block_boundary(undefined4 param_1,uint param_2)

{
  int iVar1;
  byte *in_EAX;
  byte *pbVar2;
  int *piVar3;
  int iVar4;
  undefined4 extraout_ECX;
  byte *extraout_ECX_00;
  byte *pbVar5;
  uint uVar6;
  byte bVar7;
  int iVar8;
  uint uVar9;
  byte *pbVar10;
  int iVar11;
  uint uVar12;
  int *local_5c;
  uint local_58;
  int *local_54;
  byte *local_50;
  int *local_4c;
  byte *local_48;
  int *local_44;
  byte *local_40;
  uint local_38;
  byte *local_28;
  uint local_24;
  byte local_20;
  byte local_1c;
  byte local_18;
  
  local_18 = DAT_0048392c;
  if (0x800 < param_2) {
    crt_memset(param_1,0);
    crt_memset(&DAT_00464b10,0);
    uVar9 = 0;
    crt_memset(extraout_ECX,0);
    crt_memset(extraout_ECX_00,0);
    local_5c = (int *)&DAT_00480390;
    local_44 = (int *)&DAT_00467710;
    local_48 = extraout_ECX_00;
    do {
      uVar6 = 0;
      pbVar10 = in_EAX + -uVar9;
      pbVar2 = local_48;
      pbVar5 = in_EAX;
      do {
        *pbVar2 = *pbVar5;
        if ((uVar9 != 0) && (uVar9 <= uVar6)) {
          *pbVar2 = *pbVar2 - *pbVar10;
        }
        pbVar5 = pbVar5 + 1;
        pbVar10 = pbVar10 + 1;
        bVar7 = *pbVar2;
        pbVar2 = pbVar2 + 1;
        uVar6 = uVar6 + 1;
        (&DAT_00467310)[uVar9 * 0x100 + (uint)bVar7] =
             (&DAT_00467310)[uVar9 * 0x100 + (uint)bVar7] + 1;
      } while (uVar6 < 0x400);
      piVar3 = &DAT_00467310 + uVar9 * 0x100;
      do {
        iVar4 = *piVar3;
        piVar3 = piVar3 + 1;
        *local_5c = *local_5c + iVar4 * iVar4;
      } while (piVar3 != local_44);
      uVar9 = uVar9 + 1;
      local_48 = local_48 + 0x800;
      local_44 = local_44 + 0x100;
      local_5c = local_5c + 1;
    } while (uVar9 < 5);
    local_40 = &DAT_00465310;
    local_4c = (int *)&DAT_00468b28;
    uVar9 = 0;
    local_54 = (int *)&DAT_004803a4;
    do {
      pbVar2 = in_EAX + 0x400 + -uVar9;
      pbVar10 = &DAT_00464f10 + uVar9 * 0x800;
      pbVar5 = in_EAX + 0x400;
      do {
        *pbVar10 = *pbVar5;
        if (uVar9 != 0) {
          *pbVar10 = *pbVar10 - *pbVar2;
        }
        bVar7 = *pbVar10;
        pbVar5 = pbVar5 + 1;
        pbVar10 = pbVar10 + 1;
        (&DAT_00468728)[uVar9 * 0x100 + (uint)bVar7] =
             (&DAT_00468728)[uVar9 * 0x100 + (uint)bVar7] + 1;
        pbVar2 = pbVar2 + 1;
      } while (pbVar10 != local_40);
      piVar3 = &DAT_00468728 + uVar9 * 0x100;
      do {
        iVar4 = *piVar3;
        piVar3 = piVar3 + 1;
        *local_54 = *local_54 + iVar4 * iVar4;
      } while (piVar3 != local_4c);
      uVar9 = uVar9 + 1;
      local_40 = local_40 + 0x800;
      local_4c = local_4c + 0x100;
      local_54 = local_54 + 1;
    } while (uVar9 < 5);
    local_38 = 0x800;
    if (0x800 < param_2) {
      local_50 = in_EAX + 0x800;
      local_58 = 0xc00;
      do {
        uVar9 = 0;
        iVar11 = 0;
        local_1c = 0;
        local_20 = 0;
        uVar12 = local_38 & 0x7ff;
        uVar6 = local_58 & 0x7ff;
        local_28 = in_EAX + local_38;
        iVar4 = 0;
        local_24 = uVar12;
        do {
          iVar1 = iVar11 + (uint)(byte)(&DAT_00464b10)[local_24] * 4;
          iVar8 = *(int *)((int)&DAT_00467310 + iVar1);
          *(int *)(&DAT_00480390 + iVar4) = *(int *)(&DAT_00480390 + iVar4) - iVar8;
          iVar8 = iVar8 + -1;
          *(int *)((int)&DAT_00467310 + iVar1) = iVar8;
          *(int *)(&DAT_00480390 + iVar4) = *(int *)(&DAT_00480390 + iVar4) - iVar8;
          iVar1 = iVar11 + (uint)(byte)(&DAT_00464b10)[uVar6] * 4;
          iVar8 = *(int *)((int)&DAT_00467310 + iVar1);
          *(int *)(&DAT_00480390 + iVar4) = *(int *)(&DAT_00480390 + iVar4) + iVar8;
          iVar8 = iVar8 + 1;
          *(int *)((int)&DAT_00467310 + iVar1) = iVar8;
          *(int *)(&DAT_00480390 + iVar4) = *(int *)(&DAT_00480390 + iVar4) + iVar8;
          iVar8 = *(int *)((int)&DAT_00468728 + iVar1);
          *(int *)(&DAT_004803a4 + iVar4) = *(int *)(&DAT_004803a4 + iVar4) - iVar8;
          iVar8 = iVar8 + -1;
          *(int *)((int)&DAT_00468728 + iVar1) = iVar8;
          *(int *)(&DAT_004803a4 + iVar4) = *(int *)(&DAT_004803a4 + iVar4) - iVar8;
          bVar7 = *local_50;
          if (uVar9 != 0) {
            bVar7 = bVar7 - *local_28;
          }
          (&DAT_00464b10)[uVar12] = bVar7;
          iVar1 = iVar11 + (uint)bVar7 * 4;
          uVar6 = uVar6 + 0x800;
          iVar8 = *(int *)((int)&DAT_00468728 + iVar1);
          uVar12 = uVar12 + 0x800;
          *(int *)(&DAT_004803a4 + iVar4) = *(int *)(&DAT_004803a4 + iVar4) + iVar8;
          iVar8 = iVar8 + 1;
          uVar9 = uVar9 + 1;
          *(int *)((int)&DAT_00468728 + iVar1) = iVar8;
          iVar11 = iVar11 + 0x400;
          *(int *)(&DAT_004803a4 + iVar4) = *(int *)(&DAT_004803a4 + iVar4) + iVar8;
          local_24 = local_24 + 0x800;
          local_28 = local_28 + -1;
          iVar4 = iVar4 + 4;
        } while (uVar9 < 5);
        uVar9 = 1;
        iVar4 = 4;
        do {
          if (*(uint *)(&DAT_00480390 + (uint)local_1c * 4) < *(uint *)(&DAT_00480390 + iVar4)) {
            local_1c = (byte)uVar9;
          }
          if (*(uint *)(&DAT_004803a4 + (uint)local_20 * 4) < *(uint *)(&DAT_004803a4 + iVar4)) {
            local_20 = (byte)uVar9;
          }
          uVar9 = uVar9 + 1;
          iVar4 = iVar4 + 4;
        } while (uVar9 < 5);
        if ((local_1c != local_18) &&
           ((uint)(*(int *)(&DAT_00480390 + (uint)local_1c * 4) * 3) <
            (uint)(*(int *)(&DAT_00480390 + (uint)local_18 * 4) << 2))) {
          local_1c = local_18;
        }
        if ((local_20 != local_18) &&
           ((uint)(*(int *)(&DAT_004803a4 + (uint)local_20 * 4) * 3) <
            (uint)(*(int *)(&DAT_004803a4 + (uint)local_18 * 4) << 2))) {
          local_20 = local_18;
        }
        if (local_1c != local_20) {
          DAT_0048392c = local_1c;
          return local_38 - 0x200;
        }
        local_18 = local_1c;
        local_50 = local_50 + 1;
        local_58 = local_58 + 1;
        local_38 = local_38 + 1;
      } while (local_38 < param_2);
    }
  }
  DAT_0048392c = local_18;
  return param_2;
}

/* 00422d00 | FUN_00422d00 | verified
 * Simulate predictor-family coding costs under a budget and restore live state.
 */
// [UHARC function map]
// Original: FUN_00422d00 @ 00422d00
// Responsibility: Simulate predictor-family coding costs under a budget and restore live state.
// Module: ppm_class_cost
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:26613: Saves class/position/phase,
// enables simulation, trains working contexts and calls 0x423650/0x4232a0 per node; returns
// candidate only below budget. Matches ppm_blk_cost_scan and related class selection.
// [/UHARC function map]

int __fastcall ppm_estimate_predictor_class_cost(char param_1,uint param_2)

{
  short sVar1;
  ushort uVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  char cVar6;
  char cVar7;
  byte bVar8;
  byte *in_EAX;
  byte *pbVar9;
  uint uVar10;
  uint uVar11;
  uint3 uVar12;
  uint uVar13;
  uint uVar14;
  int iVar15;
  int extraout_ECX;
  int iVar16;
  int iVar17;
  ushort *puVar18;
  byte bVar19;
  uint unaff_EBX;
  int iVar20;
  int iVar21;
  uint uVar22;
  undefined4 *puVar23;
  ushort *puVar24;
  ushort uVar25;
  undefined4 *puVar26;
  ushort *puVar27;
  byte *local_40;
  int local_2c;
  uint local_24;
  byte local_14;
  
  bVar8 = DAT_00483934;
  cVar7 = DAT_00483932;
  cVar6 = DAT_0048392f;
  uVar5 = DAT_004803d0;
  iVar4 = DAT_004803c4;
  uVar3 = DAT_004803c0;
  local_2c = DAT_004826b4;
  iVar16 = 0;
  uVar22 = 0;
  local_24 = 0;
  DAT_00483935 = 1;
  if (param_1 == '\x01') {
    pbVar9 = (byte *)(DAT_0043a21c + DAT_004826b4);
    uVar13 = 0x100;
    if (param_2 < 0x100) {
      uVar13 = param_2;
    }
    do {
      if ((*pbVar9 < 0x40) || (0xbf < *pbVar9)) {
        iVar20 = 1;
      }
      else {
        iVar20 = -1;
      }
      pbVar9 = pbVar9 + 1;
      iVar16 = iVar16 + iVar20;
      uVar13 = uVar13 - 1;
    } while (uVar13 != 0);
    if (0x100 < param_2) {
      iVar20 = param_2 - 0x100;
      pbVar9 = in_EAX;
      do {
        if (((byte)~*pbVar9 < 0x40) || (0xbf < (byte)~*pbVar9)) {
          iVar21 = 1;
        }
        else {
          iVar21 = -1;
        }
        pbVar9 = pbVar9 + 1;
        iVar16 = iVar16 + iVar21;
        iVar20 = iVar20 + -1;
      } while (iVar20 != 0);
    }
    local_14 = (0 < iVar16) + 5;
    goto LAB_00422ddc;
  }
  if (param_1 != '\x02') {
    local_14 = 9;
    goto LAB_00422ddc;
  }
  iVar20 = 0;
  iVar16 = 0;
  pbVar9 = (byte *)(DAT_0043a21c + DAT_004826b4);
  uVar13 = 0x100;
  if (param_2 < 0x100) {
    uVar13 = param_2;
  }
  do {
    if ((*pbVar9 < 0x40) || (0xbf < *pbVar9)) {
      iVar21 = 1;
    }
    else {
      iVar21 = -1;
    }
    iVar20 = iVar20 + iVar21;
    if (uVar13 == 1) break;
    if ((pbVar9[1] < 0x40) || (0xbf < pbVar9[1])) {
      iVar21 = 1;
    }
    else {
      iVar21 = -1;
    }
    pbVar9 = pbVar9 + 2;
    iVar16 = iVar16 + iVar21;
    uVar13 = uVar13 - 2;
  } while (uVar13 != 0);
  if (param_2 < 0x101) {
LAB_00422f5e:
    if (iVar20 < 1) goto LAB_00422fcc;
  }
  else {
    iVar21 = param_2 - 0x100;
    pbVar9 = in_EAX;
    do {
      if (((byte)~*pbVar9 < 0x40) || (0xbf < (byte)~*pbVar9)) {
        iVar17 = 1;
      }
      else {
        iVar17 = -1;
      }
      iVar20 = iVar20 + iVar17;
      if (iVar21 == 1) goto LAB_00422f5e;
      if (((byte)~pbVar9[1] < 0x40) || (0xbf < (byte)~pbVar9[1])) {
        iVar17 = 1;
      }
      else {
        iVar17 = -1;
      }
      pbVar9 = pbVar9 + 2;
      iVar16 = iVar16 + iVar17;
      iVar21 = iVar21 + -2;
    } while (iVar21 != 0);
    if (0 < iVar20) {
      local_14 = 8;
      goto LAB_00422ddc;
    }
LAB_00422fcc:
    if (iVar16 < 1) {
      local_14 = 7;
      goto LAB_00422ddc;
    }
  }
  local_14 = 8;
LAB_00422ddc:
  uVar14 = (uint)local_14;
  uVar13 = *(uint *)(&DAT_0043b240 + uVar14 * 4);
  iVar16 = *(int *)(&DAT_0043b290 + uVar14 * 4);
  iVar20 = *(int *)(&DAT_0043b268 + uVar14 * 4);
  iVar21 = uVar14 * 0x100 + 0x30400;
  if (local_14 != DAT_00483934) {
    DAT_00483932 = '\0';
    DAT_0048392f = '\0';
    DAT_004803d0 = 0;
    DAT_00483934 = local_14;
    DAT_004803c4 = iVar20;
    ppm_reset_class_predictor();
  }
  iVar17 = iVar16 * 0x200;
  puVar23 = (undefined4 *)(DAT_0043a260 + iVar20 * 0x200);
  uVar14 = -(int)DAT_0043a264 & 3;
  uVar10 = iVar17 - uVar14;
  uVar11 = uVar10;
  puVar26 = DAT_0043a264;
  if (uVar10 != 0 && (int)uVar14 <= iVar17) {
    for (; uVar14 != 0; uVar14 = uVar14 - 1) {
      *(undefined1 *)puVar26 = *(undefined1 *)puVar23;
      puVar23 = (undefined4 *)((int)puVar23 + 1);
      puVar26 = (undefined4 *)((int)puVar26 + 1);
    }
    uVar11 = uVar10 & 3;
    for (uVar10 = uVar10 >> 2; uVar14 = 0, uVar10 != 0; uVar10 = uVar10 - 1) {
      *puVar26 = *puVar23;
      puVar23 = puVar23 + 1;
      puVar26 = puVar26 + 1;
    }
  }
  for (iVar15 = uVar14 + uVar11; iVar15 != 0; iVar15 = iVar15 + -1) {
    *(undefined1 *)puVar26 = *(undefined1 *)puVar23;
    puVar23 = (undefined4 *)((int)puVar23 + 1);
    puVar26 = (undefined4 *)((int)puVar26 + 1);
  }
  iVar17 = iVar17 + iVar20 * 0x200;
  iVar16 = iVar16 * 2;
  iVar15 = iVar16 + iVar20 * 2;
  while( true ) {
    iVar17 = iVar17 + -0x200;
    iVar16 = iVar16 + -2;
    iVar15 = iVar15 + -2;
    if (iVar16 == -2) break;
    sVar1 = *(short *)(DAT_0043a268 + iVar15);
    *(short *)(DAT_0043a270 + iVar16) = sVar1;
    *(short *)(DAT_0043a26c + iVar16) = sVar1 + *(short *)(iVar17 + DAT_0043a25c);
  }
  local_40 = in_EAX;
  do {
    if (local_24 < 0x100) {
      bVar19 = *(byte *)(DAT_0043a21c + local_2c);
    }
    else {
      bVar19 = ~local_40[-0x100];
    }
    bVar19 = bVar19 - DAT_0048392f;
    if (DAT_00483932 != '\0') {
      bVar19 = -bVar19;
    }
    if (0x7f < bVar19) {
      DAT_00483932 = DAT_00483932 == '\0';
    }
    iVar16 = DAT_004803c4 - iVar20;
    puVar24 = (ushort *)((int)DAT_0043a264 + (iVar16 * 0x100 + (uint)bVar19) * 2);
    uVar2 = *puVar24;
    puVar27 = (ushort *)(iVar16 * 2 + DAT_0043a26c);
    uVar25 = *puVar27;
    sVar1 = *(short *)(&DAT_00482d0c + DAT_004803c4 * 2);
    if (uVar2 == 0) {
      uVar22 = uVar22 + (ushort)(&DAT_0043f154)
                                [(int)(((ulonglong)
                                        *(ushort *)(DAT_0043a260 + ((uint)bVar19 + iVar21) * 2) <<
                                       0xe) / (ulonglong)*(ushort *)(DAT_0043a25c + iVar21 * 2))];
      puVar18 = (ushort *)(DAT_0043a270 + iVar16 * 2);
      uVar2 = *puVar18;
      *puVar18 = uVar2 + sVar1;
      *puVar27 = *puVar27 + sVar1;
    }
    uVar22 = uVar22 + (ushort)(&DAT_0043f154)[((uint)uVar2 << 0xe) / (uint)uVar25];
    if (unaff_EBX < uVar22) break;
    *puVar24 = *puVar24 + sVar1;
    uVar25 = *(short *)(DAT_0043a26c + iVar16 * 2) + sVar1;
    *(ushort *)(DAT_0043a26c + iVar16 * 2) = uVar25;
    if (0x3fff < uVar25) {
      ppm_rescale_cost_context();
      iVar16 = extraout_ECX;
    }
    ppm_update_class_predictor(iVar16,bVar19);
    DAT_004803c0 = DAT_004803c0 + 1;
    DAT_004803d0 = DAT_004803c0 % uVar13;
    local_2c = local_2c + 1;
    local_40 = local_40 + 1;
    ppm_predict_next_class_context();
    local_24 = local_24 + 1;
  } while (local_24 < param_2);
  DAT_004803c0 = uVar3;
  DAT_004803d0 = uVar5;
  DAT_004803c4 = iVar4;
  uVar12 = (uint3)((uint)iVar4 >> 8);
  DAT_00483932 = cVar7;
  DAT_00483934 = bVar8;
  DAT_00483935 = 0;
  DAT_0048392f = cVar6;
  if (uVar22 < unaff_EBX) {
    return CONCAT31(uVar12,local_14);
  }
  return (uint)uVar12 << 8;
}
