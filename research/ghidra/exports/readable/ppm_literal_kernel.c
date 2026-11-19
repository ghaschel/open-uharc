/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0041c550 | FUN_0041c550 | verified
 * Choose an adaptive literal-model path and record its cost/update obligations.
 */
// [UHARC function map]
// Original: FUN_0041c550 @ 0041c550
// Responsibility: Choose an adaptive literal-model path and record its cost/update obligations.
// Module: ppm_literal_kernel
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:22733: Uses 0x6d4250/0x91adc0/0xfeff00
// age thresholds, kernel 0x41c870, alternate context 0x302+flag or uniform 256-way fallback; saves
// update records and age ring. Matches ppm_c550_decode with ppm_c550_post.
// [/UHARC function map]

undefined4 __fastcall ppm_decode_adaptive_literal(undefined4 param_1,int param_2)

{
  bool bVar1;
  undefined4 in_EAX;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  uint uVar5;
  bool bVar6;
  undefined8 uVar7;
  int local_24;
  byte local_20;
  
  bVar6 = param_2 == 0x301;
  DAT_00481bf4 = DAT_00481bf4 + 1 & 0xff;
  DAT_00481bec = 0;
  DAT_00481be8 = DAT_00481be8 - (&DAT_0046a748)[DAT_00481bf4];
  bVar1 = true;
  DAT_00481c34 = param_2;
  if ((DAT_00481be8 < 0x6d4250) || (0xfeff00 < DAT_00481be8)) {
    uVar7 = ppm_decode_context_kernel(DAT_00481be8,(&DAT_0046a748)[DAT_00481bf4]);
    local_20 = (byte)uVar7;
    if (DAT_00483943 != '\0') {
      DAT_00481c0c = DAT_00481c0c + DAT_00481bec;
    }
  }
  else if (DAT_00481be8 < 0x91adc0) {
    uVar2 = CONCAT11(1,bVar6) & 0xff;
    iVar3 = uVar2 * 4;
    if (*(uint *)(&DAT_0046ab48 + iVar3) < (uint)(&DAT_0046b350)[uVar2]) {
      DAT_00481c34 = uVar2 + 0x302;
      uVar7 = ppm_decode_context_kernel(DAT_00481be8,iVar3);
      local_24 = DAT_00481bec;
      local_20 = (byte)uVar7;
      DAT_00481bec = 0;
      DAT_00481c34 = param_2;
      ppm_accumulate_context_cost(local_24,local_20);
      iVar3 = extraout_ECX_01;
    }
    else {
      uVar7 = ppm_decode_context_kernel(DAT_00481be8,iVar3);
      iVar3 = DAT_00481bec;
      local_20 = (byte)uVar7;
      DAT_00481bec = 0;
      DAT_00481c34 = uVar2 + 0x302;
      ppm_accumulate_context_cost(iVar3,local_20);
      local_24 = DAT_00481bec;
      iVar3 = extraout_ECX_00;
      DAT_00481bec = extraout_ECX_00;
    }
    if (DAT_00483943 != '\0') {
      DAT_00481c0c = DAT_00481c0c + iVar3;
    }
    uVar4 = (uint)DAT_00483945;
    uVar5 = (uint)bVar6;
    *(undefined4 *)(&DAT_00469b38 + uVar4 * 4) = 0x200;
    (&DAT_004803d8)[uVar4] = local_20;
    uVar2 = DAT_00481bf4;
    *(uint *)(&DAT_00469b28 + uVar4 * 4) = uVar5 + 0x302;
    (&DAT_0046a748)[uVar2] = iVar3;
    DAT_00481be8 = DAT_00481be8 + iVar3;
    DAT_00483945 = DAT_00483945 + 1;
    *(uint *)(&DAT_0046ab48 + uVar5 * 4) =
         ((uint)(*(int *)(&DAT_0046ab48 + uVar5 * 4) * 0x1f) >> 5) + local_24;
    bVar1 = false;
  }
  else {
    DAT_00481c20 = 0x100;
    DAT_0048935c = DAT_0048935c / 0x100;
    uVar2 = DAT_00489358 / DAT_0048935c;
    local_20 = (byte)uVar2;
    DAT_00481c24 = uVar2 & 0xff;
    DAT_00481c28 = (uVar2 & 0xff) + 1;
    uVar4 = DAT_00489358 - DAT_00481c24 * DAT_0048935c;
    uVar2 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
    while (uVar2 < 0x1000000) {
      uVar7 = codec_read_byte(uVar4,uVar2);
      uVar4 = extraout_ECX << 8 | (uint)uVar7 & 0xff;
      uVar2 = (int)((ulonglong)uVar7 >> 0x20) << 8;
    }
    if (DAT_00483943 != '\0') {
      DAT_00481c0c = DAT_00481c0c + 0x9240;
    }
    DAT_00489358 = uVar4;
    DAT_0048935c = uVar2;
    ppm_accumulate_context_cost(uVar4,local_20);
  }
  uVar2 = (uint)DAT_00483945;
  *(int *)(&DAT_00469b28 + uVar2 * 4) = param_2;
  (&DAT_004803d8)[uVar2] = local_20;
  *(undefined4 *)(&DAT_00469b38 + uVar2 * 4) = in_EAX;
  iVar3 = DAT_00481bec;
  DAT_00483945 = DAT_00483945 + 1;
  if (bVar1) {
    (&DAT_0046a748)[DAT_00481bf4] = DAT_00481bec;
    DAT_00481be8 = DAT_00481be8 + iVar3;
    *(uint *)(&DAT_0046ab48 + (uint)bVar6 * 4) =
         ((uint)(*(int *)(&DAT_0046ab48 + (uint)bVar6 * 4) * 0x1f) >> 5) + DAT_00481bec;
  }
  iVar3 = ((uint)((&DAT_0046b350)[bVar6] * 0x1f) >> 5) + DAT_00481bec;
  (&DAT_0046b350)[bVar6] = iVar3;
  return CONCAT31((int3)((uint)iVar3 >> 8),local_20);
}

/* 0041c870 | FUN_0041c870 | verified
 * Decode a literal with exclusion, escape, secondary estimation and Fenwick lookup.
 */
// [UHARC function map]
// Original: FUN_0041c870 @ 0041c870
// Responsibility: Decode a literal with exclusion, escape, secondary estimation and Fenwick lookup.
// Module: ppm_literal_kernel
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:22843: Subtracts excluded symbols from
// 0x43a260 frequencies, uses work context 0x481c34 and SSE probabilities, normalizes range through
// 0x426d00. Matches ppm_kernel_decode in ppm_kernel.c.
// [/UHARC function map]

