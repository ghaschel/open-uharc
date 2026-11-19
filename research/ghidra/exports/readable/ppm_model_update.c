/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00417d30 | FUN_00417d30 | verified
 * Round-half fallback frequencies and rebuild their Fenwick tree.
 */
// [UHARC function map]
// Original: FUN_00417d30 @ 00417d30
// Responsibility: Round-half fallback frequencies and rebuild their Fenwick tree.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:19998: Uses packed
// (x+0x10001)&0xfffefffe >>1 across 256 frequencies, copies frequencies to Fenwick nodes and
// recomputes partial sums. Corresponds to ppm_halve_rebuild in ppm_fenwick.c.
// [/UHARC function map]

void ppm_rescale_fallback_context(void)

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
  puVar5 = (uint *)(DAT_0043a260 + in_EAX * 0x200);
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
  puVar13 = (undefined4 *)(iVar1 + 2 + DAT_0043a25c);
  puVar12 = (undefined4 *)(DAT_0043a260 + iVar1);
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
  psVar14 = (short *)(DAT_0043a25c + iVar1);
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

/* 00417e40 | FUN_00417e40 | verified
 * Rescale a literal context including escape mass and its renewal budget.
 */
// [UHARC function map]
// Original: FUN_00417e40 @ 00417e40
// Responsibility: Rescale a literal context including escape mass and its renewal budget.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20074: Text mode uses ceil-half; binary
// mode drops counts <=16 and floor-halves others; rebuilds Fenwick tree, halves escape mass and
// sets budgets weighted by 0x60 or 256. Matches ppm_t268_rescale/halve_rebuild_ex.
// [/UHARC function map]

void ppm_rescale_literal_context(void)

{
  int iVar1;
  byte bVar2;
  uint in_EAX;
  uint uVar3;
  uint uVar4;
  short *psVar5;
  ushort uVar6;
  uint uVar7;
  int iVar8;
  short sVar9;
  ushort *puVar10;
  ushort *puVar11;
  short *psVar12;
  undefined4 *puVar13;
  undefined4 *puVar14;
  
  puVar10 = (ushort *)(DAT_0043a260 + in_EAX * 0x200);
  sVar9 = 0;
  puVar11 = puVar10 + 0x100;
  do {
    if (*puVar10 != 0) {
      if (DAT_00483936 == 0) {
        uVar6 = (ushort)(*puVar10 + 1) >> 1;
        *puVar10 = *puVar10 + 1;
        *puVar10 = uVar6;
        sVar9 = sVar9 + uVar6;
      }
      else if (*puVar10 < 0x11) {
        *puVar10 = 0;
      }
      else {
        uVar6 = *puVar10 >> 1;
        *puVar10 = uVar6;
        sVar9 = sVar9 + uVar6;
      }
    }
    puVar10 = puVar10 + 1;
  } while (puVar10 != puVar11);
  iVar1 = in_EAX * 0x200;
  puVar14 = (undefined4 *)(iVar1 + 2 + DAT_0043a25c);
  puVar13 = (undefined4 *)(DAT_0043a260 + iVar1);
  uVar7 = -(int)puVar14 & 3;
  uVar3 = 0x1fe - uVar7;
  uVar4 = uVar3;
  if (uVar3 != 0 && uVar7 < 0x1ff) {
    for (; uVar7 != 0; uVar7 = uVar7 - 1) {
      *(undefined1 *)puVar14 = *(undefined1 *)puVar13;
      puVar13 = (undefined4 *)((int)puVar13 + 1);
      puVar14 = (undefined4 *)((int)puVar14 + 1);
    }
    uVar4 = uVar3 & 3;
    for (uVar3 = uVar3 >> 2; uVar7 = 0, uVar3 != 0; uVar3 = uVar3 - 1) {
      *puVar14 = *puVar13;
      puVar13 = puVar13 + 1;
      puVar14 = puVar14 + 1;
    }
  }
  for (iVar8 = uVar7 + uVar4; iVar8 != 0; iVar8 = iVar8 + -1) {
    *(undefined1 *)puVar14 = *(undefined1 *)puVar13;
    puVar13 = (undefined4 *)((int)puVar13 + 1);
    puVar14 = (undefined4 *)((int)puVar14 + 1);
  }
  psVar12 = (short *)(iVar1 + DAT_0043a25c);
  *psVar12 = sVar9;
  uVar7 = 1;
  do {
    uVar4 = uVar7 * 2;
    psVar5 = psVar12 + uVar7 * -2 + 0x100;
    do {
      *psVar5 = *psVar5 + psVar5[-uVar7];
      iVar1 = DAT_0043a268;
      psVar5 = psVar5 + uVar7 * -2;
    } while (psVar5 != psVar12);
    uVar7 = uVar4;
  } while (uVar4 < 0x80);
  puVar10 = (ushort *)(DAT_0043a25c + in_EAX * 0x200);
  if (*puVar10 != 0) {
    uVar6 = *(short *)(DAT_0043a268 + in_EAX * 2) + 1;
    *(ushort *)(DAT_0043a268 + in_EAX * 2) = uVar6;
    uVar6 = uVar6 >> 1;
    *(ushort *)(iVar1 + in_EAX * 2) = uVar6;
    bVar2 = DAT_00483936;
    (&DAT_004803dc)[in_EAX] = (uint)uVar6 + (uint)*puVar10;
    if (in_EAX < (uint)(0x200 >> (bVar2 & 0x1f))) {
      (&DAT_004803dc)[in_EAX] = (&DAT_004803dc)[in_EAX] * 0x60;
    }
    else {
      (&DAT_004803dc)[in_EAX] = (&DAT_004803dc)[in_EAX] << 8;
    }
    if ((DAT_00483934 == '\x03') &&
       ((uint)*(ushort *)(DAT_0043a268 + in_EAX * 2) * 8 <
        (uint)*(ushort *)(DAT_0043a25c + in_EAX * 0x200))) {
      (&DAT_004803dc)[in_EAX] = (&DAT_004803dc)[in_EAX] << 4;
      return;
    }
  }
  return;
}

