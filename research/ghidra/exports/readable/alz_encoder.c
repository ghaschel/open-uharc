/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00412390 | FUN_00412390 | verified
 * Encode one literal, update its context, and refill the input window.
 */
// [UHARC function map]
// Original: FUN_00412390 @ 00412390
// Responsibility: Encode one literal, update its context, and refill the input window.
// Module: alz_encoder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16042: Selects fallback context
// 0x3f9/0x401 or class+0x402, adjusts excluded symbol by predictor, calls 0x411fc0 and
// DAT_0045cb58, advances ring and reads next byte with 0x426d00.
// [/UHARC function map]

void alz_encode_literal_and_advance(void)

{
  uint uVar1;
  undefined4 extraout_EDX;
  int iVar2;
  undefined8 uVar3;
  
  if (DAT_0045ecc0 == 0) {
    if (DAT_0045ecc8 == '\0') {
      iVar2 = ((DAT_0045dca8 & 0xe0) >> 5) + 0x3f9;
    }
    else {
      iVar2 = 0x401;
    }
  }
  else {
    iVar2 = DAT_0045ecc0 + 0x402;
    if (DAT_0045ecc6 == '\0') {
      if (DAT_0045ecca != '\0') {
        DAT_0045eccb = DAT_0045eccb - DAT_0045ecbf;
      }
    }
    else if (DAT_0045ecca != '\0') {
      DAT_0045eccb = DAT_0045ecbf - DAT_0045eccb;
    }
  }
  alz_encode_literal_adaptive
            (CONCAT31((int3)(DAT_004373bc + DAT_0045dcac >> 8),
                      *(undefined1 *)(DAT_004373bc + DAT_0045dcac)),iVar2);
  (*DAT_0045cb58)();
  DAT_0045ecca = 0;
  DAT_0045dcac = DAT_0045dc98 & DAT_0045dcc4;
  if (DAT_00483fc4 <= DAT_00483fd4) {
    return;
  }
  uVar3 = codec_read_byte(DAT_0045dcc4,extraout_EDX);
  uVar1 = DAT_0045dc90;
  iVar2 = DAT_004373bc;
  *(char *)(DAT_004373bc + DAT_0045dc90) = (char)uVar3;
  if (uVar1 < 0x100) {
    *(char *)(iVar2 + uVar1 + DAT_0045dcc0) = (char)uVar3;
  }
  DAT_0045dc90 = DAT_0045dc90 + 1 & DAT_0045dcc4;
  return;
}

/* 004124e0 | FUN_004124e0 | verified
 * Encode an ALZ match's distance or recency slot and length.
 */
// [UHARC function map]
// Original: FUN_004124e0 @ 004124e0
// Responsibility: Encode an ALZ match's distance or recency slot and length.
// Module: alz_encoder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16090: Token-type branches select
// distance buckets 0x4377ac or recent-slot tree 0x4374de; codes residual distance, then uses length
// tree 0x4374f6 and length history banks; all arithmetic paths emit through 0x426e40.
// [/UHARC function map]

void alz_encode_match_distance_length(void)