undefined8 __fastcall ppm_decode_context_kernel(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  ushort uVar2;
  byte bVar3;
  uint in_EAX;
  uint uVar4;
  int iVar5;
  uint uVar6;
  short *psVar7;
  int extraout_ECX;
  int extraout_ECX_00;
  uint extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int iVar8;
  int iVar9;
  short *psVar10;
  ushort *puVar11;
  ushort *puVar12;
  uint *puVar13;
  short *psVar14;
  ushort uVar15;
  uint uVar16;
  undefined8 uVar17;
  undefined4 uStack_1d0;
  char acStack_1cc [252];
  uint auStack_d0 [23];
  short asStack_72 [25];
  ushort *local_40;
  uint local_3c;
  int local_38;
  short *local_34;
  uint *local_30;
  uint local_2c;
  uint local_28;
  uint local_24;
  uint local_20;
  byte local_1c;
  
  uVar4 = (uint)DAT_00483940;
  local_30 = (uint *)0x0;
  local_3c = uVar4;
  puVar11 = (ushort *)(DAT_0043a25c + in_EAX * 0x200);
  local_24 = CONCAT22((short)((uint)param_1 >> 0x10),*puVar11);
  if ((uint)*(ushort *)(DAT_0043a268 + in_EAX * 2) * (&DAT_00480fe0)[in_EAX] < (uint)*puVar11) {
    local_38 = DAT_0043a260 + in_EAX * 0x200;
    uVar16 = 0;
    if (uVar4 != 0) {
      do {
        local_24 = CONCAT22((short)(local_24 >> 0x10),
                            (short)local_24 -
                            *(short *)((uint)(byte)(&DAT_00483312)[uVar16] * 2 + local_38));
        uVar16 = uVar16 + 1;
      } while (uVar16 < uVar4);
    }
    uVar16 = 0x200 >> (DAT_00483936 & 0x1f);
    if (in_EAX < uVar16) {
      local_1c = (&DAT_0048362a)[in_EAX];
      uVar16 = 0;
      if (uVar4 != 0) {
        do {
          if ((&DAT_00483312)[uVar16] == local_1c) break;
          uVar16 = uVar16 + 1;
        } while (uVar16 < uVar4);
      }
      if (uVar16 == uVar4) {
        uVar16 = (uint)*(ushort *)(CONCAT31((int3)(uVar16 >> 8),local_1c) * 2 + local_38);
        local_2c = ((*(int *)(&DAT_0043e030 + (uint)(byte)(&DAT_00483329)[in_EAX] * 4) + uVar16) *
                   0x10) / (*(int *)(&DAT_0043e030 + (uint)(byte)(&DAT_00483329)[in_EAX] * 4) +
                           (uint)*(ushort *)(DAT_0043a268 + in_EAX * 2) + (local_24 & 0xffff));
        if (uVar16 < 0x601) {
          if (uVar16 < 0x101) {
            if (uVar16 < 0x41) {
              uVar6 = 0x10;
            }
            else {
              uVar6 = 0x20;
            }
          }
          else {
            uVar6 = 0x30;
          }
          local_2c = local_2c | uVar6;
        }
        if ((in_EAX & 0xc0) == 0xc0) {
          local_2c = local_2c | 0x40;
        }
        if ((local_1c & 0xc0) == 0xc0) {
          local_2c = local_2c | 0x80 << (local_1c == 0xff);
        }
        if (DAT_00483936 == 0) {
          if ((&DAT_0043df2e)[local_1c] != '\0') goto LAB_0041cd99;
        }
        else if ((uint)(DAT_004826b4 - *(int *)(&DAT_0046ab50 + (uint)local_1c * 4)) < 0x41) {
LAB_0041cd99:
          local_2c = local_2c | 0x200;
        }
        if (DAT_004803c0 == *(int *)(&DAT_0047cf08 + (uint)local_1c * 4)) {
          local_2c = local_2c | 0x400;
        }
        DAT_0048935c = DAT_0048935c / 0x2000;
        puVar13 = (uint *)(&DAT_0047ae88 + local_2c * 4);
        local_2c = (uint)((DAT_00489358 / DAT_0048935c & 0xffff) < *puVar13);
        if (local_2c == 0) {
          (&DAT_00483312)[uVar4] = local_1c;
          local_3c = uVar4 + 1;
          local_24 = local_24 - uVar16;
          DAT_00481c24 = *puVar13;
          DAT_00481c28 = 0x2000;
        }
        else {
          DAT_00481c28 = *puVar13;
          DAT_00481c24 = 0;
        }
        DAT_00481bec = DAT_00481bec +
                       (uint)(ushort)(&DAT_0043f154)[(DAT_00481c28 - DAT_00481c24) * 2];
        uVar16 = DAT_00489358 - DAT_00481c24 * DAT_0048935c;
        uVar4 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
        while (uVar4 < 0x1000000) {
          uStack_1d0 = 0x41ce6f;
          uVar17 = codec_read_byte(uVar16,uVar4);
          uVar16 = extraout_ECX_00 << 8 | (uint)uVar17 & 0xff;
          uVar4 = (int)((ulonglong)uVar17 >> 0x20) << 8;
        }
        DAT_00489358 = uVar16;
        DAT_0048935c = uVar4;
        if (local_2c != 0) {
          uVar4 = 0x2000 - *puVar13;
          *puVar13 = *puVar13 + (uVar4 >> 6);
          return CONCAT44(param_2,CONCAT31((uint3)(uVar4 >> 0xe),local_1c));
        }
        uVar16 = *puVar13 >> 6;
        *puVar13 = *puVar13 - uVar16;
        local_2c = 0;
      }
    }
    uVar15 = (ushort)local_24;
    if (uVar15 != 0) {
      if ((in_EAX < 0x200) && (uVar15 < 0x2000)) {
        uVar2 = *(ushort *)(in_EAX * 2 + DAT_0043a268);
        local_30 = &DAT_00478a08 +
                   (int)(((ulonglong)uVar2 << 5) /
                        (ulonglong)(longlong)(int)((local_24 & 0xffff) + (uint)uVar2));
        DAT_00481c20 = (int)(((ulonglong)uVar15 << 0xd) /
                            (ulonglong)
                            (uint)(&DAT_00478a08)
                                  [(int)(((ulonglong)uVar2 << 5) /
                                        (ulonglong)
                                        (longlong)(int)((local_24 & 0xffff) + (uint)uVar2))]) + 1;
        if (0x3fff < DAT_00481c20) {
          DAT_00481c20 = 0x3fff;
        }
      }
      else {
        DAT_00481c20 = (local_24 & 0xffff) + (uint)*(ushort *)(DAT_0043a268 + in_EAX * 2);
      }
      DAT_0048935c = DAT_0048935c / DAT_00481c20;
      local_20 = DAT_00489358 / DAT_0048935c;
      if (uVar15 <= (ushort)(DAT_00489358 / DAT_0048935c)) {
        uStack_1d0 = 0x41d0a8;
        crt_memset(local_3c,0);
        uVar4 = extraout_ECX_01;
        while (uVar4 != 0) {
          uVar4 = local_3c - 1;
          pbVar1 = &DAT_00483311 + local_3c;
          local_3c = uVar4;
          acStack_1cc[*pbVar1] = '\x01';
        }
        DAT_00481c24 = local_24 & 0xffff;
        DAT_00481bec = DAT_00481bec +
                       (uint)(ushort)(&DAT_0043f154)
                                     [((DAT_00481c20 - DAT_00481c24) * 0x4000) / DAT_00481c20];
        uVar16 = DAT_00489358 - DAT_00481c24 * DAT_0048935c;
        uVar4 = (DAT_00481c20 - DAT_00481c24) * DAT_0048935c;
        DAT_00481c28 = DAT_00481c20;
        while (uVar4 < 0x1000000) {
          uStack_1d0 = 0x41d146;
          uVar17 = codec_read_byte(uVar16,uVar4);
          uVar16 = extraout_ECX_02 << 8 | (uint)uVar17 & 0xff;
          uVar4 = (int)((ulonglong)uVar17 >> 0x20) << 8;
        }
        local_34 = (short *)(in_EAX * 0x200 + DAT_0043a260);
        uVar15 = 0;
        psVar14 = (short *)(DAT_0043a260 + DAT_00481c34 * 0x200);
        uVar6 = 0;
        psVar7 = local_34;
        psVar10 = psVar14;
        do {
          if ((*psVar7 != 0) || (acStack_1cc[uVar6] != '\0')) {
            uVar15 = uVar15 + *psVar10;
          }
          psVar7 = psVar7 + 1;
          uVar6 = uVar6 + 1;
          psVar10 = psVar10 + 1;
        } while (uVar6 < 0x100);
        DAT_00481c20 = (uint)*(ushort *)(DAT_0043a25c + DAT_00481c34 * 0x200) - (uint)uVar15;
        DAT_0048935c = uVar4 / DAT_00481c20;
        uVar15 = 0;
        psVar7 = local_34 + 0x100;
        iVar5 = 0x100;
        do {
          iVar8 = iVar5 + -1;
          psVar10 = psVar7 + -1;
          psVar7 = psVar7 + -1;
          if ((*psVar10 == 0) && (acStack_1cc[iVar5 + -1] == '\0')) {
            uVar15 = uVar15 + psVar14[iVar8];
          }
          iVar5 = iVar8;
        } while (uVar15 <= (ushort)(uVar16 / DAT_0048935c));
        DAT_00481c28 = (uint)uVar15;
        DAT_00481c24 = (uint)uVar15 - (uint)(ushort)psVar14[iVar8];
        DAT_00481bec = DAT_00481bec +
                       (uint)(ushort)(&DAT_0043f154)
                                     [((DAT_00481c28 - DAT_00481c24) * 0x4000) / DAT_00481c20];
        uVar6 = uVar16 - DAT_00481c24 * DAT_0048935c;
        uVar4 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
        DAT_00489358 = uVar16;
        while (uVar4 < 0x1000000) {
          uStack_1d0 = 0x41d29c;
          uVar17 = codec_read_byte(uVar6,uVar4);
          uVar6 = extraout_ECX_03 << 8 | (uint)uVar17 & 0xff;
          uVar4 = (int)((ulonglong)uVar17 >> 0x20) << 8;
        }
        uVar16 = 0;
        DAT_00489358 = uVar6;
        DAT_0048935c = uVar4;
        if (local_30 != (uint *)0x0) {
          uVar16 = *local_30 >> 6;
          *local_30 = *local_30 - uVar16;
        }
        return CONCAT44(param_2,CONCAT31((int3)(uVar16 >> 8),(char)iVar8));
      }
      goto LAB_0041c95f;
    }
    puVar11 = (ushort *)(DAT_0043a25c + DAT_00481c34 * 0x200);
    local_24 = CONCAT22((short)(uVar16 >> 0x10),*puVar11);
    local_38 = DAT_0043a260 + DAT_00481c34 * 0x200;
    for (uVar4 = local_3c; uVar4 != 0; uVar4 = uVar4 - 1) {
      local_24 = CONCAT22((short)(local_24 >> 0x10),
                          (short)local_24 -
                          *(short *)((uint)(byte)(&DAT_00483311)[uVar4] * 2 + local_38));
    }
  }
  else {
    puVar11 = (ushort *)(DAT_0043a25c + DAT_00481c34 * 0x200);
    local_24 = CONCAT22((short)((uint)DAT_0043a25c >> 0x10),*puVar11);
    local_38 = DAT_0043a260 + DAT_00481c34 * 0x200;
    for (; uVar4 != 0; uVar4 = uVar4 - 1) {
      local_24 = CONCAT22((short)(local_24 >> 0x10),
                          (short)local_24 -
                          *(short *)((uint)(byte)(&DAT_00483311)[uVar4] * 2 + local_38));
    }
  }
  DAT_00481c20 = local_24 & 0xffff;
  DAT_0048935c = DAT_0048935c / DAT_00481c20;
  local_20 = DAT_00489358 / DAT_0048935c;
LAB_0041c95f:
  iVar5 = local_38;
  if (local_3c == 0) {
    bVar3 = 0x80;
    local_24 = local_24 - local_20;
    uVar4 = DAT_0048935c;
    puVar12 = puVar11;
    do {
      uVar15 = puVar12[bVar3];
      uVar4 = CONCAT22((short)(uVar4 >> 0x10),uVar15);
      if (uVar15 < (ushort)local_24) {
        uVar4 = local_24 - uVar4;
        puVar12 = puVar12 + bVar3;
        local_24 = uVar4;
      }
      bVar3 = bVar3 >> 1;
    } while (bVar3 != 0);
    iVar5 = (int)puVar12 - (int)puVar11;
    local_24 = local_24 + local_20;
  }
  else {
    uVar4 = local_3c;
    iVar8 = local_3c * 2;
    iVar9 = local_3c * 4;
    do {
      bVar3 = (&DAT_00483311)[uVar4];
      uVar4 = uVar4 - 1;
      *(ushort **)((int)auStack_d0 + iVar9) = puVar11 + bVar3;
      *(undefined2 *)((int)asStack_72 + iVar8) = *(undefined2 *)((uint)bVar3 * 2 + iVar5);
      iVar8 = iVar8 + -2;
      iVar9 = iVar9 + -4;
    } while (uVar4 != 0);
    local_40 = puVar11;
    local_28 = 0x80;
    local_24 = local_24 - local_20;
    do {
      uVar16 = 0;
      uVar4 = 0;
      puVar12 = puVar11 + local_28;
      if (local_3c != 0) {
        iVar8 = 0;
        iVar5 = 0;
        do {
          if (*(ushort **)((int)auStack_d0 + iVar8 + 4) < puVar12) {
            uVar16 = (uint)(ushort)((short)uVar16 + *(short *)((int)asStack_72 + iVar5 + 2));
          }
          iVar8 = iVar8 + 4;
          uVar4 = uVar4 + 1;
          iVar5 = iVar5 + 2;
        } while (uVar4 < local_3c);
      }
      if ((uint)*puVar12 < uVar16 + (local_24 & 0xffff)) {
        uVar4 = 0;
        if (local_3c != 0) {
          iVar8 = local_3c << 2;
          iVar5 = local_3c * 2;
          do {
            uVar6 = uVar4;
            iVar9 = iVar5;
            if ((ushort *)auStack_d0[uVar4 + 1] < puVar12) {
              iVar9 = iVar5 + -2;
              local_3c = local_3c - 1;
              uVar6 = uVar4 - 1;
              auStack_d0[uVar4 + 1] = *(uint *)((int)auStack_d0 + iVar8);
              iVar8 = iVar8 + -4;
              asStack_72[uVar4 + 1] = *(short *)((int)asStack_72 + iVar5);
            }
            uVar4 = uVar6 + 1;
            iVar5 = iVar9;
          } while (uVar4 < local_3c);
        }
        local_24 = local_24 - (CONCAT22((short)(uVar4 >> 0x10),*puVar12) - uVar16);
        puVar11 = puVar12;
      }
      local_28 = local_28 >> 1;
    } while (local_28 != 0);
    iVar5 = (int)puVar11 - (int)local_40;
    local_24 = local_24 + local_20;
  }
  local_3c = iVar5 >> 1;
  DAT_00481c28 = local_24 & 0xffff;
  DAT_00481c24 = (local_24 & 0xffff) - (uint)*(ushort *)(local_3c * 2 + local_38);
  DAT_00481bec = DAT_00481bec +
                 (uint)(ushort)(&DAT_0043f154)
                               [((DAT_00481c28 - DAT_00481c24) * 0x4000) / DAT_00481c20];
  uVar4 = DAT_00481c24 * DAT_0048935c;
  uVar6 = DAT_00489358 - uVar4;
  uVar16 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
  while (uVar16 < 0x1000000) {
    uStack_1d0 = 0x41cb94;
    uVar17 = codec_read_byte(uVar6,uVar16);
    uVar4 = (uint)uVar17 & 0xff;
    uVar6 = extraout_ECX << 8 | uVar4;
    uVar16 = (int)((ulonglong)uVar17 >> 0x20) << 8;
  }
  DAT_00489358 = uVar6;
  DAT_0048935c = uVar16;
  if (local_30 != (uint *)0x0) {
    uVar4 = 0x2000 - *local_30 >> 6;
    *local_30 = *local_30 + uVar4;
  }
  return CONCAT44(param_2,CONCAT31((int3)(uVar4 >> 8),(undefined1)local_3c));
}