/* 00418010 | FUN_00418010 | verified
 * Add a symbol to the fallback context and rescale at total 0x4000.
 */
// [UHARC function map]
// Original: FUN_00418010 @ 00418010
// Responsibility: Add a symbol to the fallback context and rescale at total 0x4000.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20178: Uses increment table 0x48270a,
// current fallback 0x481c34, Fenwick index += index&-index, and calls 0x417d30. Corresponds to
// ppm_apply_fenwick.
// [/UHARC function map]

void __fastcall ppm_update_fallback_fenwick(undefined4 param_1,int param_2)

{
  short *psVar1;
  short sVar2;
  ushort uVar3;
  byte in_AL;
  byte bVar4;
  ushort *puVar5;
  
  puVar5 = (ushort *)(DAT_00481c34 * 0x200 + DAT_0043a25c);
  sVar2 = *(short *)(&DAT_0048270a + param_2 * 2);
  psVar1 = (short *)(DAT_0043a260 + (DAT_00481c34 * 0x100 + (uint)in_AL) * 2);
  *psVar1 = *psVar1 + sVar2;
  for (bVar4 = in_AL + 1; bVar4 != 0; bVar4 = bVar4 + (-bVar4 & bVar4)) {
    puVar5[bVar4] = puVar5[bVar4] + sVar2;
  }
  uVar3 = *puVar5;
  *puVar5 = uVar3 + sVar2;
  if ((ushort)(uVar3 + sVar2) < 0x4000) {
    return;
  }
  ppm_rescale_fallback_context();
  return;
}

/* 00418080 | FUN_00418080 | verified
 * Update literal frequencies, predictor byte, escape mass and fallback learning.
 */
// [UHARC function map]
// Original: FUN_00418080 @ 00418080
// Responsibility: Update literal frequencies, predictor byte, escape mass and fallback learning.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20206: Tracks predicted byte/repeat
// class, applies increment table 0x482d0c, conditionally calls 0x418010, updates Fenwick nodes, and
// rescales 0x417e40 on total or budget. Corresponds to ppm_apply_t268.
// [/UHARC function map]

void __fastcall ppm_update_literal_context(undefined4 param_1,int param_2)

{
  short sVar1;
  ushort uVar2;
  byte in_AL;
  int iVar3;
  short *psVar4;
  ushort *puVar5;
  ushort *extraout_ECX;
  ushort *extraout_ECX_00;
  byte bVar6;
  
  sVar1 = *(short *)(&DAT_00482d0c + param_2 * 2);
  puVar5 = (ushort *)(DAT_0043a260 + ((uint)in_AL + param_2 * 0x100) * 2);
  iVar3 = (uint)*(ushort *)(DAT_0043a268 + param_2 * 2) + (uint)*puVar5;
  if (in_AL == (&DAT_0048362a)[param_2]) {
    iVar3 = iVar3 * 0x20;
    if ((byte)(&DAT_00483329)[param_2] < 0xf) {
      (&DAT_00483329)[param_2] = (&DAT_00483329)[param_2] + 1;
    }
  }
  else {
    (&DAT_0048362a)[param_2] = in_AL;
    (&DAT_00483329)[param_2] = 0;
  }
  (&DAT_004803dc)[param_2] = (&DAT_004803dc)[param_2] - iVar3;
  if (*puVar5 == 0) {
    ppm_update_fallback_fenwick(puVar5,param_2);
    psVar4 = (short *)(DAT_0043a268 + param_2 * 2);
    *psVar4 = *psVar4 + sVar1;
    (&DAT_00480fe0)[param_2] = (&DAT_00480fe0)[param_2] + (uint)DAT_00483936;
    puVar5 = extraout_ECX;
  }
  else {
    if ((uint)*(ushort *)(param_2 * 0x200 + DAT_0043a25c) <=
        (&DAT_00480fe0)[param_2] * (uint)*(ushort *)(DAT_0043a268 + param_2 * 2)) {
      ppm_update_fallback_fenwick(puVar5,param_2);
      puVar5 = extraout_ECX_00;
    }
    (&DAT_00480fe0)[param_2] = (uint)(&DAT_00480fe0)[param_2] >> 4;
  }
  *puVar5 = *puVar5 + sVar1;
  puVar5 = (ushort *)(DAT_0043a25c + param_2 * 0x200);
  iVar3 = DAT_0043a268;
  for (bVar6 = in_AL + 1; DAT_0043a268 = iVar3, bVar6 != 0; bVar6 = bVar6 + (-bVar6 & bVar6)) {
    puVar5[bVar6] = puVar5[bVar6] + sVar1;
    iVar3 = DAT_0043a268;
  }
  uVar2 = *puVar5;
  *puVar5 = uVar2 + sVar1;
  if (((uint)*(ushort *)(iVar3 + param_2 * 2) + (uint)(ushort)(uVar2 + sVar1) < 0x4000) &&
     (-1 < (int)(&DAT_004803dc)[param_2])) {
    return;
  }
  ppm_rescale_literal_context();
  return;
}

