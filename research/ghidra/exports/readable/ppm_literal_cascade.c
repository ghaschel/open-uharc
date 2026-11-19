/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0041a1b0 | FUN_0041a1b0 | verified
 * Decode one literal through prediction and context-model fallback stages.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0041a1b0 @ 0041a1b0
// Responsibility: Decode one literal through prediction and context-model fallback stages.
// Module: ppm_literal_cascade
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:21570: Derives primary and secondary
// records from rolling context, maintains exclusion list, performs predictor decisions and falls
// back through 0x41c550, then applies records/Fenwick updates, detransforms and advances.
// Corresponds to ppm_decode_literal_cascade in ppm_cascade.c.
// [/UHARC function map]

void ppm_decode_literal_cascade(void)

{
  byte *pbVar1;
  char *pcVar2;
  bool bVar3;
  char cVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  byte *pbVar8;
  byte *pbVar9;
  undefined4 uVar10;
  byte bVar11;
  uint uVar12;
  undefined3 uVar14;
  uint *extraout_ECX;
  uint *puVar13;
  int extraout_ECX_00;
  undefined2 uVar15;
  int extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int extraout_ECX_04;
  uint *extraout_ECX_05;
  uint *extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  uint *extraout_ECX_10;
  uint *extraout_ECX_11;
  uint extraout_ECX_12;
  uint uVar16;
  byte *pbVar17;
  uint *unaff_EBP;
  uint *puVar18;
  uint uVar19;
  longlong lVar20;
  undefined8 uVar21;
  undefined4 local_108;
  undefined4 uStack_104;
  undefined4 uStack_100;
  undefined1 uStack_fc;
  undefined4 local_f8;
  undefined4 uStack_f4;
  undefined1 uStack_f0;
  uint *local_ec;
  int local_e8;
  byte *local_e4;
  uint local_e0;
  int local_dc;
  int local_d8;
  int local_d4;
  uint local_d0;
  uint *local_cc;
  uint local_c8;
  uint local_c4;
  uint local_c0;
  uint *local_bc;
  uint local_b8;
  uint *local_b4;
  uint local_b0;
  uint *local_ac;
  uint *local_a8;
  uint local_a4;
  uint *local_a0;
  uint local_9c;
  uint local_98;
  uint *local_94;
  uint *local_90;
  uint *local_8c;
  uint *local_88;
  uint *local_84;
  uint local_80;
  uint *local_7c;
  uint local_78;
  uint *local_74;
  uint local_70;
  uint *local_6c;
  uint *local_68;
  uint local_64;
  int local_60;
  int local_5c;
  uint local_58;
  char local_54;
  byte local_50;
  bool local_4c;
  char local_48;
  char local_44;
  undefined1 local_40;
  char local_3c;
  byte local_38;
  char local_34;
  byte local_30;
  char local_2c;
  byte local_28;
  byte local_24;
  byte local_20;
  byte local_1c;
  
  uVar7 = DAT_004803c0;
  local_4c = (bool)DAT_00483936;
  local_44 = '\x01';
  local_40 = 1;
  if (DAT_00483944 == '\x02') {
    DAT_00481c48 = (uint *)(((uint)_DAT_0048269c >> 8 & 0xff) +
                            ((uint)_DAT_0048269c >> 0x10 & 0xff00) + (DAT_004826a0 & 0xff00) * 0x100
                           + (DAT_004826a0 & 0xff000000));
  }
  else {
    DAT_00481c48 = _DAT_0048269c;
  }
  if (((uint)DAT_00481c48 & 0xc0) == 0xc0) {
    local_d0 = 0x10;
  }
  else {
    local_d0 = 0;
  }
  DAT_00481c38 = ((uint)DAT_00481c48 >> 0xd ^ (uint)DAT_00481c48) & 0x7fff;
  if ((DAT_00483936 == '\0') && ((&DAT_0043df2e)[(uint)DAT_00481c48 >> 0x10 & 0xff] != '\0')) {
    iVar6 = 0x10000;
  }
  else {
    iVar6 = 0;
  }
  DAT_00483938 = 0;
  DAT_0048393b = '\0';
  DAT_0048393e = '\0';
  DAT_0048393d = '\0';
  DAT_00483943 = '\0';
  DAT_00483941 = '\0';
  DAT_00483937 = '\0';
  DAT_0048393c = '\0';
  DAT_00481c40 = ((uint)DAT_00481c48 & 0xffff) + iVar6;
  DAT_00483945 = 0;
  DAT_00483948 = '\0';
  DAT_00481bfc = 0;
  local_e4 = (byte *)(DAT_0043a224 + DAT_00481c40 * 0x14);
  DAT_00481c0c = 0;
  DAT_00483940 = DAT_004826c0 != (byte *)0x0;
  if ((bool)DAT_00483940) {
    DAT_00483312 = *DAT_004826c0;
    DAT_004826c0 = (byte *)0x0;
  }
  if ((1 < DAT_00481c18) || ((byte)((char)DAT_00481bf0 - 2U) < 3)) {
    uVar16 = DAT_00481bf0;
    if (DAT_00481bf0 < 5) {
      uVar16 = *(int *)(&DAT_0043a274 + DAT_00481bf0 * 4) + DAT_004803c0 % DAT_00481bf0;
    }
    uVar12 = DAT_00481bf0;
    if (DAT_00481bf0 < 0x11) {
      uVar12 = *(int *)(&DAT_0043a288 + DAT_00481bf0 * 4) + DAT_004803c0 % DAT_00481bf0;
    }
    DAT_00481c30 = (uint *)(&DAT_00482278 + uVar16 * 4);
    DAT_00481c2c = (uint *)(&DAT_00481c5c + uVar12 * 4);
  }
  if (DAT_00483936 != '\0') {
    if (DAT_00483931 == '\0') {
      local_4c = DAT_0046b350 < DAT_0046b354;
    }
    else {
      local_4c = DAT_0046b350 * 0x1f < DAT_0046b354 << 5;
    }
  }
  if ((DAT_00483934 == 0) || ((4 < DAT_00481c18 && (0x3fe < *DAT_00481c30)))) {
    local_2c = '\0';
  }
  else {
    local_2c = '\x01';
  }
  if ((local_4c == false) || (local_2c == '\0')) {
    local_54 = '\0';
  }
  else {
    local_54 = '\x01';
  }
  if ((local_54 == '\0') || (DAT_00481bf8 <= DAT_00481be4)) {
    local_3c = '\0';
  }
  else {
    local_3c = '\x01';
  }
  local_e0 = (uint)DAT_00481c48 & 0xff;
  if ((DAT_00483936 == '\0') && ((&DAT_0043df2e)[(uint)DAT_00481c48 >> 8 & 0xff] != '\0')) {
    local_e0 = ((uint)DAT_00481c48 & 0xff) + 0x100;
  }
  local_dc = 0;
  local_d8 = *(int *)(&DAT_0043e0b0 + ((int)(uint)local_e4[0x13] >> 4) * 4);
  local_d4 = *(int *)(&DAT_0043e070 + (uint)(byte)(&DAT_00483329)[local_e0] * 4);
  local_38 = local_e4[(local_e4[0x13] & 0xf) + 9];
  local_50 = (&DAT_0048362a)[local_e0];
  *(uint *)(&DAT_0047cf08 + (uint)*DAT_004826f4 * 4) = DAT_004803c0;
  *(uint *)(&DAT_0047cf08 + (uint)*DAT_004826f8 * 4) = uVar7;
  *(uint *)(&DAT_0047cf08 + (uint)*DAT_004826fc * 4) = uVar7;
  puVar18 = (uint *)(uint)*DAT_00482700;
  *(uint *)(&DAT_0047cf08 + (int)puVar18 * 4) = uVar7;
  iVar6 = DAT_00481c38 << 5;
  do {
    pbVar17 = (byte *)(DAT_0043a220 + iVar6);
    puVar13 = DAT_00481c48;
    if (*pbVar17 == 0) {
      DAT_00481c38._2_2_ = DAT_00481c38._2_2_ + 4;
      break;
    }
    if (DAT_00481c48 == *(uint **)(pbVar17 + 0x1c)) {
      local_c8 = 0xc;
      local_c4 = 0xc;
      DAT_00483947 = 0xff;
      uVar7 = 0;
      DAT_00481c1c = (uint *)(uint)*pbVar17;
      local_c0 = (uint)pbVar17[1];
      pbVar9 = pbVar17;
      goto LAB_0041a51e;
    }
    DAT_00481c38 = DAT_00481c38 + 0x8000;
    iVar6 = iVar6 + 0x100000;
  } while (DAT_00481c38 < 0x40000);
  goto LAB_0041a5e7;
LAB_0041a97c:
  if (local_44 != '\0') {
    local_40 = 0;
    DAT_00483943 = local_54;
    uVar7 = local_e0;
    if (DAT_00483936 != '\0') {
      local_20 = *(byte *)(DAT_0043a21c + (DAT_004826b4 - DAT_00481c18 & DAT_004826bc));
      if ((1 < DAT_00481c18) && (*DAT_00481c30 != 0)) {
        local_40 = 1;
        uVar7 = local_20 + 0x100;
      }
      if (local_2c == '\0') {
        local_60 = *(int *)(&DAT_0043b2cc +
                           (uint)(byte)(local_20 -
                                       *(char *)(DAT_0043a21c +
                                                (DAT_004826bc & DAT_004826b4 + DAT_00481c18 * -2)))
                           * 4) + 0x201;
        local_5c = 0x304;
      }
      else {
        local_2c = DAT_00483932 != '\0';
        local_20 = DAT_0048392f;
        local_60 = DAT_004803c4;
        local_5c = DAT_00483934 + 0x304;
      }
    }
    cVar4 = local_2c;
    if (local_4c == false) {
      uVar10 = ppm_decode_adaptive_literal(uVar7,0x301);
      local_28 = (byte)uVar10;
      puVar13 = extraout_ECX_10;
      if (DAT_00483936 == '\0') goto LAB_0041c298;
      uVar7 = 0;
      puVar18 = extraout_ECX_10;
      if (local_2c == '\0') {
        for (; uVar7 < DAT_00483940; uVar7 = uVar7 + 1) {
          puVar18 = (uint *)CONCAT31((int3)((uint)puVar18 >> 8),(&DAT_00483312)[uVar7] - local_20);
          (&DAT_00483312)[uVar7] = (&DAT_00483312)[uVar7] - local_20;
        }
      }
      else {
        for (; uVar7 < DAT_00483940; uVar7 = uVar7 + 1) {
          puVar18 = (uint *)CONCAT22((short)((uint)puVar18 >> 0x10),
                                     CONCAT11((&DAT_00483312)[uVar7],(char)puVar18));
          (&DAT_00483312)[uVar7] = local_20 - (&DAT_00483312)[uVar7];
        }
      }
      iVar6 = local_5c;
    }
    else {
      uVar16 = 0;
      if (local_2c == '\0') {
        for (; uVar16 < DAT_00483940; uVar16 = uVar16 + 1) {
          (&DAT_00483312)[uVar16] = (&DAT_00483312)[uVar16] - local_20;
        }
      }
      else {
        for (; uVar16 < DAT_00483940; uVar16 = uVar16 + 1) {
          (&DAT_00483312)[uVar16] = local_20 - (&DAT_00483312)[uVar16];
        }
      }
      uVar10 = ppm_decode_adaptive_literal(uVar7,local_5c);
      cVar5 = (char)uVar10;
      if (cVar4 != '\0') {
        cVar5 = -cVar5;
      }
      local_28 = local_20 + cVar5;
      uVar7 = 0;
      if (local_2c == '\0') {
        for (; uVar7 < DAT_00483940; uVar7 = uVar7 + 1) {
          (&DAT_00483312)[uVar7] = (&DAT_00483312)[uVar7] + local_20;
        }
      }
      else {
        for (; uVar7 < DAT_00483940; uVar7 = uVar7 + 1) {
          (&DAT_00483312)[uVar7] = local_20 - (&DAT_00483312)[uVar7];
        }
      }
      puVar18 = extraout_ECX_05;
      iVar6 = 0x301;
    }
    ppm_queue_context_cost_update(puVar18,iVar6);
    puVar13 = extraout_ECX_06;
  }
  goto LAB_0041c298;
  while( true ) {
    bVar11 = pbVar9[2];
    puVar13 = (uint *)CONCAT31(uVar14,bVar11);
    local_c0 = (uint)bVar11;
    pbVar9 = pbVar9 + 1;
    if (bVar11 == 0) break;
LAB_0041a51e:
    uVar14 = (undefined3)((uint)puVar13 >> 8);
    if (pbVar9[0xd] == local_50) {
      local_c8 = uVar7;
    }
    puVar13 = (uint *)CONCAT31(uVar14,pbVar9[0xd]);
    if (pbVar9[0xd] == local_38) {
      local_c4 = uVar7;
    }
    uVar7 = uVar7 + 1;
    DAT_00481c1c = (uint *)((int)DAT_00481c1c + local_c0);
    if (0xb < uVar7) break;
  }
  iVar6 = (int)(uint)pbVar17[0x1a] >> 4;
  local_dc = *(int *)(&DAT_0043e0f0 + iVar6 * 4);
  local_30 = pbVar17[(pbVar17[0x1a] & 0xf) + 0xd];
  if ((((DAT_00481c44 == (uint *)0x0) && (1 < DAT_00481c18)) && (DAT_004826a8 <= DAT_004826dc)) &&
     (0x3fe < *DAT_00481c30)) {
    puVar18 = DAT_00481c2c;
    if (iVar6 * (uint)pbVar17[0x1b] * 0x40 < *DAT_00481c2c) goto LAB_0041a5e7;
  }
  if ((*local_e4 != 0) && ((DAT_00483936 != '\0' || (0x2f < local_e4[0x13])))) {
    if ((pbVar17[0x19] & 0x38) == 0) {
      puVar18 = (uint *)(((pbVar17[0x19] & 4) + (uint)pbVar17[1] + ((int)(uint)pbVar17[0x1a] >> 4))
                        * (uint)local_e4[0x12]);
      puVar13 = (uint *)((int)(uint)local_e4[0x13] >> 4);
      if (puVar18 < (uint *)((int)((uint)local_e4[1] + (int)puVar13) * (int)DAT_00481c1c))
      goto LAB_0041a5e7;
    }
    bVar11 = local_e4[0x13];
    puVar13 = (uint *)CONCAT31((int3)((uint)puVar13 >> 8),bVar11);
    if (0x5f < bVar11) {
      puVar18 = (uint *)(uint)pbVar17[0x1a];
      if (puVar18 < (uint *)((int)(uint)bVar11 >> 2)) goto LAB_0041a5e7;
    }
  }
  uVar15 = (undefined2)((uint)puVar13 >> 0x10);
  puVar13 = (uint *)CONCAT22(uVar15,CONCAT11(1,(char)puVar13));
  local_108 = 0x1010101;
  uStack_104 = 0x1010101;
  uStack_100 = 0x1010101;
  uStack_fc = 0;
  DAT_00483938 = 1;
  DAT_00481c54 = DAT_00481c54 + 1;
  DAT_00481c3c = DAT_00481c1c;
  if (DAT_00483940 != 0) {
    iVar6 = 0;
    puVar13 = (uint *)CONCAT22(uVar15,CONCAT11(pbVar17[0xd],DAT_00483312));
    pbVar9 = pbVar17;
    pbVar8 = pbVar17;
    if (DAT_00483312 != pbVar17[0xd]) {
      do {
        bVar11 = (byte)puVar13;
        puVar13 = (uint *)CONCAT22((short)((uint)puVar13 >> 0x10),CONCAT11(pbVar9[2],bVar11));
        pbVar8 = pbVar9 + 1;
        iVar6 = iVar6 + 1;
        if ((pbVar9[2] == 0) || (pbVar17 + 0xc <= pbVar8)) goto LAB_0041ac59;
        pbVar1 = pbVar9 + 0xe;
        pbVar9 = pbVar8;
      } while (bVar11 != *pbVar1);
    }
    DAT_00481c3c = (uint *)((int)DAT_00481c1c - (uint)pbVar8[1]);
    *(undefined1 *)((int)&local_108 + iVar6) = 0;
  }
LAB_0041ac59:
  puVar18 = (uint *)(uint)*pbVar17;
  if (puVar18 < DAT_00481c3c) {
    DAT_0048393b = local_54;
    DAT_00483938 = local_3c == '\0';
    if ((bool)DAT_00483938) {
      local_bc = (uint *)0x0;
      if (pbVar17[2] == 0) {
        uVar7 = (uint)pbVar17[1];
        if (pbVar17[0xd] == local_38) {
          uVar7 = uVar7 + ((int)(uint)local_e4[0x13] >> 4);
        }
        uVar16 = (uint)(pbVar17[0xd] == local_38);
        if (pbVar17[0xd] == local_50) {
          uVar16 = 1;
          uVar7 = uVar7 + (byte)(&DAT_00483329)[local_e0];
        }
        if ((local_e4[7] != 0) && (DAT_00481c54 < 6)) {
          uVar16 = uVar16 | 0x10;
        }
        if (DAT_00483936 == '\0') {
          if ((&DAT_0043df2e)[pbVar17[0xd]] != '\0') goto LAB_0041ad27;
        }
        else {
          if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)pbVar17[0xd] * 4)) {
            uVar16 = uVar16 | 0x100;
          }
          if (pbVar17[0xd] == (byte)DAT_00481c48) {
LAB_0041ad27:
            uVar16 = uVar16 | 2;
          }
        }
        if (uVar7 < 0x1e) {
          local_58 = (uint)DAT_00481c48 >> 8;
          uVar19 = (uint)DAT_00481c48 & 0xe0;
          uVar12 = uVar16 | uVar19;
          if (DAT_00483936 == '\0') {
            uVar16 = uVar12 | (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 & 0xff] * 8 +
                              (uint)(byte)(&DAT_0043df2e)[local_58 & 0xff] * 4;
          }
          else {
            if (uVar19 == (local_58 & 0xe0)) {
              uVar12 = CONCAT31((int3)(uVar16 >> 8),(char)uVar12) | 8;
            }
            uVar16 = uVar12;
            if (uVar19 == (pbVar17[0xd] & 0xe0)) {
              uVar16 = uVar16 | 4;
            }
          }
        }
        if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)pbVar17[0xd] * 4)) {
          uVar16 = uVar16 | 0x200;
        }
        local_bc = (uint *)(&DAT_0046da08 +
                           uVar16 * 4 + *(int *)(&DAT_0043a990 + uVar7 * 4) * 0x1000);
        DAT_0048935c = (uint *)((uint)DAT_0048935c / 0x2000);
        DAT_00481c28 = (uint *)*local_bc;
        if ((uint *)((uint)DAT_00489358 / (uint)DAT_0048935c & 0xffff) < DAT_00481c28) {
          local_28 = pbVar17[0xd];
          DAT_00481c24 = (uint *)0x0;
          local_44 = '\0';
          DAT_00483947 = 0;
        }
        else {
          (&DAT_00483312)[DAT_00483940] = pbVar17[0xd];
          DAT_00483947 = 0xc;
          DAT_00481c24 = (uint *)*local_bc;
          DAT_00483940 = DAT_00483940 + 1;
          DAT_00481c28 = (uint *)0x2000;
        }
        puVar13 = (uint *)((int)DAT_00489358 - (int)DAT_00481c24 * (int)DAT_0048935c);
        puVar18 = (uint *)(((int)DAT_00481c28 - (int)DAT_00481c24) * (int)DAT_0048935c);
        while (puVar18 < (uint *)0x1000000) {
          uVar21 = codec_read_byte(puVar13,puVar18);
          puVar13 = (uint *)(extraout_ECX_01 << 8 | (uint)uVar21 & 0xff);
          puVar18 = (uint *)((int)((ulonglong)uVar21 >> 0x20) << 8);
        }
        DAT_00489358 = puVar13;
        DAT_0048935c = puVar18;
      }
      else {
        local_b4 = (uint *)0x0;
        local_ac = (uint *)0x0;
        local_a8 = (uint *)0x0;
        local_a0 = (uint *)0x0;
        uVar7 = (int)DAT_00481c3c - (int)puVar18;
        if (DAT_004826a8 < DAT_004826dc) {
          local_9c = (uint)(pbVar17[0x1a] & 0xf);
        }
        else {
          local_9c = 0xc;
        }
        DAT_00481c20 = DAT_00481c3c;
        if (uVar7 < 0x80) {
          if (DAT_00483936 == '\0') {
            uVar12 = (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 & 0xff] * 4 +
                     (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 >> 8 & 0xff] * 2;
            uVar16 = (uint)((byte)DAT_00481c48 == 0xdf);
          }
          else {
            uVar12 = (uint)(((uint)DAT_00481c48 & 0xe0) == ((uint)DAT_00481c48 >> 8 & 0xe0));
            uVar16 = ((uint)DAT_00481c48 & 0xc0) >> 5;
          }
          DAT_00481c20 = (uint *)((uVar7 * 0x2000) /
                                  *(uint *)(&DAT_00475a08 +
                                           (uVar16 + uVar12 + (uint)(local_e4[7] != 0) * 8 +
                                           (uint)(5 < DAT_00481c54) * 0x10) * 4 +
                                           *(int *)(&DAT_0043a590 + uVar7 * 4) * 0x80 +
                                           *(int *)(&DAT_0043a590 + (uint)*pbVar17 * 4) * 0x400) + 1
                                 );
          local_bc = (uint *)(&DAT_00475a08 +
                             (uVar16 + uVar12 + (uint)(local_e4[7] != 0) * 8 +
                             (uint)(5 < DAT_00481c54) * 0x10) * 4 +
                             *(int *)(&DAT_0043a590 + uVar7 * 4) * 0x80 +
                             *(int *)(&DAT_0043a590 + (uint)*pbVar17 * 4) * 0x400);
        }
        if (*(char *)((int)&local_108 + local_9c) != '\0') {
          local_a4 = (uint)pbVar17[local_9c + 1];
          local_98 = 0;
          iVar6 = local_dc + (local_a4 - (local_a4 == 2)) + ((int)(uint)pbVar17[0x1b] >> 4);
          if (local_30 == local_38) {
            local_98 = 0x40;
            iVar6 = iVar6 + local_d8;
          }
          if (local_30 == local_50) {
            iVar6 = iVar6 + local_d4;
            local_98 = local_98 | 0x80;
          }
          uVar7 = (uint)(iVar6 << 4) / (((int)DAT_00481c3c - local_a4) + iVar6);
          if (local_9c != 0) {
            uVar7 = uVar7 | 0x100;
          }
          if ((local_30 & 0xc0) == 0xc0) {
            uVar7 = uVar7 | 0x20;
          }
          if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_30 * 4)) {
            uVar7 = uVar7 | 0x200;
          }
          if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_30 * 4)) {
            uVar7 = uVar7 | 0x400;
          }
          local_a0 = (uint *)(&DAT_0047db08 + (uVar7 | local_98 | local_d0) * 4);
          uVar7 = (*local_a0 * ((int)DAT_00481c3c - local_a4)) / (0x2000 - *local_a0) + 1;
          if (local_a4 < uVar7) {
            if (0xff < uVar7) {
              uVar7 = 0xff;
            }
            DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar7 - local_a4));
            pbVar17[local_9c + 1] = (byte)uVar7;
          }
        }
        if ((*(char *)((int)&local_108 + local_c8) != '\0') && (local_9c != local_c8)) {
          local_b0 = (uint)pbVar17[local_c8 + 1];
          uVar7 = ((local_b0 + local_d4) * 0x10) /
                  (((int)DAT_00481c3c - local_b0) + local_b0 + local_d4);
          if ((local_50 & 0xc0) == 0xc0) {
            uVar7 = uVar7 | 0x20;
          }
          if (local_50 == local_38) {
            uVar7 = uVar7 | 0x40;
          }
          if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_50 * 4)) {
            uVar7 = uVar7 | 0x80;
          }
          if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_50 * 4)) {
            uVar7 = uVar7 | 0x100;
          }
          local_ac = (uint *)(&DAT_0047fb08 + (uVar7 | local_d0) * 4);
          uVar7 = (*local_ac * ((int)DAT_00481c3c - local_b0)) / (0x2000 - *local_ac) + 1;
          if (local_b0 < uVar7) {
            if (0xff < uVar7) {
              uVar7 = 0xff;
            }
            DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar7 - local_b0));
            pbVar17[local_c8 + 1] = (byte)uVar7;
          }
        }
        if (((*(char *)((int)&local_108 + local_c4) != '\0') && (local_9c != local_c4)) &&
           (local_c4 != local_c8)) {
          local_64 = (uint)pbVar17[local_c4 + 1];
          uVar7 = ((local_64 + local_d8) * 0x10) /
                  (((int)DAT_00481c3c - local_64) + local_64 + local_d8);
          if ((local_38 & 0xc0) == 0xc0) {
            uVar7 = uVar7 | 0x20;
          }
          if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_38 * 4)) {
            uVar7 = uVar7 | 0x40;
          }
          if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_38 * 4)) {
            uVar7 = uVar7 | 0x80;
          }
          local_a8 = (uint *)(&DAT_0047aa88 + (uVar7 | local_d0) * 4);
          uVar7 = (*local_a8 * ((int)DAT_00481c3c - local_64)) / (0x2000 - *local_a8) + 1;
          if (local_64 < uVar7) {
            if (0xff < uVar7) {
              uVar7 = 0xff;
            }
            DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar7 - local_64));
            pbVar17[local_c4 + 1] = (byte)uVar7;
          }
        }
        if ((((char)local_108 != '\0') && (local_9c != 0)) && ((local_c8 != 0 && (local_c4 != 0))))
        {
          bVar11 = pbVar17[1];
          local_b8 = (uint)bVar11;
          uVar7 = (uint)(((ulonglong)bVar11 << 4) / ZEXT48(DAT_00481c3c));
          if ((pbVar17[0xd] & 0xc0) == 0xc0) {
            uVar7 = uVar7 | 0x20;
          }
          if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)pbVar17[0xd] * 4)) {
            uVar7 = uVar7 | 0x80;
          }
          if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)pbVar17[0xd] * 4)) {
            uVar7 = uVar7 | 0x100;
          }
          uVar16 = ((int)DAT_00481c3c * *(uint *)(&DAT_00477e08 + (uVar7 | local_d0) * 4) >> 0xd) +
                   1;
          local_b4 = (uint *)(&DAT_00477e08 + (uVar7 | local_d0) * 4);
          if (0xff < uVar16) {
            uVar16 = 0xff;
          }
          DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar16 - bVar11));
          pbVar17[1] = (byte)uVar16;
        }
        DAT_0048935c = (uint *)((uint)DAT_0048935c / (uint)DAT_00481c20);
        local_cc = (uint *)((uint)DAT_00489358 / (uint)DAT_0048935c & 0xffff);
        uVar7 = 0;
        pbVar9 = pbVar17;
        puVar18 = (uint *)0x0;
        do {
          DAT_00481c24 = puVar18;
          if (*(char *)((int)&local_108 + uVar7) != '\0') {
            if (pbVar9[1] == 0) {
              uVar7 = 0xc;
              break;
            }
            DAT_00481c24 = (uint *)((int)puVar18 + (uint)pbVar9[1]);
            local_94 = DAT_00481c24;
            if (local_cc < DAT_00481c24) {
              local_28 = pbVar9[0xd];
              local_44 = '\0';
              DAT_00481c24 = puVar18;
              break;
            }
            (&DAT_00483312)[DAT_00483940] = pbVar9[0xd];
            DAT_00483940 = DAT_00483940 + 1;
          }
          uVar7 = uVar7 + 1;
          pbVar9 = pbVar9 + 1;
          puVar18 = DAT_00481c24;
        } while (uVar7 < 0xc);
        DAT_00483947 = (byte)uVar7;
        DAT_00481c28 = local_94;
        if (DAT_00483947 == 0xc) {
          DAT_00481c28 = DAT_00481c20;
        }
        puVar13 = (uint *)((int)DAT_00489358 - (int)DAT_00481c24 * (int)DAT_0048935c);
        puVar18 = (uint *)(((int)DAT_00481c28 - (int)DAT_00481c24) * (int)DAT_0048935c);
        while (puVar18 < (uint *)0x1000000) {
          uVar21 = codec_read_byte(puVar13,puVar18);
          puVar13 = (uint *)(extraout_ECX_02 << 8 | (uint)uVar21 & 0xff);
          puVar18 = (uint *)((int)((ulonglong)uVar21 >> 0x20) << 8);
        }
        DAT_00489358 = puVar13;
        DAT_0048935c = puVar18;
        if (local_b4 != (uint *)0x0) {
          pbVar17[1] = (byte)local_b8;
          puVar18 = local_b4;
          if (DAT_00483947 == 0) {
            *local_b4 = *local_b4 + (0x2000 - *local_b4 >> 6);
          }
          else {
            puVar13 = (uint *)(*local_b4 - (*local_b4 >> 6));
            *local_b4 = (uint)puVar13;
          }
        }
        if (local_ac != (uint *)0x0) {
          pbVar17[local_c8 + 1] = (byte)local_b0;
          puVar18 = local_ac;
          if (DAT_00483947 == local_c8) {
            *local_ac = *local_ac + (0x2000 - *local_ac >> 6);
          }
          else {
            puVar13 = (uint *)(*local_ac - (*local_ac >> 6));
            *local_ac = (uint)puVar13;
          }
        }
        if (local_a8 != (uint *)0x0) {
          pbVar17[local_c4 + 1] = (byte)local_64;
          puVar18 = local_a8;
          if (DAT_00483947 == local_c4) {
            *local_a8 = *local_a8 + (0x2000 - *local_a8 >> 6);
          }
          else {
            puVar13 = (uint *)(*local_a8 - (*local_a8 >> 6));
            *local_a8 = (uint)puVar13;
          }
        }
        if (local_a0 != (uint *)0x0) {
          pbVar17[local_9c + 1] = (byte)local_a4;
          puVar18 = local_a0;
          if (DAT_00483947 == local_9c) {
            *local_a0 = *local_a0 + (0x2000 - *local_a0 >> 6);
          }
          else {
            puVar13 = (uint *)(*local_a0 - (*local_a0 >> 6));
            *local_a0 = (uint)puVar13;
          }
        }
      }
      if (local_bc != (uint *)0x0) {
        puVar18 = local_bc;
        if (local_44 == '\0') {
          *local_bc = *local_bc + (0x2000 - *local_bc >> 6);
        }
        else {
          *local_bc = *local_bc - (*local_bc >> 6);
        }
      }
    }
  }