/* 0041d390 | FUN_0041d390 | verified
 * Evaluate a known symbol's context/escape probability cost without range output.
 */
// [UHARC function map]
// Original: FUN_0041d390 @ 0041d390
// Responsibility: Evaluate a known symbol's context/escape probability cost without range output.
// Module: ppm_literal_kernel
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:23207: Replays exclusion and
// secondary-estimator branches, adds 0x43f154 costs to 0x481bec, but does not call byte I/O.
// Matches ppm_d390_update in ppm_d390.c.
// [/UHARC function map]

void __fastcall ppm_accumulate_context_cost(undefined4 param_1,byte param_2)

{
  byte *pbVar1;
  ushort uVar2;
  uint3 uVar3;
  uint in_EAX;
  uint uVar4;
  short *psVar5;
  byte bVar7;
  uint uVar6;
  undefined2 uVar8;
  uint extraout_ECX;
  uint uVar9;
  uint uVar10;
  uint *puVar11;
  char *pcVar12;
  ushort uVar13;
  uint uVar14;
  short *psVar15;
  short *psVar16;
  bool bVar17;
  char acStack_12c [256];
  uint local_2c;
  uint local_28;
  uint local_24;
  short *local_20;
  uint local_1c;
  byte local_18;
  
  uVar8 = (undefined2)((uint)param_1 >> 0x10);
  local_20 = (short *)0x0;
  uVar14 = (uint)DAT_00483940;
  if ((uint)*(ushort *)(in_EAX * 2 + DAT_0043a268) * (&DAT_00480fe0)[in_EAX] <
      (uint)*(ushort *)(in_EAX * 0x200 + DAT_0043a25c)) {
    uVar6 = CONCAT31((int3)((uint)param_1 >> 8),DAT_00483936);
    psVar16 = (short *)(in_EAX * 0x200 + DAT_0043a260);
    uVar13 = 0xffff;
    if (in_EAX < (uint)(0x200 >> (DAT_00483936 & 0x1f))) {
      bVar7 = (&DAT_0048362a)[in_EAX];
      uVar3 = CONCAT21(uVar8,bVar7);
      uVar6 = (uint)uVar3 << 8;
      uVar4 = 0;
      if (uVar14 != 0) {
        do {
          if (bVar7 == (&DAT_00483312)[uVar4]) break;
          uVar4 = uVar4 + 1;
        } while (uVar4 < uVar14);
      }
      if (uVar4 == uVar14) {
        uVar2 = psVar16[uVar3 & 0xff];
        uVar9 = (uint)uVar2;
        uVar13 = *(ushort *)(in_EAX * 0x200 + DAT_0043a25c);
        uVar10 = uVar14;
        while (uVar10 != 0) {
          uVar13 = uVar13 - psVar16[(byte)(&DAT_00483311)[uVar4]];
          uVar4 = uVar4 - 1;
          uVar10 = uVar4;
        }
        local_2c = (uint)*(ushort *)(in_EAX * 2 + DAT_0043a268) + (uint)uVar13 +
                   *(int *)(&DAT_0043e030 + (uint)(byte)(&DAT_00483329)[in_EAX] * 4);
        uVar4 = ((*(int *)(&DAT_0043e030 + (uint)(byte)(&DAT_00483329)[in_EAX] * 4) + uVar9) * 0x10)
                / local_2c;
        if (uVar9 < 0x601) {
          if (uVar9 < 0x101) {
            if (uVar9 < 0x41) {
              uVar10 = 0x10;
            }
            else {
              uVar10 = 0x20;
            }
          }
          else {
            uVar10 = 0x30;
          }
          uVar4 = uVar4 | uVar10;
        }
        if ((in_EAX & 0xc0) == 0xc0) {
          uVar4 = uVar4 | 0x40;
        }
        if ((bVar7 & 0xc0) == 0xc0) {
          uVar6 = CONCAT31(uVar3,bVar7 == 0xff);
          uVar4 = uVar4 | 0x80 << (bVar7 == 0xff);
        }
        local_28 = uVar4 | 0x200;
        bVar7 = (byte)(uVar6 >> 8);
        if (DAT_00483936 == 0) {
          if ((&DAT_0043df2e)[bVar7] != '\0') goto LAB_0041d5ae;
        }
        else if ((uint)(DAT_004826b4 - *(int *)(&DAT_0046ab50 + (uint)bVar7 * 4)) < 0x41) {
LAB_0041d5ae:
          uVar4 = local_28;
        }
        if (DAT_004803c0 == *(int *)(&DAT_0047cf08 + (uint)bVar7 * 4)) {
          uVar4 = uVar4 | 0x400;
        }
        puVar11 = (uint *)(&DAT_0047ae88 + uVar4 * 4);
        bVar17 = bVar7 == param_2;
        if (bVar17) {
          local_24 = *puVar11;
        }
        else {
          (&DAT_00483312)[uVar14] = bVar7;
          uVar13 = uVar13 - uVar2;
          local_24 = 0x2000 - *puVar11;
          uVar14 = uVar14 + 1;
        }
        DAT_00481bec = DAT_00481bec + (uint)(ushort)(&DAT_0043f154)[local_24 * 2];
        if (bVar17) {
          uVar6 = 0x2000 - *puVar11 >> 6;
          uVar4 = *puVar11 + uVar6;
        }
        else {
          uVar6 = *puVar11 >> 6;
          uVar4 = *puVar11 - uVar6;
        }
        *puVar11 = uVar4;
        if (bVar17) {
          return;
        }
      }
    }
    uVar8 = (undefined2)(uVar6 >> 0x10);
    local_1c = in_EAX;
    if (psVar16[param_2] != 0) goto LAB_0041d406;
    if (uVar13 == 0xffff) {
      uVar4 = 0;
      uVar13 = *(ushort *)(DAT_0043a25c + in_EAX * 0x200);
      uVar10 = (uint)uVar13;
      uVar6 = DAT_0043a25c;
      if (uVar14 != 0) {
        do {
          uVar6 = CONCAT22((short)(uVar6 >> 0x10),psVar16[(byte)(&DAT_00483312)[uVar4]]);
          uVar4 = uVar4 + 1;
          uVar10 = uVar10 - uVar6;
          uVar13 = (ushort)uVar10;
        } while (uVar4 < uVar14);
      }
    }
    uVar8 = (undefined2)(uVar6 >> 0x10);
    if (uVar13 != 0) {
      if ((in_EAX < 0x200) && (uVar13 < 0x2000)) {
        uVar6 = (uint)uVar13;
        uVar2 = *(ushort *)(DAT_0043a268 + in_EAX * 2);
        uVar4 = (int)(((ulonglong)uVar13 << 0xd) /
                     (ulonglong)
                     (uint)(&DAT_00478a08)
                           [(int)(((ulonglong)uVar2 << 5) /
                                 (ulonglong)(longlong)(int)(uVar6 + uVar2))]) + 1;
        if (0x3fff < uVar4) {
          uVar4 = 0x3fff;
        }
      }
      else {
        uVar4 = (uint)*(ushort *)(DAT_0043a268 + in_EAX * 2) + (uint)uVar13;
      }
      uVar8 = (undefined2)(uVar6 >> 0x10);
      DAT_00481bec = DAT_00481bec +
                     (uint)(ushort)(&DAT_0043f154)[((uVar4 - uVar13) * 0x4000) / uVar4];
      local_20 = psVar16;
    }
  }
  local_1c = DAT_00481c34;
  psVar16 = (short *)(DAT_00481c34 * 0x200 + DAT_0043a260);
LAB_0041d406:
  uVar6 = CONCAT22(uVar8,*(undefined2 *)(DAT_0043a25c + local_1c * 0x200));
  local_18 = param_2;
  if (local_1c < 0x301) {
    for (; uVar14 != 0; uVar14 = uVar14 - 1) {
      uVar6 = uVar6 - (ushort)psVar16[(byte)(&DAT_00483311)[uVar14]];
    }
    if ((local_1c < 0x200) && ((ushort)uVar6 < 0x2000)) {
      uVar13 = *(ushort *)(DAT_0043a268 + local_1c * 2);
      uVar6 = ((uVar6 & 0xffff) << 0xd) /
              (uint)(&DAT_00478a08)
                    [(int)(((ulonglong)uVar13 << 5) /
                          (ulonglong)(longlong)(int)((uVar6 & 0xffff) + (uint)uVar13))] + 1;
      if (0x3fff < uVar6) {
        uVar6 = 0x3fff;
      }
    }
    else {
      uVar6 = (uVar6 & 0xffff) + (uint)*(ushort *)(DAT_0043a268 + local_1c * 2);
    }
  }
  else if (uVar14 == 0) {
    if (local_20 != (short *)0x0) {
      psVar15 = local_20 + 0x100;
      psVar5 = local_20 + ((int)psVar16 - (int)local_20 >> 1);
      do {
        if (*local_20 != 0) {
          uVar6 = (uint)(ushort)((short)uVar6 - *psVar5);
        }
        local_20 = local_20 + 1;
        psVar5 = psVar5 + 1;
      } while (local_20 < psVar15);
    }
  }
  else if (local_20 == (short *)0x0) {
    do {
      pbVar1 = &DAT_00483311 + uVar14;
      uVar14 = uVar14 - 1;
      uVar6 = uVar6 - (ushort)psVar16[*pbVar1];
    } while (uVar14 != 0);
  }
  else {
    crt_memset(uVar6,0);
    pcVar12 = acStack_12c;
    do {
      pbVar1 = &DAT_00483311 + uVar14;
      uVar14 = uVar14 - 1;
      acStack_12c[*pbVar1] = '\x01';
    } while (uVar14 != 0);
    psVar5 = local_20 + 0x100;
    psVar15 = local_20 + ((int)psVar16 - (int)local_20 >> 1);
    uVar6 = extraout_ECX;
    do {
      while ((*local_20 != 0 || (*pcVar12 != '\0'))) {
        uVar6 = (uint)(ushort)((short)uVar6 - *psVar15);
        psVar15 = psVar15 + 1;
        local_20 = local_20 + 1;
        pcVar12 = pcVar12 + 1;
        if (psVar5 <= local_20) goto LAB_0041d80b;
      }
      psVar15 = psVar15 + 1;
      local_20 = local_20 + 1;
      pcVar12 = pcVar12 + 1;
    } while (local_20 < psVar5);
  }
LAB_0041d80b:
  DAT_00481bec = DAT_00481bec +
                 (uint)(ushort)(&DAT_0043f154)
                               [(int)(((ulonglong)(ushort)psVar16[local_18] << 0xe) /
                                     (ulonglong)(uVar6 & 0xffff))];
  return;
}

