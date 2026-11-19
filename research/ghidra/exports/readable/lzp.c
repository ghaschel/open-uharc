/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00428620 | FUN_00428620 | verified
 * Allocate and initialize LZP model banks and dictionary for orders 8 through 23.
 */
// [UHARC function map]
// Original: FUN_00428620 @ 00428620
// Responsibility: Allocate and initialize LZP model banks and dictionary for orders 8 through 23.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31794: Rejects outside 8..0x17, derives
// ring size 1<<((order-8)%16+10), allocates hash/ring/frequency banks, seeds ten rank trees and
// clears LZP state. Corresponds to lzp_reset initialization in src/lzp.c; this is not LZ78.
// [/UHARC function map]

undefined8 __fastcall lzp_initialize(undefined4 param_1,int param_2)

{
  int iVar2;
  int iVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined2 extraout_var;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  uint extraout_ECX_08;
  uint uVar3;
  uint uVar4;
  int iVar5;
  undefined4 uVar6;
  uint extraout_EDX;
  undefined4 *puVar7;
  undefined4 *puVar8;
  undefined8 uVar9;
  undefined8 uVar10;
  
  if ((param_2 < 8) || (0x17 < param_2)) {
    return CONCAT44(param_2,1);
  }
  DAT_004891e8 = 0;
  DAT_004891e4 = 0;
  uVar4 = (param_2 + -8) % 0x10 + 10;
  DAT_004891ec = 1 << ((byte)uVar4 & 0x1f);
  DAT_004891e0 = DAT_004891ec + -1;
  DAT_00449088 = DAT_00449088 + 0x205a91;
  uVar9 = crt_malloc(uVar4 & 0xff,uVar4);
  DAT_0043e6dc = (int)uVar9;
  if (DAT_0043e6dc == 0) {
    return CONCAT44((int)((ulonglong)uVar9 >> 0x20),2);
  }
  iVar5 = CONCAT22((short)((ulonglong)uVar9 >> 0x30),DAT_00449088._2_2_) + 4;
  DAT_00449088._2_2_ = (short)iVar5;
  uVar9 = crt_malloc(extraout_ECX,iVar5);
  uVar6 = (undefined4)((ulonglong)uVar9 >> 0x20);
  DAT_0043e6e4 = (int)uVar9;
  if (DAT_0043e6e4 == 0) {
    return CONCAT44(uVar6,2);
  }
  DAT_00449088._2_2_ = DAT_00449088._2_2_ + 1;
  uVar9 = crt_malloc(extraout_ECX_00,uVar6);
  uVar6 = (undefined4)((ulonglong)uVar9 >> 0x20);
  DAT_0043e6e8 = (int)uVar9;
  if (DAT_0043e6e8 == 0) {
    return CONCAT44(uVar6,2);
  }
  iVar5 = CONCAT22(extraout_var,DAT_00449088._2_2_) + 4;
  DAT_00449088 = CONCAT22((short)iVar5,(undefined2)DAT_00449088);
  uVar9 = crt_malloc(iVar5,uVar6);
  uVar6 = (undefined4)((ulonglong)uVar9 >> 0x20);
  DAT_0043e6e0 = (int)uVar9;
  if (DAT_0043e6e0 == 0) {
    return CONCAT44(uVar6,2);
  }
  DAT_00449088 = DAT_00449088 + DAT_004891ec + 0x100;
  uVar9 = crt_malloc(extraout_ECX_01,uVar6);
  uVar6 = (undefined4)((ulonglong)uVar9 >> 0x20);
  DAT_0043e6ec = (int)uVar9;
  if (DAT_0043e6ec == 0) {
    return CONCAT44(uVar6,2);
  }
  DAT_00449088 = DAT_00449088 + 0x27e00;
  uVar9 = crt_malloc(extraout_ECX_02,uVar6);
  uVar6 = (undefined4)((ulonglong)uVar9 >> 0x20);
  DAT_0043e6f0 = (int)uVar9;
  if (DAT_0043e6f0 == 0) {
    return CONCAT44(uVar6,2);
  }
  DAT_00449088 = DAT_00449088 + 0x27e00;
  uVar9 = crt_malloc(extraout_ECX_03,uVar6);
  DAT_0043e6f4 = (int)uVar9;
  if (DAT_0043e6f4 != 0) {
    DAT_00449088 = DAT_00449088 + 0x27c;
    uVar10 = crt_malloc(extraout_ECX_04,DAT_00449088);
    uVar9 = CONCAT44((int)((ulonglong)uVar10 >> 0x20),DAT_0043e6f4);
    DAT_0043e6f8 = (int)uVar10;
    if (DAT_0043e6f8 != 0) {
      crt_memset(extraout_ECX_05,0xff);
      crt_memset(400,0);
      puVar8 = (undefined4 *)&DAT_00489020;
      crt_memset(extraout_ECX_06,0);
      puVar7 = (undefined4 *)&DAT_0043e6fc;
      crt_memset(extraout_ECX_07,0xff);
      iVar5 = 0;
      uVar4 = extraout_ECX_08;
      if (0 < (int)extraout_ECX_08) {
        for (; iVar5 != 0; iVar5 = iVar5 + -1) {
          *(undefined1 *)puVar8 = *(undefined1 *)puVar7;
          puVar7 = (undefined4 *)((int)puVar7 + 1);
          puVar8 = (undefined4 *)((int)puVar8 + 1);
        }
        uVar4 = extraout_ECX_08 & 3;
        for (uVar3 = extraout_ECX_08 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
          *puVar8 = *puVar7;
          puVar7 = puVar7 + 1;
          puVar8 = puVar8 + 1;
        }
      }
      for (; uVar4 != 0; uVar4 = uVar4 - 1) {
        *(undefined1 *)puVar8 = *(undefined1 *)puVar7;
        puVar7 = (undefined4 *)((int)puVar7 + 1);
        puVar8 = (undefined4 *)((int)puVar8 + 1);
      }
      iVar5 = 0x400;
      uVar3 = 0x28000;
      uVar4 = 0;
      do {
        iVar2 = uVar4 << 0xb;
        do {
          iVar1 = iVar2 + 4;
          *(uint *)((int)&DAT_00484020 + iVar2) = uVar3 >> 6;
          *(uint *)((int)&DAT_00484420 + iVar2) = uVar3 >> 6;
          iVar2 = iVar1;
        } while (iVar1 != iVar5);
        iVar5 = iVar5 + 0x800;
        uVar4 = uVar4 + 1;
        uVar3 = uVar3 - 0x1000;
      } while (uVar4 < 10);
      DAT_004891b4 = 0xffffffff;
      DAT_004891d0 = 0;
      DAT_004891dc = 0;
      DAT_004891bc = codec_get_progress_boundaries();
      DAT_004891b0 = 0;
      DAT_004891b8 = 0;
      DAT_004891d8 = 0;
      DAT_004891cc = 0;
      DAT_004891f0 = 0;
      return (ulonglong)extraout_EDX << 0x20;
    }
  }
  DAT_0043e6f4 = (int)uVar9;
  return CONCAT44((int)((ulonglong)uVar9 >> 0x20),2);
}

/* 004288e0 | FUN_004288e0 | verified
 * Release all LZP model, hash and dictionary allocations.
 */
// [UHARC function map]
// Original: FUN_004288e0 @ 004288e0
// Responsibility: Release all LZP model, hash and dictionary allocations.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31939: Eight allocator releases cover
// banks 0x43e6dc..0x43e6f8 and clear their pointers; matching allocated set of 0x428620.
// [/UHARC function map]

void lzp_release(void)

{
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  undefined4 extraout_EDX_05;
  
  crt_free();
  DAT_0043e6f8 = 0;
  crt_free();
  DAT_0043e6f4 = extraout_EDX;
  crt_free();
  DAT_0043e6f0 = extraout_EDX_00;
  crt_free();
  DAT_0043e6ec = extraout_EDX_01;
  crt_free();
  DAT_0043e6e0 = extraout_EDX_02;
  crt_free();
  DAT_0043e6e8 = extraout_EDX_03;
  crt_free();
  DAT_0043e6e4 = extraout_EDX_04;
  crt_free();
  DAT_0043e6dc = extraout_EDX_05;
  return;
}

/* 00428970 | FUN_00428970 | verified
 * Reset LZP literal models and choose the next reset boundary.
 */
// [UHARC function map]
// Original: FUN_00428970 @ 00428970
// Responsibility: Reset LZP literal models and choose the next reset boundary.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31971: Clears model banks, seeds escape
// context at offset 0x27c00 (context 318), fills words through 0x42aa50, rescales binary decision
// records and computes boundary from file-offset list. Matches
// model_init/model_seed_escape/lzp_next_boundary.
// [/UHARC function map]