/* 00418200 | FUN_00418200 | verified
 * Adapt PPM match/literal tag cumulative probabilities and state.
 */
// [UHARC function map]
// Original: FUN_00418200 @ 00418200
// Responsibility: Adapt PPM match/literal tag cumulative probabilities and state.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20267: Eight-byte records at 0x46b358
// gain 0x20; rescale above 0x3fff; state transition table 0x43a55b. Matches ppm_lzp_apply_update.
// [/UHARC function map]

void __fastcall ppm_update_match_tag_model(undefined4 param_1,byte param_2)

{
  short *psVar1;
  short sVar2;
  ushort uVar3;
  uint in_EAX;
  int iVar4;
  uint uVar5;
  
  iVar4 = (in_EAX & 0xff) * 8;
  if (param_2 == 1) {
    psVar1 = (short *)((int)&DAT_0046b359 + iVar4 + 3);
    *psVar1 = *psVar1 + 0x20;
  }
  sVar2 = *(short *)(&DAT_0046b35e + iVar4);
  *(ushort *)(&DAT_0046b35e + iVar4) = sVar2 + 0x20U;
  if (0x3fff < (ushort)(sVar2 + 0x20U)) {
    uVar5 = (uint)*(ushort *)((int)&DAT_0046b359 + iVar4 + 3);
    uVar3 = *(ushort *)(&DAT_0046b35e + iVar4);
    sVar2 = (short)((int)((uVar5 - *(ushort *)((int)&DAT_0046b359 + iVar4 + 1)) + 1) >> 1) +
            *(short *)((int)&DAT_0046b359 + iVar4 + 1);
    *(short *)((int)&DAT_0046b359 + iVar4 + 3) = sVar2;
    *(short *)(&DAT_0046b35e + iVar4) = (short)((int)((uVar3 - uVar5) + 1) >> 1) + sVar2;
  }
  DAT_00483946 = (&DAT_0043a55b)[(uint)param_2 + (uint)DAT_00483946 * 2];
  return;
}