{
  int iVar1;
  byte bVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint uVar6;
  uint uVar7;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  uint extraout_ECX_03;
  uint extraout_ECX_04;
  uint extraout_ECX_05;
  uint extraout_ECX_06;
  uint extraout_ECX_07;
  uint extraout_ECX_08;
  uint *puVar8;
  byte *pbVar9;
  uint uVar10;
  int iVar11;
  int iVar12;
  uint local_50;
  uint local_4c;
  uint local_44;
  uint local_40;
  uint local_3c;
  uint local_34;
  undefined *local_30;
  uint local_2c;
  undefined4 *local_28;
  uint local_24;
  uint local_1c;
  
  if (DAT_0045ecb9 != '\x02') {
    if (DAT_0045ecb9 == '\x01') {
      uVar10 = 0x10;
      iVar12 = 4;
      local_30 = &DAT_00437484;
      local_28 = &DAT_0045cbcc;
      local_1c = 1;
      uVar4 = DAT_004377ac;
      while (uVar4 <= DAT_0045cb8c) {
        local_1c = local_1c + 1;
        puVar8 = (uint *)((int)&DAT_004377ac + iVar12);
        iVar12 = iVar12 + 4;
        uVar4 = *puVar8;
      }
    }
    else {
      local_28 = &DAT_0045c728;
      local_30 = &DAT_004374de;
      local_1c = (uint)DAT_0045ecbb;
      uVar10 = 1;
    }
    do {
      puVar8 = local_28 + uVar10;
      if (uVar10 < local_1c) {
        local_44 = *puVar8;
        local_40 = 0x1000;
        *puVar8 = *puVar8 - (*puVar8 >> 6);
      }
      else {
        local_44 = 0;
        local_40 = *puVar8;
        *puVar8 = *puVar8 + (0x1000 - *puVar8 >> 6);
      }
      uVar4 = local_44 * (DAT_0048935c / 0x1000);
      uVar5 = uVar4 + DAT_00489354;
      iVar12 = DAT_00489364 + (uint)CARRY4(uVar4,DAT_00489354);
      iVar11 = DAT_00489350;
      for (uVar4 = (DAT_0048935c / 0x1000) * (local_40 - local_44); uVar4 < 0x1000000;
          uVar4 = uVar4 << 8) {
        if ((iVar12 != 0) || (uVar5 < 0xff000000)) {
          codec_write_byte();
          uVar5 = extraout_ECX;
          for (; iVar11 != 0; iVar11 = iVar11 + -1) {
            codec_write_byte();
            uVar5 = extraout_ECX_00;
          }
          iVar11 = -1;
          DAT_00489360 = uVar5 >> 0x18;
        }
        iVar11 = iVar11 + 1;
        uVar5 = uVar5 << 8;
        iVar12 = 0;
      }
      uVar10 = (uint)(byte)local_30[(uint)(uVar10 < local_1c) + uVar10 * 2];
      DAT_00489350 = iVar11;
      DAT_00489354 = uVar5;
      DAT_0048935c = uVar4;
      DAT_00489364 = iVar12;
    } while (uVar10 != 0);
    uVar10 = 0;
    if ((DAT_0045ecb9 == '\x01') && (iVar3 = local_1c - 1, iVar3 != 0)) {
      iVar1 = (&DAT_004377a8)[iVar3];
      local_3c = DAT_0045cb8c - iVar1;
      uVar10 = (&DAT_004376f8)[iVar3];
      if (DAT_0045dc9c < (iVar1 + uVar10) - 1) {
        uVar10 = (DAT_0045dc9c - iVar1) + 1;
      }
    }
    if (uVar10 != 0) {
      if (3 < uVar10) {
        DAT_0045dc7c = 0x1000;
        if ((local_3c & 1) == 0) {
          uVar7 = 0x1000 - DAT_0045cb90 >> 6;
          DAT_0045dc80 = 0;
          DAT_0045dc84 = DAT_0045cb90;
        }
        else {
          uVar7 = -(DAT_0045cb90 >> 6);
          DAT_0045dc84 = 0x1000;
          DAT_0045dc80 = DAT_0045cb90;
        }
        DAT_0045cb90 = DAT_0045cb90 + uVar7;
        uVar6 = DAT_0045dc80 * (uVar4 / 0x1000);
        uVar7 = uVar6 + uVar5;
        iVar12 = iVar12 + (uint)CARRY4(uVar6,uVar5);
        for (uVar4 = (uVar4 / 0x1000) * (DAT_0045dc84 - DAT_0045dc80); uVar4 < 0x1000000;
            uVar4 = uVar4 << 8) {
          if ((iVar12 != 0) || (uVar7 < 0xff000000)) {
            codec_write_byte();
            uVar7 = extraout_ECX_01;
            for (; iVar11 != 0; iVar11 = iVar11 + -1) {
              codec_write_byte();
              uVar7 = extraout_ECX_02;
            }
            iVar11 = -1;
            DAT_00489360 = uVar7 >> 0x18;
          }
          iVar11 = iVar11 + 1;
          uVar7 = uVar7 << 8;
          iVar12 = 0;
        }
        local_3c = local_3c >> 1;
        uVar10 = uVar10 >> 1;
        DAT_00489350 = iVar11;
        DAT_00489354 = uVar7;
        DAT_0048935c = uVar4;
        DAT_00489364 = iVar12;
      }
      if (0x800 < uVar10) {
        uVar4 = uVar10 - 1 >> 0xb;
        DAT_0045dc80 = local_3c >> 0xb;
        DAT_0045dc84 = DAT_0045dc80 + 1;
        local_3c = local_3c + DAT_0045dc80 * -0x800;
        if (DAT_0045dc80 == uVar4) {
          uVar10 = uVar10 + DAT_0045dc80 * -0x800;
        }
        else {
          uVar10 = 0x800;
        }
        DAT_0045dc7c = uVar4 + 1;
        uVar4 = DAT_0045dc80 * (DAT_0048935c / DAT_0045dc7c);
        uVar5 = uVar4 + DAT_00489354;
        iVar12 = DAT_00489364 + (uint)CARRY4(uVar4,DAT_00489354);
        iVar11 = DAT_00489350;
        for (uVar4 = (DAT_0048935c / DAT_0045dc7c) * (DAT_0045dc84 - DAT_0045dc80);
            uVar4 < 0x1000000; uVar4 = uVar4 << 8) {
          if ((iVar12 != 0) || (uVar5 < 0xff000000)) {
            codec_write_byte();
            uVar5 = extraout_ECX_03;
            for (; iVar11 != 0; iVar11 = iVar11 + -1) {
              codec_write_byte();
              uVar5 = extraout_ECX_04;
            }
            iVar11 = -1;
            DAT_00489360 = uVar5 >> 0x18;
          }
          iVar11 = iVar11 + 1;
          uVar5 = uVar5 << 8;
          iVar12 = 0;
        }
        DAT_00489350 = iVar11;
        DAT_00489354 = uVar5;
        DAT_0048935c = uVar4;
        DAT_00489364 = iVar12;
      }
      if (1 < uVar10) {
        DAT_0045dc84 = local_3c + 1;
        uVar4 = local_3c * (DAT_0048935c / uVar10);
        uVar5 = uVar4 + DAT_00489354;
        iVar12 = DAT_00489364 + (uint)CARRY4(uVar4,DAT_00489354);
        DAT_0045dc80 = local_3c;
        DAT_0045dc7c = uVar10;
        iVar11 = DAT_00489350;
        for (uVar4 = (DAT_0048935c / uVar10) * (DAT_0045dc84 - local_3c); uVar4 < 0x1000000;
            uVar4 = uVar4 << 8) {
          if ((iVar12 != 0) || (uVar5 < 0xff000000)) {
            codec_write_byte();
            uVar5 = extraout_ECX_05;
            for (; iVar11 != 0; iVar11 = iVar11 + -1) {
              codec_write_byte();
              uVar5 = extraout_ECX_06;
            }
            iVar11 = -1;
            DAT_00489360 = uVar5 >> 0x18;
          }
          iVar11 = iVar11 + 1;
          uVar5 = uVar5 << 8;
          iVar12 = 0;
        }
        DAT_00489350 = iVar11;
        DAT_00489354 = uVar5;
        DAT_0048935c = uVar4;
        DAT_00489364 = iVar12;
      }
    }
  }
  bVar2 = DAT_0045ecbe;
  uVar4 = (uint)DAT_0045ecbe;
  local_34 = 2;
  if (DAT_0045ecb9 == '\x01') {
    uVar10 = 0;
    if ((((0xff < DAT_0045cb8c) && (uVar10 = 1, 0xfff < DAT_0045cb8c)) &&
        (uVar10 = 2, 0xffff < DAT_0045cb8c)) && (uVar10 = 3, 0xfffff < DAT_0045cb8c)) {
      uVar10 = 4;
    }
    local_34 = uVar10 + 3;
  }
  else {
    uVar10 = 5;
    if (DAT_0045dcb8 != 0) {
      uVar10 = (2 < DAT_0045dcb8) + 6;
    }
  }
  local_2c = 0;
  local_24 = 0;
  if ((uVar10 < 6) && (1 < DAT_0045cb8c)) {
    uVar5 = (uint)*(ushort *)(DAT_004373bc + DAT_0045dcac);
    if (uVar10 == 5) {
      uVar5 = uVar5 + 0x10000;
    }
    pbVar9 = (byte *)(uVar5 + DAT_004373e8);
    local_24 = (uint)*pbVar9;
    local_2c = (uint)pbVar9[0x20000];
    pbVar9[0x20000] = *pbVar9;
    *pbVar9 = bVar2;
  }
  uVar5 = 10;
  do {
    if (local_34 <= uVar5) {
      puVar8 = &DAT_00454308 +
               uVar10 * 0x400 +
               (uint)(local_24 <= uVar5) * 0x100 + (uint)(local_2c <= uVar5) * 0x200 + uVar5;
      if (uVar5 < uVar4) {
        local_50 = *puVar8;
        local_4c = 0x1000;
        *puVar8 = *puVar8 - (*puVar8 >> 5);
      }
      else {
        local_50 = 0;
        local_4c = *puVar8;
        *puVar8 = *puVar8 + (0x1000 - *puVar8 >> 5);
      }
      uVar7 = local_50 * (DAT_0048935c / 0x1000);
      uVar6 = uVar7 + DAT_00489354;
      iVar12 = DAT_00489364 + (uint)CARRY4(uVar7,DAT_00489354);
      iVar11 = DAT_00489350;
      for (uVar7 = (DAT_0048935c / 0x1000) * (local_4c - local_50); uVar7 < 0x1000000;
          uVar7 = uVar7 << 8) {
        if ((iVar12 != 0) || (uVar6 < 0xff000000)) {
          codec_write_byte();
          uVar6 = extraout_ECX_07;
          for (; iVar11 != 0; iVar11 = iVar11 + -1) {
            codec_write_byte();
            uVar6 = extraout_ECX_08;
          }
          iVar11 = -1;
          DAT_00489360 = uVar6 >> 0x18;
        }
        iVar11 = iVar11 + 1;
        uVar6 = uVar6 << 8;
        iVar12 = 0;
      }
      DAT_00489350 = iVar11;
      DAT_00489354 = uVar6;
      DAT_0048935c = uVar7;
      DAT_00489364 = iVar12;
    }
    uVar5 = (uint)*(byte *)(uVar5 * 2 + 0x4374f6 + (uint)(uVar5 < uVar4));
  } while (uVar5 != 0);
  return;
}