LAB_0041a5e7:
  if (local_44 != '\0') {
    if (DAT_00483936 == '\0') {
      lVar20 = 0;
    }
    else {
      lVar20 = ppm_select_window_predictor(puVar13,(uint)puVar18);
      puVar13 = extraout_ECX;
    }
    local_90 = (uint *)lVar20;
    local_48 = '\x01';
    local_34 = '\0';
    DAT_00481c54 = DAT_00481c54 >> 3;
    if (local_90 == (uint *)0x0) {
      DAT_00483941 = '\x01';
    }
    else {
      DAT_00481c44 = (uint *)((int)DAT_00481c44 + 2);
      puVar13 = DAT_00481c44;
      if ((local_e4[0x13] < 0x90) &&
         ((puVar13 = (uint *)(uint)(byte)*local_90,
          (uint)((int)puVar13 * 5) <= (uint)*(byte *)((int)local_90 + 1) * 3 ||
          (2 < (*(byte *)((int)local_90 + 3) & 0x7f))))) {
        DAT_00483941 = '\0';
      }
      else {
        DAT_00483941 = '\x01';
      }
    }
    local_24 = local_50 & 0xc0;
    local_1c = local_38 & 0xc0;
    do {
      if ((DAT_00483941 != '\0') || (local_34 != '\0')) {
        local_48 = '\0';
        if (((DAT_00481c50 == (uint *)0x0) || (local_e4[0x11] == 0)) ||
           ((DAT_00481c58 < 0xffff && (*DAT_00481c30 < 0x3ff)))) {
          DAT_00483941 = '\x01';
        }
        else {
          DAT_00483941 = '\0';
        }
        if ((DAT_00483941 != '\0') && (*local_e4 != 0)) {
          local_8c = (uint *)0x8;
          local_f8 = 0x1010101;
          uStack_f4 = 0x1010101;
          uStack_f0 = 0;
          uVar7 = 0;
          puVar18 = (uint *)0x0;
          local_88 = (uint *)(uint)local_e4[0x12];
          pbVar17 = local_e4;
          do {
            uVar7 = uVar7 + 1;
            uVar16 = 0;
            if (pbVar17[9] == local_50) {
              local_8c = puVar18;
            }
            do {
              pbVar9 = pbVar17;
              if (DAT_00483940 <= uVar16) goto LAB_0041a750;
              pbVar9 = &DAT_00483312 + uVar16;
              uVar16 = uVar16 + 1;
            } while (*pbVar9 != pbVar17[9]);
            pbVar9 = (byte *)((uint)pbVar17 & 0xffffff00);
            local_88 = (uint *)((int)local_88 - (uint)pbVar17[1]);
            *(undefined1 *)((int)&local_f8 + (int)puVar18) = 0;
LAB_0041a750:
            pbVar8 = pbVar17 + 2;
            pbVar17 = pbVar17 + 1;
            puVar18 = (uint *)((int)puVar18 + 1);
          } while ((*pbVar8 != 0) && (puVar18 < (uint *)0x8));
          DAT_00481c4c = local_88;
          DAT_00483949 = 0xff;
          puVar13 = (uint *)CONCAT22((short)((uint)pbVar9 >> 0x10),CONCAT11(*pbVar8,(char)pbVar9));
          if (((uint)*local_e4 * 5 < (uint)((int)local_88 * 4)) &&
             ((puVar13 = DAT_00481c50, DAT_00481c50 + local_e4[0x11] < (uint *)0x10 &&
              (DAT_0048393e = local_54, local_3c == '\0')))) {
            local_84 = (uint *)0x0;
            if (local_e4[2] == 0) {
              uVar7 = local_e4[1] / 2;
              if (local_e4[9] == local_50) {
                uVar7 = uVar7 + (byte)(&DAT_00483329)[local_e0];
              }
              uVar16 = (uint)(local_e4[9] == local_50);
              if (uVar7 < 0x10) {
                if (DAT_00483936 == '\0') {
                  uVar16 = uVar16 | (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 >> 8 & 0xff] * 2
                                    + (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 & 0xff] * 4;
                }
                else {
                  uVar16 = uVar16 | ((uint)DAT_00481c48 & 0xc0) >> 5;
                }
              }
              if ((DAT_00483936 != '\0') &&
                 (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_e4[9] * 4))) {
                uVar16 = uVar16 | 8;
              }
              if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_e4[9] * 4)) {
                uVar16 = uVar16 | 0x10;
              }
              local_84 = (uint *)(&DAT_00477a08 +
                                 uVar16 * 4 + *(int *)(&DAT_0043a990 + uVar7 * 4) * 0x80);
              DAT_0048935c = (uint *)((uint)DAT_0048935c / 0x2000);
              DAT_00481c28 = (uint *)*local_84;
              if ((uint *)((uint)DAT_00489358 / (uint)DAT_0048935c & 0xffff) < DAT_00481c28) {
                local_28 = local_e4[9];
                local_44 = '\0';
                DAT_00483948 = '\x01';
                DAT_00483949 = 0;
                DAT_00481c24 = (uint *)0x0;
              }
              else {
                DAT_00483949 = 8;
                (&DAT_00483312)[DAT_00483940] = local_e4[9];
                DAT_00481c28 = (uint *)0x2000;
                DAT_00483940 = DAT_00483940 + 1;
                DAT_00481c24 = (uint *)*local_84;
              }
              puVar13 = (uint *)((int)DAT_00489358 - (int)DAT_00481c24 * (int)DAT_0048935c);
              puVar18 = (uint *)(((int)DAT_00481c28 - (int)DAT_00481c24) * (int)DAT_0048935c);
              while (puVar18 < (uint *)0x1000000) {
                uVar21 = codec_read_byte(puVar13,puVar18);
                puVar13 = (uint *)(extraout_ECX_00 << 8 | (uint)uVar21 & 0xff);
                puVar18 = (uint *)((int)((ulonglong)uVar21 >> 0x20) << 8);
              }
              DAT_00489358 = puVar13;
              DAT_0048935c = puVar18;
            }
            else {
              local_7c = (uint *)0x0;
              local_74 = (uint *)0x0;
              local_6c = (uint *)0x0;
              if (DAT_004826a8 < DAT_004826dc) {
                local_68 = (uint *)(uint)(local_e4[0x13] & 0xf);
              }
              else {
                local_68 = (uint *)0x8;
              }
              DAT_00481c20 = local_88;
              if ((uVar7 < 8) && (uVar16 = (int)local_88 - (uint)*local_e4, uVar16 < 0x10)) {
                local_84 = &DAT_0047ce88 +
                           (uint)((uint *)(uint)local_e4[0x12] == local_88) +
                           *(int *)(uVar7 * 4 + 0x43a570) + (uVar16 & 0xc);
                DAT_00481c20 = (uint *)((uVar16 * 0x2000) /
                                        (uint)(&DAT_0047ce88)
                                              [(uint)((uint *)(uint)local_e4[0x12] == local_88) +
                                               *(int *)(uVar7 * 4 + 0x43a570) + (uVar16 & 0xc)] + 1
                                       + *local_e4 / 2);
              }
              if (*(char *)((int)&local_f8 + (int)local_68) != '\0') {
                local_70 = (uint)(local_e4 + (int)local_68)[1];
                iVar6 = local_70 + local_d8;
                uVar7 = 0;
                if (local_38 == local_50) {
                  iVar6 = iVar6 + local_d4;
                  uVar7 = 0x80;
                }
                uVar16 = (uint)(iVar6 << 4) / (((int)local_88 - local_70) + iVar6);
                if (local_68 != (uint *)0x0) {
                  uVar16 = uVar16 | 0x100;
                }
                if (local_1c == 0xc0) {
                  uVar16 = uVar16 | 0x20;
                }
                if ((local_90 != (uint *)0x0) && (local_38 == *(byte *)((int)local_90 + 2))) {
                  uVar16 = uVar16 | 0x40;
                }
                if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_38 * 4)) {
                  uVar16 = uVar16 | 0x200;
                }
                if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_38 * 4)) {
                  uVar16 = uVar16 | 0x400;
                }
                local_6c = (uint *)(&DAT_00478a88 + (local_d0 | uVar16 | uVar7) * 4);
                uVar7 = (*local_6c * ((int)local_88 - local_70)) / (0x2000 - *local_6c) + 1;
                if (local_70 < uVar7) {
                  if (0xff < uVar7) {
                    uVar7 = 0xff;
                  }
                  DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar7 - local_70));
                  (local_e4 + (int)local_68)[1] = (byte)uVar7;
                }
              }
              if ((*(char *)((int)&local_f8 + (int)local_8c) != '\0') && (local_68 != local_8c)) {
                local_78 = (uint)(local_e4 + (int)local_8c)[1];
                uVar7 = ((local_78 + local_d4) * 0x10) /
                        (((int)DAT_00481c4c - local_78) + local_78 + local_d4);
                if (local_24 == 0xc0) {
                  uVar7 = uVar7 | 0x20;
                }
                if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_50 * 4)) {
                  uVar7 = uVar7 | 0x40;
                }
                if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_50 * 4)) {
                  uVar7 = uVar7 | 0x80;
                }
                local_74 = (uint *)(&DAT_00478608 + (local_d0 | uVar7) * 4);
                uVar7 = (*local_74 * ((int)DAT_00481c4c - local_78)) / (0x2000 - *local_74) + 1;
                if (local_78 < uVar7) {
                  if (0xff < uVar7) {
                    uVar7 = 0xff;
                  }
                  DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar7 - local_78));
                  (local_e4 + (int)local_8c)[1] = (byte)uVar7;
                }
              }
              if ((((char)local_f8 != '\0') && (local_68 != (uint *)0x0)) &&
                 (local_8c != (uint *)0x0)) {
                bVar11 = local_e4[1];
                local_80 = (uint)bVar11;
                uVar7 = (uint)(((ulonglong)bVar11 << 4) / ZEXT48(DAT_00481c4c));
                if ((local_e4[9] & 0xc0) == 0xc0) {
                  uVar7 = uVar7 | 0x20;
                }
                if ((local_90 != (uint *)0x0) && (*(byte *)((int)local_90 + 2) == local_e4[9])) {
                  uVar7 = uVar7 | 0x40;
                }
                if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_e4[9] * 4)) {
                  uVar7 = uVar7 | 0x80;
                }
                if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_e4[9] * 4)) {
                  uVar7 = uVar7 | 0x100;
                }
                uVar16 = ((int)DAT_00481c4c * *(uint *)(&DAT_0047d308 + (uVar7 | local_d0) * 4) >>
                         0xd) + 1;
                local_7c = (uint *)(&DAT_0047d308 + (uVar7 | local_d0) * 4);
                if (0xff < uVar16) {
                  uVar16 = 0xff;
                }
                DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar16 - bVar11));
                local_e4[1] = (byte)uVar16;
              }
              DAT_0048935c = (uint *)((uint)DAT_0048935c / (uint)DAT_00481c20);
              uVar7 = (uint)DAT_00489358 / (uint)DAT_0048935c;
              uVar16 = 0;
              pbVar17 = local_e4;
              DAT_00481c24 = (uint *)0x0;
              do {
                puVar18 = DAT_00481c24;
                if (*(char *)((int)&local_f8 + uVar16) != '\0') {
                  if (pbVar17[1] == 0) {
                    uVar16 = 8;
                    break;
                  }
                  puVar18 = (uint *)((uint)pbVar17[1] + (int)DAT_00481c24);
                  unaff_EBP = puVar18;
                  if ((uint *)(uVar7 & 0xffff) < puVar18) {
                    local_28 = pbVar17[9];
                    local_44 = '\0';
                    break;
                  }
                  (&DAT_00483312)[DAT_00483940] = pbVar17[9];
                  DAT_00483940 = DAT_00483940 + 1;
                }
                uVar16 = uVar16 + 1;
                pbVar17 = pbVar17 + 1;
                DAT_00481c24 = puVar18;
              } while (uVar16 < 8);
              DAT_00483949 = (byte)uVar16;
              DAT_00481c28 = unaff_EBP;
              if (DAT_00483949 == 8) {
                DAT_00481c28 = DAT_00481c20;
              }
              puVar13 = (uint *)((int)DAT_00489358 - (int)DAT_00481c24 * (int)DAT_0048935c);
              puVar18 = (uint *)(((int)DAT_00481c28 - (int)DAT_00481c24) * (int)DAT_0048935c);
              while (puVar18 < (uint *)0x1000000) {
                uVar21 = codec_read_byte(puVar13,puVar18);
                puVar13 = (uint *)(extraout_ECX_03 << 8 | (uint)uVar21 & 0xff);
                puVar18 = (uint *)((int)((ulonglong)uVar21 >> 0x20) << 8);
              }
              DAT_00489358 = puVar13;
              DAT_0048935c = puVar18;
              if (local_7c != (uint *)0x0) {
                local_e4[1] = (byte)local_80;
                if (DAT_00483949 == 0) {
                  *local_7c = *local_7c + (0x2000 - *local_7c >> 6);
                }
                else {
                  puVar13 = (uint *)(*local_7c - (*local_7c >> 6));
                  *local_7c = (uint)puVar13;
                }
              }
              if (local_74 != (uint *)0x0) {
                (local_e4 + (int)local_8c)[1] = (byte)local_78;
                puVar13 = local_8c;
                if ((uint *)(uint)DAT_00483949 == local_8c) {
                  *local_74 = *local_74 + (0x2000 - *local_74 >> 6);
                }
                else {
                  *local_74 = *local_74 - (*local_74 >> 6);
                }
              }
              if (local_6c != (uint *)0x0) {
                (local_e4 + (int)local_68)[1] = (byte)local_70;
                puVar13 = local_68;
                if ((uint *)(uint)DAT_00483949 == local_68) {
                  *local_6c = *local_6c + (0x2000 - *local_6c >> 6);
                }
                else {
                  *local_6c = *local_6c - (*local_6c >> 6);
                }
              }
              if ((local_44 == '\0') &&
                 (puVar13 = DAT_00481c4c,
                 DAT_00481c4c <= (uint *)((uint)local_e4[DAT_00483949 + 1] << 2))) {
                DAT_00483948 = ((uint *)0x10 < DAT_00481c4c) + '\x01';
              }
            }
            if (local_84 != (uint *)0x0) {
              if (local_44 == '\0') {
                puVar13 = (uint *)*local_84;
                *local_84 = (uint)((int)puVar13 + (0x2000U - (int)puVar13 >> 6));
              }
              else {
                *local_84 = *local_84 - (*local_84 >> 6);
              }
            }
          }
        }
      }
      if (local_34 != '\0') goto LAB_0041a97c;
      DAT_00483937 = local_44;
      if (local_44 != '\0') {
        local_34 = '\x01';
        bVar3 = true;
        puVar13 = (uint *)CONCAT22((short)((uint)puVar13 >> 0x10),CONCAT11(DAT_00483936,1));
        if (DAT_00483936 == '\0') {
          DAT_00483937 = DAT_00483936;
        }
        if (local_90 != (uint *)0x0) {
          DAT_00481c44 = (uint *)((uint)DAT_00481c44 >> 2);
          uVar7 = 0;
          do {
            puVar13 = local_90;
            if (DAT_00483940 <= uVar7) goto LAB_0041bf21;
            pcVar2 = (char *)(&DAT_00483312 + uVar7);
            uVar7 = uVar7 + 1;
          } while (*pcVar2 != *(char *)((int)local_90 + 2));
          bVar3 = false;
          if ((3 < (byte)*local_90) ||
             ((uint)(byte)*local_90 < (uint)((int)(uint)*(byte *)((int)local_90 + 1) >> 6))) {
            DAT_00483937 = '\0';
            puVar13 = (uint *)((uint)local_90 & 0xffffff00);
          }
LAB_0041bf21:
          if (bVar3) {
            puVar13 = (uint *)CONCAT22((short)((uint)puVar13 >> 0x10),
                                       CONCAT11(local_3c,(char)puVar13));
            DAT_0048393d = local_54;
            if (local_3c == '\0') {
              if (DAT_004826f0 == (uint *)0x0) {
                puVar18 = local_90;
              }
              else {
                puVar18 = DAT_004826f0;
              }
              local_ec = (uint *)(uint)(byte)*puVar18;
              local_e8 = (uint)*(byte *)((int)puVar18 + 1) +
                         *(int *)(&DAT_0043e070 +
                                 ((int)(uint)*(byte *)((int)local_90 + 3) >> 3 & 0xfU) * 4);
              (&local_ec)[*(byte *)((int)local_90 + 2) == local_30] =
                   (uint *)((int)(&local_ec)[*(byte *)((int)local_90 + 2) == local_30] + local_dc);
              (&local_ec)[*(byte *)((int)local_90 + 2) == local_38] =
                   (uint *)((int)(&local_ec)[*(byte *)((int)local_90 + 2) == local_38] + local_d8);
              (&local_ec)[*(byte *)((int)local_90 + 2) == local_50] =
                   (uint *)((int)(&local_ec)[*(byte *)((int)local_90 + 2) == local_50] + local_d4);
              DAT_00481c20 = (uint *)((int)local_ec + local_e8);
              DAT_0048935c = (uint *)((uint)DAT_0048935c / (uint)DAT_00481c20);
              if ((uint *)((uint)DAT_00489358 / (uint)DAT_0048935c & 0xffff) < local_ec) {
                if (DAT_0048393c != '\0') {
                  *DAT_00481c30 = *DAT_00481c30 >> 1;
                  *DAT_00481c2c = *DAT_00481c2c >> 1;
                  DAT_00481c58 = (DAT_00481c58 >> 1) + 0xff;
                }
                DAT_00481c28 = local_ec;
                (&DAT_00483312)[DAT_00483940] = *(undefined *)((int)local_90 + 2);
                DAT_00483940 = DAT_00483940 + 1;
                DAT_00481c24 = (uint *)0x0;
              }
              else {
                if (DAT_0048393c != '\0') {
                  *DAT_00481c30 = *DAT_00481c30 + DAT_00481c58;
                  uVar7 = *DAT_00481c2c + DAT_00481c58;
                  DAT_00481c58 = DAT_00481c58 * 2;
                  *DAT_00481c2c = uVar7;
                  if (0xffff < DAT_00481c58) {
                    DAT_00481c58 = 0xffff;
                  }
                }
                DAT_00481c24 = local_ec;
                DAT_00481c28 = DAT_00481c20;
                local_44 = '\0';
                local_28 = *(byte *)((int)local_90 + 2);
              }
              puVar13 = (uint *)((int)DAT_00489358 - (int)DAT_00481c24 * (int)DAT_0048935c);
              puVar18 = (uint *)(((int)DAT_00481c28 - (int)DAT_00481c24) * (int)DAT_0048935c);
              while (puVar18 < (uint *)0x1000000) {
                uVar21 = codec_read_byte(puVar13,puVar18);
                puVar13 = (uint *)(extraout_ECX_04 << 8 | (uint)uVar21 & 0xff);
                puVar18 = (uint *)((int)((ulonglong)uVar21 >> 0x20) << 8);
              }
              DAT_00489358 = puVar13;
              DAT_0048935c = puVar18;
            }
          }
        }
      }
      if ((local_44 == '\0') || (local_48 == '\0')) goto LAB_0041a97c;
    } while( true );
  }
  if (pbVar17[DAT_00483947 + 1] < 7) {
    ppm_update_secondary_record_light();
    puVar13 = extraout_ECX_11;
  }
