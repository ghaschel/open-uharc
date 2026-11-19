/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004196c0 | FUN_004196c0 | verified
 * Find a predicted match and decode its presence and length.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_004196c0 @ 004196c0
// Responsibility: Find a predicted match and decode its presence and length.
// Module: ppm_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:21148: Uses two 0x3ffff hash tables,
// backward match evidence, tag decoder 0x419fc0 and rank tree 0x43ae40; matched bytes pass through
// detransformer and state advancement. Matches ppm_matchfinder_decode.
// [/UHARC function map]

longlong __fastcall ppm_decode_predicted_match(undefined4 param_1,uint param_2)

{
  byte bVar1;
  uint3 uVar2;
  bool bVar3;
  char cVar4;
  byte bVar5;
  uint uVar6;
  undefined1 *puVar7;
  int iVar8;
  char cVar9;
  undefined1 extraout_CL;
  undefined3 uVar12;
  undefined4 uVar10;
  uint uVar11;
  int extraout_ECX;
  uint extraout_ECX_00;
  uint *puVar13;
  uint *puVar14;
  uint uVar15;
  uint uVar16;
  char *pcVar17;
  char *pcVar18;
  undefined4 *puVar19;
  uint unaff_EDI;
  undefined8 uVar20;
  uint local_4c;
  uint local_44;
  uint local_40;
  char local_30;
  byte local_2c;
  byte local_28;
  char local_24;
  byte local_20;
  
  uVar6 = (_DAT_0048269c >> 0xd ^ _DAT_0048269c) & 0x3ffff;
  puVar13 = (uint *)(DAT_0043a228 + uVar6 * 8);
  DAT_004826ec = (byte *)(uVar6 + DAT_0043a234);
  uVar15 = CONCAT31((int3)(_DAT_0048269c >> 8),2);
  bVar1 = *DAT_004826ec;
  local_24 = '\x02';
  local_30 = '\0';
  bVar3 = false;
  local_28 = 0;
  local_4c = DAT_004826b4;
  if (DAT_004826b4 < 0x40) {
    uVar15 = DAT_004826b4 + DAT_004826b0;
    local_4c = uVar15;
  }
  puVar14 = (uint *)(DAT_0043a22c +
                    ((DAT_004826a4 >> 0xf ^ DAT_004826a4 ^
                     (_DAT_0048269c >> 0xf ^ _DAT_0048269c) << 4 ^
                     (DAT_004826a0 >> 0xf ^ DAT_004826a0) << 6) & 0x3ffff) * 8 + 4);
LAB_00419787:
  uVar11 = DAT_004826b4;
  local_24 = local_24 + -1;
  uVar2 = CONCAT21((short)(uVar15 >> 0x10),local_24);
  uVar15 = (uint)uVar2 << 8;
  uVar16 = *puVar14;
  if ((uVar16 != 0xffffffff) && (0x13f < (uVar16 - DAT_004826b4 & DAT_004826bc))) {
    if (uVar16 < 0x40) {
      uVar16 = uVar16 + DAT_004826b0;
    }
    cVar4 = *(char *)(DAT_0043a21c + -0xc + local_4c);
    uVar15 = CONCAT31(uVar2,cVar4);
    if (cVar4 != *(char *)(DAT_0043a21c + uVar16 + -0xc)) goto LAB_00419866;
    pcVar18 = (char *)(DAT_0043a21c + (uVar16 - 1));
    uVar15 = CONCAT31(uVar2,0x40);
    pcVar17 = (char *)((local_4c - 1) + DAT_0043a21c);
    while( true ) {
      bVar5 = (byte)uVar15;
      if (bVar5 < 8) {
        iVar8 = (int)pcVar18 - (int)pcVar17;
        cVar4 = *pcVar17;
        goto LAB_00419849;
      }
      if (*pcVar17 != *pcVar18) break;
      uVar12 = (undefined3)(uVar15 >> 8);
      uVar15 = CONCAT31(uVar12,bVar5 - 1);
      if (((((pcVar17[-1] != pcVar18[-1]) ||
            (uVar15 = CONCAT31(uVar12,bVar5 - 2), pcVar17[-2] != pcVar18[-2])) ||
           (uVar15 = CONCAT31(uVar12,bVar5 - 3), pcVar17[-3] != pcVar18[-3])) ||
          ((uVar15 = CONCAT31(uVar12,bVar5 - 4), pcVar17[-4] != pcVar18[-4] ||
           (uVar15 = CONCAT31(uVar12,bVar5 - 5), pcVar17[-5] != pcVar18[-5])))) ||
         ((uVar15 = CONCAT31(uVar12,bVar5 - 6), pcVar17[-6] != pcVar18[-6] ||
          (uVar15 = CONCAT31(uVar12,bVar5 - 7), pcVar17[-7] != pcVar18[-7])))) break;
      pcVar17 = pcVar17 + -8;
      pcVar18 = pcVar18 + -8;
      uVar15 = CONCAT31(uVar12,bVar5 - 8);
      if ((byte)(bVar5 - 8) == '\0') break;
    }
    goto LAB_00419856;
  }
  goto LAB_00419866;
  while( true ) {
    cVar4 = pcVar17[-1];
    pcVar17 = pcVar17 + -1;
    cVar9 = (char)uVar15 + -1;
    uVar15 = CONCAT31((int3)(uVar15 >> 8),cVar9);
    if (cVar9 == '\0') break;
LAB_00419849:
    if (cVar4 != pcVar17[iVar8]) break;
  }
LAB_00419856:
  bVar5 = 0x40 - (char)uVar15;
  if (local_28 <= bVar5) {
    unaff_EDI = *puVar14;
    local_28 = bVar5;
  }
LAB_00419866:
  if (local_24 == '\0') goto LAB_0041988c;
  *puVar14 = puVar14[-1];
  puVar14 = puVar14 + -1;
  goto LAB_00419787;
LAB_0041988c:
  *puVar14 = DAT_004826b4;
  if (DAT_004826b8 == 0) {
    if (DAT_004826d8 < 0x10) {
      bVar5 = 0x30;
    }
    else {
      bVar5 = 0xc;
    }
    if (bVar5 <= local_28) {
      local_30 = '\x15';
      goto LAB_0041994c;
    }
  }
  else {
    unaff_EDI = DAT_004826bc & uVar11 - DAT_004826d4;
    uVar15 = CONCAT31((int3)(uVar15 >> 8),1);
    local_30 = (2 < DAT_004826b8) + 'P';
    bVar3 = true;
  }
  if (local_30 == '\0') {
    unaff_EDI = DAT_004826bc & DAT_004826b4 - DAT_004826d4;
    if (0x103 < (unaff_EDI - DAT_004826b4 & DAT_004826bc)) {
      puVar7 = (undefined1 *)((unaff_EDI - 4 & DAT_004826bc) + DAT_0043a21c);
      uVar2 = CONCAT21(CONCAT11(*puVar7,puVar7[1]),puVar7[2]);
      local_40 = CONCAT31(uVar2,puVar7[3]);
      if ((((local_40 & 0xffff) == (_DAT_0048269c & 0xffff)) ||
          (CONCAT22(CONCAT11(*puVar7,puVar7[1]),(ushort)(byte)puVar7[3]) ==
           CONCAT22((short)(_DAT_0048269c >> 0x10),(ushort)(byte)_DAT_0048269c))) ||
         ((uint)uVar2 << 8 == (_DAT_0048269c & 0xffffff00))) {
        local_30 = '\v';
        bVar3 = true;
        goto LAB_0041994c;
      }
    }
    if ((bVar1 < 0x40) || (*(char *)(DAT_0043a230 + uVar6) != '\0')) {
      if (_DAT_0048269c == puVar13[1]) {
        unaff_EDI = *puVar13;
        local_30 = unaff_EDI != 0xffffffff;
      }
      else if (unaff_EDI != 0xffffffff) {
        local_30 = '\x1f';
      }
    }
  }
LAB_0041994c:
  *puVar13 = DAT_004826b4;
  uVar10 = CONCAT31((int3)(uVar15 >> 8),local_30);
  puVar13[1] = _DAT_0048269c;
  if ((local_30 != '\0') && (0xff < (unaff_EDI - DAT_004826b4 & DAT_004826bc))) {
    uVar15 = DAT_004826bc;
    if (DAT_004826b8 == 0) {
      if (*(char *)(DAT_0043a230 + uVar6) == '\0') {
        iVar8 = 0x27;
      }
      else {
        iVar8 = -1;
      }
      uVar15 = (uint)DAT_00483946 + iVar8;
    }
    if ((DAT_004826c0 == (char *)0x0) ||
       (uVar15 = CONCAT31((int3)(uVar15 >> 8),*DAT_004826c0),
       *DAT_004826c0 != *(char *)(unaff_EDI + DAT_0043a21c))) {
      uVar20 = ppm_decode_match_tag_and_class(uVar10,uVar15);
      if ((char)uVar20 == '\x01') {
        local_44 = 0xe;
        uVar15 = DAT_004826b4 - unaff_EDI & DAT_004826bc;
        if (bVar3) {
          local_2c = (&DAT_0043ae20)[(uint)(DAT_004826c4 << 2) / DAT_004826dc];
        }
        else if (DAT_004826dc < DAT_004826a8) {
          local_2c = (&DAT_0043ae10)[(DAT_004826a8 * 4) / DAT_004826dc];
        }
        else {
          local_2c = (&DAT_0043ae30)[(uint)(DAT_004826c4 << 2) / DAT_004826dc] - DAT_00483936;
          if (DAT_00483944 != '\0') {
            local_2c = local_2c * '\x02';
          }
        }
        if (bVar3) {
          puVar19 = &DAT_0046ba08 + ((uint)(2 < DAT_004826b8) + (DAT_004826b8 != 0) + 3) * 0x100;
        }
        else {
          puVar19 = &DAT_0046ba08 +
                    ((uint)(0xe < *(byte *)(DAT_0043a230 + uVar6)) +
                    (uint)(0x3e < *(byte *)(DAT_0043a230 + uVar6))) * 0x100;
        }
        do {
          local_20 = (byte)local_44 + 1;
          if (local_2c < local_20) {
            DAT_00481c20 = 0x1000;
            DAT_0048935c = DAT_0048935c / 0x1000;
            puVar13 = puVar19 + local_44;
            uVar16 = *puVar13;
            if ((DAT_00489358 / DAT_0048935c & 0xffff) < uVar16) {
              local_20 = (byte)local_44;
              DAT_00481c24 = 0;
              DAT_00481c28 = uVar16;
              *puVar13 = uVar16 + (0x1000 - uVar16 >> 4);
            }
            else {
              DAT_00481c28 = 0x1000;
              DAT_00481c24 = uVar16;
              *puVar13 = uVar16 - (uVar16 >> 4);
            }
            uVar11 = DAT_00489358 - DAT_00481c24 * DAT_0048935c;
            uVar16 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
            while (uVar16 < 0x1000000) {
              uVar20 = codec_read_byte(uVar11,uVar16);
              uVar11 = extraout_ECX << 8 | (uint)uVar20 & 0xff;
              uVar16 = (int)((ulonglong)uVar20 >> 0x20) << 8;
            }
            DAT_00489358 = uVar11;
            DAT_0048935c = uVar16;
          }
          local_44 = (uint)*(byte *)((uint)(local_44 < local_20) + local_44 * 2 + 0x43ae40);
        } while (local_44 != 0);
        if (uVar15 == DAT_004826d4) {
          DAT_004826d8 = DAT_004826d8 >> 1;
        }
        else {
          DAT_004826d8 = DAT_004826d8 + local_20;
          DAT_004826d4 = uVar15;
        }
        *(byte *)(DAT_0043a230 + uVar6) = local_20;
        if (local_20 == 0xff) {
          DAT_004826b8 = DAT_004826b8 + 1;
          DAT_004826c0 = (char *)0x0;
        }
        else {
          DAT_004826c0 = (char *)(DAT_0043a21c + (DAT_004826bc & local_20 + unaff_EDI));
          DAT_004826b8 = 0;
        }
        do {
          ppm_emit_detransformed_symbol();
          ppm_advance_symbol_state(extraout_ECX_00,(byte)(extraout_ECX_00 >> 8) < 9);
          uVar6 = DAT_004826b4;
          iVar8 = DAT_0043a21c;
          *(undefined1 *)(DAT_0043a21c + DAT_004826b4) = extraout_CL;
          if (uVar6 < 0x100) {
            *(undefined1 *)(iVar8 + uVar6 + DAT_004826b0) = extraout_CL;
          }
          DAT_004826b4 = DAT_004826b4 + 1 & DAT_004826bc;
          local_20 = local_20 - 1;
        } while (local_20 != 0);
        return CONCAT44(param_2,CONCAT31((int3)(DAT_004826bc >> 8),1));
      }
      DAT_004826d8 = DAT_004826d8 + 1;
    }
    else {
      ppm_update_match_tag_model(uVar10,2);
    }
    *(undefined1 *)(DAT_0043a230 + uVar6) = 0;
  }
  DAT_004826b8 = 0;
  return (ulonglong)param_2 << 0x20;
}

