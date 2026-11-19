/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00411050 | FUN_00411050 | verified
 * Decode and install a literal class change, including the reset class.
 */
// [UHARC function map]
// Original: FUN_00411050 @ 00411050
// Responsibility: Decode and install a literal class change, including the reset class.
// Module: alz_literal_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:15333: Range divides by 11; class 10
// rescales contexts through 0x40ffa0; installs class tables 0x43785c/0x437884 and resets predictors
// for classes above 4.
// [/UHARC function map]

void alz_decode_literal_class(void)

{
  uint uVar1;
  int extraout_ECX;
  uint uVar2;
  uint extraout_EDX;
  uint uVar3;
  undefined8 uVar4;
  
  DAT_0048935c = DAT_0048935c / 0xb;
  uVar3 = DAT_00489358 / DAT_0048935c & 0xffff;
  DAT_0045dc84 = uVar3 + 1;
  uVar1 = DAT_00489358 - uVar3 * DAT_0048935c;
  uVar2 = (DAT_0045dc84 - uVar3) * DAT_0048935c;
  DAT_0045dc80 = uVar3;
  while (uVar2 < 0x1000000) {
    uVar4 = codec_read_byte(uVar1,uVar2);
    uVar1 = extraout_ECX << 8 | (uint)uVar4 & 0xff;
    uVar2 = (int)((ulonglong)uVar4 >> 0x20) << 8;
  }
  DAT_00489358 = uVar1;
  DAT_0048935c = uVar2;
  if ((char)uVar3 == DAT_0045ecc0) {
    DAT_0045ecc8 = 0;
    return;
  }
  DAT_0045ecc8 = uVar3 == 10;
  if ((bool)DAT_0045ecc8) {
    do {
      alz_rescale_literal_context();
    } while (extraout_EDX < 0x300);
    uVar3 = 0;
  }
  DAT_0045ecc0 = (byte)uVar3;
  DAT_0045cb9c = (&DAT_0043785c)[uVar3];
  DAT_0045cbc8 = (&DAT_00437884)[uVar3];
  DAT_0045ecc7 = (&DAT_004378d4)[uVar3];
  if ((uVar3 == 5) || (uVar3 == 6)) {
    DAT_0045ecc4 = 1;
  }
  else {
    DAT_0045ecc4 = 0;
  }
  DAT_0045ecc6 = 0;
  DAT_0045ecbf = 0;
  DAT_0045cb98 = 0;
  if (4 < DAT_0045ecc0) {
    alz_reset_class_predictor();
  }
  if (DAT_0045ecc0 == 0) {
    DAT_0045cb58 = (code *)&LAB_00410490;
    return;
  }
  DAT_0045cb58 = alz_advance_literal_context;
  return;
}

/* 004111a0 | FUN_004111a0 | verified
 * Decode a literal using adaptive context selection and learn its frequencies.
 */
// [UHARC function map]
// Original: FUN_004111a0 @ 004111a0
// Responsibility: Decode a literal using adaptive context selection and learn its frequencies.
// Module: alz_literal_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:15393: Calls literal kernel 0x411570,
// uses age thresholds 0x6d4250/0x91adc0/0xfeff00 and raw 256-symbol fallback, then updates Fenwick
// frequencies and escape mass. src/alz_arena2d.c documents and implements its cold/warm learning
// rule.
// [/UHARC function map]

byte __fastcall alz_decode_literal_adaptive(undefined4 param_1,undefined4 param_2)