/* 0041d940 | FUN_0041d940 | verified
 * Encode a known literal using the PPM context and exclusion hierarchy.
 */
// [UHARC function map]
// Original: FUN_0041d940 @ 0041d940
// Responsibility: Encode a known literal using the PPM context and exclusion hierarchy.
// Module: ppm_literal_kernel
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:23446: Encoder mirror of 0x41c870: same
// frequency banks/exclusion/SSE paths, accumulates cost and emits range low/carry through 0x426e40.
// Matches ppm_kernel_encode.
// [/UHARC function map]

void __fastcall ppm_encode_context_kernel(undefined4 param_1,byte param_2)

{
  byte *pbVar1;
  byte bVar2;
  uint in_EAX;
  short *psVar3;
  ushort uVar4;
  uint uVar5;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  uint extraout_ECX_03;
  uint extraout_ECX_04;
  uint extraout_ECX_05;
  uint uVar6;
  short *psVar7;
  ushort *puVar8;
  uint uVar9;
  uint uVar10;
  char *pcVar11;
  int iVar12;
  int iVar13;
  char acStack_13c [256];
  uint local_3c;
  int local_38;
  uint *local_34;
  uint *local_30;
  short *local_2c;
  uint local_28;
  uint local_24;
  short *local_20;
  uint local_1c;
  byte local_18;
  
  pcVar11 = acStack_13c;
  local_2c = (short *)0x0;
  local_30 = (uint *)0x0;
  uVar10 = (uint)DAT_00483940;
  local_18 = param_2;
  if ((&DAT_00480fe0)[in_EAX] * (uint)*(ushort *)(DAT_0043a268 + in_EAX * 2) <
      (uint)*(ushort *)(DAT_0043a25c + in_EAX * 0x200)) {
    local_1c = 0xffff;
    local_20 = (short *)(DAT_0043a260 + in_EAX * 0x200);
    local_24 = in_EAX;
    if (in_EAX < (uint)(0x200 >> (DAT_00483936 & 0x1f))) {
      bVar2 = (&DAT_0048362a)[in_EAX];
      uVar6 = 0;
      if (uVar10 != 0) {
        do {
          if (bVar2 == (&DAT_00483312)[uVar6]) break;
          uVar6 = uVar6 + 1;
        } while (uVar6 < uVar10);
      }
      if (uVar6 == uVar10) {
        uVar9 = (uint)(ushort)local_20[bVar2];
        local_1c = CONCAT22((short)(in_EAX * 0x200 >> 0x10),
                            *(undefined2 *)(in_EAX * 0x200 + DAT_0043a25c));
        uVar5 = uVar10;
        while (uVar5 != 0) {
          local_1c = CONCAT22((short)(local_1c >> 0x10),
                              (short)local_1c - local_20[(byte)(&DAT_00483311)[uVar6]]);
          uVar6 = uVar6 - 1;
          uVar5 = uVar6;
        }
        local_28 = ((*(int *)(&DAT_0043e030 + (uint)(byte)(&DAT_00483329)[in_EAX] * 4) + uVar9) *
                   0x10) / (*(int *)(&DAT_0043e030 + (uint)(byte)(&DAT_00483329)[in_EAX] * 4) +
                           (uint)*(ushort *)(DAT_0043a268 + in_EAX * 2) + (local_1c & 0xffff));
        if (uVar9 < 0x601) {
          if (uVar9 < 0x101) {
            if (uVar9 < 0x41) {
              uVar6 = 0x10;
            }
            else {
              uVar6 = 0x20;
            }
          }
          else {
            uVar6 = 0x30;
          }
          local_28 = local_28 | uVar6;
        }
        if ((in_EAX & 0xc0) == 0xc0) {
          local_28 = local_28 | 0x40;
        }
        if ((bVar2 & 0xc0) == 0xc0) {
          local_28 = local_28 | 0x80 << (bVar2 == 0xff);
        }
        if (DAT_00483936 == 0) {
          if ((&DAT_0043df2e)[bVar2] != '\0') goto LAB_0041ddd5;
        }
        else if ((uint)(DAT_004826b4 - *(int *)(&DAT_0046ab50 + (uint)bVar2 * 4)) < 0x41) {
LAB_0041ddd5:
          local_28 = local_28 | 0x200;
        }
        if (DAT_004803c0 == *(int *)(&DAT_0047cf08 + (uint)bVar2 * 4)) {
          local_28 = local_28 | 0x400;
        }
        local_34 = (uint *)(&DAT_0047ae88 + local_28 * 4);
        local_28 = (uint)(bVar2 == param_2);
        if (local_28 == 0) {
          (&DAT_00483312)[uVar10] = bVar2;
          uVar10 = uVar10 + 1;
          DAT_00481c24 = *local_34;
          local_1c = local_1c - uVar9;
          DAT_00481c28 = 0x2000;
        }
        else {
          DAT_00481c28 = *local_34;
          DAT_00481c24 = 0;
        }
        DAT_00481c20 = 0x2000;
        DAT_00481bec = DAT_00481bec +
                       (uint)(ushort)(&DAT_0043f154)[(DAT_00481c28 - DAT_00481c24) * 2];
        uVar6 = DAT_00481c24 * (DAT_0048935c / 0x2000);
        uVar5 = uVar6 + DAT_00489354;
        iVar13 = DAT_00489364 + (uint)CARRY4(uVar6,DAT_00489354);
        iVar12 = DAT_00489350;
        for (uVar6 = (DAT_0048935c / 0x2000) * (DAT_00481c28 - DAT_00481c24); uVar6 < 0x1000000;
            uVar6 = uVar6 << 8) {
          if ((iVar13 != 0) || (uVar5 < 0xff000000)) {
            codec_write_byte();
            uVar5 = extraout_ECX_01;
            for (; iVar12 != 0; iVar12 = iVar12 + -1) {
              codec_write_byte();
              uVar5 = extraout_ECX_02;
            }
            iVar12 = -1;
            DAT_00489360 = uVar5 >> 0x18;
          }
          iVar12 = iVar12 + 1;
          uVar5 = uVar5 << 8;
          iVar13 = 0;
        }
        DAT_00489350 = iVar12;
        DAT_00489354 = uVar5;
        DAT_0048935c = uVar6;
        DAT_00489364 = iVar13;
        if (local_28 != 0) {
          *local_34 = *local_34 + (0x2000 - *local_34 >> 6);
          return;
        }
        *local_34 = *local_34 - (*local_34 >> 6);
        local_28 = 0;
      }
    }
    local_3c = (uint)(local_20[local_18] == 0);
    if (local_3c == 0) goto LAB_0041d9c3;
    if ((short)local_1c == -1) {
      local_1c = CONCAT22((short)(local_24 * 0x200 >> 0x10),
                          *(undefined2 *)(DAT_0043a25c + local_24 * 0x200));
      for (uVar6 = uVar10; uVar6 != 0; uVar6 = uVar6 - 1) {
        local_1c = CONCAT22((short)(local_1c >> 0x10),
                            (short)local_1c - local_20[(byte)(&DAT_00483311)[uVar6]]);
      }
    }
    if ((ushort)local_1c != 0) {
      if ((local_24 < 0x200) && ((ushort)local_1c < 0x2000)) {
        uVar4 = *(ushort *)(DAT_0043a268 + local_24 * 2);
        local_30 = &DAT_00478a08 +
                   (int)(((ulonglong)uVar4 << 5) /
                        (ulonglong)(longlong)(int)((local_1c & 0xffff) + (uint)uVar4));
        DAT_00481c20 = ((local_1c & 0xffff) << 0xd) / *local_30 + 1;
        if (0x3fff < DAT_00481c20) {
          DAT_00481c20 = 0x3fff;
        }
      }
      else {
        DAT_00481c20 = (uint)*(ushort *)(DAT_0043a268 + local_24 * 2) + (local_1c & 0xffff);
      }
      DAT_00481c24 = local_1c & 0xffff;
      DAT_00481bec = DAT_00481bec +
                     (uint)(ushort)(&DAT_0043f154)
                                   [((DAT_00481c20 - DAT_00481c24) * 0x4000) / DAT_00481c20];
      uVar6 = DAT_00481c24 * (DAT_0048935c / DAT_00481c20);
      uVar5 = uVar6 + DAT_00489354;
      iVar13 = DAT_00489364 + (uint)CARRY4(uVar6,DAT_00489354);
      DAT_00481c28 = DAT_00481c20;
      iVar12 = DAT_00489350;
      for (uVar6 = (DAT_0048935c / DAT_00481c20) * (DAT_00481c20 - DAT_00481c24); uVar6 < 0x1000000;
          uVar6 = uVar6 << 8) {
        if ((iVar13 != 0) || (uVar5 < 0xff000000)) {
          codec_write_byte();
          uVar5 = extraout_ECX_03;
          for (; iVar12 != 0; iVar12 = iVar12 + -1) {
            codec_write_byte();
            uVar5 = extraout_ECX_04;
          }
          iVar12 = -1;
          DAT_00489360 = uVar5 >> 0x18;
        }
        iVar12 = iVar12 + 1;
        uVar5 = uVar5 << 8;
        iVar13 = 0;
      }
      DAT_00489350 = iVar12;
      DAT_00489354 = uVar5;
      DAT_0048935c = uVar6;
      DAT_00489364 = iVar13;
      local_2c = local_20;
    }
  }
  local_24 = DAT_00481c34;
  local_20 = (short *)(DAT_0043a260 + DAT_00481c34 * 0x200);
LAB_0041d9c3:
  puVar8 = (ushort *)(DAT_0043a25c + local_24 * 0x200);
  uVar4 = *puVar8;
  DAT_00481c20 = (uint)uVar4;
  for (uVar6 = (uint)local_18; uVar6 != 0; uVar6 = uVar6 & uVar6 - 1) {
    uVar4 = uVar4 - puVar8[uVar6];
  }
  uVar6 = 0;
  DAT_00481c28 = (uint)uVar4;
  uVar5 = 0;
  if (local_24 < 0x301) {
    while (uVar10 != 0) {
      pbVar1 = &DAT_00483311 + uVar10;
      uVar10 = uVar10 - 1;
      uVar5 = uVar5 + (ushort)local_20[*pbVar1];
      if (local_18 < *pbVar1) {
        uVar6 = uVar6 + (ushort)local_20[*pbVar1];
      }
    }
    uVar10 = DAT_00481c20 - (uVar5 & 0xffff);
    DAT_00481c28 = DAT_00481c28 - (uVar6 & 0xffff);
    if ((local_24 < 0x200) && (uVar10 < 0x2000)) {
      local_30 = &DAT_00478a08 +
                 (int)(((ulonglong)*(ushort *)(DAT_0043a268 + local_24 * 2) << 5) /
                      (ulonglong)(uVar10 + *(ushort *)(DAT_0043a268 + local_24 * 2)));
      DAT_00481c20 = (uVar10 * 0x2000) / *local_30 + 1;
      if (0x3fff < DAT_00481c20) {
        DAT_00481c20 = 0x3fff;
      }
    }
    else {
      DAT_00481c20 = uVar10 + *(ushort *)(DAT_0043a268 + local_24 * 2);
    }
  }
  else {
    if (uVar10 == 0) {
      if (local_2c != (short *)0x0) {
        iVar13 = (int)local_20 - (int)local_2c >> 1;
        psVar7 = local_2c + iVar13;
        psVar3 = local_2c;
        do {
          if (*psVar3 != 0) {
            uVar5 = (uint)(ushort)((short)uVar5 + *psVar7);
          }
          psVar3 = psVar3 + 1;
          psVar7 = psVar7 + 1;
        } while (psVar3 <= local_2c + local_18);
        if (psVar3 < local_2c + 0x100) {
          puVar8 = (ushort *)(psVar3 + iVar13);
          do {
            if (*psVar3 != 0) {
              uVar5 = uVar5 + *puVar8;
              uVar6 = uVar6 + *puVar8;
            }
            psVar3 = psVar3 + 1;
            puVar8 = puVar8 + 1;
          } while (psVar3 < local_2c + 0x100);
        }
      }
    }
    else if (local_2c == (short *)0x0) {
      do {
        pbVar1 = &DAT_00483311 + uVar10;
        uVar10 = uVar10 - 1;
        uVar5 = uVar5 + (ushort)local_20[*pbVar1];
        if (local_18 < *pbVar1) {
          uVar6 = uVar6 + (ushort)local_20[*pbVar1];
        }
      } while (uVar10 != 0);
    }
    else {
      crt_memset(0,0);
      do {
        pbVar1 = &DAT_00483311 + uVar10;
        uVar10 = uVar10 - 1;
        acStack_13c[*pbVar1] = '\x01';
      } while (uVar10 != 0);
      local_38 = (int)local_20 - (int)local_2c >> 1;
      psVar7 = local_2c + local_38;
      psVar3 = local_2c;
      uVar5 = extraout_ECX_05;
      do {
        if ((*psVar3 != 0) || (*pcVar11 != '\0')) {
          uVar5 = (uint)(ushort)((short)uVar5 + *psVar7);
        }
        psVar7 = psVar7 + 1;
        psVar3 = psVar3 + 1;
        pcVar11 = pcVar11 + 1;
      } while (psVar3 <= local_2c + local_18);
      psVar7 = local_2c + 0x100;
      if (psVar3 < psVar7) {
        puVar8 = (ushort *)(psVar3 + local_38);
        do {
          while ((*psVar3 == 0 && (*pcVar11 == '\0'))) {
            puVar8 = puVar8 + 1;
            psVar3 = psVar3 + 1;
            pcVar11 = pcVar11 + 1;
            if (psVar7 <= psVar3) goto LAB_0041e289;
          }
          uVar5 = uVar5 + *puVar8;
          uVar6 = uVar6 + *puVar8;
          puVar8 = puVar8 + 1;
          psVar3 = psVar3 + 1;
          pcVar11 = pcVar11 + 1;
        } while (psVar3 < psVar7);
      }
    }
LAB_0041e289:
    DAT_00481c20 = DAT_00481c20 - (uVar5 & 0xffff);
    DAT_00481c28 = DAT_00481c28 - (uVar6 & 0xffff);
  }
  DAT_00481c24 = DAT_00481c28 - (ushort)local_20[local_18];
  DAT_00481bec = DAT_00481bec +
                 (uint)(ushort)(&DAT_0043f154)
                               [((DAT_00481c28 - DAT_00481c24) * 0x4000) / DAT_00481c20];
  uVar10 = DAT_00481c24 * (DAT_0048935c / DAT_00481c20);
  uVar6 = uVar10 + DAT_00489354;
  iVar13 = DAT_00489364 + (uint)CARRY4(uVar10,DAT_00489354);
  iVar12 = DAT_00489350;
  for (uVar10 = (DAT_0048935c / DAT_00481c20) * (DAT_00481c28 - DAT_00481c24); uVar10 < 0x1000000;
      uVar10 = uVar10 << 8) {
    if ((iVar13 != 0) || (uVar6 < 0xff000000)) {
      codec_write_byte();
      uVar6 = extraout_ECX;
      for (; iVar12 != 0; iVar12 = iVar12 + -1) {
        codec_write_byte();
        uVar6 = extraout_ECX_00;
      }
      iVar12 = -1;
      DAT_00489360 = uVar6 >> 0x18;
    }
    iVar12 = iVar12 + 1;
    uVar6 = uVar6 << 8;
    iVar13 = 0;
  }
  DAT_00489350 = iVar12;
  DAT_00489354 = uVar6;
  DAT_0048935c = uVar10;
  DAT_00489364 = iVar13;
  if (local_30 != (uint *)0x0) {
    if (local_3c != 0) {
      *local_30 = *local_30 - (*local_30 >> 6);
      return;
    }
    *local_30 = *local_30 + (0x2000 - *local_30 >> 6);
  }
  return;
}