void __fastcall lzp_reset_block_model(undefined4 param_1)

{
  uint *puVar1;
  short *psVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  uint *puVar6;
  int extraout_ECX;
  uint uVar7;
  int iVar8;
  undefined4 extraout_ECX_00;
  uint *puVar9;
  undefined4 *puVar10;
  undefined4 *puVar11;
  
  crt_memset(param_1,0);
  crt_memset(0x200,0);
  puVar10 = (undefined4 *)&DAT_0043e4c0;
  puVar11 = (undefined4 *)(DAT_0043e6f0 + 0x27c00);
  uVar7 = -(int)puVar11 & 3;
  uVar3 = extraout_ECX - uVar7;
  uVar4 = uVar3;
  if (uVar3 != 0 && (int)uVar7 <= extraout_ECX) {
    for (; uVar7 != 0; uVar7 = uVar7 - 1) {
      *(undefined1 *)puVar11 = *(undefined1 *)puVar10;
      puVar10 = (undefined4 *)((int)puVar10 + 1);
      puVar11 = (undefined4 *)((int)puVar11 + 1);
    }
    uVar4 = uVar3 & 3;
    for (uVar3 = uVar3 >> 2; uVar7 = 0, uVar3 != 0; uVar3 = uVar3 - 1) {
      *puVar11 = *puVar10;
      puVar10 = puVar10 + 1;
      puVar11 = puVar11 + 1;
    }
  }
  for (iVar8 = uVar7 + uVar4; iVar8 != 0; iVar8 = iVar8 + -1) {
    *(undefined1 *)puVar11 = *(undefined1 *)puVar10;
    puVar10 = (undefined4 *)((int)puVar10 + 1);
    puVar11 = (undefined4 *)((int)puVar11 + 1);
  }
  crt_fill_words(0,DAT_0043e6f4 + 0x27c00);
  crt_fill_words(extraout_ECX_00,DAT_0043e6f8);
  iVar8 = 0;
  do {
    psVar2 = (short *)(DAT_0043e6f0 + 0x27c00 + iVar8);
    iVar8 = iVar8 + 2;
    *(short *)(DAT_0043e6f0 + 0x27bfe + iVar8) = *psVar2 << 3;
  } while (iVar8 != 0x200);
  iVar8 = 0;
  do {
    *(short *)((int)&DAT_00489021 + iVar8 + 1) =
         (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar8 + 1) + 7) >> 3);
    iVar5 = iVar8 + 8;
    *(short *)((int)&DAT_00489021 + iVar8 + 3) =
         (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar8 + 3) + 0xf) >> 3);
    iVar8 = iVar5;
  } while (iVar5 != 400);
  if (DAT_004891bc == 0) {
    DAT_004891b0 = DAT_00483fc4;
  }
  else {
    DAT_004891b0._2_2_ = DAT_004891b0._2_2_ + 1;
    if (DAT_00483fc4 < DAT_004891b0) {
      DAT_004891b0 = DAT_00483fc4;
    }
    iVar8 = DAT_004891b8 * 4;
    while( true ) {
      puVar9 = (uint *)(DAT_004891bc + iVar8);
      uVar7 = *puVar9;
      if (DAT_004891b0 <= uVar7) break;
      iVar8 = iVar8 + 4;
      DAT_004891b8 = DAT_004891b8 + 1;
    }
    DAT_004891b0 = uVar7;
    if ((DAT_004891b8 != 0) && (uVar7 < DAT_00483fc4)) {
      uVar7 = uVar7 - puVar9[-1];
      uVar4 = puVar9[1] - *puVar9;
      if (uVar7 < 0x4000) {
        while (uVar4 < uVar7) {
          DAT_004891b8 = DAT_004891b8 + 1;
          DAT_004891b0 = puVar9[1];
          puVar6 = puVar9 + 1;
          if (DAT_00483fc4 <= DAT_004891b0) {
            return;
          }
          puVar1 = puVar9 + 2;
          puVar9 = puVar6;
          uVar7 = uVar4;
          uVar4 = *puVar1 - *puVar6;
        }
      }
    }
  }
  return;
}

/* 00428b20 | FUN_00428b20 | verified
 * Halve a literal context and rebuild its Fenwick tree.
 */
// [UHARC function map]
// Original: FUN_00428b20 @ 00428b20
// Responsibility: Halve a literal context and rebuild its Fenwick tree.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32071: Escape weight becomes
// (weight>>2)+1 for rows below 318; round-halves 256 frequencies, copies them and rebuilds
// cumulative sums. Matches model_rescale_context/model_rebuild_tree.
// [/UHARC function map]

void lzp_rescale_context(void)

{
  int iVar1;
  uint in_EAX;
  uint uVar2;
  uint uVar3;
  short *psVar4;
  uint *puVar5;
  uint *puVar6;
  uint *puVar7;
  int iVar8;
  ushort uVar9;
  uint uVar10;
  uint uVar11;
  int iVar12;
  undefined4 *puVar13;
  undefined4 *puVar14;
  short *psVar15;
  
  iVar12 = DAT_0043e6f8;
  if (in_EAX < 0x13e) {
    uVar9 = *(ushort *)(DAT_0043e6f8 + in_EAX * 2) >> 2;
    *(ushort *)(DAT_0043e6f8 + in_EAX * 2) = uVar9;
    *(ushort *)(iVar12 + in_EAX * 2) = uVar9 + 1;
  }
  iVar12 = 0;
  puVar5 = (uint *)(in_EAX * 0x200 + DAT_0043e6f4);
  puVar6 = puVar5;
  do {
    uVar2 = (*puVar6 + 0x10001 & 0xfffefffe) >> 1;
    uVar10 = (puVar6[1] + 0x10001 & 0xfffefffe) >> 1;
    puVar7 = puVar6 + 4;
    puVar6[1] = uVar10;
    *puVar6 = uVar2;
    uVar11 = (puVar6[3] + 0x10001 & 0xfffefffe) >> 1;
    uVar3 = (puVar6[2] + 0x10001 & 0xfffefffe) >> 1;
    puVar6[3] = uVar11;
    iVar12 = iVar12 + uVar2 + uVar10 + uVar3 + uVar11;
    puVar6[2] = uVar3;
    puVar6 = puVar7;
  } while (puVar7 != puVar5 + 0x80);
  iVar1 = in_EAX * 0x200;
  puVar14 = (undefined4 *)(DAT_0043e6f0 + iVar1 + 2);
  puVar13 = (undefined4 *)(DAT_0043e6f4 + iVar1);
  uVar2 = -(int)puVar14 & 3;
  uVar10 = 0x1fe - uVar2;
  uVar3 = uVar10;
  if (uVar10 != 0 && uVar2 < 0x1ff) {
    for (; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined1 *)puVar14 = *(undefined1 *)puVar13;
      puVar13 = (undefined4 *)((int)puVar13 + 1);
      puVar14 = (undefined4 *)((int)puVar14 + 1);
    }
    uVar3 = uVar10 & 3;
    for (uVar10 = uVar10 >> 2; uVar2 = 0, uVar10 != 0; uVar10 = uVar10 - 1) {
      *puVar14 = *puVar13;
      puVar13 = puVar13 + 1;
      puVar14 = puVar14 + 1;
    }
  }
  for (iVar8 = uVar2 + uVar3; iVar8 != 0; iVar8 = iVar8 + -1) {
    *(undefined1 *)puVar14 = *(undefined1 *)puVar13;
    puVar13 = (undefined4 *)((int)puVar13 + 1);
    puVar14 = (undefined4 *)((int)puVar14 + 1);
  }
  psVar15 = (short *)(DAT_0043e6f0 + iVar1);
  *psVar15 = (short)iVar12 + (short)((uint)iVar12 >> 0x10);
  uVar2 = 1;
  do {
    uVar3 = uVar2 * 2;
    psVar4 = psVar15 + uVar2 * -2 + 0x100;
    do {
      *psVar4 = *psVar4 + psVar4[-uVar2];
      psVar4 = psVar4 + uVar2 * -2;
    } while (psVar4 != psVar15);
    uVar2 = uVar3;
  } while (uVar3 < 0x80);
  return;
}

/* 00428c60 | FUN_00428c60 | verified
 * Learn a literal in context, including escape-context learning on first observation.
 */