{
  short sVar1;
  ushort uVar2;
  ushort uVar3;
  bool bVar4;
  undefined1 uVar5;
  byte bVar6;
  int in_EAX;
  uint uVar7;
  uint uVar8;
  int extraout_ECX;
  ushort *puVar9;
  ushort *extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar10;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  int iVar11;
  int iVar12;
  undefined8 uVar13;
  char local_1c;
  byte local_18;
  
  uVar5 = DAT_0045ecca;
  local_1c = '\x01';
  bVar4 = true;
  DAT_0045dc78 = DAT_0045dc78 + 1 & 0xff;
  DAT_0045cc80 = DAT_0045cc80 - (&DAT_0045c758)[DAT_0045dc78];
  DAT_0045cc88 = 0;
  DAT_0045dcb4 = param_2;
  if ((DAT_0045cc80 < 0x6d4250) || (0xfeff00 < DAT_0045cc80)) {
    uVar13 = alz_decode_literal_kernel(param_2,DAT_0045cc80);
    local_18 = (byte)uVar13;
  }
  else if (DAT_0045cc80 < 0x91adc0) {
    if (DAT_0045cc90 < DAT_0045cc8c) {
      DAT_0045ecca = 0;
      DAT_0045dcb4 = 0x402;
      uVar13 = alz_decode_literal_kernel
                         (param_2,CONCAT22((short)(DAT_0045cc8c >> 0x10),(ushort)(byte)DAT_0045cc8c)
                         );
      iVar12 = DAT_0045cc88;
      local_18 = (byte)uVar13;
      local_1c = (char)((ulonglong)uVar13 >> 0x28);
      DAT_0045cc80 = DAT_0045cc80 + DAT_0045cc88;
      (&DAT_0045c758)[DAT_0045dc78] = DAT_0045cc88;
      if (DAT_0045dca4 != (char *)0x0) {
        if (DAT_0045ecc6 == '\0') {
          local_18 = local_18 - *DAT_0045dca4;
        }
        else {
          local_18 = *DAT_0045dca4 - local_18;
        }
      }
      DAT_0045cc88 = 0;
      DAT_0045ecca = uVar5;
      alz_accumulate_literal_cost(extraout_ECX_04,local_18);
      uVar10 = extraout_ECX_05;
      iVar11 = DAT_0045cc88;
    }
    else {
      uVar13 = alz_decode_literal_kernel(param_2,DAT_0045cc8c);
      iVar11 = DAT_0045cc88;
      local_18 = (byte)uVar13;
      DAT_0045cc88 = 0;
      DAT_0045dcb4 = 0x402;
      DAT_0045ecca = 0;
      if (DAT_0045dca4 == (char *)0x0) {
        bVar6 = local_18;
      }
      else if (DAT_0045ecc6 == '\0') {
        bVar6 = *DAT_0045dca4 + local_18;
      }
      else {
        bVar6 = *DAT_0045dca4 - local_18;
      }
      alz_accumulate_literal_cost(extraout_ECX_01,bVar6);
      uVar10 = extraout_ECX_02;
      iVar12 = DAT_0045cc88;
    }
    DAT_0045dcb4 = 0x402;
    alz_update_fallback_fenwick(uVar10,0x300);
    DAT_0045cc90 = (DAT_0045cc90 * 0x1f >> 5) + iVar12;
    bVar4 = false;
    DAT_0045cc88 = iVar11;
    DAT_0045dcb4 = extraout_ECX_03;
  }
  else {
    DAT_0048935c = DAT_0048935c / 0x100;
    uVar7 = DAT_00489358 / DAT_0048935c;
    local_18 = (byte)uVar7;
    DAT_0045dc80 = uVar7 & 0xff;
    DAT_0045dc84 = (uVar7 & 0xff) + 1;
    uVar8 = DAT_00489358 - DAT_0045dc80 * DAT_0048935c;
    uVar7 = (DAT_0045dc84 - DAT_0045dc80) * DAT_0048935c;
    while (uVar7 < 0x1000000) {
      uVar13 = codec_read_byte(uVar8,uVar7);
      uVar8 = extraout_ECX << 8 | (uint)uVar13 & 0xff;
      uVar7 = (int)((ulonglong)uVar13 >> 0x20) << 8;
    }
    DAT_00489358 = uVar8;
    DAT_0048935c = uVar7;
    alz_accumulate_literal_cost(uVar8,local_18);
  }
  iVar12 = in_EAX * 2;
  sVar1 = *(short *)(&DAT_0045e4c0 + iVar12);
  puVar9 = (ushort *)(DAT_004373cc + (in_EAX * 0x100 + (uint)local_18) * 2);
  (&DAT_0045cc94)[in_EAX] =
       (&DAT_0045cc94)[in_EAX] - ((uint)*puVar9 + (uint)*(ushort *)(DAT_004373d4 + iVar12));
  if (*puVar9 == 0) {
    alz_update_fallback_fenwick(puVar9,in_EAX);
    *(short *)(iVar12 + DAT_004373d4) = *(short *)(iVar12 + DAT_004373d4) + sVar1;
    puVar9 = extraout_ECX_00;
  }
  *puVar9 = *puVar9 + sVar1;
  puVar9 = (ushort *)(DAT_004373c8 + in_EAX * 0x200);
  for (bVar6 = local_18 + 1; bVar6 != 0; bVar6 = bVar6 + (-bVar6 & bVar6)) {
    puVar9[bVar6] = puVar9[bVar6] + sVar1;
  }
  uVar2 = *(ushort *)(DAT_004373d4 + in_EAX * 2);
  uVar3 = *puVar9;
  *puVar9 = uVar3 + sVar1;
  if ((0x3fff < (uint)uVar2 + (uint)(ushort)(uVar3 + sVar1)) || ((int)(&DAT_0045cc94)[in_EAX] < 0))
  {
    alz_rescale_literal_context();
  }
  if (local_1c != '\0') {
    DAT_0045cc80 = DAT_0045cc80 + DAT_0045cc88;
    (&DAT_0045c758)[DAT_0045dc78] = DAT_0045cc88;
  }
  if (bVar4) {
    DAT_0045cc90 = (DAT_0045cc90 * 0x1f >> 5) + DAT_0045cc88;
  }
  DAT_0045cc8c = (DAT_0045cc8c * 0x1f >> 5) + DAT_0045cc88;
  return local_18;
}