/* 00412c30 | FUN_00412c30 | verified
 * Compare candidate match cost with projected literal cost.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00412c30 @ 00412c30
// Responsibility: Compare candidate match cost with projected literal cost.
// Module: alz_encoder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16383: Uses length/distance classes,
// density LUT 0x439714, log-cost LUT 0x43f154, deferred literal state transitions 0x437464, returns
// boolean cost verdict. src/alz_lm.c alz_lm_decide transcribes these branches.
// [/UHARC function map]

undefined8 __fastcall alz_choose_match_by_cost(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  byte bVar2;
  byte in_AL;
  int iVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  
  iVar5 = 4;
  uVar4 = (uint)DAT_0045ecbe;
  if (((DAT_0045dcb8 == 0) || (DAT_0045ecb9 == 1)) && (1 < DAT_0045cb8c)) {
    uVar7 = (uint)*(ushort *)(DAT_004373bc + DAT_0045dcac);
    if (DAT_0045ecb9 != 1) {
      uVar7 = uVar7 + 0x10000;
    }
    if (*(byte *)(DAT_004373e8 + uVar7) == uVar4) {
      iVar5 = 3;
    }
  }
  if (DAT_0045ecb9 == 1) {
    iVar3 = uVar4 * DAT_0045cb8c;
    iVar5 = iVar5 + (uint)DAT_0045ecbc;
    if ((0xff < DAT_0045cb8c) && (iVar5 = iVar5 + 1, 0xffff < DAT_0045cb8c)) {
      iVar5 = iVar5 + *(int *)(&DAT_00439910 + (DAT_0045cb8c >> 0x13) * 4) + 1;
    }
  }
  else if (DAT_0045ecbb == 0) {
    iVar5 = iVar5 - ((uVar4 < 5) + 1);
    iVar3 = 0;
  }
  else {
    if (uVar4 < 4) {
      iVar5 = iVar5 + -1;
      uVar4 = uVar4 - 1;
    }
    iVar3 = uVar4 * DAT_0045ecbb;
  }
  uVar4 = (uint)(iVar3 << 2) / (7 - DAT_0045ecbc);
  while (uVar4 = uVar4 >> 1, uVar4 != 0) {
    iVar5 = iVar5 + 1;
  }
  if (DAT_0045cc80 < 0x91adc0) {
    uVar7 = DAT_0045dcc4 & DAT_0045dcac - _DAT_0045cb68;
    uVar4 = DAT_0045ecbe + uVar7;
    if (DAT_0045cb5c <= DAT_0045ecbe + uVar7) {
      uVar4 = DAT_0045cb5c;
    }
    uVar9 = 0;
    uVar6 = uVar7;
    if ((DAT_0045cc80 < 0x6d4250) || (DAT_0045cc8c <= DAT_0045cc90)) {
      iVar3 = uVar7 * 4;
      for (; uVar6 < uVar4; uVar6 = uVar6 + 1) {
        piVar1 = (int *)(iVar3 + DAT_0045cb7c);
        iVar3 = iVar3 + 4;
        uVar9 = uVar9 + *piVar1;
      }
    }
    if (uVar6 - uVar7 == 0) {
      iVar3 = (DAT_0045cc80 >> 8) * (uint)DAT_0045ecbe;
    }
    else {
      uVar9 = uVar9 / (uVar6 - uVar7);
      if (0x1247 < uVar9) {
        uVar9 = uVar9 * (*(int *)(&DAT_00439714 + ((uVar9 + (DAT_0045cc80 >> 8)) / 0x1248) * 4) +
                         (DAT_0045cc80 >> 5) / (uVar9 + 1) + 0x3b) >> 6;
      }
      iVar3 = uVar9 * DAT_0045ecbe;
    }
  }
  else {
    iVar3 = (uint)DAT_0045ecbe * 0x9240;
  }
  iVar8 = (uint)in_AL * 0x10;
  uVar4 = (uint)*(ushort *)(&DAT_0045c312 + iVar8);
  uVar6 = iVar5 * 0x1248 +
          (uint)(ushort)(&DAT_0043f154)
                        [(((uint)*(ushort *)(iVar8 + 0x45c30a + (uint)DAT_0045ecb9 * 2) -
                          (uint)*(ushort *)((int)&DAT_0045c308 + (uint)DAT_0045ecb9 * 2 + iVar8)) *
                         0x4000) / uVar4];
  uVar7 = (uint)(ushort)(&DAT_0043f154)
                        [((uVar4 - *(ushort *)(&DAT_0045c310 + iVar8)) * 0x4000) / uVar4];
  uVar4 = iVar3 + uVar7;
  if (uVar4 <= uVar6) {
    uVar9 = (uint)DAT_0045ecbe;
    bVar2 = DAT_0045ecc9;
    while (uVar9 = uVar9 - 1, uVar9 != 0) {
      bVar2 = (&DAT_00437464)[bVar2];
      iVar5 = (uint)bVar2 * 0x10;
      uVar7 = (uint)(ushort)(&DAT_0043f154)
                            [(((uint)*(ushort *)(&DAT_0045c312 + iVar5) -
                              (uint)*(ushort *)(&DAT_0045c310 + iVar5)) * 0x4000) /
                             (uint)*(ushort *)(&DAT_0045c312 + iVar5)];
      if (bVar2 == 0) {
        uVar4 = uVar7 * uVar9 + uVar4;
        return CONCAT44(param_2,CONCAT31((int3)(uVar4 >> 8),uVar6 < uVar4));
      }
      uVar4 = uVar4 + uVar7;
      if (uVar6 < uVar4) {
        return CONCAT44(param_2,CONCAT31((uint3)(byte)((ushort)(&DAT_0043f154)
                                                               [(((uint)*(ushort *)
                                                                         (&DAT_0045c312 + iVar5) -
                                                                 (uint)*(ushort *)
                                                                        (&DAT_0045c310 + iVar5)) *
                                                                0x4000) / (uint)*(ushort *)
                                                                                 (&DAT_0045c312 +
                                                                                 iVar5)] >> 8),1));
      }
    }
  }
  return CONCAT44(param_2,CONCAT31((int3)(uVar7 >> 8),uVar6 < uVar4));
}

/* 00412f70 | FUN_00412f70 | verified
 * Find and accept a match or emit a literal token tag and manage deferred search.
 */