/* 00418290 | FUN_00418290 | verified
 * Choose the strongest of eight window-derived byte predictors.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00418290 @ 00418290
// Responsibility: Choose the strongest of eight window-derived byte predictors.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20300: Builds eight context keys from
// rolling bytes and 0xff patterns, scores four-byte records by hit strength, chooses best eligible
// record and optional correction table. Corresponds to ppm_window_predictor_gate and predictor
// support in ppm_post.c.
// [/UHARC function map]

longlong __fastcall ppm_select_window_predictor(undefined4 param_1,uint param_2)

{
  char cVar1;
  char cVar2;
  byte *pbVar3;
  uint uVar4;
  uint uVar5;
  byte bVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  
  uVar4 = 0;
  _DAT_0046b600 = 0;
  DAT_004826f0 = (undefined *)0x0;
  uVar8 = _DAT_0048269c >> 8;
  _DAT_0046b5f0 = _DAT_0048269c >> 0x10;
  uVar7 = 0x800;
  if (_DAT_0048269c >> 0x10 == 0xffff) {
    _DAT_0046b600 = 0x10000;
  }
  else if ((_DAT_0048269c & 0xffff) == 0xffff) {
    _DAT_0046b600 = 0x20000;
  }
  else if ((_DAT_0048269c & 0xff000000) == 0xff000000) {
    _DAT_0046b600 = 0x30000;
  }
  else if ((_DAT_0048269c & 0xff0000) == 0xff0000) {
    _DAT_0046b600 = 0x40000;
  }
  else if ((_DAT_0048269c & 0xff00) == 0xff00) {
    _DAT_0046b600 = 0x50000;
  }
  else if ((_DAT_0048269c & 0xff) == 0xff) {
    _DAT_0046b600 = 0x60000;
  }
  uVar9 = _DAT_0046b5f0 & 0xff00;
  _DAT_0046b5e8 = (DAT_004826a0 >> 0x18) + uVar9;
  _DAT_0046b5ec = uVar8 & 0xffff;
  uVar5 = _DAT_0048269c & 0xff;
  _DAT_0046b5f4 = (uVar8 & 0xff00) + uVar5;
  _DAT_0046b5f8 = uVar9 + (uVar8 & 0xff);
  _DAT_0046b5fc = uVar9 + uVar5;
  _DAT_0046b600 = (DAT_004826a0 & 0xffff) + _DAT_0046b600;
  if (uVar5 == 0xff) {
    _DAT_0046b5ec = CONCAT22(1,(short)(_DAT_0048269c >> 8));
    _DAT_0046b5f0 = CONCAT22(1,(short)(_DAT_0048269c >> 0x10));
  }
  cVar1 = *(char *)((DAT_004826bc & DAT_004826b4 - DAT_00481bf0) + DAT_0043a21c);
  cVar2 = *(char *)((DAT_004826b4 + DAT_00481bf0 * -2 & DAT_004826bc) + DAT_0043a21c);
  if (DAT_00483939 == DAT_00481bf0) {
    if (DAT_0048269c == '\x01') {
      uVar7 = 0x808;
    }
    uVar8 = (uint)(_DAT_0048269c >> 0x10 == 0xf6ff);
  }
  else {
    uVar8 = DAT_004803c0 % DAT_00481bf0;
  }
  DAT_0046b604 = uVar8 * 0x100 + (uint)(byte)(cVar1 - cVar2);
  *(char *)(DAT_0043a258 + 2 + DAT_0046b604 * 4) = cVar1 * '\x02' - cVar2;
  bVar6 = (byte)uVar7;
  while (bVar6 < 8) {
    pbVar3 = (byte *)((&DAT_0043a23c)[uVar7 & 0xff] +
                     *(int *)(&DAT_0046b5e8 + (uVar7 & 0xff) * 4) * 4);
    if (((*pbVar3 != 0) && (pbVar3[3] < 0x80)) &&
       (uVar8 = ((uint)pbVar3[3] * (uint)pbVar3[1] * 0x100) / (uint)*pbVar3, uVar4 < uVar8)) {
      uVar7 = (uint)CONCAT11((char)uVar7,(char)uVar7);
      uVar4 = uVar8;
    }
    bVar6 = (char)uVar7 + 1;
    uVar7 = CONCAT31((int3)(uVar7 >> 8),bVar6);
  }
  bVar6 = (byte)(uVar7 >> 8);
  if ((7 < bVar6) ||
     ((pbVar3 = (byte *)((&DAT_0043a23c)[bVar6] + *(int *)(&DAT_0046b5e8 + (uint)bVar6 * 4) * 4),
      pbVar3[1] <= *pbVar3 && ((pbVar3[3] & 0x7f) < 2)))) {
    if (1 < DAT_00481c18) {
      *DAT_00481c30 = *DAT_00481c30 >> 1;
    }
    return (ulonglong)param_2 << 0x20;
  }
  if (1 < DAT_00481bf0) {
    DAT_0048393c = bVar6 == 7;
  }
  if ((*pbVar3 == 2) && ((byte)(pbVar3[1] - 3) < 4)) {
    DAT_004826f0 = &DAT_00480308 + ((uint)pbVar3[1] * 8 + -0x18 + (uint)bVar6) * 2;
  }
  if ((*pbVar3 == 3) && ((byte)(pbVar3[1] - 4) < 4)) {
    DAT_004826f0 = (undefined *)(((uint)pbVar3[1] * 8 + -0x20 + (uint)bVar6) * 2 + 0x480348);
  }
  DAT_0048393a = bVar6;
  return CONCAT44(param_2,pbVar3);
}

/* 00418610 | FUN_00418610 | verified
 * Update eight window predictor records after a symbol.
 */
// [UHARC function map]
// Original: FUN_00418610 @ 00418610
// Responsibility: Update eight window predictor records after a symbol.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20398: Four-byte records hold miss/hit
// counts, predicted byte and confidence; counts rescale near 0xfe, hit streak increments and misses
// may replace prediction. Corresponds to window predictor update logic in ppm_post.c.
// [/UHARC function map]

void ppm_update_window_predictors(void)