/* 00411570 | FUN_00411570 | verified
 * Decode a context-model literal with exclusions and escape fallback.
 */
// [UHARC function map]
// Original: FUN_00411570 @ 00411570
// Responsibility: Decode a context-model literal with exclusions and escape fallback.
// Module: alz_literal_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:15535: Reads frequencies at 0x4373cc
// and Fenwick trees at 0x4373c8, excludes DAT_0045eccb, falls back to DAT_0045dcb4, and normalizes
// range with byte reads at 0x426d00.
// [/UHARC function map]

undefined8 __fastcall alz_decode_literal_kernel(undefined4 param_1,undefined4 param_2)

{
  short *psVar1;
  short *psVar2;
  int in_EAX;
  ushort *puVar3;
  short *psVar4;
  uint uVar5;
  uint uVar6;
  int extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  ushort uVar7;
  uint uVar8;
  ushort *puVar9;
  ushort *puVar10;
  ushort *puVar11;
  int iVar12;
  undefined8 uVar13;
  int local_34;
  int local_24;
  uint local_20;
  short local_1c;
  
  puVar10 = (ushort *)(in_EAX * 0x200 + DAT_004373c8);
  uVar7 = *puVar10;
  if (DAT_0045ecca != '\0') {
    uVar7 = uVar7 - *(short *)(DAT_004373cc + ((uint)DAT_0045eccb + in_EAX * 0x100) * 2);
  }
  DAT_0045dc80 = (uint)uVar7;
  if (uVar7 == 0) {
    local_34 = DAT_0045dcb4;
    puVar10 = (ushort *)(DAT_0045dcb4 * 0x200 + DAT_004373c8);
    uVar7 = *puVar10;
    if (DAT_0045ecca != '\0') {
      uVar7 = uVar7 - *(short *)(DAT_004373cc + ((uint)DAT_0045eccb + DAT_0045dcb4 * 0x100) * 2);
    }
    DAT_0045dc80 = (uint)uVar7;
    DAT_0048935c = DAT_0048935c / DAT_0045dc80;
    local_20 = DAT_00489358 / DAT_0048935c;
    DAT_0045dc7c = DAT_0045dc80;
  }
  else {
    DAT_0045dc7c = DAT_0045dc80 + *(ushort *)(DAT_004373d4 + in_EAX * 2);
    DAT_0048935c = DAT_0048935c / DAT_0045dc7c;
    local_20 = DAT_00489358 / DAT_0048935c;
    local_34 = in_EAX;
    if (uVar7 <= (ushort)local_20) {
      DAT_0045cc88 = DAT_0045cc88 +
                     (uint)(ushort)(&DAT_0043f154)
                                   [((DAT_0045dc7c - DAT_0045dc80) * 0x4000) / DAT_0045dc7c];
      uVar5 = DAT_00489358 - DAT_0045dc80 * DAT_0048935c;
      uVar8 = (DAT_0045dc7c - DAT_0045dc80) * DAT_0048935c;
      DAT_0045dc84 = DAT_0045dc7c;
      while (uVar8 < 0x1000000) {
        uVar13 = codec_read_byte(uVar5,uVar8);
        uVar5 = extraout_ECX_00 << 8 | (uint)uVar13 & 0xff;
        uVar8 = (int)((ulonglong)uVar13 >> 0x20) << 8;
      }
      psVar2 = (short *)(DAT_004373cc + in_EAX * 0x200);
      iVar12 = DAT_004373cc + DAT_0045dcb4 * 0x200;
      DAT_00489358 = uVar5;
      DAT_0048935c = uVar8;
      if (DAT_0045ecca != '\0') {
        local_1c = psVar2[DAT_0045eccb];
        psVar2[DAT_0045eccb] = 1;
      }
      uVar8 = 0;
      uVar7 = 0;
      psVar4 = psVar2;
      do {
        if (*psVar4 != 0) {
          uVar7 = uVar7 + *(short *)(iVar12 + uVar8 * 2);
        }
        uVar8 = uVar8 + 1;
        psVar4 = psVar4 + 1;
      } while (uVar8 < 0x100);
      DAT_0045dc7c = (uint)*(ushort *)(DAT_0045dcb4 * 0x200 + DAT_004373c8) - (uint)uVar7;
      uVar7 = 0;
      DAT_0048935c = DAT_0048935c / DAT_0045dc7c;
      local_24 = 0x100;
      psVar4 = psVar2 + 0x100;
      do {
        local_24 = local_24 + -1;
        psVar1 = psVar4 + -1;
        psVar4 = psVar4 + -1;
        if (*psVar1 == 0) {
          uVar7 = uVar7 + *(short *)(iVar12 + local_24 * 2);
        }
      } while (uVar7 <= (ushort)(DAT_00489358 / DAT_0048935c));
      DAT_0045dc84 = (uint)uVar7;
      DAT_0045dc80 = (uint)uVar7 - (uint)*(ushort *)(iVar12 + local_24 * 2);
      DAT_0045cc88 = DAT_0045cc88 +
                     (uint)(ushort)(&DAT_0043f154)
                                   [((DAT_0045dc84 - DAT_0045dc80) * 0x4000) / DAT_0045dc7c];
      uVar8 = DAT_0045dc80 * DAT_0048935c;
      uVar6 = DAT_00489358 - uVar8;
      uVar5 = (DAT_0045dc84 - DAT_0045dc80) * DAT_0048935c;
      while (uVar5 < 0x1000000) {
        uVar13 = codec_read_byte(uVar6,uVar5);
        uVar8 = (uint)uVar13 & 0xff;
        uVar6 = extraout_ECX_01 << 8 | uVar8;
        uVar5 = (int)((ulonglong)uVar13 >> 0x20) << 8;
      }
      DAT_00489358 = uVar6;
      DAT_0048935c = uVar5;
      if (DAT_0045ecca != '\0') {
        uVar8 = (uint)DAT_0045eccb;
        psVar2[uVar8] = local_1c;
        return CONCAT44(param_2,CONCAT31((int3)((uint)(psVar2 + uVar8) >> 8),(undefined1)local_24));
      }
      goto LAB_00411772;
    }
  }
  uVar8 = DAT_0045dc80 - local_20;
  puVar11 = puVar10;
  if (DAT_0045ecca == '\0') {
    uVar5 = 0x80;
    do {
      uVar7 = puVar11[uVar5];
      if (uVar7 < (ushort)uVar8) {
        uVar8 = uVar8 - uVar7;
        puVar11 = puVar11 + uVar5;
      }
      uVar5 = uVar5 >> 1;
    } while (uVar5 != 0);
  }
  else {
    puVar9 = puVar10 + DAT_0045eccb;
    uVar7 = *(ushort *)(DAT_004373cc + (local_34 * 0x100 + (uint)DAT_0045eccb) * 2);
    uVar5 = 0x80;
    do {
      puVar3 = puVar11 + uVar5;
      if (puVar9 < puVar3) {
        if ((uint)*puVar3 < (uVar8 & 0xffff) + (uint)uVar7) {
          puVar9 = (ushort *)0xffffffff;
          uVar8 = uVar8 - ((uint)*puVar3 - (uint)uVar7);
          puVar11 = puVar3;
        }
      }
      else if (*puVar3 < (ushort)uVar8) {
        uVar8 = uVar8 - *puVar3;
        puVar11 = puVar3;
      }
      uVar5 = uVar5 >> 1;
    } while (uVar5 != 0);
  }
  DAT_0045dc84 = uVar8 + local_20 & 0xffff;
  local_24 = (int)puVar11 - (int)puVar10 >> 1;
  DAT_0045dc80 = (uVar8 + local_20 & 0xffff) -
                 (uint)*(ushort *)((local_34 * 0x100 + local_24) * 2 + DAT_004373cc);
  DAT_0045cc88 = DAT_0045cc88 +
                 (uint)(ushort)(&DAT_0043f154)
                               [((DAT_0045dc84 - DAT_0045dc80) * 0x4000) / DAT_0045dc7c];
  uVar8 = DAT_0045dc80 * DAT_0048935c;
  uVar6 = DAT_00489358 - uVar8;
  uVar5 = (DAT_0045dc84 - DAT_0045dc80) * DAT_0048935c;
  while (uVar5 < 0x1000000) {
    uVar13 = codec_read_byte(uVar6,uVar5);
    uVar8 = (uint)uVar13 & 0xff;
    uVar6 = extraout_ECX << 8 | uVar8;
    uVar5 = (int)((ulonglong)uVar13 >> 0x20) << 8;
  }
  DAT_00489358 = uVar6;
  DAT_0048935c = uVar5;
LAB_00411772:
  return CONCAT44(param_2,CONCAT31((int3)(uVar8 >> 8),(undefined1)local_24));
}