// [UHARC function map]
// Original: FUN_00412f70 @ 00412f70
// Responsibility: Find and accept a match or emit a literal token tag and manage deferred search.
// Module: alz_encoder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16503: Calls finder 0x4136a0 and cost
// decision 0x412c30; accepted path emits tag 0x413230 then distance/length 0x4124e0; rejected path
// drains 0x45ecb7, refreshes block selection and emits tag 4. Native alz.c describes the same
// pending-counter law.
// [/UHARC function map]

longlong __fastcall alz_encode_match_or_literal_tag(byte *param_1,uint param_2)

{
  int iVar1;
  uint *puVar2;
  undefined1 uVar3;
  uint *puVar5;
  uint *puVar4;
  byte *extraout_ECX;
  byte *extraout_ECX_00;
  byte *extraout_ECX_01;
  undefined4 extraout_ECX_02;
  byte *extraout_ECX_03;
  uint uVar6;
  uint extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 uVar7;
  byte bVar8;
  undefined8 uVar9;
  
  if (DAT_0045dcb8 == 0) {
    uVar6 = (uint)DAT_0045ecc9;
  }
  else {
    uVar6 = (2 < DAT_0045dcb8) + 0x40;
  }
  if ((byte)uVar6 < 0x10) {
    param_1 = (byte *)(DAT_004373e0 + (DAT_0045dca8 & 0xffff));
    bVar8 = *param_1;
    uVar6 = (uint)CONCAT11(bVar8,(byte)uVar6);
    DAT_004373e4 = param_1;
    if ((bVar8 & 0x38) != 0) {
      uVar6 = (uint)CONCAT11(bVar8,(char)((int)(uint)bVar8 >> 3) + ' ');
    }
  }
  if (DAT_0045ecb7 == '\0') {
    if (DAT_00439711 == '\0') {
      DAT_0045dc98 = DAT_0045dc98 + 1;
    }
    else {
      alz_find_next_match();
      param_1 = extraout_ECX_01;
      uVar6 = extraout_EDX;
    }
    if (DAT_0045ecb5 != '\0') {
      if (DAT_0045ecbe != 0xff) {
        uVar9 = alz_choose_match_by_cost(param_1,uVar6);
        uVar6 = (uint)((ulonglong)uVar9 >> 0x20);
        if ((char)uVar9 == '\0') {
          param_1 = extraout_ECX_03;
          if (DAT_0045ecbc < 3) {
            param_1 = (byte *)CONCAT31((int3)((uint)extraout_ECX_03 >> 8),DAT_0045ecbc);
            DAT_0045ecb7 = (char)((int)(DAT_0045ecbe - 2) >> (DAT_0045ecbc & 0x1f));
            DAT_0045ecb6 = 0;
          }
          goto LAB_00412fde;
        }
      }
      bVar8 = DAT_0045ecbe;
      alz_encode_token_type(uVar6 & 0xff,DAT_0045ecb9);
      alz_encode_match_distance_length();
      puVar2 = DAT_00439904;
      if (((1 < DAT_0045cb8c) || (1 < DAT_0045dcb8)) && (uVar6 = (uint)DAT_0045ecbb, uVar6 != 0)) {
        if (uVar6 == 0xff) {
          uVar6 = 0xb;
        }
        puVar4 = DAT_00439904 + uVar6;
        do {
          puVar5 = puVar4 + -1;
          *puVar4 = *puVar5;
          puVar4 = puVar5;
        } while (puVar5 != puVar2);
        *puVar2 = DAT_0045cb8c;
      }
      DAT_0045ecca = bVar8 != 0xff;
      if ((bool)DAT_0045ecca) {
        DAT_0045eccb = *(undefined1 *)
                        (DAT_004373bc + ((DAT_0045dcac - DAT_0045cb8c) + (uint)bVar8 & DAT_0045dcc4)
                        );
        DAT_0045dcb8 = 0;
      }
      else {
        DAT_0045dcb8 = DAT_0045dcb8 + 1;
      }
      while( true ) {
        (*DAT_0045cb58)();
        DAT_0045dcac = DAT_0045dc98 & DAT_0045dcc4;
        uVar6 = DAT_0045dcac;
        uVar7 = extraout_EDX_00;
        if (DAT_00483fd4 < DAT_00483fc4) {
          uVar9 = codec_read_byte(extraout_ECX_02,extraout_EDX_00);
          uVar6 = DAT_0045dc90;
          iVar1 = DAT_004373bc;
          uVar3 = (undefined1)uVar9;
          uVar7 = CONCAT31((int3)((ulonglong)uVar9 >> 0x28),uVar3);
          *(undefined1 *)(DAT_004373bc + DAT_0045dc90) = uVar3;
          if (uVar6 < 0x100) {
            *(undefined1 *)(iVar1 + uVar6 + DAT_0045dcc0) = uVar3;
          }
          DAT_0045dc90 = DAT_0045dc90 + 1 & DAT_0045dcc4;
          uVar6 = DAT_0045dcc4;
        }
        bVar8 = bVar8 - 1;
        if (bVar8 == 0) break;
        if (bVar8 == 1) {
          DAT_0045ecb6 = (undefined1)((uint)uVar7 >> 8);
          alz_find_next_match();
        }
        else if ((bVar8 & *(byte *)((uint)(bVar8 < 6) + DAT_0045cb64)) == 0) {
          alz_insert_tree_position();
        }
        else {
          DAT_0045dc98 = DAT_0045dc98 + 1;
        }
      }
      return CONCAT44(param_2,CONCAT31((int3)(uVar6 >> 8),1));
    }
  }
  else {
    DAT_0045ecb7 = DAT_0045ecb7 + -1;
    alz_insert_tree_position();
    param_1 = extraout_ECX;
  }
LAB_00412fde:
  if (DAT_0045cc84 <= DAT_0045dc9c) {
    alz_select_block_literal_class();
    param_1 = extraout_ECX_00;
  }
  alz_encode_token_type(param_1,4);
  DAT_0045dcb8 = 0;
  return (ulonglong)param_2 << 0x20;
}