{
  byte bVar1;
  uint in_EAX;
  byte *pbVar2;
  byte bVar3;
  byte bVar4;
  byte bVar6;
  uint uVar5;
  
  uVar5 = in_EAX & 0xff;
  do {
    bVar6 = (byte)(uVar5 >> 8);
    pbVar2 = (byte *)(*(int *)(&DAT_0046b5e8 + (uint)bVar6 * 4) * 4 + (&DAT_0043a23c)[bVar6]);
    bVar4 = (byte)uVar5;
    if (*pbVar2 == 0) {
      pbVar2[0] = 2;
      pbVar2[1] = 2;
      pbVar2[2] = bVar4;
      pbVar2[3] = 0;
    }
    else {
      if (bVar6 == DAT_0048393a) {
        if (DAT_0048393d != '\0') {
          if (bVar4 == pbVar2[2]) {
            DAT_00483943 = 0;
            bVar1 = pbVar2[1];
          }
          else {
            bVar1 = *pbVar2;
          }
          DAT_00481bfc = DAT_00481bfc +
                         (uint)(ushort)(&DAT_0043f154)
                                       [((uint)bVar1 << 0xe) / ((uint)*pbVar2 + (uint)pbVar2[1])];
        }
        if ((DAT_004826f0 != (byte *)0x0) &&
           ((DAT_004826f0[bVar4 == pbVar2[2]] = DAT_004826f0[bVar4 == pbVar2[2]] + 1,
            0xfd < DAT_004826f0[1] || (0xfd < *DAT_004826f0)))) {
          bVar1 = *DAT_004826f0;
          *DAT_004826f0 = bVar1 + 1;
          *DAT_004826f0 = (byte)(bVar1 + 1) >> 1;
          bVar1 = DAT_004826f0[1];
          DAT_004826f0[1] = bVar1 + 1;
          DAT_004826f0[1] = (byte)(bVar1 + 1) >> 1;
        }
      }
      pbVar2[3] = pbVar2[3] & 0x7f;
      if (bVar4 == pbVar2[2]) {
        if (0xfd < pbVar2[1]) {
          bVar1 = *pbVar2;
          bVar3 = pbVar2[1];
          *pbVar2 = bVar1 + 1;
          pbVar2[1] = bVar3 + 1;
          *pbVar2 = (byte)(bVar1 + 1) >> 1;
          pbVar2[1] = (byte)(bVar3 + 1) >> 1;
        }
        pbVar2[1] = pbVar2[1] + 1;
        if (pbVar2[3] < 0x7f) {
          pbVar2[3] = pbVar2[3] + 1;
        }
      }
      else {
        if (0xfd < *pbVar2) {
          bVar1 = pbVar2[1];
          bVar3 = *pbVar2 + 1;
          *pbVar2 = bVar3;
          pbVar2[1] = bVar1 + 1;
          *pbVar2 = bVar3 >> 1;
          pbVar2[1] = (byte)(bVar1 + 1) >> 1;
        }
        *pbVar2 = *pbVar2 + 1;
        if (pbVar2[3] < 2) {
          pbVar2[3] = 0;
          pbVar2[2] = bVar4;
          pbVar2[3] = pbVar2[3] + 0x80;
        }
        else {
          pbVar2[3] = pbVar2[3] / 2;
          pbVar2[3] = pbVar2[3] + 0x80;
        }
      }
    }
    uVar5 = (uint)CONCAT11(bVar6 + 1,bVar4);
  } while ((byte)(bVar6 + 1) < 8);
  return;
}

/* 004187a0 | FUN_004187a0 | verified
 * Update or replace a 32-byte primary context record and rank its twelve symbols.
 */
// [UHARC function map]
// Original: FUN_004187a0 @ 004187a0
// Responsibility: Update or replace a 32-byte primary context record and rank its twelve symbols.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20488: Handles eight-bank collision
// replacement, increments counts and recency, swaps frequency/symbol pairs, stores context tag at
// +0x1c and updates global recency counters. Corresponds to ppm_rec1_apply in ppm_records.c.
// [/UHARC function map]

void __fastcall ppm_update_primary_record(undefined4 param_1)