/* 00411a30 | FUN_00411a30 | verified
 * Accumulate a literal's coding cost without writing the range stream.
 */
// [UHARC function map]
// Original: FUN_00411a30 @ 00411a30
// Responsibility: Accumulate a literal's coding cost without writing the range stream.
// Module: alz_literal_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:15707: Uses log-cost LUT 0x43f154 on
// symbol/escape probabilities, subtracts exclusion frequencies, and only updates cost accumulator
// 0x45cc88; unlike 0x411bb0 it performs no range output.
// [/UHARC function map]

void __fastcall alz_accumulate_literal_cost(undefined4 param_1,byte param_2)

{
  uint in_EAX;
  ushort *puVar1;
  short *psVar2;
  ushort uVar3;
  int iVar4;
  short *psVar5;
  short *psVar6;
  short *psVar7;
  
  psVar7 = (short *)(DAT_004373cc + in_EAX * 0x200);
  psVar6 = (short *)0x0;
  if (psVar7[param_2] == 0) {
    uVar3 = *(ushort *)(DAT_004373c8 + in_EAX * 0x200);
    if (DAT_0045ecca != '\0') {
      uVar3 = uVar3 - psVar7[DAT_0045eccb];
    }
    if (uVar3 != 0) {
      puVar1 = (ushort *)(in_EAX * 2 + DAT_004373d4);
      DAT_0045cc88 = DAT_0045cc88 +
                     (uint)(ushort)(&DAT_0043f154)
                                   [(int)(((ulonglong)*puVar1 << 0xe) /
                                         (ulonglong)((uint)*puVar1 + (uint)uVar3))];
      psVar6 = psVar7;
    }
    psVar7 = (short *)(DAT_004373cc + DAT_0045dcb4 * 0x200);
    in_EAX = DAT_0045dcb4;
  }
  uVar3 = *(ushort *)(DAT_004373c8 + in_EAX * 0x200);
  if (in_EAX < 0x3f9) {
    uVar3 = uVar3 + *(short *)(in_EAX * 2 + DAT_004373d4);
  }
  else if (psVar6 != (short *)0x0) {
    iVar4 = (int)psVar7 - (int)psVar6 >> 1;
    psVar5 = psVar6 + iVar4;
    psVar2 = psVar6;
    do {
      if (*psVar2 != 0) {
        uVar3 = uVar3 - *psVar5;
      }
      psVar2 = psVar2 + 1;
      psVar5 = psVar5 + 1;
    } while (psVar2 < psVar6 + 0x100);
    if ((DAT_0045ecca != '\0') && (psVar6[DAT_0045eccb] == 0)) {
      uVar3 = uVar3 - (psVar6 + DAT_0045eccb)[iVar4];
    }
    goto LAB_00411b0d;
  }
  if (DAT_0045ecca != '\0') {
    uVar3 = uVar3 - psVar7[DAT_0045eccb];
  }
LAB_00411b0d:
  DAT_0045cc88 = DAT_0045cc88 +
                 (uint)(ushort)(&DAT_0043f154)
                               [(int)(((ulonglong)(ushort)psVar7[param_2] << 0xe) / (ulonglong)uVar3
                                     )];
  return;
}