LAB_0041c298:
  ppm_update_primary_record(puVar13);
  uVar10 = extraout_ECX_07;
  if (DAT_00483941 != '\0') {
    ppm_update_secondary_record_heavy(extraout_ECX_07);
    uVar10 = extraout_ECX_08;
  }
  if (DAT_00483937 != '\0') {
    ppm_update_window_predictors();
    uVar10 = extraout_ECX_09;
  }
  if (local_54 != '\0') {
    DAT_00483940 = 0;
    ppm_update_context_cost_average(uVar10,DAT_00483934 + 0x304);
    if (DAT_00483943 != '\0') {
      DAT_00481bfc = DAT_00481bfc + DAT_00481c0c;
    }
    DAT_00481bf8 = (DAT_00481bf8 * 0x1f >> 5) + DAT_00481bfc;
  }
  while (DAT_00483945 = DAT_00483945 - 1, DAT_00483945 != 0xff) {
    iVar6 = (uint)DAT_00483945 * 4;
    DAT_00481c34 = *(undefined4 *)(&DAT_00469b28 + iVar6);
    if (*(int *)(&DAT_00469b38 + iVar6) == 0x200) {
      ppm_update_fallback_fenwick((uint)(byte)(&DAT_004803d8)[DAT_00483945],0x200);
    }
    else {
      ppm_update_literal_context(DAT_00481c34,*(int *)(&DAT_00469b38 + iVar6));
    }
  }
  ppm_emit_detransformed_symbol();
  uVar7 = extraout_ECX_12;
  if ((char)extraout_ECX_12 != '\0') {
    uVar7 = CONCAT22((short)(extraout_ECX_12 >> 0x10),CONCAT11(local_28,(char)extraout_ECX_12));
    if (local_28 == (&DAT_0048362a)[local_e0]) {
      if ((byte)(&DAT_00483329)[local_e0] < 0xf) {
        (&DAT_00483329)[local_e0] = (&DAT_00483329)[local_e0] + 1;
      }
    }
    else {
      (&DAT_0048362a)[local_e0] = local_28;
      (&DAT_00483329)[local_e0] = 0;
    }
  }
  ppm_advance_symbol_state(uVar7,'\x01');
  uVar7 = DAT_004826b4;
  iVar6 = DAT_0043a21c;
  *(byte *)(DAT_0043a21c + DAT_004826b4) = local_28;
  if (uVar7 < 0x100) {
    *(byte *)(uVar7 + DAT_004826b0 + iVar6) = local_28;
  }
  DAT_004826b4 = DAT_004826b4 + 1 & DAT_004826bc;
  return;
}