/* 00413230 | FUN_00413230 | verified
 * Encode and adapt the ALZ token-type model.
 */
// [UHARC function map]
// Original: FUN_00413230 @ 00413230
// Responsibility: Encode and adapt the ALZ token-type model.
// Module: alz_encoder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16638: Uses 16-byte cumulative records
// at 0x45c308, adds 0x58 to selected cumulative boundaries, rescales via 0x410150, updates state
// through 0x437404.
// [/UHARC function map]

void __fastcall alz_encode_token_type(undefined4 param_1,byte param_2)

{
  short sVar1;
  uint in_EAX;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint extraout_ECX;
  uint extraout_ECX_00;
  byte extraout_DL;
  byte bVar5;
  int iVar6;
  int iVar7;
  
  iVar2 = (in_EAX & 0xff) * 0x10;
  DAT_0045dc7c = (uint)*(ushort *)(&DAT_0045c312 + iVar2);
  DAT_0045dc80 = (uint)*(ushort *)((int)&DAT_0045c308 + (uint)param_2 * 2 + iVar2);
  DAT_0045dc84 = (uint)*(ushort *)(iVar2 + 0x45c30a + (uint)param_2 * 2);
  uVar3 = DAT_0045dc80 * (DAT_0048935c / DAT_0045dc7c);
  uVar4 = uVar3 + DAT_00489354;
  iVar7 = DAT_00489364 + (uint)CARRY4(uVar3,DAT_00489354);
  iVar6 = DAT_00489350;
  for (uVar3 = (DAT_0048935c / DAT_0045dc7c) * (DAT_0045dc84 - DAT_0045dc80); uVar3 < 0x1000000;
      uVar3 = uVar3 << 8) {
    if ((iVar7 != 0) || (uVar4 < 0xff000000)) {
      codec_write_byte();
      uVar4 = extraout_ECX;
      for (; iVar6 != 0; iVar6 = iVar6 + -1) {
        codec_write_byte();
        uVar4 = extraout_ECX_00;
      }
      iVar6 = -1;
      DAT_00489360 = uVar4 >> 0x18;
    }
    iVar6 = iVar6 + 1;
    uVar4 = uVar4 << 8;
    iVar7 = 0;
  }
  DAT_00489350 = iVar6;
  DAT_00489354 = uVar4;
  DAT_0048935c = uVar3;
  DAT_00489364 = iVar7;
  if (((param_2 < 4) &&
      (*(short *)(&DAT_0045c310 + iVar2) = *(short *)(&DAT_0045c310 + iVar2) + 0x58, param_2 < 3))
     && (*(short *)(&DAT_0045c30e + iVar2) = *(short *)(&DAT_0045c30e + iVar2) + 0x58, param_2 < 2))
  {
    *(short *)(&DAT_0045c30c + iVar2) = *(short *)(&DAT_0045c30c + iVar2) + 0x58;
  }
  sVar1 = *(short *)(&DAT_0045c312 + iVar2);
  *(ushort *)(&DAT_0045c312 + iVar2) = sVar1 + 0x58U;
  if (0x3fff < (ushort)(sVar1 + 0x58U)) {
    alz_rescale_token_type();
    param_2 = extraout_DL;
  }
  bVar5 = param_2 - 1;
  uVar3 = (uint)bVar5;
  if (DAT_004373e4 != (byte *)0x0) {
    if ((int)(uint)*DAT_004373e4 >> 6 == (uint)bVar5) {
      uVar3 = CONCAT11(*DAT_004373e4,bVar5) & 0xffff3fff;
      if ((char)(uVar3 >> 8) != '?') {
        *DAT_004373e4 = *DAT_004373e4 + 1;
      }
    }
    else {
      uVar3 = (uint)CONCAT11(bVar5 * '@',bVar5);
      *DAT_004373e4 = bVar5 * '@';
    }
    DAT_004373e4 = (byte *)0x0;
  }
  DAT_0045ecc9 = (&DAT_00437404)[(uVar3 & 0xff) * 0x20 + (uint)DAT_0045ecc9];
  return;
}