/* 00411bb0 | FUN_00411bb0 | verified
 * Range-encode a literal with exclusions and escape fallback while accumulating cost.
 */
// [UHARC function map]
// Original: FUN_00411bb0 @ 00411bb0
// Responsibility: Range-encode a literal with exclusions and escape fallback while accumulating
// cost.
// Module: alz_literal_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:15770: Computes Fenwick prefix mass,
// escape mass and exclusions, updates range/low/carry, calls output byte 0x426e40.
// src/alz_arena_c4.c reproduces its cost model; the original also emits compressed bytes.
// [/UHARC function map]

void __fastcall alz_encode_literal_kernel(undefined4 param_1,byte param_2)

{
  uint in_EAX;
  uint uVar1;
  uint uVar2;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  ushort uVar3;
  short *psVar4;
  uint uVar5;
  short *psVar6;
  int iVar7;
  ushort *puVar8;
  int iVar9;
  bool bVar10;
  bool bVar11;
  short *local_1c;
  
  psVar6 = (short *)(DAT_004373cc + in_EAX * 0x200);
  local_1c = (short *)0x0;
  if (psVar6[param_2] == 0) {
    uVar3 = *(ushort *)(DAT_004373c8 + in_EAX * 0x200);
    if (DAT_0045ecca != '\0') {
      uVar3 = uVar3 - psVar6[DAT_0045eccb];
    }
    if (uVar3 != 0) {
      DAT_0045dc80 = (uint)uVar3;
      DAT_0045dc7c = (uint)uVar3 + (uint)*(ushort *)(DAT_004373d4 + in_EAX * 2);
      DAT_0045cc88 = DAT_0045cc88 +
                     (uint)(ushort)(&DAT_0043f154)
                                   [((DAT_0045dc7c - DAT_0045dc80) * 0x4000) / DAT_0045dc7c];
      uVar1 = DAT_0045dc80 * (DAT_0048935c / DAT_0045dc7c);
      uVar2 = uVar1 + DAT_00489354;
      iVar9 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
      DAT_0045dc84 = DAT_0045dc7c;
      iVar7 = DAT_00489350;
      for (uVar1 = (DAT_0048935c / DAT_0045dc7c) * (DAT_0045dc7c - DAT_0045dc80); uVar1 < 0x1000000;
          uVar1 = uVar1 << 8) {
        if ((iVar9 != 0) || (uVar2 < 0xff000000)) {
          codec_write_byte();
          uVar2 = extraout_ECX;
          for (; iVar7 != 0; iVar7 = iVar7 + -1) {
            codec_write_byte();
            uVar2 = extraout_ECX_00;
          }
          iVar7 = -1;
          DAT_00489360 = uVar2 >> 0x18;
        }
        iVar7 = iVar7 + 1;
        uVar2 = uVar2 << 8;
        iVar9 = 0;
      }
      DAT_00489350 = iVar7;
      DAT_00489354 = uVar2;
      DAT_0048935c = uVar1;
      DAT_00489364 = iVar9;
      local_1c = psVar6;
    }
    psVar6 = (short *)(DAT_0045dcb4 * 0x200 + DAT_004373cc);
    in_EAX = DAT_0045dcb4;
  }
  puVar8 = (ushort *)(in_EAX * 0x200 + DAT_004373c8);
  uVar3 = *puVar8;
  DAT_0045dc7c = (uint)uVar3;
  for (uVar1 = (uint)param_2; uVar1 != 0; uVar1 = uVar1 & uVar1 - 1) {
    uVar3 = uVar3 - puVar8[uVar1];
  }
  DAT_0045dc84 = (uint)uVar3;
  if (in_EAX < 0x3f9) {
    DAT_0045dc7c = DAT_0045dc7c + *(ushort *)(in_EAX * 2 + DAT_004373d4);
    if (DAT_0045ecca == '\0') goto LAB_00411db5;
    uVar1 = (uint)(ushort)psVar6[DAT_0045eccb];
    DAT_0045dc7c = DAT_0045dc7c - uVar1;
    bVar10 = DAT_0045eccb < param_2;
    bVar11 = DAT_0045eccb == param_2;
  }
  else if (local_1c == (short *)0x0) {
    if (DAT_0045ecca == '\0') goto LAB_00411db5;
    uVar1 = (uint)(ushort)psVar6[DAT_0045eccb];
    DAT_0045dc7c = DAT_0045dc7c - uVar1;
    bVar10 = DAT_0045eccb < param_2;
    bVar11 = DAT_0045eccb == param_2;
  }
  else {
    uVar2 = (uint)param_2;
    uVar1 = 0;
    psVar4 = local_1c;
    do {
      if (*psVar4 != 0) {
        DAT_0045dc7c = DAT_0045dc7c - (ushort)psVar6[uVar1];
      }
      uVar1 = uVar1 + 1;
      psVar4 = psVar4 + 1;
    } while (uVar1 <= uVar2);
    psVar4 = local_1c + uVar1;
    for (; uVar1 < 0x100; uVar1 = uVar1 + 1) {
      if (*psVar4 != 0) {
        DAT_0045dc7c = DAT_0045dc7c - (ushort)psVar6[uVar1];
        DAT_0045dc84 = DAT_0045dc84 - (ushort)psVar6[uVar1];
      }
      psVar4 = psVar4 + 1;
    }
    if (DAT_0045ecca == '\0') goto LAB_00411db5;
    uVar5 = (uint)DAT_0045eccb;
    if (local_1c[uVar5] != 0) goto LAB_00411db5;
    uVar1 = (uint)(ushort)psVar6[uVar5];
    DAT_0045dc7c = DAT_0045dc7c - uVar1;
    bVar10 = uVar5 < uVar2;
    bVar11 = uVar5 == uVar2;
  }
  if (!bVar10 && !bVar11) {
    DAT_0045dc84 = DAT_0045dc84 - uVar1;
  }
LAB_00411db5:
  DAT_0045dc80 = DAT_0045dc84 - (ushort)psVar6[param_2];
  DAT_0045cc88 = DAT_0045cc88 +
                 (uint)(ushort)(&DAT_0043f154)
                               [((DAT_0045dc84 - DAT_0045dc80) * 0x4000) / DAT_0045dc7c];
  uVar1 = DAT_0045dc80 * (DAT_0048935c / DAT_0045dc7c);
  uVar2 = uVar1 + DAT_00489354;
  iVar9 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
  iVar7 = DAT_00489350;
  for (uVar1 = (DAT_0048935c / DAT_0045dc7c) * (DAT_0045dc84 - DAT_0045dc80); uVar1 < 0x1000000;
      uVar1 = uVar1 << 8) {
    if ((iVar9 != 0) || (uVar2 < 0xff000000)) {
      codec_write_byte();
      uVar2 = extraout_ECX_01;
      for (; iVar7 != 0; iVar7 = iVar7 + -1) {
        codec_write_byte();
        uVar2 = extraout_ECX_02;
      }
      iVar7 = -1;
      DAT_00489360 = uVar2 >> 0x18;
    }
    iVar7 = iVar7 + 1;
    uVar2 = uVar2 << 8;
    iVar9 = 0;
  }
  DAT_0048935c = uVar1;
  DAT_00489354 = uVar2;
  DAT_00489364 = iVar9;
  DAT_00489350 = iVar7;
  return;
}

