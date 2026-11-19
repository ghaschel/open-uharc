/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040fe90 | FUN_0040fe90 | verified
 * Ceil-halve a 256-symbol fallback context and rebuild its Fenwick tree (native escape model).
 */
// [UHARC function map]
// Original: FUN_0040fe90 @ 0040fe90
// Responsibility: Ceil-halve a 256-symbol fallback context and rebuild its Fenwick tree (native
// escape model).
// Module: alz_models
// Confidence: verified
// Evidence: Packed (freq+1)&0xfffe then >>1; tree rebuild; native/src/alz_esc_line.c explicitly
// identifies 0x40fe90.; research/ghidra/exports/uharc-unpacked-decomp.c:14543; function index body
// size 266 bytes.
// [/UHARC function map]

void alz_rescale_fallback_context(void)

{
  int iVar1;
  int in_EAX;
  uint uVar2;
  uint uVar3;
  short *psVar4;
  uint *puVar5;
  uint *puVar6;
  uint *puVar7;
  int iVar8;
  uint uVar9;
  uint uVar10;
  int iVar11;
  undefined4 *puVar12;
  undefined4 *puVar13;
  short *psVar14;
  
  iVar11 = 0;
  puVar5 = (uint *)(DAT_004373cc + in_EAX * 0x200);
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
    puVar6 = puVar7;
  } while (puVar7 != puVar5 + 0x80);
  iVar1 = in_EAX * 0x200;
  puVar13 = (undefined4 *)(iVar1 + 2 + DAT_004373c8);
  puVar12 = (undefined4 *)(DAT_004373cc + iVar1);
  uVar2 = -(int)puVar13 & 3;
  uVar9 = 0x1fe - uVar2;
  uVar3 = uVar9;
  if (uVar9 != 0 && uVar2 < 0x1ff) {
    for (; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined1 *)puVar13 = *(undefined1 *)puVar12;
      puVar12 = (undefined4 *)((int)puVar12 + 1);
      puVar13 = (undefined4 *)((int)puVar13 + 1);
    }
    uVar3 = uVar9 & 3;
    for (uVar9 = uVar9 >> 2; uVar2 = 0, uVar9 != 0; uVar9 = uVar9 - 1) {
      *puVar13 = *puVar12;
      puVar12 = puVar12 + 1;
      puVar13 = puVar13 + 1;
    }
  }
  for (iVar8 = uVar2 + uVar3; iVar8 != 0; iVar8 = iVar8 + -1) {
    *(undefined1 *)puVar13 = *(undefined1 *)puVar12;
    puVar12 = (undefined4 *)((int)puVar12 + 1);
    puVar13 = (undefined4 *)((int)puVar13 + 1);
  }
  psVar14 = (short *)(DAT_004373c8 + iVar1);
  *psVar14 = (short)iVar11 + (short)((uint)iVar11 >> 0x10);
  uVar2 = 1;
  do {
    uVar3 = uVar2 * 2;
    psVar4 = psVar14 + uVar2 * -2 + 0x100;
    do {
      *psVar4 = *psVar4 + psVar4[-uVar2];
      psVar4 = psVar4 + uVar2 * -2;
    } while (psVar4 != psVar14);
    uVar2 = uVar3;
  } while (uVar3 < 0x80);
  return;
}

/* 0040ffa0 | FUN_0040ffa0 | verified
 * Age a literal context, rebuild its Fenwick tree and refresh the aging budget (native master model).
 */
// [UHARC function map]
// Original: FUN_0040ffa0 @ 0040ffa0
// Responsibility: Age a literal context, rebuild its Fenwick tree and refresh the aging budget
// (native master model).
// Module: alz_models
// Confidence: verified
// Evidence: freq>16 becomes freq>>1 else zero, master total ceil-halved, budget shifted by 6 or 8;
// native/src/alz_arena2d.c identifies 0x40ffa0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14619; function index body size 305 bytes.
// [/UHARC function map]