/* 00419fc0 | FUN_00419fc0 | verified
 * Decode a match/literal tag, processing embedded class changes.
 */
// [UHARC function map]
// Original: FUN_00419fc0 @ 00419fc0
// Responsibility: Decode a match/literal tag, processing embedded class changes.
// Module: ppm_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:21487: Reads three-symbol cumulative
// record, tag zero decodes one of ten classes and retries; nonzero calls 0x418200 and returns tag.
// Matches ppm_lzp_decode_class.
// [/UHARC function map]

undefined8 __fastcall ppm_decode_match_tag_and_class(undefined4 param_1,undefined4 param_2)

{
  ushort *puVar1;
  byte in_AL;
  undefined4 uVar2;
  uint uVar3;
  uint uVar4;
  int extraout_ECX;
  int extraout_ECX_00;
  uint uVar5;
  byte bVar6;
  ushort *puVar7;
  undefined8 uVar8;
  byte local_1c;
  
  do {
    local_1c = 3;
    DAT_00481c20 = (uint)*(ushort *)(&DAT_0046b35e + (uint)in_AL * 8);
    DAT_0048935c = DAT_0048935c / DAT_00481c20;
    puVar1 = (ushort *)(&DAT_0046b35e + (uint)in_AL * 8);
    do {
      puVar7 = puVar1;
      local_1c = local_1c - 1;
      if (puVar7[-1] <= (ushort)(DAT_00489358 / DAT_0048935c)) break;
      puVar1 = puVar7 + -1;
    } while (local_1c != 0);
    DAT_00481c24 = (uint)puVar7[-1];
    DAT_00481c28 = (uint)*puVar7;
    uVar4 = DAT_00489358 - DAT_00481c24 * DAT_0048935c;
    uVar5 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
    while (uVar5 < 0x1000000) {
      uVar8 = codec_read_byte(uVar4,uVar5);
      uVar4 = extraout_ECX << 8 | (uint)uVar8 & 0xff;
      uVar5 = (int)((ulonglong)uVar8 >> 0x20) << 8;
    }
    DAT_00489358 = uVar4;
    if (local_1c != 0) {
      DAT_0048935c = uVar5;
      uVar2 = ppm_update_match_tag_model(uVar4,local_1c);
      return CONCAT44(param_2,CONCAT31((int3)((uint)uVar2 >> 8),local_1c));
    }
    DAT_00481c20 = 10;
    DAT_0048935c = uVar5 / 10;
    uVar3 = uVar4 / DAT_0048935c;
    bVar6 = (byte)uVar3;
    DAT_00481c24 = uVar3 & 0xff;
    uVar3 = uVar3 & 0xff;
    DAT_00481c28 = uVar3 + 1;
    uVar4 = uVar4 - DAT_00481c24 * DAT_0048935c;
    uVar5 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
    while (uVar5 < 0x1000000) {
      uVar8 = codec_read_byte(uVar4,uVar5);
      uVar4 = extraout_ECX_00 << 8 | (uint)uVar8 & 0xff;
      uVar5 = (int)((ulonglong)uVar8 >> 0x20) << 8;
    }
    DAT_00489358 = uVar4;
    DAT_0048935c = uVar5;
    if (bVar6 != DAT_00483934) {
      DAT_004803c4 = *(undefined4 *)(&DAT_0043b268 + uVar3 * 4);
      DAT_004803c8 = *(undefined4 *)(&DAT_0043b240 + uVar3 * 4);
      DAT_00483930 = (&DAT_0043b2b8)[uVar3];
      if ((bVar6 == 5) || (bVar6 == 6)) {
        DAT_00483931 = 1;
      }
      else {
        DAT_00483931 = 0;
      }
      DAT_00483932 = 0;
      DAT_0048392f = 0;
      DAT_004803d0 = 0;
      DAT_00483934 = bVar6;
      if (4 < bVar6) {
        ppm_reset_class_predictor();
      }
    }
  } while( true );
}