// [UHARC function map]
// Original: FUN_00428c60 @ 00428c60
// Responsibility: Learn a literal in context, including escape-context learning on first
// observation.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32154: Cold symbol adds escape weight
// 32 and fallback frequency 16; ordinary context adds 32 through Fenwick tree, rescaling at 0x4000.
// Matches model_update_symbol.
// [/UHARC function map]

void __fastcall lzp_update_literal_model(undefined4 param_1,byte param_2)

{
  ushort uVar1;
  ushort uVar2;
  int iVar3;
  int in_EAX;
  short *psVar4;
  int iVar5;
  byte bVar6;
  byte extraout_DL;
  short *psVar7;
  ushort *puVar8;
  
  psVar7 = (short *)(((uint)param_2 + in_EAX * 0x100) * 2 + DAT_0043e6f4);
  if (*psVar7 == 0) {
    psVar4 = (short *)(DAT_0043e6f8 + in_EAX * 2);
    iVar5 = DAT_0043e6f4 + (uint)param_2 * 2;
    *psVar4 = *psVar4 + 0x20;
    iVar3 = DAT_0043e6f0;
    *(short *)(iVar5 + 0x27c00) = *(short *)(iVar5 + 0x27c00) + 0x10;
    puVar8 = (ushort *)(iVar3 + 0x27c00);
    for (bVar6 = param_2 + 1; bVar6 != 0; bVar6 = bVar6 + (-bVar6 & bVar6)) {
      puVar8[bVar6] = puVar8[bVar6] + 0x10;
    }
    uVar1 = *puVar8;
    *puVar8 = uVar1 + 0x10;
    if (0x3fff < (ushort)(uVar1 + 0x10)) {
      lzp_rescale_context();
      param_2 = extraout_DL;
    }
  }
  iVar3 = DAT_0043e6f0;
  *psVar7 = *psVar7 + 0x20;
  puVar8 = (ushort *)(iVar3 + in_EAX * 0x200);
  for (bVar6 = param_2 + 1; bVar6 != 0; bVar6 = bVar6 + (-bVar6 & bVar6)) {
    puVar8[bVar6] = puVar8[bVar6] + 0x20;
  }
  uVar1 = *(ushort *)(DAT_0043e6f8 + in_EAX * 2);
  uVar2 = *puVar8;
  *puVar8 = uVar2 + 0x20;
  if ((uint)uVar1 + (uint)(ushort)(uVar2 + 0x20) < 0x4000) {
    return;
  }
  lzp_rescale_context();
  return;
}

/* 00428d70 | FUN_00428d70 | verified
 * Run LZP decoding until the requested output length.
 */
// [UHARC function map]
// Original: FUN_00428d70 @ 00428d70
// Responsibility: Run LZP decoding until the requested output length.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32204: Initializes range decoder,
// resets at boundaries, tries match decoder 0x429330 and otherwise literal 0x4291d0, with
// progress/error checks. Corresponds to uha_lzp_decode/lzp_decode_to.
// [/UHARC function map]

void lzp_decode_stream(void)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar1;
  undefined4 extraout_ECX_03;
  uint extraout_EDX;
  uint uVar2;
  uint extraout_EDX_00;
  uint extraout_EDX_01;
  uint extraout_EDX_02;
  ulonglong uVar3;
  
  range_decoder_initialize();
  uVar1 = extraout_ECX;
  uVar2 = extraout_EDX;
  do {
    if (DAT_004891b0 <= DAT_00483fd8) {
      lzp_reset_block_model(uVar1);
      uVar1 = extraout_ECX_03;
      uVar2 = extraout_EDX_02;
    }
    uVar3 = lzp_decode_predicted_match(uVar1,uVar2);
    uVar2 = (uint)(uVar3 >> 0x20);
    uVar1 = extraout_ECX_00;
    if ((char)uVar3 == '\0') {
      lzp_decode_literal(extraout_ECX_00,uVar2);
      uVar1 = extraout_ECX_01;
      uVar2 = extraout_EDX_00;
    }
    if ((DAT_00483fd8 & 0xf) == 0) {
      codec_poll_progress();
      uVar1 = extraout_ECX_02;
      uVar2 = extraout_EDX_01;
    }
  } while ((DAT_00483fd8 < DAT_00483fc4) && (DAT_0043e4b0 == 0));
  return;
}

/* 00428dd0 | FUN_00428dd0 | verified
 * Decode a modeled literal with exclusion and escape fallback.
 */
// [UHARC function map]
// Original: FUN_00428dd0 @ 00428dd0
// Responsibility: Decode a modeled literal with exclusion and escape fallback.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32248: Uses context frequency/Fenwick
// banks, optionally excludes predicted byte, falls back to context 0x13e, binary-searches
// cumulative mass and reads range bytes. Matches model_decode_symbol.
// [/UHARC function map]

undefined8 __fastcall lzp_decode_literal_kernel(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  ushort *puVar1;
  short *psVar2;
  uint uVar3;
  uint uVar4;
  int extraout_ECX;
  int extraout_ECX_00;
  int iVar5;
  int iVar6;
  ushort uVar7;
  ushort uVar8;
  uint uVar9;
  ushort *puVar10;
  ushort *puVar11;
  ushort *puVar12;
  int iVar13;
  undefined8 uVar14;
  int local_28;
  int local_20;
  uint local_1c;
  
  puVar11 = (ushort *)(in_EAX * 0x200 + DAT_0043e6f0);
  local_28 = 0x100;
  uVar7 = *puVar11;
  if (DAT_004891dc != (byte *)0x0) {
    uVar7 = uVar7 - *(short *)(DAT_0043e6f4 + ((uint)*DAT_004891dc + in_EAX * 0x100) * 2);
  }
  DAT_004891c4 = (uint)uVar7;
  if (uVar7 == 0) {
    puVar11 = (ushort *)(DAT_0043e6f0 + 0x27c00);
    local_20 = 0x13e;
    uVar7 = *puVar11;
    if (DAT_004891dc != (byte *)0x0) {
      uVar7 = uVar7 - *(short *)(DAT_0043e6f4 + 0x27c00 + (uint)*DAT_004891dc * 2);
    }
    DAT_004891c4 = (uint)uVar7;
    DAT_0048935c = DAT_0048935c / DAT_004891c4;
    local_1c = DAT_00489358 / DAT_0048935c;
  }
  else {
    DAT_004891c8 = *(ushort *)(DAT_0043e6f8 + in_EAX * 2) + DAT_004891c4;
    DAT_0048935c = DAT_0048935c / DAT_004891c8;
    local_1c = DAT_00489358 / DAT_0048935c;
    local_20 = in_EAX;
    if (uVar7 <= (ushort)local_1c) {
      iVar13 = DAT_0043e6f4 + 0x27c00;
      uVar3 = DAT_00489358 - DAT_004891c4 * DAT_0048935c;
      uVar9 = (DAT_004891c8 - DAT_004891c4) * DAT_0048935c;
      while (uVar9 < 0x1000000) {
        uVar14 = codec_read_byte(uVar3,uVar9);
        uVar3 = extraout_ECX_00 << 8 | (uint)uVar14 & 0xff;
        uVar9 = (int)((ulonglong)uVar14 >> 0x20) << 8;
      }
      uVar7 = 0;
      iVar6 = DAT_0043e6f4 + in_EAX * 0x200;
      iVar5 = 0xff;
      psVar2 = (short *)(iVar6 + 0x1fe);
      do {
        if (*psVar2 != 0) {
          uVar7 = uVar7 + *(short *)(iVar13 + iVar5 * 2);
        }
        iVar5 = iVar5 + -1;
        psVar2 = psVar2 + -1;
      } while (-1 < iVar5);
      if ((DAT_004891dc != (byte *)0x0) && (*(short *)(iVar6 + (uint)*DAT_004891dc * 2) == 0)) {
        uVar7 = uVar7 + *(short *)(iVar13 + (uint)*DAT_004891dc * 2);
      }
      uVar8 = 0;
      DAT_0048935c = uVar9 / ((uint)*(ushort *)(DAT_0043e6f0 + 0x27c00) - (uint)uVar7);
      uVar7 = (ushort)(uVar3 / DAT_0048935c);
      if (DAT_004891dc != (byte *)0x0) {
        if (*DAT_004891dc + 1 != 0x100) {
          iVar5 = iVar6 + 0x200;
          do {
            psVar2 = (short *)(iVar5 + -2);
            local_28 = local_28 + -1;
            iVar5 = iVar5 + -2;
            if ((*psVar2 == 0) && (uVar8 = uVar8 + *(short *)(iVar13 + local_28 * 2), uVar7 < uVar8)
               ) break;
          } while (*DAT_004891dc + 1 != local_28);
        }
        if (uVar8 <= uVar7) {
          local_28 = local_28 + -1;
        }
      }
      if (uVar8 <= uVar7) {
        iVar6 = local_28 * 2 + iVar6;
        do {
          do {
            psVar2 = (short *)(iVar6 + -2);
            local_28 = local_28 + -1;
            iVar6 = iVar6 + -2;
          } while (*psVar2 != 0);
          uVar8 = uVar8 + *(short *)(iVar13 + local_28 * 2);
        } while (uVar8 <= uVar7);
      }
      DAT_004891c8 = (uint)uVar8;
      DAT_004891c4 = (uint)uVar8 - (uint)*(ushort *)(iVar13 + local_28 * 2);
      DAT_00489358 = uVar3;
      goto LAB_00428f53;
    }
  }
  uVar9 = DAT_004891c4 - local_1c;
  puVar12 = puVar11;
  if (DAT_004891dc == (byte *)0x0) {
    uVar3 = 0x80;
    do {
      uVar7 = puVar12[uVar3];
      if (uVar7 < (ushort)uVar9) {
        uVar9 = uVar9 - uVar7;
        puVar12 = puVar12 + uVar3;
      }
      uVar3 = uVar3 >> 1;
    } while (uVar3 != 0);
  }
  else {
    puVar10 = puVar11 + *DAT_004891dc;
    uVar3 = 0x80;
    uVar7 = *(ushort *)(((uint)*DAT_004891dc + local_20 * 0x100) * 2 + DAT_0043e6f4);
    do {
      puVar1 = puVar12 + uVar3;
      if (puVar10 < puVar1) {
        if ((uint)*puVar1 < (uVar9 & 0xffff) + (uint)uVar7) {
          puVar10 = (ushort *)0xffffffff;
          uVar9 = uVar9 - ((uint)*puVar1 - (uint)uVar7);
          puVar12 = puVar1;
        }
      }
      else if (*puVar1 < (ushort)uVar9) {
        uVar9 = uVar9 - *puVar1;
        puVar12 = puVar1;
      }
      uVar3 = uVar3 >> 1;
    } while (uVar3 != 0);
  }
  DAT_004891c8 = uVar9 + local_1c & 0xffff;
  local_28 = (int)puVar12 - (int)puVar11 >> 1;
  DAT_004891c4 = (uVar9 + local_1c & 0xffff) -
                 (uint)*(ushort *)((local_20 * 0x100 + local_28) * 2 + DAT_0043e6f4);
LAB_00428f53:
  uVar9 = DAT_004891c4 * DAT_0048935c;
  uVar4 = DAT_00489358 - uVar9;
  uVar3 = (DAT_004891c8 - DAT_004891c4) * DAT_0048935c;
  while (uVar3 < 0x1000000) {
    uVar14 = codec_read_byte(uVar4,uVar3);
    uVar9 = (uint)uVar14 & 0xff;
    uVar4 = extraout_ECX << 8 | uVar9;
    uVar3 = (int)((ulonglong)uVar14 >> 0x20) << 8;
  }
  DAT_00489358 = uVar4;
  DAT_0048935c = uVar3;
  return CONCAT44(param_2,CONCAT31((int3)(uVar9 >> 8),(undefined1)local_28));
}