/* 004133c0 | FUN_004133c0 | verified
 * Run ALZ encoding from input ring through final range flush.
 */
// [UHARC function map]
// Original: FUN_004133c0 @ 004133c0
// Responsibility: Run ALZ encoding from input ring through final range flush.
// Module: alz_encoder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16714: Prefills 256 bytes, calls block
// reset 0x40fb40, match/tag driver 0x412f70 and literal emitter 0x412390, reports progress and
// flushes five range bytes.
// [/UHARC function map]

void alz_encode_stream(void)

{
  int extraout_ECX;
  byte *pbVar1;
  byte *extraout_ECX_00;
  byte *extraout_ECX_01;
  byte *extraout_ECX_02;
  byte *extraout_ECX_03;
  uint extraout_ECX_04;
  uint extraout_ECX_05;
  uint uVar2;
  uint extraout_EDX;
  uint extraout_EDX_00;
  char cVar3;
  int iVar4;
  int iVar5;
  longlong lVar6;
  undefined8 uVar7;
  
  range_encoder_initialize();
  iVar4 = extraout_ECX;
  uVar2 = extraout_EDX;
  while ((DAT_0045dc90 < 0x100 && (DAT_00483fd4 < DAT_00483fc4))) {
    uVar7 = codec_read_byte(iVar4,uVar2);
    iVar5 = DAT_0045dcc0;
    iVar4 = DAT_004373bc;
    *(char *)(DAT_004373bc + DAT_0045dc90) = (char)uVar7;
    uVar2 = iVar5 + DAT_0045dc90;
    *(char *)(iVar4 + uVar2) = (char)uVar7;
    DAT_0045dc90 = DAT_0045dc90 + 1 & DAT_0045dcc4;
  }
  pbVar1 = (byte *)0x0;
  do {
    if (DAT_0045dc88 <= DAT_0045dc9c) {
      alz_reset_block_model(pbVar1);
      pbVar1 = extraout_ECX_00;
      uVar2 = extraout_EDX_00;
    }
    lVar6 = alz_encode_match_or_literal_tag(pbVar1,uVar2);
    pbVar1 = extraout_ECX_01;
    if ((char)lVar6 == '\0') {
      alz_encode_literal_and_advance();
      pbVar1 = extraout_ECX_02;
    }
    if ((DAT_0045dc9c & 0xf) == 0) {
      codec_poll_progress();
      pbVar1 = extraout_ECX_03;
    }
  } while ((DAT_0045dc9c < DAT_00483fc4) && (uVar2 = DAT_00483fc4, pbVar1 == DAT_0043e4b0));
  if (DAT_0043e4b0 != (byte *)0x0) {
    return;
  }
  cVar3 = '\x05';
  uVar2 = DAT_00489354;
  iVar4 = DAT_00489350;
  iVar5 = DAT_00489364;
  do {
    if ((iVar5 != 0) || (uVar2 < 0xff000000)) {
      codec_write_byte();
      uVar2 = extraout_ECX_04;
      for (; iVar4 != 0; iVar4 = iVar4 + -1) {
        codec_write_byte();
        uVar2 = extraout_ECX_05;
      }
      iVar4 = -1;
      DAT_00489360 = uVar2 >> 0x18;
    }
    uVar2 = uVar2 << 8;
    iVar4 = iVar4 + 1;
    iVar5 = 0;
    cVar3 = cVar3 + -1;
  } while (cVar3 != '\0');
  DAT_00489354 = uVar2;
  DAT_00489364 = 0;
  DAT_00489350 = iVar4;
  return;
}