void alz_rescale_literal_context(void)

{
  int *piVar1;
  int iVar2;
  uint in_EAX;
  uint uVar3;
  uint uVar4;
  short *psVar5;
  uint uVar6;
  int iVar7;
  short sVar8;
  ushort *puVar9;
  ushort *puVar10;
  undefined4 *puVar11;
  ushort uVar12;
  undefined4 *puVar13;
  short *psVar14;
  
  sVar8 = 0;
  puVar10 = (ushort *)(DAT_004373cc + in_EAX * 0x200);
  puVar9 = puVar10 + 0x100;
  do {
    uVar12 = *puVar10;
    if (uVar12 != 0) {
      if (uVar12 < 0x11) {
        *puVar10 = 0;
      }
      else {
        *puVar10 = uVar12 >> 1;
        sVar8 = sVar8 + *puVar10;
      }
    }
    puVar10 = puVar10 + 1;
  } while (puVar10 != puVar9);
  iVar2 = in_EAX * 0x200;
  puVar13 = (undefined4 *)(DAT_004373c8 + iVar2 + 2);
  puVar11 = (undefined4 *)(DAT_004373cc + iVar2);
  uVar6 = -(int)puVar13 & 3;
  uVar3 = 0x1fe - uVar6;
  uVar4 = uVar3;
  if (uVar3 != 0 && uVar6 < 0x1ff) {
    for (; uVar6 != 0; uVar6 = uVar6 - 1) {
      *(undefined1 *)puVar13 = *(undefined1 *)puVar11;
      puVar11 = (undefined4 *)((int)puVar11 + 1);
      puVar13 = (undefined4 *)((int)puVar13 + 1);
    }
    uVar4 = uVar3 & 3;
    for (uVar3 = uVar3 >> 2; uVar6 = 0, uVar3 != 0; uVar3 = uVar3 - 1) {
      *puVar13 = *puVar11;
      puVar11 = puVar11 + 1;
      puVar13 = puVar13 + 1;
    }
  }
  for (iVar7 = uVar6 + uVar4; iVar7 != 0; iVar7 = iVar7 + -1) {
    *(undefined1 *)puVar13 = *(undefined1 *)puVar11;
    puVar11 = (undefined4 *)((int)puVar11 + 1);
    puVar13 = (undefined4 *)((int)puVar13 + 1);
  }
  psVar14 = (short *)(DAT_004373c8 + iVar2);
  *psVar14 = sVar8;
  uVar6 = 1;
  do {
    uVar4 = uVar6 * 2;
    psVar5 = psVar14 + uVar6 * -2 + 0x100;
    do {
      *psVar5 = *psVar5 + psVar5[-uVar6];
      psVar5 = psVar5 + uVar6 * -2;
    } while (psVar5 != psVar14);
    uVar6 = uVar4;
  } while (uVar4 < 0x80);
  puVar10 = (ushort *)(in_EAX * 2 + DAT_004373d4);
  uVar12 = *puVar10;
  puVar9 = (ushort *)(in_EAX * 0x200 + DAT_004373c8);
  *puVar10 = uVar12 + 1;
  uVar12 = (ushort)(uVar12 + 1) >> 1;
  *puVar10 = uVar12;
  piVar1 = &DAT_0045cc94 + in_EAX;
  (&DAT_0045cc94)[in_EAX] = (uint)uVar12 + (uint)*puVar9;
  if (in_EAX < 0x300) {
    *piVar1 = *piVar1 << 6;
    return;
  }
  *piVar1 = *piVar1 << 8;
  return;
}

/* 004100e0 | FUN_004100e0 | verified
 * Increase one fallback-symbol frequency and Fenwick ancestors, rescaling at 0x4000.
 */