/* 004291d0 | FUN_004291d0 | verified
 * Choose literal context, decode and learn a byte, and append it to output/window.
 */
// [UHARC function map]
// Original: FUN_004291d0 @ 004291d0
// Responsibility: Choose literal context, decode and learn a byte, and append it to output/window.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32407: Special contexts for
// 0xffff/0xd1df/0xd3df/0xdf, calls 0x428dd0 and 0x428c60, complements output byte, maintains
// prediction exclusion and rolling ring. Matches lzp_decode_one_literal.
// [/UHARC function map]

void __fastcall lzp_decode_literal(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  byte *pbVar2;
  int iVar3;
  int iVar4;
  byte bVar5;
  uint uVar6;
  uint uVar7;
  undefined4 extraout_ECX;
  undefined8 uVar8;
  
  uVar6 = DAT_004891d8 & 0xffff;
  if (uVar6 == 0xffff) {
    uVar7 = 0x13a;
  }
  else if (uVar6 == 0xd1df) {
    uVar7 = 0x13b;
  }
  else if (uVar6 == 0xd3df) {
    uVar7 = 0x13c;
  }
  else {
    uVar7 = DAT_004891d8 & 0xff;
    uVar6 = DAT_004891d8 >> 8 & 0xff;
    if (uVar7 == 0xdf) {
      if ((&DAT_0043ee9c)[uVar6] != '\0') {
        uVar7 = 0x13d;
      }
    }
    else if (((&DAT_0043ee9c)[uVar7] == '\0') && ((&DAT_0043ee9c)[uVar6] != '\0')) {
      uVar7 = uVar7 + 0x7b;
    }
  }
  uVar8 = lzp_decode_literal_kernel(uVar7,param_2);
  bVar5 = (byte)uVar8;
  lzp_update_literal_model(extraout_ECX,bVar5);
  iVar4 = DAT_00483fc0;
  iVar3 = DAT_0043e4bc;
  DAT_004891dc = 0;
  if ((DAT_004891d4 != -1) && (bVar5 == *(byte *)(DAT_004891d4 + DAT_0043e6ec))) {
    DAT_004891dc = DAT_0043e6ec + (DAT_004891d4 + 1U & DAT_004891e0);
  }
  iVar1 = DAT_00483fcc + 1;
  DAT_00483fd8 = DAT_00483fd8 + 1;
  pbVar2 = (byte *)(DAT_0043e4bc + DAT_00483fcc);
  DAT_00483fcc = iVar1;
  *pbVar2 = ~bVar5;
  if (iVar1 == iVar4) {
    codec_flush_output(iVar1,iVar3);
  }
  uVar6 = DAT_004891e8;
  iVar3 = DAT_0043e6ec;
  DAT_004891d8 = DAT_004891d8 * 0x100 + (CONCAT11(~bVar5,bVar5) & 0xff);
  *(byte *)(DAT_0043e6ec + DAT_004891e8) = bVar5;
  if (uVar6 < 0x100) {
    *(byte *)(iVar3 + uVar6 + DAT_004891ec) = bVar5;
  }
  DAT_004891e8 = DAT_004891e8 + 1 & DAT_004891e0;
  return;
}

/* 00429330 | FUN_00429330 | verified
 * Decode predicted-match decision and rank/length, then copy its bytes.
 */
// [UHARC function map]
// Original: FUN_00429330 @ 00429330
// Responsibility: Decode predicted-match decision and rank/length, then copy its bytes.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32472: Uses
// hash=(history>>13^history)&0x3ffff and pair evidence, adaptive decision/length trees, copies ring
// bytes to output complemented and updates match state. Matches lzp_try_lzp_or_match.
// [/UHARC function map]

ulonglong __fastcall lzp_decode_predicted_match(undefined4 param_1,uint param_2)