/* 00421150 | FUN_00421150 | verified
 * Search predicted matches, encode match tags/length and advance the model.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00421150 @ 00421150
// Responsibility: Search predicted matches, encode match tags/length and advance the model.
// Module: ppm_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:25377: Two hash tables and backward
// evidence mirror decoder 0x4196c0; range output uses tag 0x4219b0, length tree and repeated
// maintenance/prefetch. Matches ppm_matchfinder_encode.
// [/UHARC function map]

ulonglong __fastcall ppm_encode_predicted_match(undefined4 param_1,undefined4 param_2)

{
  uint3 uVar1;
  char cVar2;
  uint uVar3;
  uint uVar4;
  undefined1 *puVar5;
  uint uVar6;
  undefined4 uVar7;
  byte bVar8;
  byte bVar9;
  byte bVar10;
  char cVar11;
  undefined3 uVar14;
  uint uVar12;
  uint uVar13;
  uint extraout_ECX;
  uint extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  char *extraout_ECX_03;
  uint *puVar15;
  uint uVar16;
  char *pcVar17;
  uint *puVar18;
  char *pcVar19;
  char *pcVar20;
  int iVar21;
  int iVar22;
  bool bVar23;
  bool bVar24;
  uint local_50;
  uint local_44;
  byte local_30;
  byte local_2c;
  char local_28;
  byte local_24;
  char local_20;
  
  uVar3 = ((uint)_DAT_0048269c >> 0xd ^ (uint)_DAT_0048269c) & 0x3ffff;
  puVar15 = (uint *)(DAT_0043a228 + uVar3 * 8);
  DAT_004826ec = (byte *)(uVar3 + DAT_0043a234);
  local_20 = '\x02';
  bVar10 = *DAT_004826ec;
  local_28 = '\0';
  bVar23 = false;
  local_24 = 0;
  uVar6 = DAT_004826b4;
  if (DAT_004826b4 < 0x40) {
    uVar6 = DAT_004826b4 + DAT_004826b0;
  }
  puVar18 = (uint *)(((DAT_004826a4 >> 0xf ^ DAT_004826a4 ^
                      ((uint)_DAT_0048269c >> 0xf ^ (uint)_DAT_0048269c) << 4 ^
                      (DAT_004826a0 >> 0xf ^ DAT_004826a0) << 6) & 0x3ffff) * 8 + 4 + DAT_0043a22c);
LAB_00421217:
  uVar12 = DAT_004826b8;
  uVar16 = DAT_004826b4;
  local_20 = local_20 + -1;
  uVar4 = *puVar18;
  if ((uVar4 != 0xffffffff) && (0x13f < (uVar4 - DAT_004826b4 & DAT_004826bc))) {
    if (uVar4 < 0x40) {
      uVar4 = uVar4 + DAT_004826b0;
    }
    if (*(char *)(DAT_0043a21c + uVar6 + -0xc) != *(char *)(DAT_0043a21c + uVar4 + -0xc))
    goto LAB_004212fc;
    pcVar19 = (char *)(DAT_0043a21c + (uVar4 - 1));
    bVar8 = 0x40;
    pcVar17 = (char *)((uVar6 - 1) + DAT_0043a21c);
    do {
      if (bVar8 < 8) {
        iVar22 = (int)pcVar19 - (int)pcVar17;
        cVar2 = *pcVar17;
        goto LAB_004212db;
      }
      bVar9 = bVar8;
      if ((((((*pcVar17 != *pcVar19) || (bVar9 = bVar8 - 1, pcVar17[-1] != pcVar19[-1])) ||
            (bVar9 = bVar8 - 2, pcVar17[-2] != pcVar19[-2])) ||
           ((bVar9 = bVar8 - 3, pcVar17[-3] != pcVar19[-3] ||
            (bVar9 = bVar8 - 4, pcVar17[-4] != pcVar19[-4])))) ||
          (bVar9 = bVar8 - 5, pcVar17[-5] != pcVar19[-5])) ||
         ((bVar9 = bVar8 - 6, pcVar17[-6] != pcVar19[-6] ||
          (bVar9 = bVar8 - 7, pcVar17[-7] != pcVar19[-7])))) break;
      pcVar17 = pcVar17 + -8;
      pcVar19 = pcVar19 + -8;
      bVar8 = bVar8 - 8;
      bVar9 = bVar8;
    } while (bVar8 != 0);
    goto LAB_004212e8;
  }
  goto LAB_004212fc;
  while( true ) {
    cVar2 = pcVar17[-1];
    pcVar17 = pcVar17 + -1;
    bVar8 = bVar8 - 1;
    bVar9 = bVar8;
    if (bVar8 == 0) break;
LAB_004212db:
    bVar9 = bVar8;
    if (cVar2 != pcVar17[iVar22]) break;
  }
LAB_004212e8:
  if (local_24 <= (byte)(0x40 - bVar9)) {
    local_50 = *puVar18;
    local_24 = 0x40 - bVar9;
  }
LAB_004212fc:
  if (local_20 == '\0') goto LAB_0042131c;
  *puVar18 = puVar18[-1];
  puVar18 = puVar18 + -1;
  goto LAB_00421217;
LAB_0042131c:
  *puVar18 = DAT_004826b4;
  if (uVar12 == 0) {
    if (DAT_004826d8 < 0x10) {
      bVar8 = 0x30;
    }
    else {
      bVar8 = 0xc;
    }
    if (local_24 < bVar8) goto LAB_00421355;
    local_28 = '\x15';
  }
  else {
    local_50 = DAT_004826bc & uVar16 - DAT_004826d4;
    local_28 = (2 < uVar12) + 'P';
    bVar23 = true;
LAB_00421355:
    if (local_28 == '\0') {
      local_50 = DAT_004826bc & DAT_004826b4 - DAT_004826d4;
      if (0x103 < (local_50 - DAT_004826b4 & DAT_004826bc)) {
        puVar5 = (undefined1 *)((local_50 - 4 & DAT_004826bc) + DAT_0043a21c);
        uVar1 = CONCAT21(CONCAT11(*puVar5,puVar5[1]),puVar5[2]);
        local_44 = CONCAT31(uVar1,puVar5[3]);
        if ((((local_44 & 0xffff) == ((uint)_DAT_0048269c & 0xffff)) ||
            (CONCAT22(CONCAT11(*puVar5,puVar5[1]),(ushort)(byte)puVar5[3]) ==
             CONCAT22((short)((uint)_DAT_0048269c >> 0x10),(ushort)(byte)_DAT_0048269c))) ||
           ((uint)uVar1 << 8 == ((uint)_DAT_0048269c & 0xffffff00))) {
          local_28 = '\v';
          bVar23 = true;
          goto LAB_004213e3;
        }
      }
      if ((bVar10 < 0x40) || (*(char *)(DAT_0043a230 + uVar3) != '\0')) {
        if (_DAT_0048269c == (undefined1 *)puVar15[1]) {
          local_50 = *puVar15;
          local_28 = local_50 != 0xffffffff;
        }
        else if (local_50 != 0xffffffff) {
          local_28 = '\x1f';
        }
      }
    }
  }
LAB_004213e3:
  *puVar15 = DAT_004826b4;
  puVar5 = _DAT_0048269c;
  puVar15[1] = (uint)_DAT_0048269c;
  if ((local_28 == '\0') ||
     (puVar5 = (undefined1 *)(local_50 - DAT_004826b4 & DAT_004826bc), puVar5 < (undefined1 *)0x100)
     ) goto LAB_00421899;
  if ((DAT_004826c0 == (char *)0x0) || (*DAT_004826c0 != *(char *)(local_50 + DAT_0043a21c))) {
    local_30 = 0;
    pcVar19 = DAT_004826c0;
    if (DAT_0043d4f5 != '\0') {
      uVar6 = DAT_004803cc - DAT_004803c0;
      if (0xff < uVar6) {
        uVar6 = 0xff;
      }
      pcVar19 = (char *)CONCAT31((int3)((uint)DAT_004826c0 >> 8),(char)uVar6);
      pcVar20 = (char *)(local_50 + DAT_0043a21c);
      pcVar17 = (char *)(DAT_0043a21c + DAT_004826b4);
      while( true ) {
        bVar10 = (byte)pcVar19;
        if (bVar10 < 8) {
          iVar22 = (int)pcVar20 - (int)pcVar17;
          cVar2 = *pcVar17;
          goto LAB_00421508;
        }
        if (*pcVar17 != *pcVar20) break;
        uVar14 = (undefined3)((uint)pcVar19 >> 8);
        pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 1);
        if ((((pcVar17[1] != pcVar20[1]) ||
             (pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 2), pcVar17[2] != pcVar20[2])) ||
            (pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 3), pcVar17[3] != pcVar20[3])) ||
           (((pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 4), pcVar17[4] != pcVar20[4] ||
             (pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 5), pcVar17[5] != pcVar20[5])) ||
            ((pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 6), pcVar17[6] != pcVar20[6] ||
             (pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 7), pcVar17[7] != pcVar20[7])))))) break;
        pcVar17 = pcVar17 + 8;
        pcVar20 = pcVar20 + 8;
        pcVar19 = (char *)CONCAT31(uVar14,bVar10 - 8);
        if ((byte)(bVar10 - 8) == '\0') break;
      }
      goto LAB_00421515;
    }
    goto LAB_0042151b;
  }
  ppm_update_match_tag_model(DAT_004826c0,2);
  goto LAB_0042188b;
  while( true ) {
    cVar2 = pcVar17[1];
    pcVar17 = pcVar17 + 1;
    cVar11 = (char)pcVar19 + -1;
    pcVar19 = (char *)CONCAT31((int3)((uint)pcVar19 >> 8),cVar11);
    if (cVar11 == '\0') break;
LAB_00421508:
    if (cVar2 != pcVar17[iVar22]) break;
  }
LAB_00421515:
  local_30 = (char)uVar6 - (char)pcVar19;
LAB_0042151b:
  if (2 < local_30) {
    if (bVar23) {
      local_2c = (&DAT_0043ae20)[(uint)(DAT_004826c4 << 2) / DAT_004826dc];
    }
    else if (DAT_004826dc < DAT_004826a8) {
      local_2c = (&DAT_0043ae10)[(DAT_004826a8 * 4) / DAT_004826dc];
    }
    else {
      local_2c = (&DAT_0043ae30)[(uint)(DAT_004826c4 << 2) / DAT_004826dc] - DAT_00483936;
      pcVar19 = (char *)CONCAT22((short)((uint)pcVar19 >> 0x10),CONCAT11(DAT_00483944,DAT_00483936))
      ;
      if (DAT_00483944 != '\0') {
        local_2c = local_2c * '\x02';
      }
    }
    if (local_2c <= local_30) {
      uVar6 = DAT_004826bc & DAT_004826b4 - local_50;
      ppm_encode_match_tag(pcVar19,1);
      uVar4 = 0xe;
      if (bVar23) {
        uVar16 = (DAT_004826b8 != 0) + 3;
        bVar23 = DAT_004826b8 < 2;
        bVar24 = DAT_004826b8 == 2;
      }
      else {
        uVar16 = (uint)(0xe < *(byte *)(DAT_0043a230 + uVar3));
        bVar10 = *(byte *)(DAT_0043a230 + uVar3);
        bVar23 = bVar10 < 0x3e;
        bVar24 = bVar10 == 0x3e;
      }
      do {
        if (local_2c <= uVar4) {
          puVar15 = &DAT_0046ba08 + ((!bVar23 && !bVar24) + uVar16) * 0x100 + uVar4;
          if (uVar4 < local_30) {
            DAT_00481c24 = *puVar15;
            DAT_00481c28 = 0x1000;
            *puVar15 = *puVar15 - (DAT_00481c24 >> 4);
          }
          else {
            DAT_00481c24 = 0;
            DAT_00481c28 = *puVar15;
            *puVar15 = *puVar15 + (0x1000 - *puVar15 >> 4);
          }
          DAT_00481c20 = 0x1000;
          uVar12 = DAT_00481c24 * (DAT_0048935c / 0x1000);
          uVar13 = uVar12 + DAT_00489354;
          iVar22 = DAT_00489364 + (uint)CARRY4(uVar12,DAT_00489354);
          iVar21 = DAT_00489350;
          for (uVar12 = (DAT_0048935c / 0x1000) * (DAT_00481c28 - DAT_00481c24); uVar12 < 0x1000000;
              uVar12 = uVar12 << 8) {
            if ((iVar22 != 0) || (uVar13 < 0xff000000)) {
              codec_write_byte();
              uVar13 = extraout_ECX;
              for (; iVar21 != 0; iVar21 = iVar21 + -1) {
                codec_write_byte();
                uVar13 = extraout_ECX_00;
              }
              iVar21 = -1;
              DAT_00489360 = uVar13 >> 0x18;
            }
            iVar21 = iVar21 + 1;
            uVar13 = uVar13 << 8;
            iVar22 = 0;
          }
          DAT_00489350 = iVar21;
          DAT_00489354 = uVar13;
          DAT_0048935c = uVar12;
          DAT_00489364 = iVar22;
        }
        iVar22 = uVar4 * 2 + 0x43ae40;
        uVar4 = (uint)*(byte *)(iVar22 + (uint)(uVar4 < local_30));
      } while (uVar4 != 0);
      if (uVar6 == DAT_004826d4) {
        DAT_004826d8 = DAT_004826d8 >> 1;
      }
      else {
        DAT_004826d8 = DAT_004826d8 + local_30;
        DAT_004826d4 = uVar6;
      }
      *(byte *)(DAT_0043a230 + uVar3) = local_30;
      if (local_30 == 0xff) {
        iVar22 = 0;
        DAT_004826b8 = DAT_004826b8 + 1;
        DAT_004826c0 = (char *)0x0;
      }
      else {
        DAT_004826c0 = (char *)(DAT_0043a21c + (DAT_004826bc & local_30 + local_50));
        DAT_004826b8 = 0;
      }
      do {
        ppm_advance_symbol_state(CONCAT31((int3)((uint)iVar22 >> 8),local_30),local_30 < 9);
        DAT_004826ac = DAT_004826ac + (&DAT_0046b608)[DAT_004826b4 & 0xff];
        DAT_004826b4 = DAT_004826b4 + 1 & DAT_004826bc;
        uVar7 = ppm_transform_and_prefetch_symbol
                          (CONCAT22((short)((uint)extraout_ECX_01 >> 0x10),
                                    CONCAT11((char)extraout_ECX_01,(char)extraout_ECX_01)),
                           DAT_004826b4);
        local_30 = (char)((uint)extraout_ECX_02 >> 8) - 1;
        iVar22 = (uint)CONCAT21((short)((uint)extraout_ECX_02 >> 0x10),local_30) << 8;
      } while (local_30 != 0);
      return CONCAT44(param_2,CONCAT31((int3)((uint)uVar7 >> 8),1));
    }
  }
  if (DAT_004803d4 <= DAT_004826ac) {
    ppm_select_block_class();
    pcVar19 = extraout_ECX_03;
  }
  ppm_encode_match_tag(pcVar19,2);
  DAT_004826d8 = DAT_004826d8 + 1;
LAB_0042188b:
  puVar5 = (undefined1 *)(DAT_0043a230 + uVar3);
  *puVar5 = 0;
LAB_00421899:
  DAT_004826b8 = 0;
  return CONCAT44(param_2,puVar5) & 0xffffffffffffff00;
}

/* 004219b0 | FUN_004219b0 | verified
 * Range-encode the PPM match/literal tag and adapt its model.
 */