/* 0041e3d0 | FUN_0041e3d0 | verified
 * Encode a literal through adaptive selection and queue its learning obligations.
 */
// [UHARC function map]
// Original: FUN_0041e3d0 @ 0041e3d0
// Responsibility: Encode a literal through adaptive selection and queue its learning obligations.
// Module: ppm_literal_kernel
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:23802: Mirrors decoder 0x41c550 with
// age-ring thresholds; invokes 0x41d940 or uniform path, uses 0x41d390 for alternate costs, queues
// context/symbol updates. Matches ppm_c550_encode plus post handling.
// [/UHARC function map]

void __fastcall ppm_encode_adaptive_literal(undefined4 param_1,int param_2)

{
  bool bVar1;
  int iVar2;
  undefined4 in_EAX;
  uint uVar3;
  uint uVar4;
  uint extraout_ECX;
  uint extraout_ECX_00;
  int extraout_ECX_01;
  undefined4 extraout_ECX_02;
  byte unaff_BL;
  int iVar5;
  int iVar6;
  bool bVar7;
  
  bVar7 = param_2 == 0x301;
  DAT_00481bec = 0;
  DAT_00481bf4 = DAT_00481bf4 + 1 & 0xff;
  bVar1 = true;
  DAT_00481be8 = DAT_00481be8 - (&DAT_0046a748)[DAT_00481bf4];
  DAT_00481c34 = param_2;
  if ((DAT_00481be8 < 0x6d4250) || (0xfeff00 < DAT_00481be8)) {
    ppm_encode_context_kernel(DAT_00481be8,unaff_BL);
    if (DAT_00483943 != '\0') {
      DAT_00481c0c = DAT_00481c0c + DAT_00481bec;
    }
  }
  else if (DAT_00481be8 < 0x91adc0) {
    uVar3 = (uint)bVar7;
    if (*(uint *)(&DAT_0046ab48 + uVar3 * 4) < (uint)(&DAT_0046b350)[uVar3]) {
      ppm_accumulate_context_cost((uint)unaff_BL,unaff_BL);
      iVar6 = DAT_00481bec;
      DAT_00481bec = 0;
      DAT_00481c34 = uVar3 + 0x302;
      ppm_encode_context_kernel(extraout_ECX_02,(byte)extraout_ECX_02);
      iVar5 = DAT_00481bec;
    }
    else {
      ppm_encode_context_kernel(DAT_00481be8,unaff_BL);
      iVar6 = DAT_00481bec;
      DAT_00481bec = 0;
      DAT_00481c34 = uVar3 + 0x302;
      ppm_accumulate_context_cost(iVar6,unaff_BL);
      iVar5 = extraout_ECX_01;
    }
    iVar2 = DAT_00481c34;
    if (DAT_00483943 != '\0') {
      DAT_00481c0c = DAT_00481c0c + iVar5;
    }
    uVar4 = (uint)DAT_00483945;
    DAT_00481be8 = DAT_00481be8 + iVar5;
    (&DAT_004803d8)[uVar4] = unaff_BL;
    uVar3 = DAT_00481bf4;
    *(int *)(&DAT_00469b28 + uVar4 * 4) = iVar2;
    (&DAT_0046a748)[uVar3] = iVar5;
    *(undefined4 *)(&DAT_00469b38 + uVar4 * 4) = 0x200;
    DAT_00483945 = DAT_00483945 + 1;
    bVar1 = false;
    iVar5 = ((uint)(*(int *)(&DAT_0046ab48 + (uint)bVar7 * 4) * 0x1f) >> 5) + DAT_00481bec;
    DAT_00481bec = iVar6;
    *(int *)(&DAT_0046ab48 + (uint)bVar7 * 4) = iVar5;
  }
  else {
    DAT_00481c24 = (uint)unaff_BL;
    DAT_00481c28 = unaff_BL + 1;
    DAT_00481c20 = 0x100;
    uVar3 = DAT_00481c24 * (DAT_0048935c / 0x100);
    uVar4 = uVar3 + DAT_00489354;
    iVar6 = DAT_00489364 + (uint)CARRY4(uVar3,DAT_00489354);
    iVar5 = DAT_00489350;
    for (uVar3 = (DAT_0048935c / 0x100) * (DAT_00481c28 - DAT_00481c24); uVar3 < 0x1000000;
        uVar3 = uVar3 << 8) {
      if ((iVar6 != 0) || (uVar4 < 0xff000000)) {
        codec_write_byte();
        uVar4 = extraout_ECX;
        for (; iVar5 != 0; iVar5 = iVar5 + -1) {
          codec_write_byte();
          uVar4 = extraout_ECX_00;
        }
        iVar5 = -1;
        DAT_00489360 = uVar4 >> 0x18;
      }
      iVar5 = iVar5 + 1;
      uVar4 = uVar4 << 8;
      iVar6 = 0;
    }
    if (DAT_00483943 != '\0') {
      DAT_00481c0c = DAT_00481c0c + 0x9240;
    }
    DAT_00489350 = iVar5;
    DAT_00489354 = uVar4;
    DAT_0048935c = uVar3;
    DAT_00489364 = iVar6;
    ppm_accumulate_context_cost(uVar4,unaff_BL);
  }
  uVar3 = (uint)DAT_00483945;
  *(int *)(&DAT_00469b28 + uVar3 * 4) = param_2;
  *(undefined4 *)(&DAT_00469b38 + uVar3 * 4) = in_EAX;
  (&DAT_004803d8)[uVar3] = unaff_BL;
  DAT_00483945 = DAT_00483945 + 1;
  if (bVar1) {
    DAT_00481be8 = DAT_00481be8 + DAT_00481bec;
    (&DAT_0046a748)[DAT_00481bf4] = DAT_00481bec;
    *(uint *)(&DAT_0046ab48 + (uint)bVar7 * 4) =
         ((uint)(*(int *)(&DAT_0046ab48 + (uint)bVar7 * 4) * 0x1f) >> 5) + DAT_00481bec;
  }
  (&DAT_0046b350)[bVar7] = ((uint)((&DAT_0046b350)[bVar7] * 0x1f) >> 5) + DAT_00481bec;
  return;
}