{
  byte bVar1;
  uint3 uVar2;
  uint uVar3;
  int iVar4;
  char cVar5;
  uint uVar6;
  int extraout_ECX;
  int extraout_ECX_00;
  undefined4 uVar7;
  undefined4 extraout_ECX_01;
  ushort uVar8;
  uint *puVar9;
  int iVar10;
  uint uVar11;
  uint uVar12;
  undefined1 *puVar13;
  uint uVar14;
  ushort *puVar15;
  bool bVar16;
  undefined8 uVar17;
  int local_38;
  uint local_2c;
  uint local_28;
  uint local_20;
  byte local_1c;
  
  uVar11 = DAT_004891e8;
  uVar3 = (DAT_004891d8 >> 0xd ^ DAT_004891d8) & 0x3ffff;
  puVar9 = (uint *)(uVar3 * 8 + DAT_0043e6dc);
  DAT_004891d4 = 0xffffffff;
  iVar4 = 0;
  uVar14 = *puVar9;
  local_38 = 0;
  if (DAT_004891d0 != 0) {
    uVar14 = DAT_004891e0 & DAT_004891e8 - DAT_004891b4;
    iVar4 = (2 < DAT_004891d0) + 0x30;
  }
  if (iVar4 == 0) {
    if ((uVar14 == 0xffffffff) || (DAT_004891d8 != puVar9[1])) {
      local_38 = 0;
    }
    else {
      local_38 = 1;
    }
    iVar4 = local_38;
    if (local_38 == 0) {
      uVar14 = DAT_004891e0 & DAT_004891e8 - DAT_004891b4;
      if (0x103 < (uVar14 - DAT_004891e8 & DAT_004891e0)) {
        puVar13 = (undefined1 *)(DAT_0043e6ec + (uVar14 - 4 & DAT_004891e0));
        uVar2 = CONCAT21(CONCAT11(*puVar13,puVar13[1]),puVar13[2]);
        local_28 = CONCAT31(uVar2,puVar13[3]);
        if ((((local_28 & 0xffff) == (DAT_004891d8 & 0xffff)) ||
            (CONCAT22(CONCAT11(*puVar13,puVar13[1]),(ushort)(byte)puVar13[3]) ==
             CONCAT22((short)(DAT_004891d8 >> 0x10),(ushort)(byte)DAT_004891d8))) ||
           ((uint)uVar2 << 8 == (DAT_004891d8 & 0xffffff00))) {
          iVar4 = 9;
          goto LAB_0042944c;
        }
      }
      uVar14 = *(uint *)(DAT_0043e6e0 + (DAT_004891d8 & 0xffff) * 4);
      if (uVar14 != 0xffffffff) {
        iVar4 = 0x11;
      }
    }
  }
LAB_0042944c:
  *puVar9 = DAT_004891e8;
  *(uint *)(DAT_0043e6e0 + (DAT_004891d8 & 0xffff) * 4) = uVar11;
  puVar9[1] = DAT_004891d8;
  if ((iVar4 != 0) && (0xff < (uVar14 - uVar11 & DAT_004891e0))) {
    if (DAT_004891d0 == 0) {
      if (*(char *)(DAT_0043e6e4 + uVar3) == '\0') {
        iVar10 = 0x17;
      }
      else {
        iVar10 = -1;
      }
      iVar4 = iVar4 + iVar10 + (uint)DAT_004891f0;
    }
    if ((DAT_004891dc == (char *)0x0) || (*DAT_004891dc != *(char *)(DAT_0043e6ec + uVar14))) {
      local_2c = (uint)*(byte *)(DAT_0043e6ec + uVar14) << 8;
      uVar11 = uVar14 + 1 & DAT_004891e0;
      if (uVar11 != DAT_004891e8) {
        local_2c = (uint)CONCAT11(*(byte *)(DAT_0043e6ec + uVar14),
                                  *(undefined1 *)(uVar11 + DAT_0043e6ec));
      }
      iVar4 = iVar4 * 8;
      DAT_0048935c = DAT_0048935c / *(ushort *)((int)&DAT_00489021 + iVar4 + 3);
      bVar16 = *(ushort *)((int)&DAT_00489021 + iVar4 + 1) <= (ushort)(DAT_00489358 / DAT_0048935c);
      uVar11 = (uint)bVar16;
      puVar15 = (ushort *)(&DAT_00489020 + uVar11 * 2 + iVar4);
      uVar6 = DAT_00489358 - *puVar15 * DAT_0048935c;
      uVar12 = ((uint)puVar15[1] - (uint)*puVar15) * DAT_0048935c;
      DAT_004891d4 = uVar14;
      while (uVar12 < 0x1000000) {
        uVar17 = codec_read_byte(uVar6,uVar12);
        uVar6 = extraout_ECX << 8 | (uint)uVar17 & 0xff;
        uVar12 = (int)((ulonglong)uVar17 >> 0x20) << 8;
      }
      DAT_00489358 = uVar6;
      DAT_0048935c = uVar12;
      if (!bVar16) {
        puVar15[1] = puVar15[1] + 0x40;
      }
      uVar8 = *(short *)((int)&DAT_00489021 + iVar4 + 3) + 0x40;
      *(ushort *)((int)&DAT_00489021 + iVar4 + 3) = uVar8;
      if (0x3fff < uVar8) {
        *(short *)((int)&DAT_00489021 + iVar4 + 1) =
             (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar4 + 1) + 1) >> 1);
        *(short *)((int)&DAT_00489021 + iVar4 + 3) =
             (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar4 + 3) + 2) >> 1);
      }
      DAT_004891f0 = (&DAT_0043e88c)[(uint)DAT_004891f0 * 2 + uVar11];
      if (uVar11 != 0) {
        *(undefined1 *)(DAT_0043e6e4 + uVar3) = 0;
        puVar13 = (undefined1 *)(DAT_0043e6e8 + local_2c);
        *puVar13 = 0;
        DAT_004891d0 = 0;
        return CONCAT44(param_2,puVar13) & 0xffffffffffffff00;
      }
      local_20 = 6;
      bVar1 = *(byte *)(DAT_0043e6e8 + local_2c);
      local_1c = 0xff;
      if (DAT_004891d0 == 0) {
        if (local_38 == 0) {
          iVar4 = *(int *)(&DAT_0043ea9c + (uint)bVar1 * 4);
        }
        else {
          iVar4 = *(int *)(&DAT_0043ea9c + (uint)*(byte *)(DAT_0043e6e4 + uVar3) * 4);
        }
      }
      else {
        iVar4 = (2 < DAT_004891d0) + 8;
      }
      do {
        puVar9 = &DAT_00484020 + iVar4 * 0x200 + (uint)(bVar1 <= local_20) * 0x100 + local_20;
        DAT_0048935c = DAT_0048935c >> 0xc;
        DAT_004891c4 = *puVar9;
        if ((DAT_00489358 / DAT_0048935c & 0xffff) < DAT_004891c4) {
          local_1c = (byte)local_20;
          DAT_004891c8 = *puVar9;
          DAT_004891c4 = 0;
          *puVar9 = *puVar9 + (0x1000 - *puVar9 >> 6);
        }
        else {
          DAT_004891c8 = 0x1000;
          *puVar9 = DAT_004891c4 - (DAT_004891c4 >> 6);
        }
        uVar12 = DAT_00489358 - DAT_004891c4 * DAT_0048935c;
        uVar11 = (DAT_004891c8 - DAT_004891c4) * DAT_0048935c;
        while (uVar11 < 0x1000000) {
          uVar17 = codec_read_byte(uVar12,uVar11);
          uVar12 = extraout_ECX_00 << 8 | (uint)uVar17 & 0xff;
          uVar11 = (int)((ulonglong)uVar17 >> 0x20) << 8;
        }
        local_20 = (uint)*(byte *)(local_20 * 2 + 0x43e89c + (uint)(local_20 < local_1c));
        DAT_00489358 = uVar12;
        DAT_0048935c = uVar11;
      } while (local_20 != 0);
      *(byte *)(DAT_0043e6e4 + uVar3) = local_1c;
      *(byte *)(DAT_0043e6e8 + local_2c) = local_1c;
      uVar11 = DAT_004891e0;
      DAT_004891b4 = DAT_004891e8 - uVar14 & DAT_004891e0;
      if (local_1c == 0xff) {
        DAT_004891d0 = DAT_004891d0 + 1;
        DAT_004891dc = (char *)0x0;
      }
      else {
        DAT_004891dc = (char *)(DAT_0043e6ec + (DAT_004891e0 & local_1c + uVar14));
        DAT_004891d0 = 0;
      }
      uVar6 = (uint)local_1c;
      uVar3 = DAT_004891e8;
      uVar12 = DAT_004891d8;
      do {
        iVar4 = DAT_0043e6ec;
        bVar1 = *(byte *)(DAT_0043e6ec + uVar14);
        uVar12 = (uint)bVar1 + uVar12 * 0x100;
        *(byte *)(DAT_0043e6ec + uVar3) = bVar1;
        if (uVar3 < 0x100) {
          *(byte *)(iVar4 + DAT_004891ec + uVar3) = bVar1;
        }
        uVar7 = CONCAT22((short)(uVar6 >> 0x10),CONCAT11(~bVar1,(char)uVar6));
        iVar4 = DAT_00483fcc + 1;
        *(byte *)(DAT_0043e4bc + DAT_00483fcc) = ~bVar1;
        iVar10 = DAT_00483fd8 + 1;
        DAT_00483fcc = iVar4;
        DAT_00483fd8 = iVar10;
        if (iVar4 == DAT_00483fc0) {
          iVar10 = codec_flush_output(uVar7,DAT_00483fc0);
          uVar7 = extraout_ECX_01;
        }
        uVar3 = uVar3 + 1 & uVar11;
        uVar14 = uVar14 + 1 & uVar11;
        cVar5 = (char)uVar7 + -1;
        uVar6 = CONCAT31((int3)((uint)uVar7 >> 8),cVar5);
      } while (cVar5 != '\0');
      DAT_004891d8 = uVar12;
      DAT_004891e8 = uVar3;
      return CONCAT44(param_2,CONCAT31((int3)((uint)iVar10 >> 8),1));
    }
    iVar4 = iVar4 * 8;
    uVar8 = *(short *)((int)&DAT_00489021 + iVar4 + 3) + 0x40;
    *(ushort *)((int)&DAT_00489021 + iVar4 + 3) = uVar8;
    if (0x3fff < uVar8) {
      *(short *)((int)&DAT_00489021 + iVar4 + 1) =
           (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar4 + 1) + 1) >> 1);
      *(short *)((int)&DAT_00489021 + iVar4 + 3) =
           (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar4 + 3) + 2) >> 1);
    }
    DAT_004891f0 = (&DAT_0043e88d)[(uint)DAT_004891f0 * 2];
  }
  DAT_004891d0 = 0;
  return (ulonglong)param_2 << 0x20;
}