// [UHARC function map]
// Original: FUN_004219b0 @ 004219b0
// Responsibility: Range-encode the PPM match/literal tag and adapt its model.
// Module: ppm_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:25707: Reads cumulative endpoints from
// 0x46b358 records, emits arithmetic interval via 0x426e40, calls 0x418200. Matches
// ppm_lzp_encode_class.
// [/UHARC function map]

void __fastcall ppm_encode_match_tag(undefined4 param_1,byte param_2)

{
  uint in_EAX;
  uint uVar1;
  uint uVar2;
  uint extraout_ECX;
  uint extraout_ECX_00;
  int iVar3;
  int iVar4;
  
  iVar4 = (in_EAX & 0xff) * 8;
  DAT_00481c20 = (uint)*(ushort *)(&DAT_0046b35e + iVar4);
  DAT_00481c24 = (uint)*(ushort *)(&DAT_0046b358 + (uint)param_2 * 2 + iVar4);
  DAT_00481c28 = (uint)*(ushort *)((int)(&DAT_0046b358 + (uint)param_2 * 2 + iVar4) + 2);
  uVar1 = DAT_00481c24 * (DAT_0048935c / DAT_00481c20);
  uVar2 = uVar1 + DAT_00489354;
  iVar4 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
  iVar3 = DAT_00489350;
  for (uVar1 = (DAT_0048935c / DAT_00481c20) * (DAT_00481c28 - DAT_00481c24); uVar1 < 0x1000000;
      uVar1 = uVar1 << 8) {
    if ((iVar4 != 0) || (uVar2 < 0xff000000)) {
      codec_write_byte();
      uVar2 = extraout_ECX;
      for (; iVar3 != 0; iVar3 = iVar3 + -1) {
        codec_write_byte();
        uVar2 = extraout_ECX_00;
      }
      iVar3 = -1;
      DAT_00489360 = uVar2 >> 0x18;
    }
    iVar3 = iVar3 + 1;
    uVar2 = uVar2 << 8;
    iVar4 = 0;
  }
  DAT_00489350 = iVar3;
  DAT_00489354 = uVar2;
  DAT_0048935c = uVar1;
  DAT_00489364 = iVar4;
  ppm_update_match_tag_model(uVar2,param_2);
  return;
}