/* 00411fc0 | FUN_00411fc0 | verified
 * Encode a literal using adaptive context selection and learn its frequencies.
 */
// [UHARC function map]
// Original: FUN_00411fc0 @ 00411fc0
// Responsibility: Encode a literal using adaptive context selection and learn its frequencies.
// Module: alz_literal_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:15920: Encoder counterpart of 0x4111a0:
// same age thresholds and recency terms, calls 0x411bb0/0x411a30, updates context frequency and
// Fenwick nodes, rescales via 0x40ffa0.
// [/UHARC function map]

void __fastcall alz_encode_literal_adaptive(undefined4 param_1,undefined4 param_2)

{
  short sVar1;
  ushort uVar2;
  ushort uVar3;
  bool bVar4;
  byte bVar5;
  int in_EAX;
  uint uVar6;
  uint uVar7;
  uint extraout_ECX;
  uint extraout_ECX_00;
  ushort *puVar8;
  ushort *extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar9;
  int extraout_ECX_03;
  undefined4 extraout_ECX_04;
  byte unaff_BL;
  int iVar10;
  int iVar11;
  
  bVar4 = true;
  DAT_0045dc78 = DAT_0045dc78 + 1 & 0xff;
  DAT_0045cc88 = 0;
  DAT_0045cc80 = DAT_0045cc80 - (&DAT_0045c758)[DAT_0045dc78];
  DAT_0045dcb4 = param_2;
  if ((DAT_0045cc80 < 0x6d4250) || (0xfeff00 < DAT_0045cc80)) {
    alz_encode_literal_kernel(0,unaff_BL);
  }
  else if (DAT_0045cc80 < 0x91adc0) {
    if (DAT_0045cc90 < DAT_0045cc8c) {
      alz_accumulate_literal_cost(0,unaff_BL);
      iVar11 = DAT_0045cc88;
      DAT_0045ecca = 0;
      DAT_0045dcb4 = 0x402;
      DAT_0045cc88 = 0;
      alz_encode_literal_kernel(iVar11,*(byte *)(DAT_004373bc + DAT_0045dcac));
      (&DAT_0045c758)[DAT_0045dc78] = DAT_0045cc88;
      uVar9 = extraout_ECX_04;
    }
    else {
      alz_encode_literal_kernel(0,unaff_BL);
      iVar11 = DAT_0045cc88;
      DAT_0045dcb4 = 0x402;
      DAT_0045cc88 = 0;
      DAT_0045ecca = 0;
      alz_accumulate_literal_cost(iVar11,*(byte *)(DAT_004373bc + DAT_0045dcac));
      (&DAT_0045c758)[DAT_0045dc78] = extraout_ECX_02;
      uVar9 = extraout_ECX_02;
    }
    alz_update_fallback_fenwick(uVar9,0x300);
    DAT_0045cc80 = DAT_0045cc80 + (&DAT_0045c758)[DAT_0045dc78];
    bVar4 = false;
    DAT_0045cc90 = (DAT_0045cc90 * 0x1f >> 5) + DAT_0045cc88;
    DAT_0045cc88 = extraout_ECX_03;
  }
  else {
    DAT_0045dc7c = 0x100;
    DAT_0045dc80 = (uint)unaff_BL;
    DAT_0045dc84 = unaff_BL + 1;
    uVar6 = DAT_0045dc80 * (DAT_0048935c / 0x100);
    uVar7 = uVar6 + DAT_00489354;
    iVar11 = DAT_00489364 + (uint)CARRY4(uVar6,DAT_00489354);
    iVar10 = DAT_00489350;
    for (uVar6 = (DAT_0048935c / 0x100) * (DAT_0045dc84 - DAT_0045dc80); uVar6 < 0x1000000;
        uVar6 = uVar6 << 8) {
      if ((iVar11 != 0) || (uVar7 < 0xff000000)) {
        codec_write_byte();
        uVar7 = extraout_ECX;
        for (; iVar10 != 0; iVar10 = iVar10 + -1) {
          codec_write_byte();
          uVar7 = extraout_ECX_00;
        }
        iVar10 = -1;
        DAT_00489360 = uVar7 >> 0x18;
      }
      iVar10 = iVar10 + 1;
      uVar7 = uVar7 << 8;
      iVar11 = 0;
    }
    DAT_00489350 = iVar10;
    DAT_00489354 = uVar7;
    DAT_0048935c = uVar6;
    DAT_00489364 = iVar11;
    alz_accumulate_literal_cost(uVar7,unaff_BL);
  }
  iVar11 = in_EAX * 2;
  sVar1 = *(short *)(&DAT_0045e4c0 + iVar11);
  puVar8 = (ushort *)(DAT_004373cc + ((uint)unaff_BL + in_EAX * 0x100) * 2);
  DAT_0045dcb4 = param_2;
  (&DAT_0045cc94)[in_EAX] =
       (&DAT_0045cc94)[in_EAX] - ((uint)*(ushort *)(DAT_004373d4 + iVar11) + (uint)*puVar8);
  if (*puVar8 == 0) {
    alz_update_fallback_fenwick(puVar8,in_EAX);
    *(short *)(iVar11 + DAT_004373d4) = *(short *)(iVar11 + DAT_004373d4) + sVar1;
    puVar8 = extraout_ECX_01;
  }
  *puVar8 = *puVar8 + sVar1;
  puVar8 = (ushort *)(in_EAX * 0x200 + DAT_004373c8);
  for (bVar5 = unaff_BL + 1; bVar5 != 0; bVar5 = bVar5 + (-bVar5 & bVar5)) {
    puVar8[bVar5] = puVar8[bVar5] + sVar1;
  }
  uVar2 = *puVar8;
  uVar3 = *(ushort *)(in_EAX * 2 + DAT_004373d4);
  *puVar8 = uVar2 + sVar1;
  if ((0x3fff < (uint)(ushort)(uVar2 + sVar1) + (uint)uVar3) || ((int)(&DAT_0045cc94)[in_EAX] < 0))
  {
    alz_rescale_literal_context();
  }
  if (bVar4) {
    DAT_0045cc80 = DAT_0045cc80 + DAT_0045cc88;
    (&DAT_0045c758)[DAT_0045dc78] = DAT_0045cc88;
    DAT_0045cc90 = (DAT_0045cc90 * 0x1f >> 5) + DAT_0045cc88;
  }
  DAT_0045cc8c = (DAT_0045cc8c * 0x1f >> 5) + DAT_0045cc88;
  return;
}