/* 0041e740 | FUN_0041e740 | verified
 * Measure alternate-context cost, enqueue its update, and adapt two recency estimates.
 */
// [UHARC function map]
// Original: FUN_0041e740 @ 0041e740
// Responsibility: Measure alternate-context cost, enqueue its update, and adapt two recency
// estimates.
// Module: ppm_literal_kernel
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:23916: Zeros 0x481bec, calls 0x41d390,
// appends work/primary context and symbol using 0x483945 index, then updates two recency tables
// with old*31>>5.
// [/UHARC function map]

void __fastcall ppm_queue_context_cost_update(undefined4 param_1,undefined4 param_2)

{
  undefined4 in_EAX;
  int extraout_ECX;
  uint uVar1;
  byte unaff_BL;
  
  DAT_00481bec = 0;
  DAT_00481c34 = param_2;
  ppm_accumulate_context_cost(param_2,unaff_BL);
  uVar1 = (uint)DAT_00483945;
  *(undefined4 *)(&DAT_00469b28 + uVar1 * 4) = DAT_00481c34;
  *(undefined4 *)(&DAT_00469b38 + uVar1 * 4) = in_EAX;
  DAT_00483945 = DAT_00483945 + 1;
  (&DAT_004803d8)[uVar1] = unaff_BL;
  *(uint *)(&DAT_0046ab48 + (uint)(extraout_ECX == 0x301) * 4) =
       DAT_00481bec +
       ((uint)(*(int *)(&DAT_0046ab48 + (uint)(extraout_ECX == 0x301) * 4) * 0x1f) >> 5);
  (&DAT_0046b350)[extraout_ECX == 0x301] =
       DAT_00481bec + ((uint)((&DAT_0046b350)[extraout_ECX == 0x301] * 0x1f) >> 5);
  return;
}

/* 0041e810 | FUN_0041e810 | verified
 * Measure a context's known-symbol cost and update its running average.
 */
// [UHARC function map]
// Original: FUN_0041e810 @ 0041e810
// Responsibility: Measure a context's known-symbol cost and update its running average.
// Module: ppm_literal_kernel
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:23942: Sets work context, zeroes
// 0x481bec, calls 0x41d390 and computes 0x481be4=(old*31>>5)+cost; no bitstream output.
// [/UHARC function map]

void __fastcall ppm_update_context_cost_average(undefined4 param_1,undefined4 param_2)

{
  byte unaff_BL;
  
  DAT_00481bec = 0;
  DAT_00481c34 = param_2;
  ppm_accumulate_context_cost(0,unaff_BL);
  DAT_00481be4 = ((uint)(DAT_00481be4 * 0x1f) >> 5) + DAT_00481bec;
  return;
}