/* 004299c0 | FUN_004299c0 | verified
 * Run LZP encoding with lookahead and final range flush.
 */
// [UHARC function map]
// Original: FUN_004299c0 @ 004299c0
// Responsibility: Run LZP encoding with lookahead and final range flush.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32693: Prefills 256 complemented source
// bytes, resets boundaries, tries 0x42a060 else 0x429eb0, and flushes five range bytes. Corresponds
// to uha_lzp_encode.
// [/UHARC function map]

void lzp_encode_stream(void)

{
  int iVar1;
  int extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  uint extraout_ECX_04;
  uint extraout_ECX_05;
  uint uVar2;
  int extraout_EDX;
  int extraout_EDX_00;
  int extraout_EDX_01;
  int extraout_EDX_02;
  char cVar3;
  int iVar4;
  int iVar5;
  ulonglong uVar6;
  undefined8 uVar7;
  
  range_encoder_initialize();
  iVar4 = extraout_ECX;
  iVar5 = extraout_EDX;
  while ((DAT_004891e4 < 0x100 && (DAT_004891e4 < DAT_00483fc4))) {
    uVar7 = codec_read_byte(iVar4,iVar5);
    iVar4 = DAT_004891ec;
    iVar5 = DAT_0043e6ec;
    *(byte *)(DAT_0043e6ec + DAT_004891e4) = ~(byte)uVar7;
    iVar1 = iVar4 + DAT_004891e4;
    DAT_004891e4 = DAT_004891e4 + 1;
    *(byte *)(iVar5 + iVar1) = ~(byte)uVar7;
  }
  do {
    if (DAT_004891b0 <= DAT_004891cc) {
      lzp_reset_block_model(iVar4);
      iVar4 = extraout_ECX_00;
      iVar5 = extraout_EDX_00;
    }
    uVar6 = lzp_encode_predicted_match(iVar4,iVar5);
    iVar5 = (int)(uVar6 >> 0x20);
    iVar4 = extraout_ECX_01;
    if ((char)uVar6 == '\0') {
      lzp_encode_literal();
      iVar4 = extraout_ECX_02;
      iVar5 = extraout_EDX_01;
    }
    if ((DAT_004891cc & 0xf) == 0) {
      codec_poll_progress();
      iVar4 = extraout_ECX_03;
      iVar5 = extraout_EDX_02;
    }
  } while ((DAT_004891cc < DAT_00483fc4) && (DAT_0043e4b0 == 0));
  if (DAT_0043e4b0 != 0) {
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

/* 00429b20 | FUN_00429b20 | verified
 * Range-encode a modeled literal with exclusions and escape fallback.
 */
// [UHARC function map]
// Original: FUN_00429b20 @ 00429b20
// Responsibility: Range-encode a modeled literal with exclusions and escape fallback.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32778: Encoder counterpart of 0x428dd0,
// same context-318 fallback and exclusion logic, writes arithmetic range via 0x426e40. Matches
// model_encode_symbol.
// [/UHARC function map]

void __fastcall lzp_encode_literal_kernel(undefined4 param_1,byte param_2)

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
  
  psVar6 = (short *)(DAT_0043e6f4 + in_EAX * 0x200);
  local_1c = (short *)0x0;
  if (psVar6[param_2] == 0) {
    uVar3 = *(ushort *)(DAT_0043e6f0 + in_EAX * 0x200);
    if (DAT_004891dc != (byte *)0x0) {
      uVar3 = uVar3 - psVar6[*DAT_004891dc];
    }
    if (uVar3 != 0) {
      DAT_004891c4 = (uint)uVar3;
      DAT_004891c0 = (uint)uVar3 + (uint)*(ushort *)(DAT_0043e6f8 + in_EAX * 2);
      uVar1 = DAT_004891c4 * (DAT_0048935c / DAT_004891c0);
      uVar2 = uVar1 + DAT_00489354;
      iVar9 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
      DAT_004891c8 = DAT_004891c0;
      iVar7 = DAT_00489350;
      for (uVar1 = (DAT_0048935c / DAT_004891c0) * (DAT_004891c0 - DAT_004891c4); uVar1 < 0x1000000;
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
    in_EAX = 0x13e;
    psVar6 = (short *)(DAT_0043e6f4 + 0x27c00);
  }
  puVar8 = (ushort *)(in_EAX * 0x200 + DAT_0043e6f0);
  uVar3 = *puVar8;
  DAT_004891c0 = (uint)uVar3;
  for (uVar1 = (uint)param_2; uVar1 != 0; uVar1 = uVar1 & uVar1 - 1) {
    uVar3 = uVar3 - puVar8[uVar1];
  }
  DAT_004891c8 = (uint)uVar3;
  if (in_EAX < 0x13e) {
    DAT_004891c0 = DAT_004891c0 + *(ushort *)(DAT_0043e6f8 + in_EAX * 2);
    if (DAT_004891dc == (byte *)0x0) goto LAB_00429ce9;
    uVar1 = (uint)(ushort)psVar6[*DAT_004891dc];
    DAT_004891c0 = DAT_004891c0 - uVar1;
    bVar10 = *DAT_004891dc < param_2;
    bVar11 = *DAT_004891dc == param_2;
  }
  else if (local_1c == (short *)0x0) {
    if (DAT_004891dc == (byte *)0x0) goto LAB_00429ce9;
    uVar1 = (uint)(ushort)psVar6[*DAT_004891dc];
    DAT_004891c0 = DAT_004891c0 - uVar1;
    bVar10 = *DAT_004891dc < param_2;
    bVar11 = *DAT_004891dc == param_2;
  }
  else {
    uVar2 = (uint)param_2;
    uVar1 = 0;
    psVar4 = local_1c;
    do {
      if (*psVar4 != 0) {
        DAT_004891c0 = DAT_004891c0 - (ushort)psVar6[uVar1];
      }
      uVar1 = uVar1 + 1;
      psVar4 = psVar4 + 1;
    } while (uVar1 <= uVar2);
    psVar4 = local_1c + uVar1;
    for (; uVar1 < 0x100; uVar1 = uVar1 + 1) {
      if (*psVar4 != 0) {
        DAT_004891c0 = DAT_004891c0 - (ushort)psVar6[uVar1];
        DAT_004891c8 = DAT_004891c8 - (ushort)psVar6[uVar1];
      }
      psVar4 = psVar4 + 1;
    }
    if (DAT_004891dc == (byte *)0x0) goto LAB_00429ce9;
    uVar5 = (uint)*DAT_004891dc;
    if (local_1c[uVar5] != 0) goto LAB_00429ce9;
    uVar1 = (uint)(ushort)psVar6[uVar5];
    DAT_004891c0 = DAT_004891c0 - uVar1;
    bVar10 = uVar5 < uVar2;
    bVar11 = uVar5 == uVar2;
  }
  if (!bVar10 && !bVar11) {
    DAT_004891c8 = DAT_004891c8 - uVar1;
  }
LAB_00429ce9:
  DAT_004891c4 = DAT_004891c8 - (ushort)psVar6[param_2];
  uVar1 = DAT_004891c4 * (DAT_0048935c / DAT_004891c0);
  uVar2 = uVar1 + DAT_00489354;
  iVar9 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
  iVar7 = DAT_00489350;
  for (uVar1 = (DAT_0048935c / DAT_004891c0) * (DAT_004891c8 - DAT_004891c4); uVar1 < 0x1000000;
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

/* 00429eb0 | FUN_00429eb0 | verified
 * Encode and learn a literal, advance history and refill lookahead.
 */
// [UHARC function map]
// Original: FUN_00429eb0 @ 00429eb0
// Responsibility: Encode and learn a literal, advance history and refill lookahead.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32922: Selects same special contexts as
// decoder, calls 0x429b20/0x428c60, updates prediction-exclusion pointer and rolling context,
// fetches next complemented byte. Matches literal branch of uha_lzp_encode.
// [/UHARC function map]

void lzp_encode_literal(void)

{
  byte bVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  
  uVar3 = DAT_004891d8 & 0xffff;
  if (uVar3 == 0xffff) {
    uVar4 = 0x13a;
  }
  else if (uVar3 == 0xd1df) {
    uVar4 = 0x13b;
  }
  else if (uVar3 == 0xd3df) {
    uVar4 = 0x13c;
  }
  else {
    uVar4 = DAT_004891d8 & 0xff;
    uVar3 = DAT_004891d8 >> 8 & 0xff;
    if (uVar4 == 0xdf) {
      if ((&DAT_0043ee9c)[uVar3] != '\0') {
        uVar4 = 0x13d;
      }
    }
    else if (((&DAT_0043ee9c)[uVar4] == '\0') && ((&DAT_0043ee9c)[uVar3] != '\0')) {
      uVar4 = uVar4 + 0x7b;
    }
  }
  bVar1 = *(byte *)(DAT_0043e6ec + DAT_004891e8);
  lzp_encode_literal_kernel(uVar4,bVar1);
  lzp_update_literal_model(extraout_ECX,bVar1);
  DAT_004891dc = 0;
  if ((DAT_004891d4 != -1) && (*(byte *)(DAT_004891d4 + DAT_0043e6ec) == bVar1)) {
    DAT_004891dc = DAT_0043e6ec + (DAT_004891d4 + 1U & DAT_004891e0);
  }
  DAT_004891d8 = DAT_004891d8 * 0x100 + (uint)bVar1;
  DAT_004891cc = DAT_004891cc + 1;
  DAT_004891e8 = DAT_004891e8 + 1 & DAT_004891e0;
  if (DAT_00483fd4 < DAT_00483fc4) {
    if (DAT_00483fc8 == DAT_00483fd0) {
      codec_refill_input(DAT_004891e8,extraout_EDX);
    }
    uVar3 = DAT_004891e4;
    iVar2 = DAT_0043e6ec;
    DAT_00483fd4 = DAT_00483fd4 + 1;
    bVar1 = *(byte *)(DAT_0043e4b8 + DAT_00483fc8);
    DAT_00483fc8 = DAT_00483fc8 + 1;
    *(byte *)(DAT_0043e6ec + DAT_004891e4) = ~bVar1;
    if (uVar3 < 0x100) {
      *(byte *)(iVar2 + uVar3 + DAT_004891ec) = ~bVar1;
    }
    DAT_004891e4 = DAT_004891e4 + 1 & DAT_004891e0;
  }
  return;
}

/* 0042a060 | FUN_0042a060 | verified
 * Find and range-encode a predicted match and its length.
 */
// [UHARC function map]
// Original: FUN_0042a060 @ 0042a060
// Responsibility: Find and range-encode a predicted match and its length.
// Module: lzp
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:32984: Hash/pair/continuation search
// mirrors 0x429330, compares source ring, emits adaptive binary decision and rank-tree length,
// advances history and refills consumed source bytes. Matches lzp_try_encode_match.
// [/UHARC function map]

ulonglong __fastcall lzp_encode_predicted_match(undefined4 param_1,undefined4 param_2)

{
  ushort *puVar1;
  uint3 uVar2;
  char cVar3;
  uint uVar4;
  uint *puVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  byte bVar9;
  undefined1 *puVar10;
  uint uVar11;
  uint uVar12;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  ushort uVar13;
  int iVar14;
  uint extraout_EDX;
  char *pcVar15;
  char *pcVar16;
  int iVar17;
  uint local_50;
  uint local_4c;
  int local_44;
  int local_3c;
  uint local_38;
  uint local_30;
  uint local_2c;
  byte local_20;
  
  uVar7 = DAT_004891e8;
  uVar4 = (DAT_004891d8 >> 0xd ^ DAT_004891d8) & 0x3ffff;
  puVar5 = (uint *)(uVar4 * 8 + DAT_0043e6dc);
  local_2c = *puVar5;
  iVar14 = 0;
  DAT_004891d4 = 0xffffffff;
  local_44 = 0;
  if (DAT_004891d0 != 0) {
    local_2c = DAT_004891e0 & DAT_004891e8 - DAT_004891b4;
    iVar14 = (2 < DAT_004891d0) + 0x30;
  }
  if (iVar14 == 0) {
    if ((local_2c == 0xffffffff) || (DAT_004891d8 != puVar5[1])) {
      local_44 = 0;
    }
    else {
      local_44 = 1;
    }
    iVar14 = local_44;
    if (local_44 == 0) {
      local_2c = DAT_004891e0 & DAT_004891e8 - DAT_004891b4;
      if (0x103 < (local_2c - DAT_004891e8 & DAT_004891e0)) {
        puVar10 = (undefined1 *)((local_2c - 4 & DAT_004891e0) + DAT_0043e6ec);
        uVar2 = CONCAT21(CONCAT11(*puVar10,puVar10[1]),puVar10[2]);
        local_30 = CONCAT31(uVar2,puVar10[3]);
        if ((((local_30 & 0xffff) == (DAT_004891d8 & 0xffff)) ||
            (CONCAT22(CONCAT11(*puVar10,puVar10[1]),(ushort)(byte)puVar10[3]) ==
             CONCAT22((short)(DAT_004891d8 >> 0x10),(ushort)(byte)DAT_004891d8))) ||
           ((uint)uVar2 << 8 == (DAT_004891d8 & 0xffffff00))) {
          iVar14 = 9;
          goto LAB_0042a18d;
        }
      }
      local_2c = *(uint *)(DAT_0043e6e0 + (DAT_004891d8 & 0xffff) * 4);
      if (local_2c != 0xffffffff) {
        iVar14 = 0x11;
      }
    }
  }
LAB_0042a18d:
  *puVar5 = DAT_004891e8;
  *(uint *)(DAT_0043e6e0 + (DAT_004891d8 & 0xffff) * 4) = uVar7;
  puVar5[1] = DAT_004891d8;
  if ((iVar14 == 0) || (puVar5 = (uint *)(local_2c - uVar7 & DAT_004891e0), puVar5 < (uint *)0x100))
  {
LAB_0042a7cc:
    DAT_004891d0 = 0;
    return CONCAT44(param_2,puVar5) & 0xffffffffffffff00;
  }
  if (DAT_004891d0 == 0) {
    if (*(char *)(DAT_0043e6e4 + uVar4) == '\0') {
      iVar6 = 0x17;
    }
    else {
      iVar6 = -1;
    }
    iVar14 = iVar14 + iVar6 + (uint)DAT_004891f0;
  }
  if ((DAT_004891dc != (char *)0x0) && (*(char *)(local_2c + DAT_0043e6ec) == *DAT_004891dc)) {
    iVar14 = iVar14 * 8;
    uVar13 = *(short *)((int)&DAT_00489021 + iVar14 + 3) + 0x40;
    *(ushort *)((int)&DAT_00489021 + iVar14 + 3) = uVar13;
    if (0x3fff < uVar13) {
      *(short *)((int)&DAT_00489021 + iVar14 + 1) =
           (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar14 + 1) + 1) >> 1);
      *(short *)((int)&DAT_00489021 + iVar14 + 3) =
           (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar14 + 3) + 2) >> 1);
    }
    DAT_004891f0 = (&DAT_0043e88d)[(uint)DAT_004891f0 * 2];
    puVar5 = (uint *)0x0;
    goto LAB_0042a7cc;
  }
  local_38 = (uint)*(byte *)(DAT_0043e6ec + local_2c) << 8;
  uVar7 = DAT_00483fc4 - DAT_004891cc;
  uVar11 = local_2c + 1 & DAT_004891e0;
  if (0xff < uVar7) {
    uVar7 = 0xff;
  }
  if (uVar11 != DAT_004891e8) {
    local_38 = (uint)CONCAT11(*(byte *)(DAT_0043e6ec + local_2c),
                              *(undefined1 *)(uVar11 + DAT_0043e6ec));
  }
  pcVar16 = (char *)(local_2c + DAT_0043e6ec);
  pcVar15 = (char *)(DAT_0043e6ec + DAT_004891e8);
  bVar9 = (byte)uVar7;
  do {
    if (bVar9 < 8) {
      iVar6 = (int)pcVar16 - (int)pcVar15;
      cVar3 = *pcVar15;
      goto LAB_0042a2ee;
    }
    local_20 = bVar9;
    if (((((*pcVar15 != *pcVar16) || (local_20 = bVar9 - 1, pcVar15[1] != pcVar16[1])) ||
         (local_20 = bVar9 - 2, pcVar15[2] != pcVar16[2])) ||
        ((local_20 = bVar9 - 3, pcVar15[3] != pcVar16[3] ||
         (local_20 = bVar9 - 4, pcVar15[4] != pcVar16[4])))) ||
       ((local_20 = bVar9 - 5, pcVar15[5] != pcVar16[5] ||
        ((local_20 = bVar9 - 6, pcVar15[6] != pcVar16[6] ||
         (local_20 = bVar9 - 7, pcVar15[7] != pcVar16[7])))))) break;
    pcVar15 = pcVar15 + 8;
    pcVar16 = pcVar16 + 8;
    bVar9 = bVar9 - 8;
    local_20 = bVar9;
  } while (bVar9 != 0);
  goto LAB_0042a2fb;
  while( true ) {
    cVar3 = pcVar15[1];
    pcVar15 = pcVar15 + 1;
    bVar9 = bVar9 - 1;
    local_20 = bVar9;
    if (bVar9 == 0) break;
LAB_0042a2ee:
    local_20 = bVar9;
    if (cVar3 != pcVar15[iVar6]) break;
  }
LAB_0042a2fb:
  local_20 = (byte)uVar7 - local_20;
  if (local_20 == 1) {
    local_20 = 0;
  }
  else if (local_20 != 0) {
    local_3c = 0;
    goto LAB_0042a31b;
  }
  local_3c = 1;
LAB_0042a31b:
  iVar14 = iVar14 * 8;
  puVar1 = (ushort *)(&DAT_00489020 + local_3c * 2 + iVar14);
  uVar7 = DAT_0048935c / *(ushort *)((int)&DAT_00489021 + iVar14 + 3);
  uVar12 = *puVar1 * uVar7;
  uVar11 = uVar12 + DAT_00489354;
  iVar6 = DAT_00489364 + (uint)CARRY4(uVar12,DAT_00489354);
  DAT_004891d4 = local_2c;
  iVar17 = DAT_00489350;
  for (uVar7 = uVar7 * ((uint)puVar1[1] - (uint)*puVar1); uVar7 < 0x1000000; uVar7 = uVar7 << 8) {
    if ((iVar6 != 0) || (uVar11 < 0xff000000)) {
      codec_write_byte();
      uVar11 = extraout_ECX;
      for (; iVar17 != 0; iVar17 = iVar17 + -1) {
        codec_write_byte();
        uVar11 = extraout_ECX_00;
      }
      iVar17 = -1;
      DAT_00489360 = uVar11 >> 0x18;
    }
    iVar17 = iVar17 + 1;
    uVar11 = uVar11 << 8;
    iVar6 = 0;
  }
  DAT_00489350 = iVar17;
  DAT_00489354 = uVar11;
  DAT_0048935c = uVar7;
  DAT_00489364 = iVar6;
  if (local_3c == 0) {
    puVar1[1] = puVar1[1] + 0x40;
  }
  uVar13 = *(short *)((int)&DAT_00489021 + iVar14 + 3) + 0x40;
  *(ushort *)((int)&DAT_00489021 + iVar14 + 3) = uVar13;
  if (0x3fff < uVar13) {
    *(short *)((int)&DAT_00489021 + iVar14 + 1) =
         (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar14 + 1) + 1) >> 1);
    *(short *)((int)&DAT_00489021 + iVar14 + 3) =
         (short)((int)(*(ushort *)((int)&DAT_00489021 + iVar14 + 3) + 2) >> 1);
  }
  DAT_004891f0 = (&DAT_0043e88c)[(uint)DAT_004891f0 * 2 + local_3c];
  if (local_20 == 0) {
    *(undefined1 *)(DAT_0043e6e4 + uVar4) = 0;
    puVar10 = (undefined1 *)(DAT_0043e6e8 + local_38);
    *puVar10 = 0;
    DAT_004891d0 = 0;
    return CONCAT44(param_2,puVar10) & 0xffffffffffffff00;
  }
  bVar9 = *(byte *)(DAT_0043e6e8 + local_38);
  uVar7 = 6;
  if (DAT_004891d0 == 0) {
    uVar11 = (uint)bVar9;
    if (local_44 != 0) {
      uVar11 = (uint)*(byte *)(DAT_0043e6e4 + uVar4);
    }
    iVar14 = *(int *)(&DAT_0043ea9c + uVar11 * 4);
  }
  else {
    iVar14 = (2 < DAT_004891d0) + 8;
  }
  do {
    puVar5 = &DAT_00484020 + iVar14 * 0x200 + (uint)(bVar9 <= uVar7) * 0x100 + uVar7;
    if (uVar7 < local_20) {
      local_50 = *puVar5;
      local_4c = 0x1000;
      *puVar5 = *puVar5 - (*puVar5 >> 6);
    }
    else {
      local_50 = 0;
      local_4c = *puVar5;
      *puVar5 = *puVar5 + (0x1000 - *puVar5 >> 6);
    }
    uVar11 = local_50 * (DAT_0048935c / 0x1000);
    uVar12 = uVar11 + DAT_00489354;
    iVar6 = DAT_00489364 + (uint)CARRY4(uVar11,DAT_00489354);
    iVar17 = DAT_00489350;
    for (uVar11 = (DAT_0048935c / 0x1000) * (local_4c - local_50); uVar11 < 0x1000000;
        uVar11 = uVar11 << 8) {
      if ((iVar6 != 0) || (uVar12 < 0xff000000)) {
        codec_write_byte();
        uVar12 = extraout_ECX_01;
        for (; iVar17 != 0; iVar17 = iVar17 + -1) {
          codec_write_byte();
          uVar12 = extraout_ECX_02;
        }
        iVar17 = -1;
        DAT_00489360 = uVar12 >> 0x18;
      }
      iVar17 = iVar17 + 1;
      uVar12 = uVar12 << 8;
      iVar6 = 0;
    }
    uVar7 = (uint)*(byte *)(uVar7 * 2 + 0x43e89c + (uint)(uVar7 < local_20));
    DAT_00489350 = iVar17;
    DAT_00489354 = uVar12;
    DAT_0048935c = uVar11;
    DAT_00489364 = iVar6;
  } while (uVar7 != 0);
  *(byte *)(DAT_0043e6e4 + uVar4) = local_20;
  *(byte *)(DAT_0043e6e8 + local_38) = local_20;
  uVar7 = DAT_004891e0;
  DAT_004891cc = DAT_004891cc + (uint)local_20;
  DAT_004891b4 = DAT_004891e8 - local_2c & DAT_004891e0;
  if (local_20 == 0xff) {
    DAT_004891d0 = DAT_004891d0 + 1;
    DAT_004891dc = (char *)0x0;
  }
  else {
    DAT_004891dc = (char *)(DAT_0043e6ec + (local_20 + local_2c & DAT_004891e0));
    DAT_004891d0 = 0;
  }
  uVar4 = DAT_004891e4;
  uVar11 = DAT_004891d8;
  uVar12 = DAT_004891e8;
  do {
    uVar11 = uVar11 * 0x100 + (uint)*(byte *)(DAT_0043e6ec + uVar12);
    uVar12 = uVar12 + 1 & uVar7;
    uVar8 = DAT_00483fd4;
    if (DAT_00483fd4 < DAT_00483fc4) {
      if (DAT_00483fc8 == DAT_00483fd0) {
        codec_refill_input(DAT_0043e6ec,uVar4);
        uVar4 = extraout_EDX;
      }
      iVar14 = DAT_0043e6ec;
      DAT_00483fd4 = DAT_00483fd4 + 1;
      bVar9 = ~*(byte *)(DAT_0043e4b8 + DAT_00483fc8);
      uVar8 = CONCAT31((int3)((uint)DAT_00483fc8 >> 8),bVar9);
      DAT_00483fc8 = DAT_00483fc8 + 1;
      *(byte *)(DAT_0043e6ec + uVar4) = bVar9;
      if (uVar4 < 0x100) {
        *(byte *)(iVar14 + DAT_004891ec + uVar4) = bVar9;
      }
      uVar4 = uVar4 + 1 & uVar7;
    }
    local_20 = local_20 - 1;
  } while (local_20 != 0);
  DAT_004891d8 = uVar11;
  DAT_004891e8 = uVar12;
  DAT_004891e4 = uVar4;
  return CONCAT44(param_2,CONCAT31((int3)(uVar8 >> 8),1));
}