{
  char cVar1;
  byte in_AL;
  byte bVar2;
  byte *pbVar3;
  byte *pbVar4;
  char *pcVar5;
  byte bVar7;
  uint uVar6;
  uint uVar8;
  byte *pbVar9;
  char *pcVar10;
  uint uVar11;
  bool bVar12;
  
  uVar6 = CONCAT31((int3)((uint)param_1 >> 8),DAT_00483947);
  if (0x3ffff < DAT_00481c38) {
    DAT_00481c38 = DAT_00481c38 & 0x7fff;
    uVar11 = 0;
    pcVar10 = (char *)(DAT_00481c38 * 0x20 + DAT_0043a220);
    uVar8 = 0;
    cVar1 = *pcVar10;
    pcVar5 = pcVar10;
    while (cVar1 != '\0') {
      uVar6 = CONCAT22((short)(uVar6 >> 0x10),CONCAT11(pcVar5[0x19],(char)uVar6)) & 0xffff3fff;
      if ((uVar6 >> 8 & 0xff) <
          (uint)(pcVar10[uVar11 * 0x20 + 0x19] & 0x3f) +
          (uint)((byte)pcVar5[1] + 1 < (uint)(byte)pcVar10[uVar11 * 0x20 + 1])) {
        uVar11 = uVar8;
      }
      uVar8 = uVar8 + 0x8000;
      pcVar5 = pcVar5 + 0x100000;
      if (0x3ffff < uVar8) goto LAB_00418b39;
      cVar1 = *pcVar5;
    }
    uVar11 = uVar8;
LAB_00418b39:
    DAT_00483947 = (char)uVar6;
    if (uVar8 < 0x38000) {
      pcVar10[uVar8 * 0x20 + 0x100000] = '\0';
    }
    pbVar9 = (byte *)(pcVar10 + uVar11 * 0x20);
    crt_memset(uVar6,0);
    *pbVar9 = 1;
    cVar1 = DAT_00483948;
    pbVar9[0x1a] = 0x20;
    pbVar9[1] = cVar1 + 1;
    pbVar9[0xd] = in_AL;
    *(undefined4 *)(pbVar9 + 0x1c) = DAT_00481c48;
    goto LAB_00418a6c;
  }
  pbVar9 = (byte *)(DAT_00481c38 * 0x20 + DAT_0043a220);
  if (DAT_00483947 == -1) {
    uVar6 = (uint)in_AL << 8;
    do {
      if ((byte)(uVar6 >> 8) == pbVar9[(uVar6 & 0xff) + 0xd]) break;
      bVar7 = (char)uVar6 + 1;
      uVar6 = CONCAT31((int3)(uVar6 >> 8),bVar7);
    } while (bVar7 < 0xc);
  }
  bVar7 = (byte)uVar6;
  if (((DAT_00483938 != '\0') && (bVar7 < 0xc)) &&
     ((uint)*pbVar9 < (uint)((int)(uint)pbVar9[(uVar6 & 0xff) + 1] >> 6))) {
    DAT_004826a8 = DAT_004826a8 + 4;
  }
  if (DAT_0048393b != '\0') {
    if (bVar7 < 0xc) {
      DAT_0048393e = 0;
      DAT_0048393d = 0;
      DAT_00483943 = 0;
      bVar2 = pbVar9[(uVar6 & 0xff) + 1];
    }
    else {
      bVar2 = *pbVar9;
    }
    DAT_00481bfc = DAT_00481bfc + (uint)(ushort)(&DAT_0043f154)[((uint)bVar2 << 0xe) / DAT_00481c3c]
    ;
  }
  bVar12 = (byte)(&DAT_0043b040)[*pbVar9] < DAT_00481c1c;
  if (bVar7 < 0xc) {
    if (pbVar9[(uVar6 & 0xff) + 1] + 1 < (uint)((int)(uint)pbVar9[1] >> 1)) {
      bVar2 = (pbVar9[0x19] & 0xc0) + 0x40;
      if (bVar2 == 0) {
        bVar2 = 0;
        bVar12 = true;
      }
    }
    else {
      bVar2 = (byte)((int)(pbVar9[0x19] & 0xc0) >> 1) & 0xc0;
    }
    pbVar9[0x19] = pbVar9[0x19] & 0x3f | bVar2;
    if (((bVar7 == 0) || ((uint)((int)(uint)pbVar9[0x1a] >> 4) < 4)) ||
       ((pbVar9[0x1a] & 0xf) != bVar7)) goto LAB_004189c7;
LAB_004188f4:
    pbVar4 = pbVar9 + 0xc;
    do {
      bVar7 = *pbVar4;
      pbVar3 = pbVar4 + -1;
      *pbVar4 = bVar7 + 1;
      bVar7 = (byte)(bVar7 + 1) >> 1;
      uVar6 = (uint)CONCAT11(bVar7,(char)uVar6);
      *pbVar4 = bVar7;
      pbVar4 = pbVar3;
    } while (pbVar3 != pbVar9 + -1);
  }
  else {
LAB_004189c7:
    if (bVar12) goto LAB_004188f4;
  }
  bVar7 = (byte)uVar6;
  if (bVar7 < 0xc) {
    pbVar9[(uVar6 & 0xff) + 1] = pbVar9[(uVar6 & 0xff) + 1] + 2;
    if ((pbVar9[0x19] & 0x3f) < 0x3f) {
      pbVar9[0x19] = pbVar9[0x19] + 1;
    }
    if ((pbVar9[0x1a] & 0xf) == bVar7) {
      if (pbVar9[0x1a] < 0xf0) {
        bVar2 = pbVar9[0x1a] + 0x10;
        uVar6 = (uint)CONCAT11(bVar2,bVar7);
        pbVar9[0x1a] = bVar2;
      }
      if (pbVar9[0x1b] < 0xf8) {
        pbVar9[0x1b] = pbVar9[0x1b] + 8;
      }
      DAT_004826c4 = DAT_004826c4 + 5;
    }
    else {
      pbVar9[0x1a] = bVar7;
      pbVar9[0x1b] = pbVar9[0x1b] >> 1;
      DAT_004826c4 = DAT_004826c4 + 5;
    }
  }
  else {
    *pbVar9 = *pbVar9 + 2;
    uVar6 = 1;
    pbVar9[0x1b] = pbVar9[0x1b] >> 1;
    do {
      if (pbVar9[uVar6 + 1] == 0) break;
      bVar7 = (char)uVar6 + 1;
      uVar6 = (uint)bVar7;
    } while (bVar7 != 0xb);
    if (pbVar9[uVar6 + 1] < 6) {
      pbVar9[uVar6 + 1] = DAT_00483948 + 2;
      pbVar9[uVar6 + 0xd] = in_AL;
      pbVar9[0x1a] = (byte)uVar6;
    }
    else {
      uVar6 = 0;
    }
    pbVar9[0x19] = (char)((int)(uint)(pbVar9[0x19] & 0x3f) >> 1) + (pbVar9[0x19] & 0xc0);
  }
  while (DAT_00483947 = (char)uVar6, DAT_00483947 != '\0') {
    pbVar4 = pbVar9 + (uVar6 & 0xff);
    bVar7 = *pbVar4;
    if (pbVar4[1] < bVar7) break;
    *pbVar4 = pbVar4[1];
    bVar2 = pbVar4[0xc];
    pbVar4[0xc] = pbVar4[0xd];
    pbVar4[1] = bVar7;
    pbVar4[0xd] = bVar2;
    pbVar9[0x1a] = pbVar9[0x1a] - 1;
    uVar6 = (uint)(byte)(DAT_00483947 - 1);
  }
  DAT_004826dc = DAT_004826dc + 2;
  if (0x800 < DAT_004826dc) {
    DAT_004826dc = DAT_004826dc >> 1;
    DAT_004826c4 = DAT_004826c4 >> 1;
    DAT_004826a8 = DAT_004826a8 >> 1;
  }
LAB_00418a6c:
  *DAT_004826ec = pbVar9[0x1a];
  return;
}