// [UHARC function map]
// Original: FUN_004100e0 @ 004100e0
// Responsibility: Increase one fallback-symbol frequency and Fenwick ancestors, rescaling at
// 0x4000.
// Module: alz_models
// Confidence: verified
// Evidence: Uses increment table DAT_0045dcce, byte-index lowbit walk and 0040fe90;
// native/src/alz_esc_line.c identifies 0x4100e0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14708; function index body size 111 bytes.
// [/UHARC function map]

void __fastcall alz_update_fallback_fenwick(undefined4 param_1,int param_2)

{
  short *psVar1;
  short sVar2;
  ushort uVar3;
  byte in_AL;
  byte bVar4;
  ushort *puVar5;
  
  puVar5 = (ushort *)(DAT_0045dcb4 * 0x200 + DAT_004373c8);
  sVar2 = *(short *)(&DAT_0045dcce + param_2 * 2);
  psVar1 = (short *)(DAT_004373cc + (DAT_0045dcb4 * 0x100 + (uint)in_AL) * 2);
  *psVar1 = *psVar1 + sVar2;
  for (bVar4 = in_AL + 1; bVar4 != 0; bVar4 = bVar4 + (-bVar4 & bVar4)) {
    puVar5[bVar4] = puVar5[bVar4] + sVar2;
  }
  uVar3 = *puVar5;
  *puVar5 = uVar3 + sVar2;
  if ((ushort)(uVar3 + sVar2) < 0x4000) {
    return;
  }
  alz_rescale_fallback_context();
  return;
}

/* 00410150 | FUN_00410150 | verified
 * Halve frequencies encoded in a small cumulative token model.
 */
// [UHARC function map]
// Original: FUN_00410150 @ 00410150
// Responsibility: Halve frequencies encoded in a small cumulative token model.
// Module: alz_models
// Confidence: verified
// Evidence: Reconstructs cumulative entries at offsets 4,6,8,10 by ceil-halving adjacent
// differences; called after token total exceeds 0x3fff.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14736; function index body size 121 bytes.
// [/UHARC function map]

void alz_rescale_token_type(void)

{
  ushort uVar1;
  short sVar2;
  short sVar3;
  int in_EAX;
  
  uVar1 = *(ushort *)(in_EAX + 8);
  sVar3 = (short)((int)(((uint)*(ushort *)(in_EAX + 4) - (uint)*(ushort *)(in_EAX + 2)) + 1) >> 1) +
          *(short *)(in_EAX + 2);
  sVar2 = (short)((int)(((uint)*(ushort *)(in_EAX + 6) - (uint)*(ushort *)(in_EAX + 4)) + 1) >> 1) +
          sVar3;
  *(short *)(in_EAX + 4) = sVar3;
  sVar3 = (short)((int)(((uint)uVar1 - (uint)*(ushort *)(in_EAX + 6)) + 1) >> 1) + sVar2;
  *(short *)(in_EAX + 6) = sVar2;
  *(short *)(in_EAX + 8) = sVar3;
  *(short *)(in_EAX + 10) =
       (short)((int)(((uint)*(ushort *)(in_EAX + 10) - (uint)uVar1) + 1) >> 1) + sVar3;
  return;
}

/* 004101d0 | FUN_004101d0 | verified
 * Update byte-delta prediction contexts and periodic/channel state.
 */
// [UHARC function map]
// Original: FUN_004101d0 @ 004101d0
// Responsibility: Update byte-delta prediction contexts and periodic/channel state.
// Module: alz_models
// Confidence: verified
// Evidence: Tracks DAT_0045dca8 byte history, delta sign, mode 1..4 contexts and period counters;
// native/src/alz_parse_score.c cites 0x4101e6/0x4101fd.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14760; function index body size 697 bytes.
// [/UHARC function map]

void __fastcall alz_advance_literal_context(undefined4 param_1)