/* 0041e850 | FUN_0041e850 | verified
 * Encode one literal through predictor and fallback stages then maintain state.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0041e850 @ 0041e850
// Responsibility: Encode one literal through predictor and fallback stages then maintain state.
// Module: ppm_literal_cascade
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:23958: Encoder mirror of 0x41a1b0,
// obtains target byte from window, emits binary decisions and adaptive fallback 0x41e3d0, updates
// records, advances model and prefetches 0x420c20. Matches ppm_encode_literal_cascade.
// [/UHARC function map]

void ppm_encode_literal_cascade(void)

{
  byte *pbVar1;
  byte bVar2;
  int iVar3;
  uint *puVar4;
  uint uVar5;
  uint *extraout_ECX;
  byte *pbVar6;
  uint *extraout_ECX_00;
  uint *extraout_ECX_01;
  uint uVar7;
  uint *extraout_ECX_02;
  uint *extraout_ECX_03;
  uint *extraout_ECX_04;
  uint *extraout_ECX_05;
  uint *extraout_ECX_06;
  uint *extraout_ECX_07;
  uint *extraout_ECX_08;
  uint *extraout_ECX_09;
  undefined4 extraout_ECX_10;
  uint *extraout_ECX_11;
  uint extraout_ECX_12;
  uint extraout_ECX_13;
  uint extraout_ECX_14;
  uint extraout_ECX_15;
  uint *extraout_ECX_16;
  undefined4 uVar8;
  uint *extraout_ECX_17;
  uint extraout_ECX_18;
  uint extraout_ECX_19;
  undefined4 extraout_ECX_20;
  uint *extraout_EDX;
  uint *extraout_EDX_00;
  uint *extraout_EDX_01;
  uint *extraout_EDX_02;
  uint uVar9;
  uint *puVar10;
  uint *puVar11;
  uint uVar12;
  byte *pbVar13;
  int iVar14;
  bool bVar15;
  longlong lVar16;
  undefined4 local_fc;
  undefined4 uStack_f8;
  undefined4 uStack_f4;
  undefined1 uStack_f0;
  undefined4 local_ec;
  undefined4 uStack_e8;
  undefined1 uStack_e4;
  uint *local_e0;
  int local_dc;
  byte *local_d8;
  uint local_d4;
  int local_d0;
  int local_cc;
  int local_c8;
  uint local_c4;
  uint *local_c0;
  uint *local_bc;
  uint *local_b8;
  uint local_b4;
  uint *local_b0;
  uint local_ac;
  uint local_a8;
  uint *local_a4;
  uint local_a0;
  uint *local_9c;
  uint *local_98;
  uint *local_94;
  uint *local_90;
  uint *local_8c;
  uint *local_88;
  uint *local_84;
  uint local_80;
  uint *local_7c;
  uint local_78;
  uint *local_74;
  uint local_70;
  uint *local_6c;
  uint *local_68;
  uint *local_64;
  int local_60;
  int local_5c;
  byte local_58;
  char local_54;
  byte local_50;
  char local_4c;
  bool local_48;
  byte local_44;
  char local_40;
  char local_3c;
  char local_38;
  byte local_34;
  char local_30;
  byte local_2c;
  byte local_28;
  byte local_24;
  char local_20;
  byte local_1c;
  
  uVar12 = DAT_004803c0;
  local_48 = (bool)DAT_00483936;
  local_50 = 1;
  local_38 = '\x01';
  local_28 = *(byte *)(DAT_0043a21c + DAT_004826b4);
  if (DAT_00483944 == '\x02') {
    DAT_00481c48 = (uint *)(((uint)_DAT_0048269c >> 8 & 0xff) +
                            ((uint)_DAT_0048269c >> 0x10 & 0xff00) + (DAT_004826a0 & 0xff00) * 0x100
                           + (DAT_004826a0 & 0xff000000));
  }
  else {
    DAT_00481c48 = _DAT_0048269c;
  }
  if (((uint)DAT_00481c48 & 0xc0) == 0xc0) {
    local_c4 = 0x10;
  }
  else {
    local_c4 = 0;
  }
  DAT_00481c38 = ((uint)DAT_00481c48 >> 0xd ^ (uint)DAT_00481c48) & 0x7fff;
  if ((DAT_00483936 == 0) && ((&DAT_0043df2e)[(uint)DAT_00481c48 >> 0x10 & 0xff] != '\0')) {
    iVar3 = 0x10000;
  }
  else {
    iVar3 = 0;
  }
  DAT_00483938 = 0;
  DAT_0048393b = '\0';
  DAT_0048393e = '\0';
  DAT_0048393d = '\0';
  DAT_00483943 = '\0';
  DAT_00483941 = '\0';
  DAT_00483937 = 0;
  DAT_0048393c = '\0';
  DAT_00481c40 = ((uint)DAT_00481c48 & 0xffff) + iVar3;
  DAT_00481bfc = 0;
  DAT_00481c0c = 0;
  DAT_00483945 = 0;
  local_d8 = (byte *)(DAT_0043a224 + DAT_00481c40 * 0x14);
  DAT_00483948 = '\0';
  DAT_00483940 = DAT_004826c0 != (byte *)0x0;
  if ((bool)DAT_00483940) {
    DAT_00483312 = *DAT_004826c0;
    DAT_004826c0 = (byte *)0x0;
  }
  if ((1 < DAT_00481c18) || ((byte)((char)DAT_00481bf0 - 2U) < 3)) {
    uVar9 = DAT_00481bf0;
    if (DAT_00481bf0 < 5) {
      uVar9 = *(int *)(&DAT_0043a274 + DAT_00481bf0 * 4) + DAT_004803c0 % DAT_00481bf0;
    }
    uVar5 = DAT_00481bf0;
    if (DAT_00481bf0 < 0x11) {
      uVar5 = *(int *)(&DAT_0043a288 + DAT_00481bf0 * 4) + DAT_004803c0 % DAT_00481bf0;
    }
    DAT_00481c30 = (uint *)(&DAT_00482278 + uVar9 * 4);
    DAT_00481c2c = (uint *)(&DAT_00481c5c + uVar5 * 4);
  }
  if (DAT_00483936 != 0) {
    if (DAT_00483931 == '\0') {
      local_48 = DAT_0046b350 < DAT_0046b354;
    }
    else {
      local_48 = DAT_0046b350 * 0x1f < DAT_0046b354 << 5;
    }
  }
  if ((DAT_00483934 == 0) || ((4 < DAT_00481c18 && (0x3fe < *DAT_00481c30)))) {
    local_4c = '\0';
  }
  else {
    local_4c = '\x01';
  }
  if ((local_48 == false) || (local_4c == '\0')) {
    local_3c = '\0';
  }
  else {
    local_3c = '\x01';
  }
  if ((local_3c == '\0') || (DAT_00481bf8 <= DAT_00481be4)) {
    local_40 = '\0';
  }
  else {
    local_40 = '\x01';
  }
  local_d4 = (uint)DAT_00481c48 & 0xff;
  if ((DAT_00483936 == 0) && ((&DAT_0043df2e)[(uint)DAT_00481c48 >> 8 & 0xff] != '\0')) {
    local_d4 = ((uint)DAT_00481c48 & 0xff) + 0x100;
  }
  local_cc = *(int *)(&DAT_0043e0b0 + ((int)(uint)local_d8[0x13] >> 4) * 4);
  local_c8 = *(int *)(&DAT_0043e070 + (uint)(byte)(&DAT_00483329)[local_d4] * 4);
  local_d0 = 0;
  local_44 = local_d8[(local_d8[0x13] & 0xf) + 9];
  local_58 = (&DAT_0048362a)[local_d4];
  *(uint *)(&DAT_0047cf08 + (uint)*DAT_004826f4 * 4) = DAT_004803c0;
  *(uint *)(&DAT_0047cf08 + (uint)*DAT_004826f8 * 4) = uVar12;
  *(uint *)(&DAT_0047cf08 + (uint)*DAT_004826fc * 4) = uVar12;
  puVar10 = (uint *)(uint)*DAT_00482700;
  *(uint *)(&DAT_0047cf08 + (int)puVar10 * 4) = uVar12;
  iVar3 = DAT_00481c38 << 5;
  do {
    puVar11 = (uint *)(DAT_0043a220 + iVar3);
    puVar4 = DAT_00481c48;
    if ((byte)*puVar11 == 0) {
      DAT_00481c38._2_2_ = DAT_00481c38._2_2_ + 4;
      break;
    }
    if (DAT_00481c48 == (uint *)puVar11[7]) {
      DAT_00481c1c = (uint *)(uint)(byte)*puVar11;
      local_c0 = (uint *)0xc;
      local_bc = (uint *)0xc;
      DAT_00483947 = 0xff;
      bVar2 = *(byte *)((int)puVar11 + 1);
      puVar4 = (uint *)0x0;
      puVar10 = puVar11;
      goto LAB_0041ebd4;
    }
    DAT_00481c38 = DAT_00481c38 + 0x8000;
    iVar3 = iVar3 + 0x100000;
  } while (DAT_00481c38 < 0x40000);
  goto LAB_0041ec96;
LAB_0041f037:
  if (local_50 != 0) {
    DAT_00483943 = local_3c;
    local_38 = '\0';
    uVar12 = local_d4;
    if (DAT_00483936 != 0) {
      local_24 = *(byte *)((DAT_004826bc & DAT_004826b4 - DAT_00481c18) + DAT_0043a21c);
      if ((1 < DAT_00481c18) && (*DAT_00481c30 != 0)) {
        local_38 = '\x01';
        uVar12 = local_24 + 0x100;
      }
      if (local_4c == '\0') {
        local_60 = *(int *)(&DAT_0043b2cc +
                           (uint)(byte)(local_24 -
                                       *(char *)((DAT_004826b4 + DAT_00481c18 * -2 & DAT_004826bc) +
                                                DAT_0043a21c)) * 4) + 0x201;
        local_5c = 0x304;
        local_20 = local_28 - local_24;
      }
      else {
        local_4c = DAT_00483932 != '\0';
        local_24 = DAT_0048392f;
        local_60 = DAT_004803c4;
        local_5c = DAT_00483934 + 0x304;
        if (DAT_00483932 == '\0') {
          local_20 = local_28 - DAT_0048392f;
        }
        else {
          local_20 = DAT_0048392f - local_28;
        }
      }
    }
    if (local_48 == false) {
      ppm_encode_adaptive_literal(uVar12,0x301);
      puVar4 = extraout_ECX_16;
      if (DAT_00483936 == 0) goto LAB_004209a2;
      uVar8 = CONCAT31((int3)((uint)extraout_ECX_16 >> 8),local_4c);
      uVar12 = 0;
      if (local_4c == '\0') {
        for (; uVar12 < DAT_00483940; uVar12 = uVar12 + 1) {
          (&DAT_00483312)[uVar12] = (&DAT_00483312)[uVar12] - local_24;
        }
      }
      else {
        for (; uVar12 < DAT_00483940; uVar12 = uVar12 + 1) {
          uVar8 = CONCAT31((int3)((uint)uVar8 >> 8),(&DAT_00483312)[uVar12]);
          (&DAT_00483312)[uVar12] = local_24 - (&DAT_00483312)[uVar12];
        }
      }
      iVar3 = local_5c;
    }
    else {
      uVar9 = 0;
      if (local_4c == '\0') {
        for (; uVar9 < DAT_00483940; uVar9 = uVar9 + 1) {
          (&DAT_00483312)[uVar9] = (&DAT_00483312)[uVar9] - local_24;
        }
      }
      else {
        for (; uVar9 < DAT_00483940; uVar9 = uVar9 + 1) {
          (&DAT_00483312)[uVar9] = local_24 - (&DAT_00483312)[uVar9];
        }
      }
      ppm_encode_adaptive_literal(uVar12,local_5c);
      uVar12 = 0;
      if (local_4c == '\0') {
        for (; uVar12 < DAT_00483940; uVar12 = uVar12 + 1) {
          (&DAT_00483312)[uVar12] = (&DAT_00483312)[uVar12] + local_24;
        }
      }
      else {
        for (; uVar12 < DAT_00483940; uVar12 = uVar12 + 1) {
          (&DAT_00483312)[uVar12] = local_24 - (&DAT_00483312)[uVar12];
        }
      }
      uVar8 = extraout_ECX_10;
      iVar3 = 0x301;
    }
    ppm_queue_context_cost_update(uVar8,iVar3);
    puVar4 = extraout_ECX_11;
  }
  goto LAB_004209a2;
  while( true ) {
    bVar2 = *(byte *)((int)puVar10 + 2);
    puVar10 = (uint *)((int)puVar10 + 1);
    if (bVar2 == 0) break;
LAB_0041ebd4:
    if (*(byte *)((int)puVar10 + 0xd) == local_58) {
      local_c0 = puVar4;
    }
    if (*(byte *)((int)puVar10 + 0xd) == local_44) {
      local_bc = puVar4;
    }
    puVar4 = (uint *)((int)puVar4 + 1);
    DAT_00481c1c = (uint *)((int)DAT_00481c1c + (uint)bVar2);
    if ((uint *)0xb < puVar4) break;
  }
  iVar3 = (int)(uint)*(byte *)((int)puVar11 + 0x1a) >> 4;
  local_d0 = *(int *)(&DAT_0043e0f0 + iVar3 * 4);
  local_1c = *(byte *)((*(byte *)((int)puVar11 + 0x1a) & 0xf) + 0xd + (int)puVar11);
  puVar4 = DAT_00481c44;
  if ((((DAT_00481c44 != (uint *)0x0) || (DAT_00481c18 < 2)) || (DAT_004826dc < DAT_004826a8)) ||
     ((*DAT_00481c30 < 0x3ff ||
      (puVar10 = DAT_00481c2c, *DAT_00481c2c <= iVar3 * (uint)*(byte *)((int)puVar11 + 0x1b) * 0x40)
      ))) {
    if ((*local_d8 != 0) && ((DAT_00483936 != 0 || (0x2f < local_d8[0x13])))) {
      if ((*(byte *)((int)puVar11 + 0x19) & 0x38) == 0) {
        puVar10 = (uint *)((uint)local_d8[0x12] *
                          (((int)(uint)*(byte *)((int)puVar11 + 0x1a) >> 4) +
                          (*(byte *)((int)puVar11 + 0x19) & 4) + (uint)*(byte *)((int)puVar11 + 1)))
        ;
        puVar4 = (uint *)(uint)local_d8[1];
        if (puVar10 < (uint *)((int)(((int)(uint)local_d8[0x13] >> 4) + (int)puVar4) *
                              (int)DAT_00481c1c)) goto LAB_0041ec96;
      }
      if (0x5f < local_d8[0x13]) {
        puVar10 = (uint *)(uint)*(byte *)((int)puVar11 + 0x1a);
        if (puVar10 < (uint *)((int)(uint)local_d8[0x13] >> 2)) goto LAB_0041ec96;
      }
    }
    local_fc = 0x1010101;
    uStack_f8 = 0x1010101;
    uStack_f4 = 0x1010101;
    uStack_f0 = 0;
    puVar4 = (uint *)CONCAT31((int3)((uint)puVar4 >> 8),DAT_00483940);
    DAT_00483938 = 1;
    DAT_00481c54 = DAT_00481c54 + 1;
    DAT_00481c3c = DAT_00481c1c;
    if (DAT_00483940 != 0) {
      iVar3 = 0;
      puVar4 = puVar11 + 3;
      bVar2 = *(byte *)((int)puVar11 + 0xd);
      puVar10 = puVar11;
      while (DAT_00483312 != bVar2) {
        iVar3 = iVar3 + 1;
        if ((*(byte *)((int)puVar10 + 2) == 0) || (puVar4 <= (uint *)((int)puVar10 + 1)))
        goto LAB_0041f332;
        bVar2 = *(byte *)((int)puVar10 + 0xe);
        puVar10 = (uint *)((int)puVar10 + 1);
      }
      puVar4 = (uint *)((uint)puVar4 & 0xffffff00);
      DAT_00481c3c = (uint *)((int)DAT_00481c1c - (uint)*(byte *)((int)puVar10 + 1));
      *(undefined1 *)((int)&local_fc + iVar3) = 0;
    }
LAB_0041f332:
    puVar10 = (uint *)(uint)(byte)*puVar11;
    if (puVar10 < DAT_00481c3c) {
      puVar4 = (uint *)CONCAT22((short)((uint)puVar4 >> 0x10),CONCAT11(local_40,(char)puVar4));
      DAT_0048393b = local_3c;
      DAT_00483938 = local_40 == '\0';
      if ((bool)DAT_00483938) {
        local_b8 = (uint *)0x0;
        if (*(byte *)((int)puVar11 + 2) == 0) {
          uVar12 = (uint)*(byte *)((int)puVar11 + 1);
          bVar15 = *(byte *)((int)puVar11 + 0xd) == local_44;
          if (bVar15) {
            uVar12 = uVar12 + ((int)(uint)local_d8[0x13] >> 4);
          }
          uVar9 = (uint)bVar15;
          if (local_58 == *(byte *)((int)puVar11 + 0xd)) {
            uVar9 = 1;
            uVar12 = uVar12 + (byte)(&DAT_00483329)[local_d4];
          }
          if ((local_d8[7] != 0) && (DAT_00481c54 < 6)) {
            uVar9 = uVar9 | 0x10;
          }
          if (DAT_00483936 == 0) {
            if ((&DAT_0043df2e)[*(byte *)((int)puVar11 + 0xd)] != '\0') goto LAB_0041f408;
          }
          else {
            if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)*(byte *)((int)puVar11 + 0xd) * 4))
            {
              uVar9 = uVar9 | 0x100;
            }
            if (*(byte *)((int)puVar11 + 0xd) == (byte)DAT_00481c48) {
LAB_0041f408:
              uVar9 = uVar9 | 2;
            }
          }
          if (uVar12 < 0x1e) {
            uVar7 = (uint)DAT_00481c48 & 0xe0;
            uVar5 = uVar9 | uVar7;
            if (DAT_00483936 == 0) {
              uVar9 = uVar5 | (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 & 0xff] * 8 +
                              (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 >> 8 & 0xff] * 4;
            }
            else {
              if (uVar7 == ((uint)DAT_00481c48 >> 8 & 0xe0)) {
                uVar5 = CONCAT31((int3)(uVar9 >> 8),(char)uVar5) | 8;
              }
              uVar9 = uVar5;
              if (uVar7 == (*(byte *)((int)puVar11 + 0xd) & 0xe0)) {
                uVar9 = uVar9 | 4;
              }
            }
          }
          if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)*(byte *)((int)puVar11 + 0xd) * 4)) {
            uVar9 = uVar9 | 0x200;
          }
          local_b8 = (uint *)(&DAT_0046da08 +
                             uVar9 * 4 + *(int *)(&DAT_0043a990 + uVar12 * 4) * 0x1000);
          if (*(byte *)((int)puVar11 + 0xd) == local_28) {
            local_50 = *(byte *)((int)puVar11 + 0xd) ^ local_28;
            DAT_00483947 = 0;
            DAT_00481c28 = (uint *)*local_b8;
            DAT_00481c24 = (uint *)0x0;
          }
          else {
            (&DAT_00483312)[DAT_00483940] = *(byte *)((int)puVar11 + 0xd);
            DAT_00483947 = 0xc;
            DAT_00481c24 = (uint *)*local_b8;
            DAT_00483940 = DAT_00483940 + 1;
            DAT_00481c28 = (uint *)0x2000;
          }
          DAT_00481c20 = (uint *)0x2000;
          puVar10 = (uint *)0x0;
          uVar12 = (int)DAT_00481c24 * (DAT_0048935c / 0x2000);
          puVar4 = (uint *)(uVar12 + (int)DAT_00489354);
          iVar3 = DAT_00489364 + (uint)CARRY4(uVar12,(uint)DAT_00489354);
          iVar14 = DAT_00489350;
          for (uVar12 = (DAT_0048935c / 0x2000) * ((int)DAT_00481c28 - (int)DAT_00481c24);
              uVar12 < 0x1000000; uVar12 = uVar12 << 8) {
            if ((iVar3 != 0) || (puVar4 < (uint *)0xff000000)) {
              codec_write_byte();
              puVar4 = extraout_ECX_02;
              puVar10 = extraout_EDX;
              for (; iVar14 != 0; iVar14 = iVar14 + -1) {
                codec_write_byte();
                puVar4 = extraout_ECX_03;
                puVar10 = extraout_EDX_00;
              }
              iVar14 = -1;
              DAT_00489360 = (uint)puVar4 >> 0x18;
            }
            iVar14 = iVar14 + 1;
            puVar4 = (uint *)((int)puVar4 << 8);
            iVar3 = 0;
          }
          DAT_00489350 = iVar14;
          DAT_00489354 = puVar4;
          DAT_0048935c = uVar12;
          DAT_00489364 = iVar3;
        }
        else {
          local_b0 = (uint *)0x0;
          local_88 = (uint *)0x0;
          local_a4 = (uint *)0x0;
          local_9c = (uint *)0x0;
          uVar12 = (int)DAT_00481c3c - (int)puVar10;
          if (DAT_004826a8 < DAT_004826dc) {
            local_98 = (uint *)(uint)(*(byte *)((int)puVar11 + 0x1a) & 0xf);
          }
          else {
            local_98 = (uint *)0xc;
          }
          DAT_00481c20 = DAT_00481c3c;
          if (uVar12 < 0x80) {
            if (DAT_00483936 == 0) {
              uVar5 = (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 & 0xff] * 4 +
                      (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 >> 8 & 0xff] * 2;
              uVar9 = (uint)((byte)DAT_00481c48 == 0xdf);
            }
            else {
              uVar9 = ((uint)DAT_00481c48 & 0xc0) >> 5;
              uVar5 = (uint)(((uint)DAT_00481c48 & 0xe0) == ((uint)DAT_00481c48 >> 8 & 0xe0));
            }
            DAT_00481c20 = (uint *)((uVar12 * 0x2000) /
                                    *(uint *)(&DAT_00475a08 +
                                             (uVar9 + uVar5 + (uint)(local_d8[7] != 0) * 8 +
                                             (uint)(5 < DAT_00481c54) * 0x10) * 4 +
                                             *(int *)(&DAT_0043a590 + uVar12 * 4) * 0x80 +
                                             *(int *)(&DAT_0043a590 + (uint)(byte)*puVar11 * 4) *
                                             0x400) + 1);
            local_b8 = (uint *)(&DAT_00475a08 +
                               (uVar9 + uVar5 + (uint)(local_d8[7] != 0) * 8 +
                               (uint)(5 < DAT_00481c54) * 0x10) * 4 +
                               *(int *)(&DAT_0043a590 + uVar12 * 4) * 0x80 +
                               *(int *)(&DAT_0043a590 + (uint)(byte)*puVar11 * 4) * 0x400);
          }
          if (*(char *)((int)&local_fc + (int)local_98) != '\0') {
            local_a0 = (uint)*(byte *)((int)local_98 + 1 + (int)puVar11);
            uVar12 = 0;
            iVar3 = local_d0 + (local_a0 - (local_a0 == 2)) +
                    ((int)(uint)*(byte *)((int)puVar11 + 0x1b) >> 4);
            if (local_1c == local_44) {
              iVar3 = iVar3 + local_cc;
              uVar12 = 0x40;
            }
            if (local_1c == local_58) {
              uVar12 = uVar12 | 0x80;
              iVar3 = iVar3 + local_c8;
            }
            uVar9 = (uint)(iVar3 << 4) / (((int)DAT_00481c3c - local_a0) + iVar3);
            if (local_98 != (uint *)0x0) {
              uVar9 = uVar9 | 0x100;
            }
            if ((local_1c & 0xc0) == 0xc0) {
              uVar9 = uVar9 | 0x20;
            }
            if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_1c * 4)) {
              uVar9 = uVar9 | 0x200;
            }
            if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_1c * 4)) {
              uVar9 = uVar9 | 0x400;
            }
            local_9c = (uint *)(&DAT_0047db08 + (uVar9 | uVar12 | local_c4) * 4);
            uVar12 = (*local_9c * ((int)DAT_00481c3c - local_a0)) / (0x2000 - *local_9c) + 1;
            if (local_a0 < uVar12) {
              if (0xff < uVar12) {
                uVar12 = 0xff;
              }
              DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar12 - local_a0));
              *(byte *)((int)local_98 + 1 + (int)puVar11) = (byte)uVar12;
            }
          }
          if ((*(char *)((int)&local_fc + (int)local_c0) != '\0') && (local_98 != local_c0)) {
            local_ac = (uint)*(byte *)((int)local_c0 + 1 + (int)puVar11);
            uVar12 = ((local_ac + local_c8) * 0x10) /
                     (((int)DAT_00481c3c - local_ac) + local_ac + local_c8);
            if ((local_58 & 0xc0) == 0xc0) {
              uVar12 = uVar12 | 0x20;
            }
            if (local_58 == local_44) {
              uVar12 = uVar12 | 0x40;
            }
            if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_58 * 4)) {
              uVar12 = uVar12 | 0x80;
            }
            if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_58 * 4)) {
              uVar12 = uVar12 | 0x100;
            }
            local_88 = (uint *)(&DAT_0047fb08 + (uVar12 | local_c4) * 4);
            uVar12 = (*local_88 * ((int)DAT_00481c3c - local_ac)) / (0x2000 - *local_88) + 1;
            if (local_ac < uVar12) {
              if (0xff < uVar12) {
                uVar12 = 0xff;
              }
              DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar12 - local_ac));
              *(byte *)((int)local_c0 + 1 + (int)puVar11) = (byte)uVar12;
            }
          }
          if (((*(char *)((int)&local_fc + (int)local_bc) != '\0') && (local_98 != local_bc)) &&
             (local_bc != local_c0)) {
            local_a8 = (uint)*(byte *)((int)local_bc + 1 + (int)puVar11);
            uVar12 = ((local_a8 + local_cc) * 0x10) /
                     (((int)DAT_00481c3c - local_a8) + local_a8 + local_cc);
            if ((local_44 & 0xc0) == 0xc0) {
              uVar12 = uVar12 | 0x20;
            }
            if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_44 * 4)) {
              uVar12 = uVar12 | 0x40;
            }
            if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_44 * 4)) {
              uVar12 = uVar12 | 0x80;
            }
            local_a4 = (uint *)(&DAT_0047aa88 + (uVar12 | local_c4) * 4);
            uVar12 = (*local_a4 * ((int)DAT_00481c3c - local_a8)) / (0x2000 - *local_a4) + 1;
            if (local_a8 < uVar12) {
              if (0xff < uVar12) {
                uVar12 = 0xff;
              }
              DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar12 - local_a8));
              *(byte *)((int)local_bc + 1 + (int)puVar11) = (byte)uVar12;
            }
          }
          if ((((char)local_fc != '\0') && (local_98 != (uint *)0x0)) &&
             ((local_c0 != (uint *)0x0 && (local_bc != (uint *)0x0)))) {
            bVar2 = *(byte *)((int)puVar11 + 1);
            local_b4 = (uint)bVar2;
            uVar12 = (uint)(((ulonglong)bVar2 << 4) / ZEXT48(DAT_00481c3c));
            if ((*(byte *)((int)puVar11 + 0xd) & 0xc0) == 0xc0) {
              uVar12 = uVar12 | 0x20;
            }
            if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)*(byte *)((int)puVar11 + 0xd) * 4))
            {
              uVar12 = uVar12 | 0x80;
            }
            if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)*(byte *)((int)puVar11 + 0xd) * 4))
            {
              uVar12 = uVar12 | 0x100;
            }
            uVar9 = ((int)DAT_00481c3c * *(uint *)(&DAT_00477e08 + (uVar12 | local_c4) * 4) >> 0xd)
                    + 1;
            local_b0 = (uint *)(&DAT_00477e08 + (uVar12 | local_c4) * 4);
            if (0xff < uVar9) {
              uVar9 = 0xff;
            }
            DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar9 - bVar2));
            *(byte *)((int)puVar11 + 1) = (byte)uVar9;
          }
          uVar12 = 0;
          puVar10 = puVar11;
          puVar4 = (uint *)0x0;
          do {
            DAT_00481c24 = puVar4;
            if (*(char *)((int)&local_fc + uVar12) != '\0') {
              if (*(byte *)((int)puVar10 + 1) == 0) {
                uVar12 = 0xc;
                break;
              }
              DAT_00481c24 = (uint *)((int)puVar4 + (uint)*(byte *)((int)puVar10 + 1));
              local_94 = DAT_00481c24;
              if (*(byte *)((int)puVar10 + 0xd) == local_28) {
                local_50 = 0;
                DAT_00481c24 = puVar4;
                break;
              }
              (&DAT_00483312)[CONCAT11(local_28,DAT_00483940) & 0xff] =
                   *(byte *)((int)puVar10 + 0xd);
              DAT_00483940 = DAT_00483940 + 1;
            }
            uVar12 = uVar12 + 1;
            puVar10 = (uint *)((int)puVar10 + 1);
            puVar4 = DAT_00481c24;
          } while (uVar12 < 0xc);
          DAT_00483947 = (byte)uVar12;
          DAT_00481c28 = local_94;
          if (DAT_00483947 == 0xc) {
            DAT_00481c28 = DAT_00481c20;
          }
          puVar10 = (uint *)0x0;
          uVar12 = (int)DAT_00481c24 * (DAT_0048935c / (uint)DAT_00481c20);
          puVar4 = (uint *)(uVar12 + (int)DAT_00489354);
          iVar3 = DAT_00489364 + (uint)CARRY4(uVar12,(uint)DAT_00489354);
          iVar14 = DAT_00489350;
          for (uVar12 = (DAT_0048935c / (uint)DAT_00481c20) *
                        ((int)DAT_00481c28 - (int)DAT_00481c24); uVar12 < 0x1000000;
              uVar12 = uVar12 << 8) {
            if ((iVar3 != 0) || (puVar4 < (uint *)0xff000000)) {
              codec_write_byte();
              puVar4 = extraout_ECX_04;
              puVar10 = extraout_EDX_01;
              for (; iVar14 != 0; iVar14 = iVar14 + -1) {
                codec_write_byte();
                puVar4 = extraout_ECX_05;
                puVar10 = extraout_EDX_02;
              }
              iVar14 = -1;
              DAT_00489360 = (uint)puVar4 >> 0x18;
            }
            iVar14 = iVar14 + 1;
            puVar4 = (uint *)((int)puVar4 << 8);
            iVar3 = 0;
          }
          DAT_00489350 = iVar14;
          DAT_00489354 = puVar4;
          DAT_0048935c = uVar12;
          DAT_00489364 = iVar3;
          if (local_b0 != (uint *)0x0) {
            *(byte *)((int)puVar11 + 1) = (byte)local_b4;
            if (DAT_00483947 == 0) {
              puVar4 = (uint *)*local_b0;
              *local_b0 = (uint)((int)puVar4 + (0x2000U - (int)puVar4 >> 6));
            }
            else {
              *local_b0 = *local_b0 - (*local_b0 >> 6);
            }
          }
          if (local_88 != (uint *)0x0) {
            puVar10 = (uint *)CONCAT31((int3)((uint)puVar10 >> 8),(byte)local_ac);
            *(byte *)((int)local_c0 + 1 + (int)puVar11) = (byte)local_ac;
            if ((uint *)(uint)DAT_00483947 == local_c0) {
              *local_88 = *local_88 + (0x2000 - *local_88 >> 6);
              puVar10 = local_88;
            }
            else {
              puVar4 = (uint *)(*local_88 - (*local_88 >> 6));
              *local_88 = (uint)puVar4;
            }
          }
          if (local_a4 != (uint *)0x0) {
            *(byte *)((int)local_bc + 1 + (int)puVar11) = (byte)local_a8;
            puVar10 = local_bc;
            if ((uint *)(uint)DAT_00483947 == local_bc) {
              *local_a4 = *local_a4 + (0x2000 - *local_a4 >> 6);
            }
            else {
              puVar4 = (uint *)(*local_a4 - (*local_a4 >> 6));
              *local_a4 = (uint)puVar4;
            }
          }
          if (local_9c != (uint *)0x0) {
            *(byte *)((int)local_98 + 1 + (int)puVar11) = (byte)local_a0;
            puVar10 = local_98;
            if ((uint *)(uint)DAT_00483947 == local_98) {
              *local_9c = *local_9c + (0x2000 - *local_9c >> 6);
            }
            else {
              puVar4 = (uint *)(*local_9c - (*local_9c >> 6));
              *local_9c = (uint)puVar4;
            }
          }
        }
        if (local_b8 != (uint *)0x0) {
          if (local_50 == 0) {
            *local_b8 = *local_b8 + (0x2000 - *local_b8 >> 6);
          }
          else {
            puVar4 = (uint *)(*local_b8 - (*local_b8 >> 6));
            *local_b8 = (uint)puVar4;
          }
        }
      }
    }
  }
LAB_0041ec96:
  if (local_50 != 0) {
    if (DAT_00483936 == 0) {
      lVar16 = 0;
    }
    else {
      lVar16 = ppm_select_window_predictor(puVar4,(uint)puVar10);
      puVar4 = extraout_ECX;
    }
    local_90 = (uint *)lVar16;
    local_30 = '\x01';
    DAT_00481c54 = DAT_00481c54 >> 3;
    puVar4 = (uint *)CONCAT22((short)((uint)puVar4 >> 0x10),1);
    local_54 = '\0';
    if (local_90 == (uint *)0x0) {
      DAT_00483941 = '\x01';
    }
    else {
      DAT_00481c44 = (uint *)((int)DAT_00481c44 + 2);
      if ((local_d8[0x13] < 0x90) &&
         ((puVar4 = (uint *)(uint)(byte)*local_90,
          (uint)((int)puVar4 * 5) <= (uint)*(byte *)((int)local_90 + 1) * 3 ||
          (2 < (*(byte *)((int)local_90 + 3) & 0x7f))))) {
        DAT_00483941 = '\0';
      }
      else {
        DAT_00483941 = '\x01';
      }
    }
    local_34 = local_58 & 0xc0;
    local_2c = local_44 & 0xc0;
    do {
      if ((DAT_00483941 != '\0') || (local_54 != '\0')) {
        puVar4 = (uint *)CONCAT22((short)((uint)puVar4 >> 0x10),(ushort)(byte)puVar4);
        local_30 = '\0';
        if (((DAT_00481c50 == 0) || (local_d8[0x11] == 0)) ||
           ((DAT_00481c58 < 0xffff && (*DAT_00481c30 < 0x3ff)))) {
          DAT_00483941 = '\x01';
        }
        else {
          DAT_00483941 = '\0';
        }
        if ((DAT_00483941 != '\0') && (*local_d8 != 0)) {
          uVar12 = 0;
          local_ec = 0x1010101;
          uStack_e8 = 0x1010101;
          uStack_e4 = 0;
          local_8c = (uint *)0x8;
          DAT_00481c4c = (uint *)(uint)local_d8[0x12];
          puVar10 = (uint *)0x0;
          pbVar13 = local_d8;
          do {
            uVar12 = uVar12 + 1;
            uVar9 = 0;
            if (pbVar13[9] == local_58) {
              local_8c = puVar10;
            }
            do {
              pbVar6 = pbVar13;
              if (DAT_00483940 <= uVar9) goto LAB_0041ede5;
              pbVar6 = &DAT_00483312 + uVar9;
              uVar9 = uVar9 + 1;
            } while (*pbVar6 != pbVar13[9]);
            pbVar6 = (byte *)((uint)pbVar13 & 0xffffff00);
            DAT_00481c4c = (uint *)((int)DAT_00481c4c - (uint)pbVar13[1]);
            *(byte *)((int)&local_ec + (int)puVar10) = 0;
LAB_0041ede5:
            pbVar1 = pbVar13 + 2;
            puVar4 = (uint *)CONCAT22((short)((uint)pbVar6 >> 0x10),CONCAT11(*pbVar1,(char)pbVar6));
            pbVar13 = pbVar13 + 1;
            puVar10 = (uint *)((int)puVar10 + 1);
          } while ((*pbVar1 != 0) && (puVar10 < (uint *)0x8));
          DAT_00483949 = 0xff;
          if (((uint)*local_d8 * 5 < (uint)((int)DAT_00481c4c * 4)) &&
             (((uint)local_d8[0x11] * 4 + DAT_00481c50 < 0x10 &&
              (DAT_0048393e = local_3c, local_40 == '\0')))) {
            local_84 = (uint *)0x0;
            if (local_d8[2] == 0) {
              uVar12 = local_d8[1] / 2;
              if (local_d8[9] == local_58) {
                uVar12 = uVar12 + (byte)(&DAT_00483329)[local_d4];
              }
              uVar9 = (uint)(local_d8[9] == local_58);
              if (uVar12 < 0x10) {
                if (DAT_00483936 == 0) {
                  uVar5 = (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 & 0xff] * 4 +
                          (uint)(byte)(&DAT_0043df2e)[(uint)DAT_00481c48 >> 8 & 0xff] * 2;
                }
                else {
                  uVar5 = ((uint)DAT_00481c48 & 0xc0) >> 5;
                }
                uVar9 = uVar9 | uVar5;
              }
              if ((DAT_00483936 != 0) &&
                 (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_d8[9] * 4))) {
                uVar9 = uVar9 | 8;
              }
              if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_d8[9] * 4)) {
                uVar9 = uVar9 | 0x10;
              }
              local_84 = (uint *)(&DAT_00477a08 +
                                 uVar9 * 4 + *(int *)(&DAT_0043a990 + uVar12 * 4) * 0x80);
              if (local_d8[9] == local_28) {
                local_50 = local_d8[9] ^ local_28;
                DAT_00483949 = 0;
                DAT_00481c24 = (uint *)0x0;
                DAT_00481c28 = (uint *)*local_84;
                DAT_00483948 = '\x01';
              }
              else {
                DAT_00483949 = 8;
                (&DAT_00483312)[DAT_00483940] = local_d8[9];
                DAT_00481c28 = (uint *)0x2000;
                DAT_00483940 = DAT_00483940 + 1;
                DAT_00481c24 = (uint *)*local_84;
              }
              DAT_00481c20 = (uint *)0x2000;
              uVar12 = (int)DAT_00481c24 * (DAT_0048935c / 0x2000);
              puVar4 = (uint *)(uVar12 + (int)DAT_00489354);
              iVar3 = DAT_00489364 + (uint)CARRY4(uVar12,(uint)DAT_00489354);
              iVar14 = DAT_00489350;
              for (uVar12 = (DAT_0048935c / 0x2000) * ((int)DAT_00481c28 - (int)DAT_00481c24);
                  uVar12 < 0x1000000; uVar12 = uVar12 << 8) {
                if ((iVar3 != 0) || (puVar4 < (uint *)0xff000000)) {
                  codec_write_byte();
                  puVar4 = extraout_ECX_00;
                  for (; iVar14 != 0; iVar14 = iVar14 + -1) {
                    codec_write_byte();
                    puVar4 = extraout_ECX_01;
                  }
                  iVar14 = -1;
                  DAT_00489360 = (uint)puVar4 >> 0x18;
                }
                iVar14 = iVar14 + 1;
                puVar4 = (uint *)((int)puVar4 << 8);
                iVar3 = 0;
              }
              DAT_00489350 = iVar14;
              DAT_00489354 = puVar4;
              DAT_0048935c = uVar12;
              DAT_00489364 = iVar3;
            }
            else {
              local_7c = (uint *)0x0;
              local_74 = (uint *)0x0;
              local_6c = (uint *)0x0;
              if (DAT_004826a8 < DAT_004826dc) {
                local_68 = (uint *)(uint)(local_d8[0x13] & 0xf);
              }
              else {
                local_68 = (uint *)0x8;
              }
              DAT_00481c20 = DAT_00481c4c;
              if ((uVar12 < 8) && (uVar9 = (int)DAT_00481c4c - (uint)*local_d8, uVar9 < 0x10)) {
                local_84 = &DAT_0047ce88 +
                           (uint)((uint *)(uint)local_d8[0x12] == DAT_00481c4c) +
                           *(int *)(uVar12 * 4 + 0x43a570) + (uVar9 & 0xc);
                DAT_00481c20 = (uint *)((uVar9 * 0x2000) /
                                        (uint)(&DAT_0047ce88)
                                              [(uint)((uint *)(uint)local_d8[0x12] == DAT_00481c4c)
                                               + *(int *)(uVar12 * 4 + 0x43a570) + (uVar9 & 0xc)] +
                                        1 + *local_d8 / 2);
              }
              if (*(byte *)((int)&local_ec + (int)local_68) != 0) {
                local_70 = (uint)(local_d8 + (int)local_68)[1];
                iVar3 = local_70 + local_cc;
                uVar12 = 0;
                if (local_44 == local_58) {
                  iVar3 = iVar3 + local_c8;
                  uVar12 = 0x80;
                }
                uVar9 = (uint)(iVar3 << 4) / (((int)DAT_00481c4c - local_70) + iVar3);
                if (local_68 != (uint *)0x0) {
                  uVar9 = uVar9 | 0x100;
                }
                if (local_2c == 0xc0) {
                  uVar9 = uVar9 | 0x20;
                }
                if ((local_90 != (uint *)0x0) && (local_44 == *(byte *)((int)local_90 + 2))) {
                  uVar9 = uVar9 | 0x40;
                }
                if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_44 * 4)) {
                  uVar9 = uVar9 | 0x200;
                }
                if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_44 * 4)) {
                  uVar9 = uVar9 | 0x400;
                }
                local_6c = (uint *)(&DAT_00478a88 + (local_c4 | uVar9 | uVar12) * 4);
                uVar12 = (*local_6c * ((int)DAT_00481c4c - local_70)) / (0x2000 - *local_6c) + 1;
                if (local_70 < uVar12) {
                  if (0xff < uVar12) {
                    uVar12 = 0xff;
                  }
                  DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar12 - local_70));
                  (local_d8 + (int)local_68)[1] = (byte)uVar12;
                }
              }
              if ((*(byte *)((int)&local_ec + (int)local_8c) != 0) && (local_68 != local_8c)) {
                local_78 = (uint)(local_d8 + (int)local_8c)[1];
                uVar12 = ((local_78 + local_c8) * 0x10) /
                         (((int)DAT_00481c4c - local_78) + local_78 + local_c8);
                if (local_34 == 0xc0) {
                  uVar12 = uVar12 | 0x20;
                }
                if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_58 * 4)) {
                  uVar12 = uVar12 | 0x40;
                }
                if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_58 * 4)) {
                  uVar12 = uVar12 | 0x80;
                }
                local_74 = (uint *)(&DAT_00478608 + (local_c4 | uVar12) * 4);
                uVar12 = (*local_74 * ((int)DAT_00481c4c - local_78)) / (0x2000 - *local_74) + 1;
                if (local_78 < uVar12) {
                  if (0xff < uVar12) {
                    uVar12 = 0xff;
                  }
                  DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar12 - local_78));
                  (local_d8 + (int)local_8c)[1] = (byte)uVar12;
                }
              }
              if ((((char)local_ec != '\0') && (local_68 != (uint *)0x0)) &&
                 (local_8c != (uint *)0x0)) {
                bVar2 = local_d8[1];
                local_80 = (uint)bVar2;
                uVar12 = (uint)(((ulonglong)bVar2 << 4) / ZEXT48(DAT_00481c4c));
                if ((local_d8[9] & 0xc0) == 0xc0) {
                  uVar12 = uVar12 | 0x20;
                }
                if ((local_90 != (uint *)0x0) && (*(byte *)((int)local_90 + 2) == local_d8[9])) {
                  uVar12 = uVar12 | 0x40;
                }
                if (DAT_004826b4 <= *(uint *)(&DAT_0046a348 + (uint)local_d8[9] * 4)) {
                  uVar12 = uVar12 | 0x80;
                }
                if (DAT_004803c0 == *(uint *)(&DAT_0047cf08 + (uint)local_d8[9] * 4)) {
                  uVar12 = uVar12 | 0x100;
                }
                uVar9 = ((int)DAT_00481c4c * *(uint *)(&DAT_0047d308 + (uVar12 | local_c4) * 4) >>
                        0xd) + 1;
                local_7c = (uint *)(&DAT_0047d308 + (uVar12 | local_c4) * 4);
                if (0xff < uVar9) {
                  uVar9 = 0xff;
                }
                DAT_00481c20 = (uint *)((int)DAT_00481c20 + (uVar9 - bVar2));
                local_d8[1] = (byte)uVar9;
              }
              uVar12 = 0;
              pbVar13 = local_d8;
              puVar10 = (uint *)0x0;
              do {
                DAT_00481c24 = puVar10;
                if (*(char *)((int)&local_ec + uVar12) != '\0') {
                  if (pbVar13[1] == 0) {
                    uVar12 = 8;
                    break;
                  }
                  DAT_00481c24 = (uint *)((int)puVar10 + (uint)pbVar13[1]);
                  local_64 = DAT_00481c24;
                  if (pbVar13[9] == local_28) {
                    local_50 = 0;
                    DAT_00481c24 = puVar10;
                    break;
                  }
                  (&DAT_00483312)[CONCAT11(local_28,DAT_00483940) & 0xff] = pbVar13[9];
                  DAT_00483940 = DAT_00483940 + 1;
                }
                uVar12 = uVar12 + 1;
                pbVar13 = pbVar13 + 1;
                puVar10 = DAT_00481c24;
              } while (uVar12 < 8);
              DAT_00483949 = (byte)uVar12;
              DAT_00481c28 = local_64;
              if (DAT_00483949 == 8) {
                DAT_00481c28 = DAT_00481c20;
              }
              uVar12 = (int)DAT_00481c24 * (DAT_0048935c / (uint)DAT_00481c20);
              puVar10 = (uint *)(uVar12 + (int)DAT_00489354);
              iVar3 = DAT_00489364 + (uint)CARRY4(uVar12,(uint)DAT_00489354);
              iVar14 = DAT_00489350;
              for (uVar12 = (DAT_0048935c / (uint)DAT_00481c20) *
                            ((int)DAT_00481c28 - (int)DAT_00481c24); uVar12 < 0x1000000;
                  uVar12 = uVar12 << 8) {
                if ((iVar3 != 0) || (puVar10 < (uint *)0xff000000)) {
                  codec_write_byte();
                  puVar10 = extraout_ECX_06;
                  for (; iVar14 != 0; iVar14 = iVar14 + -1) {
                    codec_write_byte();
                    puVar10 = extraout_ECX_07;
                  }
                  iVar14 = -1;
                  DAT_00489360 = (uint)puVar10 >> 0x18;
                }
                iVar14 = iVar14 + 1;
                puVar10 = (uint *)((int)puVar10 << 8);
                iVar3 = 0;
              }
              DAT_00489350 = iVar14;
              DAT_00489354 = puVar10;
              DAT_0048935c = uVar12;
              DAT_00489364 = iVar3;
              if (local_7c != (uint *)0x0) {
                local_d8[1] = (byte)local_80;
                if (DAT_00483949 == 0) {
                  *local_7c = *local_7c + (0x2000 - *local_7c >> 6);
                }
                else {
                  *local_7c = *local_7c - (*local_7c >> 6);
                }
              }
              puVar4 = local_7c;
              if (local_74 != (uint *)0x0) {
                (local_d8 + (int)local_8c)[1] = (byte)local_78;
                puVar4 = local_8c;
                if ((uint *)(uint)DAT_00483949 == local_8c) {
                  *local_74 = *local_74 + (0x2000 - *local_74 >> 6);
                }
                else {
                  *local_74 = *local_74 - (*local_74 >> 6);
                }
              }
              if (local_6c != (uint *)0x0) {
                (local_d8 + (int)local_68)[1] = (byte)local_70;
                puVar4 = local_68;
                if ((uint *)(uint)DAT_00483949 == local_68) {
                  *local_6c = *local_6c + (0x2000 - *local_6c >> 6);
                }
                else {
                  *local_6c = *local_6c - (*local_6c >> 6);
                }
              }
              if ((local_50 == 0) &&
                 (DAT_00481c4c <= (uint *)((uint)local_d8[DAT_00483949 + 1] << 2))) {
                DAT_00483948 = ((uint *)0x10 < DAT_00481c4c) + '\x01';
              }
            }
            if (local_84 != (uint *)0x0) {
              if (local_50 == 0) {
                *local_84 = *local_84 + (0x2000 - *local_84 >> 6);
              }
              else {
                *local_84 = *local_84 - (*local_84 >> 6);
              }
            }
          }
        }
      }
      if (local_54 != '\0') goto LAB_0041f037;
      DAT_00483937 = local_50;
      if (local_50 != 0) {
        local_54 = '\x01';
        bVar15 = true;
        puVar4 = (uint *)CONCAT22((short)((uint)puVar4 >> 0x10),CONCAT11(DAT_00483936,1));
        if (DAT_00483936 == 0) {
          DAT_00483937 = DAT_00483936;
        }
        if (local_90 != (uint *)0x0) {
          DAT_00481c44 = (uint *)((uint)DAT_00481c44 >> 2);
          uVar12 = 0;
          do {
            puVar4 = local_90;
            if (DAT_00483940 <= uVar12) goto LAB_004205f8;
            pbVar13 = &DAT_00483312 + uVar12;
            uVar12 = uVar12 + 1;
          } while (*pbVar13 != *(byte *)((int)local_90 + 2));
          bVar15 = false;
          if ((3 < (byte)*local_90) ||
             ((uint)(byte)*local_90 < (uint)((int)(uint)*(byte *)((int)local_90 + 1) >> 6))) {
            DAT_00483937 = 0;
            puVar4 = (uint *)((uint)local_90 & 0xffffff00);
          }
LAB_004205f8:
          if (bVar15) {
            puVar4 = (uint *)CONCAT22((short)((uint)puVar4 >> 0x10),CONCAT11(local_40,(char)puVar4))
            ;
            DAT_0048393d = local_3c;
            if (local_40 == '\0') {
              if (DAT_004826f0 == (byte *)0x0) {
                local_e0 = (uint *)(uint)(byte)*local_90;
                bVar2 = *(byte *)((int)local_90 + 1);
              }
              else {
                local_e0 = (uint *)(uint)*DAT_004826f0;
                bVar2 = DAT_004826f0[1];
              }
              local_dc = (uint)bVar2 +
                         *(int *)(&DAT_0043e070 +
                                 ((int)(uint)*(byte *)((int)local_90 + 3) >> 3 & 0xfU) * 4);
              (&local_e0)[*(byte *)((int)local_90 + 2) == local_1c] =
                   (uint *)((int)(&local_e0)[*(byte *)((int)local_90 + 2) == local_1c] + local_d0);
              (&local_e0)[*(byte *)((int)local_90 + 2) == local_44] =
                   (uint *)((int)(&local_e0)[*(byte *)((int)local_90 + 2) == local_44] + local_cc);
              (&local_e0)[*(byte *)((int)local_90 + 2) == local_58] =
                   (uint *)((int)(&local_e0)[*(byte *)((int)local_90 + 2) == local_58] + local_c8);
              DAT_00481c20 = (uint *)((int)local_e0 + local_dc);
              if (local_28 == *(byte *)((int)local_90 + 2)) {
                if (DAT_0048393c != '\0') {
                  *DAT_00481c30 = *DAT_00481c30 + DAT_00481c58;
                  *DAT_00481c2c = *DAT_00481c2c + DAT_00481c58;
                  DAT_00481c58 = DAT_00481c58 * 2;
                  if (0xffff < DAT_00481c58) {
                    DAT_00481c58 = 0xffff;
                  }
                }
                DAT_00481c24 = local_e0;
                local_50 = 0;
                DAT_00481c28 = DAT_00481c20;
              }
              else {
                if (DAT_0048393c != '\0') {
                  *DAT_00481c30 = *DAT_00481c30 >> 1;
                  *DAT_00481c2c = *DAT_00481c2c >> 1;
                  DAT_00481c58 = (DAT_00481c58 >> 1) + 0xff;
                }
                DAT_00481c28 = local_e0;
                (&DAT_00483312)[DAT_00483940] = *(byte *)((int)local_90 + 2);
                DAT_00483940 = DAT_00483940 + 1;
                DAT_00481c24 = (uint *)0x0;
              }
              uVar12 = (int)DAT_00481c24 * (DAT_0048935c / (uint)DAT_00481c20);
              puVar4 = (uint *)(uVar12 + (int)DAT_00489354);
              iVar3 = DAT_00489364 + (uint)CARRY4(uVar12,(uint)DAT_00489354);
              iVar14 = DAT_00489350;
              for (uVar12 = (DAT_0048935c / (uint)DAT_00481c20) *
                            ((int)DAT_00481c28 - (int)DAT_00481c24); uVar12 < 0x1000000;
                  uVar12 = uVar12 << 8) {
                if ((iVar3 != 0) || (puVar4 < (uint *)0xff000000)) {
                  codec_write_byte();
                  puVar4 = extraout_ECX_08;
                  for (; iVar14 != 0; iVar14 = iVar14 + -1) {
                    codec_write_byte();
                    puVar4 = extraout_ECX_09;
                  }
                  iVar14 = -1;
                  DAT_00489360 = (uint)puVar4 >> 0x18;
                }
                iVar14 = iVar14 + 1;
                puVar4 = (uint *)((int)puVar4 << 8);
                iVar3 = 0;
              }
              DAT_00489350 = iVar14;
              DAT_00489354 = puVar4;
              DAT_0048935c = uVar12;
              DAT_00489364 = iVar3;
            }
          }
        }
      }
      if ((local_50 == 0) || (local_30 == '\0')) goto LAB_0041f037;
    } while( true );
  }
  if (*(byte *)(DAT_00483947 + 1 + (int)puVar11) < 7) {
    ppm_update_secondary_record_light();
    puVar4 = extraout_ECX_17;
  }
LAB_004209a2:
  ppm_update_primary_record(puVar4);
  uVar12 = extraout_ECX_12;
  if (DAT_00483941 != '\0') {
    ppm_update_secondary_record_heavy(extraout_ECX_12);
    uVar12 = extraout_ECX_13;
  }
  if (DAT_00483937 != 0) {
    ppm_update_window_predictors();
    uVar12 = extraout_ECX_14;
  }
  if (local_3c != '\0') {
    DAT_00483940 = 0;
    ppm_update_context_cost_average(uVar12,DAT_00483934 + 0x304);
    if (DAT_00483943 != '\0') {
      DAT_00481bfc = DAT_00481bfc + DAT_00481c0c;
    }
    DAT_00481bf8 = (DAT_00481bf8 * 0x1f >> 5) + DAT_00481bfc;
    uVar12 = extraout_ECX_18;
  }
  while (DAT_00483945 = DAT_00483945 - 1, DAT_00483945 != 0xff) {
    DAT_00481c34 = *(undefined4 *)(&DAT_00469b28 + (uint)DAT_00483945 * 4);
    iVar3 = *(int *)(&DAT_00469b38 + (uint)DAT_00483945 * 4);
    if (iVar3 == 0x200) {
      ppm_update_fallback_fenwick(0x200,0x200);
      uVar12 = extraout_ECX_15;
    }
    else {
      ppm_update_literal_context(iVar3,iVar3);
      uVar12 = extraout_ECX_19;
    }
  }
  if (local_38 != '\0') {
    uVar12 = CONCAT22((short)(uVar12 >> 0x10),CONCAT11(local_28,(char)uVar12));
    if (local_28 == (&DAT_0048362a)[local_d4]) {
      if ((byte)(&DAT_00483329)[local_d4] < 0xf) {
        (&DAT_00483329)[local_d4] = (&DAT_00483329)[local_d4] + 1;
      }
    }
    else {
      (&DAT_0048362a)[local_d4] = local_28;
      (&DAT_00483329)[local_d4] = 0;
    }
  }
  ppm_advance_symbol_state(uVar12,'\x01');
  DAT_004826ac = DAT_004826ac + (&DAT_0046b608)[DAT_004826b4 & 0xff];
  DAT_004826b4 = DAT_004826b4 + 1 & DAT_004826bc;
  ppm_transform_and_prefetch_symbol(extraout_ECX_20,DAT_004826b4);
  return;
}