/* 00418b90 | FUN_00418b90 | verified
 * Learn a secondary context record with one-unit increments.
 */
// [UHARC function map]
// Original: FUN_00418b90 @ 00418b90
// Responsibility: Learn a secondary context record with one-unit increments.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20666: Twenty-byte record, eight symbol
// entries, initializer 0x0202, total+1, symbol count+1, history and insertion sort. Matches
// ppm_rec2_apply_light.
// [/UHARC function map]

void ppm_update_secondary_record_light(void)

{
  byte bVar1;
  byte in_AL;
  byte *pbVar2;
  byte *pbVar3;
  undefined2 *extraout_ECX;
  byte bVar4;
  
  pbVar3 = (byte *)(DAT_0043a224 + DAT_00481c40 * 0x14);
  if (*pbVar3 == 0) {
    crt_memset(pbVar3,0);
    *extraout_ECX = 0x202;
    *(undefined1 *)(extraout_ECX + 9) = 4;
    *(byte *)((int)extraout_ECX + 9) = in_AL;
  }
  else {
    DAT_00483949 = 0;
    do {
      if (in_AL == pbVar3[DAT_00483949 + 9]) break;
      DAT_00483949 = DAT_00483949 + 1;
    } while (DAT_00483949 < 8);
    if ((byte)(&DAT_0043b140)[*pbVar3] < pbVar3[0x12]) {
      pbVar2 = pbVar3 + 8;
      pbVar3[0x12] = 0;
      do {
        bVar4 = *pbVar2;
        *pbVar2 = bVar4 + 1;
        bVar4 = (byte)(bVar4 + 1) >> 1;
        *pbVar2 = bVar4;
        pbVar2 = pbVar2 + -1;
        pbVar3[0x12] = pbVar3[0x12] + bVar4;
      } while (pbVar2 != pbVar3 + -1);
    }
    pbVar3[0x12] = pbVar3[0x12] + 1;
    bVar4 = DAT_00483949;
    if (DAT_00483949 < 8) {
      pbVar3[DAT_00483949 + 1] = pbVar3[DAT_00483949 + 1] + 1;
      if ((pbVar3[0x13] & 0xf) == bVar4) {
        if (pbVar3[0x13] < 0x40) {
          pbVar3[0x13] = pbVar3[0x13] + 0x10;
        }
      }
      else {
        pbVar3[0x13] = bVar4;
      }
    }
    else {
      DAT_00483949 = 1;
      pbVar3[0x11] = pbVar3[0x11] + 1;
      *pbVar3 = *pbVar3 + 1;
      do {
        if (pbVar3[DAT_00483949 + 1] == 0) break;
        DAT_00483949 = DAT_00483949 + 1;
      } while (DAT_00483949 != 7);
      bVar4 = DAT_00483949;
      if (pbVar3[DAT_00483949 + 1] < 0xc) {
        pbVar3[0x12] = pbVar3[0x12] + ('\x01' - pbVar3[DAT_00483949 + 1]);
        pbVar3[bVar4 + 1] = 1;
        pbVar3[bVar4 + 9] = in_AL;
        pbVar3[0x13] = DAT_00483949;
      }
      else {
        DAT_00483949 = 0;
      }
    }
    while (DAT_00483949 != 0) {
      pbVar2 = pbVar3 + DAT_00483949;
      bVar4 = *pbVar2;
      if (pbVar2[1] < bVar4) {
        return;
      }
      *pbVar2 = pbVar2[1];
      bVar1 = pbVar2[8];
      pbVar2[8] = pbVar2[9];
      pbVar2[1] = bVar4;
      pbVar2[9] = bVar1;
      DAT_00483949 = DAT_00483949 - 1;
      pbVar3[0x13] = pbVar3[0x13] - 1;
    }
  }
  return;
}

/* 00418d50 | FUN_00418d50 | verified
 * Learn a secondary context record with four-unit increments and cost accounting.
 */
// [UHARC function map]
// Original: FUN_00418d50 @ 00418d50
// Responsibility: Learn a secondary context record with four-unit increments and cost accounting.
// Module: ppm_model_update
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20753: Same 20-byte layout as 0x418b90,
// initializer counts 3/3, total+4 and count+4, log-cost contribution and recency update. Matches
// ppm_rec2_apply_heavy.
// [/UHARC function map]