{
  int iVar1;
  byte bVar2;
  uint uVar3;
  byte in_AL;
  byte bVar4;
  uint uVar5;
  
  bVar4 = in_AL - DAT_0045ecbf;
  if (DAT_0045ecc6 != '\0') {
    bVar4 = -bVar4;
  }
  if (0x7f < bVar4) {
    DAT_0045ecc6 = DAT_0045ecc6 == '\0';
  }
  if (DAT_0045ecc0 == 1) {
    DAT_0045cbc8 = (uint)(byte)(&DAT_004378f8)[bVar4] +
                   (uint)(byte)(&DAT_004378e8)[DAT_0045cbc8 - 0x301U & 0xf] * 0x10 + 0x301;
  }
  else if (DAT_0045ecc0 == 2) {
    DAT_0045cbc8 = DAT_0045cb98 * 0x10 + (uint)(byte)(&DAT_004378f8)[bVar4] + 0x321;
  }
  else if (DAT_0045ecc0 == 3) {
    if (DAT_0045ecc2 != '\0') {
      bVar4 = in_AL - (char)(DAT_0045dca8 >> 0x10);
      DAT_0045ecc6 = DAT_0045ecc5;
      if (DAT_0045ecc5 != '\0') {
        bVar4 = -bVar4;
      }
      if (0x7f < bVar4) {
        DAT_0045ecc6 = DAT_0045ecc5 == '\0';
      }
    }
    bVar2 = (&DAT_0045dcc8)[DAT_0045ecc3];
    iVar1 = (uint)DAT_0045ecc3 * 4;
    if (in_AL == bVar2) {
      *(int *)(&DAT_00451af0 + iVar1) = *(int *)(&DAT_00451af0 + iVar1) + 1;
    }
    else {
      *(uint *)(&DAT_00451af0 + iVar1) = *(uint *)(&DAT_00451af0 + iVar1) >> 1;
    }
    DAT_0045cbc8 = (uint)(byte)(&DAT_004379f8)[CONCAT11(bVar2,bVar4) & 0xff] + DAT_0045cb98 * 0x20 +
                   0x341;
  }
  else if (DAT_0045ecc0 == 4) {
    DAT_0045cbc8 = (uint)(byte)(&DAT_004378f8)[bVar4] + DAT_0045cb98 * 0x10 + 0x3a1;
  }
  else {
    alz_update_class_predictor(param_1,bVar4);
  }
  iVar1 = DAT_0045cb98;
  DAT_0045dca8 = DAT_0045dca8 * 0x100 + (uint)in_AL;
  DAT_0045dc9c = DAT_0045dc9c + 1;
  DAT_0045cb98 = DAT_0045dc9c % DAT_0045cb9c;
  DAT_0045ecbf = (char)(DAT_0045dca8 >> (DAT_0045ecc7 & 0x1f));
  if (DAT_0045ecc0 == 3) {
    uVar5 = DAT_0045dc9c % 6;
    DAT_0045ecc3 = (byte)uVar5;
    uVar3 = *(uint *)(&DAT_00451af0 + uVar5 * 4);
    (&DAT_0045dcc8)[uVar5] = DAT_0045ecbf + ((char)DAT_0045dca8 - (char)(DAT_0045dca8 >> 0x18));
    if ((uVar3 < 9) || (4 < DAT_0045cb94)) {
      DAT_0045ecc2 = '\0';
    }
    else {
      DAT_0045ecc2 = '\x01';
    }
    if (DAT_0045ecc2 != '\0') {
      DAT_0045ecc5 = DAT_0045ecc6;
      DAT_0045cbc8 = iVar1 * 0x20 + 0x351;
      DAT_0045ecbf = (&DAT_0045dcc8)[DAT_0045ecc3];
      DAT_0045ecc6 = '\0';
    }
    if (uVar3 < 9) {
      DAT_0045cb94 = 0;
      return;
    }
    DAT_0045cb94 = DAT_0045cb94 + 1;
  }
  else if (4 < DAT_0045ecc0) {
    alz_predict_next_class_context();
    return;
  }
  return;
}