void __fastcall ppm_update_secondary_record_heavy(undefined4 param_1)

{
  undefined1 in_AL;
  byte *pbVar1;
  uint uVar2;
  char cVar3;
  byte bVar4;
  byte extraout_CH;
  uint uVar5;
  byte bVar6;
  byte *pbVar7;
  
  uVar5 = CONCAT22((short)((uint)param_1 >> 0x10),CONCAT11(in_AL,DAT_00483949));
  pbVar7 = (byte *)(DAT_0043a224 + DAT_00481c40 * 0x14);
  if (*pbVar7 == 0) {
    crt_memset(uVar5,0);
    pbVar7[0] = 3;
    pbVar7[1] = 3;
    pbVar7[0x12] = 6;
    pbVar7[9] = extraout_CH;
    return;
  }
  if (DAT_00483949 == -1) {
    uVar5 = uVar5 & 0xffffff00;
    do {
      if ((byte)(uVar5 >> 8) == pbVar7[(uVar5 & 0xff) + 9]) break;
      bVar4 = (char)uVar5 + 1;
      uVar5 = CONCAT31((int3)(uVar5 >> 8),bVar4);
    } while (bVar4 < 8);
  }
  bVar4 = (byte)uVar5;
  if (DAT_0048393e != '\0') {
    if (bVar4 < 8) {
      DAT_0048393d = 0;
      DAT_00483943 = 0;
      bVar6 = pbVar7[(uVar5 & 0xff) + 1];
    }
    else {
      bVar6 = *pbVar7;
    }
    DAT_00481bfc = DAT_00481bfc + (uint)(ushort)(&DAT_0043f154)[((uint)bVar6 << 0xe) / DAT_00481c4c]
    ;
  }
  if ((byte)(&DAT_0043b140)[*pbVar7] < pbVar7[0x12]) {
    pbVar1 = pbVar7 + 8;
    pbVar7[0x12] = 0;
    do {
      bVar6 = *pbVar1;
      *pbVar1 = bVar6 + 1;
      bVar6 = (byte)(bVar6 + 1) >> 1;
      *pbVar1 = bVar6;
      pbVar1 = pbVar1 + -1;
      pbVar7[0x12] = pbVar7[0x12] + bVar6;
    } while (pbVar1 != pbVar7 + -1);
  }
  pbVar7[0x12] = pbVar7[0x12] + 4;
  if (bVar4 < 8) {
    DAT_00481c50 = DAT_00481c50 * 3 >> 2;
    pbVar7[0x11] = (byte)((int)(uint)pbVar7[0x11] >> 1);
    pbVar7[(uVar5 & 0xff) + 1] = pbVar7[(uVar5 & 0xff) + 1] + 4;
    if ((pbVar7[0x13] & 0xf) == bVar4) {
      if (pbVar7[0x13] < 0xf0) {
        pbVar7[0x13] = pbVar7[0x13] + 0x10;
      }
      DAT_004826c4 = DAT_004826c4 + 5;
    }
    else {
      pbVar7[0x13] = bVar4;
      DAT_004826c4 = DAT_004826c4 + 5;
    }
  }
  else {
    uVar5 = CONCAT31((int3)(uVar5 >> 8),1);
    DAT_00481c50 = DAT_00481c50 + 1;
    pbVar7[0x11] = pbVar7[0x11] + 1;
    *pbVar7 = *pbVar7 + 4;
    do {
      if (pbVar7[(uVar5 & 0xff) + 1] == 0) break;
      cVar3 = (char)uVar5 + '\x01';
      uVar5 = CONCAT31((int3)(uVar5 >> 8),cVar3);
    } while (cVar3 != '\a');
    uVar2 = uVar5 & 0xff;
    if (pbVar7[uVar2 + 1] < 0xc) {
      pbVar7[0x12] = pbVar7[0x12] + ('\x04' - pbVar7[uVar2 + 1]);
      pbVar7[uVar2 + 1] = 4;
      pbVar7[uVar2 + 9] = (byte)(uVar5 >> 8);
      pbVar7[0x13] = (byte)uVar5;
    }
    else {
      uVar5 = 0;
    }
  }
  while (DAT_00483949 = (char)uVar5, DAT_00483949 != '\0') {
    pbVar1 = pbVar7 + (uVar5 & 0xff);
    bVar4 = pbVar1[1];
    if (bVar4 < *pbVar1) break;
    bVar6 = pbVar1[8];
    pbVar1[1] = *pbVar1;
    *pbVar1 = bVar4;
    pbVar1[8] = pbVar1[9];
    pbVar1[9] = bVar6;
    pbVar7[0x13] = pbVar7[0x13] - 1;
    uVar5 = (uint)(byte)(DAT_00483949 - 1);
  }
  DAT_004826dc = DAT_004826dc + 2;
  if (DAT_004826dc < 0x801) {
    return;
  }
  DAT_004826dc = DAT_004826dc >> 1;
  DAT_004826c4 = DAT_004826c4 >> 1;
  DAT_004826a8 = DAT_004826a8 >> 1;
  return;
}
