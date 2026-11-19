/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00416390 | FUN_00416390 | probable
 * Set two PPM configuration bytes only while the model is uninitialized.
 */
// [UHARC function map]
// Original: FUN_00416390 @ 00416390
// Responsibility: Set two PPM configuration bytes only while the model is uninitialized.
// Module: ppm_model
// Confidence: probable
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:18884: Returns zero when 0x43d4f4 is
// set; otherwise stores AL and DL in 0x43d4f5/0x43d4f6. Init sets that flag and free clears it;
// exact user-facing option names are not inferred.
// [/UHARC function map]

undefined1 __fastcall ppm_configure_before_init(undefined4 param_1,undefined1 param_2)

{
  undefined1 in_AL;
  
  if (DAT_0043d4f4 == '\0') {
    DAT_0043d4f5 = in_AL;
    DAT_0043d4f6 = param_2;
    return 1;
  }
  return 0;
}

/* 004163b0 | FUN_004163b0 | verified
 * Allocate and seed the PPM model and dictionary for order 24 through 39.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_004163b0 @ 004163b0
// Responsibility: Allocate and seed the PPM model and dictionary for order 24 through 39.
// Module: ppm_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:18901: Rejects order outside
// 0x18..0x27, sets initialized flag, sizes ring as 1<<((order%16)+10), allocates model banks and
// initializes probability tables through 0x417410. Corresponds to ppm_model_alloc in
// src/ppm_model.c.
// [/UHARC function map]

undefined8 __fastcall ppm_initialize(undefined4 param_1,int param_2)

{
  undefined1 in_AL;
  int iVar1;
  uint uVar2;
  undefined1 extraout_CL;
  undefined2 extraout_CX;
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
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 extraout_ECX_10;
  undefined4 extraout_ECX_11;
  undefined4 extraout_ECX_12;
  undefined4 extraout_ECX_13;
  undefined4 extraout_ECX_14;
  undefined4 extraout_ECX_15;
  undefined4 extraout_ECX_16;
  undefined4 extraout_ECX_17;
  undefined4 extraout_ECX_18;
  undefined4 extraout_ECX_19;
  undefined4 extraout_ECX_20;
  undefined4 extraout_ECX_21;
  undefined4 extraout_ECX_22;
  undefined4 extraout_ECX_23;
  undefined4 extraout_ECX_24;
  undefined2 extraout_DX;
  int extraout_EDX;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  undefined8 uVar6;
  
  if ((param_2 < 0x18) || (0x27 < param_2)) {
    return CONCAT44(param_2,1);
  }
  DAT_0043d4f4 = 1;
  DAT_0048392b = in_AL;
  codec_expand_cumulative_lookup_table();
  uVar3 = extraout_EDX % 0x10 + 10;
  DAT_004826b0 = 1 << ((byte)uVar3 & 0x1f);
  DAT_004826bc = DAT_004826b0 + -1;
  DAT_004826b4 = 0;
  DAT_00449088 = DAT_00449088 + DAT_004826b0 + 0x16b60;
  DAT_004826e4 = 0;
  uVar6 = crt_malloc(uVar3 & 0xff,uVar3);
  DAT_0043a21c = (int)uVar6;
  if (DAT_0043a21c == 0) {
    return CONCAT44((int)((ulonglong)uVar6 >> 0x20),2);
  }
  iVar4 = CONCAT22((short)((ulonglong)uVar6 >> 0x30),DAT_00449088._2_2_) + 0x80;
  DAT_00449088._2_2_ = (short)iVar4;
  uVar6 = crt_malloc(extraout_ECX,iVar4);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a220 = (int)uVar6;
  if (DAT_0043a220 == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088._2_2_ = DAT_00449088._2_2_ + 0x54;
  uVar6 = crt_malloc(extraout_ECX_00,uVar5);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a224 = (int)uVar6;
  if (DAT_0043a224 == 0) {
    return CONCAT44(uVar5,2);
  }
  iVar4 = CONCAT22(extraout_var,DAT_00449088._2_2_) + 0x20;
  DAT_00449088._2_2_ = (short)iVar4;
  uVar6 = crt_malloc(iVar4,uVar5);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a228 = (int)uVar6;
  if (DAT_0043a228 == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088._2_2_ = DAT_00449088._2_2_ + 0x20;
  uVar6 = crt_malloc(extraout_ECX_01,uVar5);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a22c = (int)uVar6;
  if (DAT_0043a22c == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088._2_2_ = DAT_00449088._2_2_ + 4;
  uVar6 = crt_malloc(extraout_ECX_02,uVar5);
  DAT_0043a230 = (int)uVar6;
  if (DAT_0043a230 == 0) {
    return CONCAT44((int)((ulonglong)uVar6 >> 0x20),2);
  }
  iVar4 = CONCAT22((short)((ulonglong)uVar6 >> 0x30),DAT_00449088._2_2_) + 4;
  DAT_00449088 = CONCAT22((short)iVar4,(undefined2)DAT_00449088);
  uVar6 = crt_malloc(extraout_ECX_03,iVar4);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a234 = (int)uVar6;
  if (DAT_0043a234 == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088 = DAT_00449088 + 0x61e00;
  uVar6 = crt_malloc(extraout_ECX_04,uVar5);
  DAT_0043a25c = (int)uVar6;
  if (DAT_0043a25c == 0) {
    return CONCAT44((int)((ulonglong)uVar6 >> 0x20),2);
  }
  DAT_00449088 = DAT_00449088 + 0x61e00;
  uVar6 = crt_malloc(extraout_ECX_05,DAT_00449088);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a260 = (int)uVar6;
  if (DAT_0043a260 == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088 = DAT_00449088 + 0xc000;
  uVar6 = crt_malloc(DAT_00449088,uVar5);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a264 = (int)uVar6;
  if (DAT_0043a264 == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088 = DAT_00449088 + 0x602;
  uVar6 = crt_malloc(extraout_ECX_06,uVar5);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a268 = (int)uVar6;
  if (DAT_0043a268 == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088 = DAT_00449088 + 0xc0;
  uVar6 = crt_malloc(extraout_ECX_07,uVar5);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a26c = (int)uVar6;
  if (DAT_0043a26c == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088 = DAT_00449088 + 0xc0;
  uVar6 = crt_malloc(extraout_ECX_08,uVar5);
  uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
  DAT_0043a270 = (int)uVar6;
  if (DAT_0043a270 == 0) {
    return CONCAT44(uVar5,2);
  }
  DAT_00449088 = DAT_00449088 + 0x25800;
  uVar6 = crt_malloc(extraout_ECX_09,uVar5);
  DAT_0048038c = (int)uVar6;
  if (DAT_0048038c != 0) {
    DAT_00449088 = CONCAT22(DAT_00449088._2_2_ + 4,(undefined2)DAT_00449088);
    uVar6 = crt_malloc(extraout_ECX_10,(int)((ulonglong)uVar6 >> 0x20));
    DAT_0043a238 = (int)uVar6;
    uVar6 = CONCAT44(DAT_0043a238,DAT_0048038c);
    if (DAT_0043a238 != 0) {
      DAT_0043a23c = DAT_0043a224 + 0x140000;
      _DAT_0043a240 = DAT_0043a224 + 0x180000;
      _DAT_0043a244 = DAT_0043a224 + 0x200000;
      _DAT_0043a248 = DAT_0043a224 + 0x280000;
      _DAT_0043a24c = DAT_0043a224 + 0x2c0000;
      _DAT_0043a250 = DAT_0043a224 + 0x300000;
      _DAT_0043a254 = DAT_0043a224 + 0x340000;
      DAT_0043a258 = DAT_0043a224 + 0x500000;
      DAT_004826f8 = DAT_0043a238 + 0x10000;
      DAT_004826fc = DAT_0043a238 + 0x20000;
      DAT_00482700 = DAT_0043a238 + 0x30000;
      DAT_004826f4 = DAT_0043a238;
      crt_memset(_DAT_0043a254,0);
      crt_memset(extraout_ECX_11,0);
      crt_memset(extraout_ECX_12,0);
      crt_memset(extraout_ECX_13,0xff);
      crt_memset(extraout_ECX_14,0xff);
      crt_memset(extraout_ECX_15,0);
      crt_memset(extraout_ECX_16,0);
      crt_memset(extraout_ECX_17,0);
      crt_memset(extraout_ECX_18,0);
      crt_memset(extraout_ECX_19,0);
      crt_memset(extraout_ECX_20,0);
      crt_fill_words(extraout_ECX_21,DAT_0043a268 + 0x412);
      crt_fill_words(extraout_ECX_22,&DAT_00482d0c);
      crt_fill_words(extraout_ECX_23,&DAT_0048270a);
      crt_fill_words(extraout_ECX_24,&DAT_004832fe);
      crt_fill_words(6,&DAT_00482cdc);
      iVar4 = 0;
      _DAT_00482b0a = extraout_CX;
      do {
        iVar1 = iVar4 + 4;
        *(undefined4 *)((int)&DAT_00480fe0 + iVar4) = 1;
        iVar4 = iVar1;
      } while (iVar1 != 0xc04);
      iVar4 = 0;
      do {
        iVar1 = iVar4 + 4;
        *(undefined4 *)((int)&DAT_004803dc + iVar4) = 0x4000;
        iVar4 = iVar1;
      } while (iVar1 != 0xc04);
      uVar3 = 0;
      do {
        uVar2 = uVar3 + 1;
        (&DAT_0048362a)[uVar3] = 0xff;
        uVar3 = uVar2;
      } while (uVar2 < 0x301);
      uVar3 = 0;
      do {
        uVar2 = uVar3 + 1;
        (&DAT_00483329)[uVar3] = 0;
        uVar3 = uVar2;
      } while (uVar2 < 0x301);
      ppm_seed_probability_tables();
      DAT_004826e0 = 0xffffffff;
      DAT_004826d4 = 0xffffffff;
      DAT_004826d8 = 0;
      DAT_004826b8 = 0;
      DAT_004826c0 = 0;
      DAT_004826c8 = -1;
      DAT_004826cc = codec_get_progress_boundaries();
      DAT_004826d0 = 0;
      DAT_004826e8 = 0;
      DAT_004826dc = 1;
      DAT_004826c4 = 1;
      DAT_004826a8 = 1;
      _DAT_0048269c = 0;
      DAT_004826a0 = 0;
      DAT_004826a4 = 0;
      DAT_004826ac = 0;
      DAT_004803c0 = 0;
      DAT_004803d4 = 0;
      DAT_004803d0 = 0;
      _DAT_00468710 = 0;
      _DAT_00468714 = 0;
      _DAT_00468718 = 0;
      _DAT_0046871c = 0;
      _DAT_00468720 = 0;
      _DAT_00468724 = 0;
      DAT_004803bc = 0;
      DAT_004803b8 = 0;
      DAT_00480388 = 0;
      DAT_00482704 = (undefined1)extraout_DX;
      DAT_004803cc = DAT_00483fc4;
      DAT_00483931 = 0;
      DAT_0048392e = 0;
      DAT_0048330e = 0;
      DAT_00483310 = (undefined1)((ushort)extraout_DX >> 8);
      uVar3 = 0xfffff800;
      DAT_00482705 = DAT_00482704;
      DAT_00482706 = DAT_00482704;
      DAT_00482707 = DAT_00482704;
      DAT_00482708 = DAT_00482704;
      DAT_00482709 = DAT_00482704;
      DAT_0048330f = DAT_00482704;
      DAT_00483311 = extraout_CL;
      DAT_0048392c = extraout_CL;
      DAT_0048392d = extraout_CL;
      DAT_0048392f = DAT_00482704;
      DAT_00483930 = DAT_00482704;
      DAT_00483932 = DAT_00483310;
      DAT_00483933 = DAT_00482704;
      DAT_00483934 = DAT_00482704;
      DAT_00483935 = DAT_00482704;
      DAT_00483936 = DAT_00483310;
      DAT_0048393f = extraout_CL;
      DAT_00483944 = extraout_CL;
      DAT_00483946 = DAT_00482704;
      do {
        uVar2 = uVar3 & 0xfff;
        iVar4 = -uVar3;
        uVar3 = uVar3 + 1;
        (&DAT_0045ecd0)[uVar2] = iVar4;
      } while ((int)uVar3 < 0);
      uVar3 = 0;
      do {
        uVar2 = uVar3 & 0xfff;
        (&DAT_0045ecd0)[uVar2] = uVar3;
        uVar3 = uVar3 + 1;
      } while ((int)uVar3 < 0x800);
      if ((DAT_004826cc != 0) && (DAT_00437319 != '\0')) {
        DAT_004826c8 = 0;
        for (uVar2 = 0; *(int *)(DAT_004826cc + uVar2) - DAT_004826c8 != 0xfb670; uVar2 = uVar2 + 4)
        {
          DAT_004826c8 = *(int *)(DAT_004826cc + uVar2);
        }
      }
      if (DAT_004826c8 == 0) {
        DAT_00483939 = 10;
        return (ulonglong)uVar2 << 0x20;
      }
      DAT_00483939 = 0;
      return (ulonglong)uVar2 << 0x20;
    }
  }
  DAT_0048038c = (int)uVar6;
  return CONCAT44((int)((ulonglong)uVar6 >> 0x20),2);
}

/* 00416bc0 | FUN_00416bc0 | verified
 * Release PPM ring and model allocations and clear initialized flag.
 */
// [UHARC function map]
// Original: FUN_00416bc0 @ 00416bc0
// Responsibility: Release PPM ring and model allocations and clear initialized flag.
// Module: ppm_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:19195: Repeatedly calls allocator
// release 0x40ca70 for banks 0x43a21c..0x43a270 plus prediction cache, clears 0x43d4f4. Corresponds
// to ppm_model_free.
// [/UHARC function map]

void ppm_release(void)

{
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  undefined4 extraout_EDX_05;
  undefined4 extraout_EDX_06;
  undefined4 extraout_EDX_07;
  undefined4 extraout_EDX_08;
  undefined4 extraout_EDX_09;
  undefined4 extraout_EDX_10;
  undefined4 extraout_EDX_11;
  
  crt_free();
  DAT_0048038c = 0;
  crt_free();
  DAT_0043a270 = extraout_EDX;
  crt_free();
  DAT_0043a26c = extraout_EDX_00;
  crt_free();
  DAT_0043a268 = extraout_EDX_01;
  crt_free();
  DAT_0043a264 = extraout_EDX_02;
  crt_free();
  DAT_0043a260 = extraout_EDX_03;
  crt_free();
  DAT_0043a25c = extraout_EDX_04;
  crt_free();
  DAT_0043a234 = extraout_EDX_05;
  crt_free();
  DAT_0043a230 = extraout_EDX_06;
  crt_free();
  DAT_0043a22c = extraout_EDX_07;
  crt_free();
  DAT_0043a228 = extraout_EDX_08;
  crt_free();
  DAT_0043a224 = extraout_EDX_09;
  crt_free();
  DAT_0043a220 = extraout_EDX_10;
  crt_free();
  DAT_0043a21c = extraout_EDX_11;
  DAT_0043d4f4 = 0;
  return;
}

/* 00416cb0 | FUN_00416cb0 | verified
 * Quarter frequencies in the 20-byte secondary records and reduce their histories.
 */
// [UHARC function map]
// Original: FUN_00416cb0 @ 00416cb0
// Responsibility: Quarter frequencies in the 20-byte secondary records and reduce their histories.
// Module: ppm_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:19246: Iterates 0x20000>>byte_class
// records with stride 0x14, quarters eight symbol counts, halves byte 0x11 and rebuilds total at
// 0x12. Matches rescale_rec2_table in src/ppm_model.c.
// [/UHARC function map]

void ppm_rescale_secondary_records(void)

{
  byte *pbVar1;
  byte bVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  
  iVar4 = 0;
  for (uVar5 = 0; uVar5 < (uint)(0x20000 >> (DAT_00483936 & 0x1f)); uVar5 = uVar5 + 1) {
    pbVar1 = (byte *)(DAT_0043a224 + iVar4);
    if (*pbVar1 != 0) {
      bVar2 = 8;
      cVar3 = '\0';
      do {
        bVar2 = bVar2 - 1;
        pbVar1[bVar2 + 1] = pbVar1[bVar2 + 1] >> 2;
        cVar3 = cVar3 + pbVar1[bVar2 + 1];
      } while (bVar2 != 0);
      if (cVar3 == '\0') {
        bVar2 = 0;
      }
      else {
        bVar2 = (char)((int)(uint)*pbVar1 >> 2) + 1;
      }
      *pbVar1 = bVar2;
      pbVar1[0x11] = pbVar1[0x11] >> 1;
      pbVar1[0x13] = pbVar1[0x13] & 0xf;
      pbVar1[0x12] = cVar3 + *pbVar1;
      if (pbVar1[pbVar1[0x13] + 1] == 0) {
        pbVar1[0x13] = 0;
      }
    }
    iVar4 = iVar4 + 0x14;
  }
  return;
}

/* 00416d40 | FUN_00416d40 | verified
 * Quarter primary-record counts and compact empty collision-chain slots.
 */
// [UHARC function map]
// Original: FUN_00416d40 @ 00416d40
// Responsibility: Quarter primary-record counts and compact empty collision-chain slots.
// Module: ppm_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:19287: Walks 32-byte records across
// eight 0x8000-slot banks, quarters twelve counts, moves higher collision entries when a record
// becomes empty and reduces history metadata. Matches quarter_rec1 in ppm_model.c.
// [/UHARC function map]

void ppm_rescale_primary_records(void)

{
  int iVar1;
  byte bVar2;
  char cVar4;
  byte *pbVar3;
  uint uVar5;
  int iVar6;
  byte *pbVar7;
  byte *pbVar8;
  uint local_1c;
  
  local_1c = 0;
LAB_00416d4e:
  do {
    pbVar8 = (byte *)(local_1c * 0x20 + DAT_0043a220);
    if (*pbVar8 != 0) {
      uVar5 = 0xc;
      do {
        bVar2 = (char)uVar5 - 1;
        cVar4 = (char)(uVar5 >> 8) + (pbVar8[bVar2 + 1] >> 2);
        uVar5 = (uint)CONCAT11(cVar4,bVar2);
        pbVar8[bVar2 + 1] = pbVar8[bVar2 + 1] >> 2;
      } while (bVar2 != 0);
      if (cVar4 == '\0') {
        iVar6 = local_1c << 5;
        uVar5 = local_1c;
        while( true ) {
          uVar5 = uVar5 + 0x8000;
          iVar6 = iVar6 + 0x100000;
          if ((0x3ffff < uVar5) || (pbVar3 = (byte *)(DAT_0043a220 + iVar6), *pbVar3 == 0)) break;
          pbVar7 = pbVar3;
          for (iVar1 = 8; iVar1 != 0; iVar1 = iVar1 + -1) {
            *(undefined4 *)pbVar8 = *(undefined4 *)pbVar7;
            pbVar7 = pbVar7 + 4;
            pbVar8 = pbVar8 + 4;
          }
          for (iVar1 = 0; iVar1 != 0; iVar1 = iVar1 + -1) {
            *pbVar8 = *pbVar7;
            pbVar7 = pbVar7 + 1;
            pbVar8 = pbVar8 + 1;
          }
          pbVar8 = pbVar3;
        }
        local_1c = local_1c - 0x8000;
        *pbVar8 = 0;
      }
      else {
        *pbVar8 = (char)((int)(uint)*pbVar8 >> 2) + 1;
        pbVar8[0x19] = (byte)((int)(uint)(pbVar8[0x19] & 0x3f) >> 1);
        pbVar8[0x1a] = pbVar8[0x1a] & 0xf;
        pbVar8[0x1b] = 0;
        if (pbVar8[pbVar8[0x1a] + 1] == 0) {
          pbVar8[0x1a] = 0;
        }
      }
      local_1c = local_1c + 0x8000;
      if (local_1c < 0x40000) goto LAB_00416d4e;
    }
    local_1c = (local_1c & 0x7fff) + 1;
    if (0x7fff < local_1c) {
      return;
    }
  } while( true );
}

/* 00416e60 | FUN_00416e60 | verified
 * Promote to binary-class mode by rebuilding model history from the window.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00416e60 @ 00416e60
// Responsibility: Promote to binary-class mode by rebuilding model history from the window.
// Module: ppm_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:19358: Replays window history into
// hash/primary records, restores counters, calls 0x417410 and sets byte-class 0x483936 to 1 and
// promotion boundary to -1. Corresponds to ppm_promote_to_bc1 in src/ppm_model.c.
// [/UHARC function map]

void ppm_promote_binary_model(void)

{
  byte *pbVar1;
  byte bVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  uint *puVar6;
  byte *pbVar7;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  byte bVar8;
  undefined1 extraout_DL;
  ushort uVar9;
  uint uVar10;
  uint uVar11;
  uint *puVar12;
  byte *pbVar13;
  char *pcVar14;
  char cVar15;
  undefined4 *puVar16;
  undefined4 *puVar17;
  undefined1 local_12c [256];
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  uint local_20;
  uint local_1c;
  
  local_28 = DAT_004826dc;
  local_24 = DAT_004826c4;
  local_2c = DAT_004826a8;
  uVar11 = 0;
  uVar10 = DAT_004826b4;
  do {
    uVar4 = uVar11 + 1;
    local_12c[uVar11] = *(undefined1 *)((int)DAT_0043a21c + uVar10);
    uVar10 = uVar10 + 1 & DAT_004826bc;
    uVar11 = uVar4;
  } while (uVar4 < 0x100);
  uVar11 = DAT_004826b0 - 0x140U >> 1;
  local_20 = DAT_004826b4 + 0x140 & DAT_004826bc;
  uVar10 = local_20 + uVar11 & DAT_004826bc;
  if (DAT_004803c0 < uVar11) {
    uVar10 = 0;
  }
  DAT_0048393f = '\0';
  uVar11 = local_20;
  uVar4 = local_20;
  if (uVar10 != DAT_004826b4) {
    do {
      bVar8 = ~*(byte *)(uVar10 + (int)DAT_0043a21c);
      uVar9 = CONCAT11(DAT_0048393f,bVar8);
      uVar11 = uVar4 + 1 & DAT_004826bc;
      if (DAT_0048393f == '\x01') {
        DAT_0048393f = '\0';
        bVar8 = (&DAT_0043dd1a)[(DAT_00483942 - 0xa6) * 0xb + (uVar9 & 0xff)];
LAB_00416f4c:
        *(byte *)(uVar4 + (int)DAT_0043a21c) = ~bVar8;
      }
      else {
        if ((bVar8 < 0x80) && (DAT_0048393f == '\0')) goto LAB_00416f4c;
        bVar2 = (&DAT_0043dcc0)[bVar8];
        uVar11 = uVar4 + 1 & DAT_004826bc;
        if (bVar2 < 200) {
          if (bVar2 == 100) {
            DAT_0048393f = '\x01';
            uVar11 = uVar4;
            DAT_00483942 = bVar8;
          }
          else if (bVar2 == 99) {
            DAT_0048393f = ' ';
            uVar11 = uVar4;
          }
          else {
            pcVar14 = (&PTR_DAT_0043d664)[bVar2];
            cVar15 = (&DAT_0043d7f4)[bVar2];
            if (DAT_0048393f != '\0') {
              cVar3 = *pcVar14;
              pcVar14 = pcVar14 + 1;
              *(char *)(uVar4 + (int)DAT_0043a21c) = cVar3 + ' ';
              cVar15 = cVar15 + -1;
              DAT_0048393f = '\0';
              uVar4 = uVar11;
            }
            do {
              uVar11 = DAT_004826bc;
              *(char *)((int)DAT_0043a21c + uVar4) = *pcVar14;
              uVar11 = uVar4 + 1 & uVar11;
              pcVar14 = pcVar14 + 1;
              if (uVar10 == uVar11) break;
              cVar15 = cVar15 + -1;
              uVar4 = uVar11;
            } while (cVar15 != '\0');
          }
        }
        else {
          *(byte *)((int)DAT_0043a21c + uVar4) = ~(bVar8 - DAT_0048393f);
          DAT_0048393f = '\0';
        }
      }
      if (uVar10 == uVar11) break;
      uVar10 = uVar10 + 1 & DAT_004826bc;
      uVar4 = uVar11;
    } while (uVar10 != DAT_004826b4);
  }
  DAT_0048393f = 0;
  DAT_004826e4 = (DAT_004826e4 + uVar11) - DAT_004826b4 & DAT_004826bc;
  uVar10 = 0;
  DAT_004826b4 = uVar11;
  do {
    (&DAT_0046b608)[uVar11 & 0xff] = 1;
    uVar4 = DAT_004826bc;
    *(undefined1 *)((int)DAT_0043a21c + uVar11) = local_12c[uVar10];
    uVar10 = uVar10 + 1;
    uVar11 = uVar11 + 1 & uVar4;
  } while (uVar10 < 0x100);
  iVar5 = 0x40;
  uVar11 = local_20;
  do {
    puVar16 = DAT_0043a21c;
    uVar11 = uVar11 - 1 & DAT_004826bc;
    *(undefined1 *)(uVar11 + (int)DAT_0043a21c) = 0;
    iVar5 = iVar5 + -1;
  } while (iVar5 != 0);
  puVar17 = (undefined4 *)(DAT_004826b0 + (int)puVar16);
  uVar11 = -(int)puVar17 & 3;
  uVar4 = 0x100 - uVar11;
  uVar10 = uVar4;
  if (uVar4 != 0 && uVar11 < 0x101) {
    for (; uVar11 != 0; uVar11 = uVar11 - 1) {
      *(undefined1 *)puVar17 = *(undefined1 *)puVar16;
      puVar16 = (undefined4 *)((int)puVar16 + 1);
      puVar17 = (undefined4 *)((int)puVar17 + 1);
    }
    uVar10 = uVar4 & 3;
    for (uVar4 = uVar4 >> 2; uVar11 = 0, uVar4 != 0; uVar4 = uVar4 - 1) {
      *puVar17 = *puVar16;
      puVar16 = puVar16 + 1;
      puVar17 = puVar17 + 1;
    }
  }
  for (iVar5 = uVar11 + uVar10; iVar5 != 0; iVar5 = iVar5 + -1) {
    *(undefined1 *)puVar17 = *(undefined1 *)puVar16;
    puVar16 = (undefined4 *)((int)puVar16 + 1);
    puVar17 = (undefined4 *)((int)puVar17 + 1);
  }
  ppm_rescale_primary_records();
  crt_memset(extraout_ECX,extraout_DL);
  crt_memset(extraout_ECX_00,0xff);
  crt_memset(extraout_ECX_01,0xff);
  crt_memset(extraout_ECX_02,0);
  crt_memset(extraout_ECX_03,0);
  _DAT_0048269c = 0;
  DAT_004826a0 = 0;
  DAT_004826a4 = 0;
  DAT_00483938 = 0;
  DAT_0048393b = 0;
  uVar11 = local_20;
  if (((DAT_004826b4 + DAT_004826b0) - local_20 & DAT_004826bc) < 0x8001) {
    local_1c = 0xffffffff;
  }
  else {
    local_1c = DAT_004826bc & DAT_004826b4 - 0x8000;
  }
LAB_004170cd:
  if (uVar11 == DAT_004826b4) {
    DAT_004826dc = local_28;
    DAT_004826c4 = local_24;
    DAT_004826a8 = local_2c;
    ppm_seed_probability_tables();
    if (DAT_0048392b == '\x01') {
      DAT_004826d0 = DAT_004826ac;
    }
    else {
      DAT_004826d0 = DAT_00483fd8;
    }
    DAT_004826e0 = 0xffffffff;
    DAT_00483936 = 1;
    return;
  }
  puVar12 = (uint *)(DAT_0043a228 + ((_DAT_0048269c >> 0xd ^ _DAT_0048269c) & 0x3ffff) * 8);
  puVar6 = (uint *)((((DAT_004826a0 >> 0xf ^ DAT_004826a0) << 6 ^
                      (_DAT_0048269c ^ _DAT_0048269c >> 0xf) << 4 ^
                     DAT_004826a4 >> 0xf ^ DAT_004826a4) & 0x3ffff) * 8 + 4 + DAT_0043a22c);
  uVar10 = puVar6[-1];
  *puVar6 = uVar10;
  puVar6[-1] = uVar11;
  puVar12[1] = _DAT_0048269c;
  *puVar12 = uVar11;
  if (uVar11 == local_1c) {
    local_1c = 0xffffffff;
LAB_00417174:
    DAT_00481c48 = _DAT_0048269c;
    DAT_00481c38 = (_DAT_0048269c ^ _DAT_0048269c >> 0xd) & 0x7fff;
    iVar5 = DAT_00481c38 << 5;
    do {
      pbVar13 = (byte *)(DAT_0043a220 + iVar5);
      if (*pbVar13 == 0) {
        DAT_00481c38._2_2_ = DAT_00481c38._2_2_ + 4;
        break;
      }
      if (_DAT_0048269c == *(uint *)(pbVar13 + 0x1c)) {
        DAT_00483947 = 0xff;
        uVar10 = (uint)pbVar13[1];
        DAT_00481c1c = (uint)*pbVar13;
        pbVar7 = pbVar13;
        goto LAB_004171c8;
      }
      DAT_00481c38 = DAT_00481c38 + 0x8000;
      iVar5 = iVar5 + 0x100000;
    } while (DAT_00481c38 < 0x40000);
    goto LAB_004171dc;
  }
  if (local_1c == 0xffffffff) goto LAB_00417174;
  goto LAB_004171f7;
  while( true ) {
    pbVar1 = pbVar7 + 2;
    uVar10 = (uint)*pbVar1;
    pbVar7 = pbVar7 + 1;
    if (*pbVar1 == 0) break;
LAB_004171c8:
    DAT_00481c1c = DAT_00481c1c + uVar10;
    if (pbVar13 + 0xc <= pbVar7 + 1) break;
  }
LAB_004171dc:
  ppm_update_primary_record(uVar10);
LAB_004171f7:
  DAT_004826a4 = DAT_004826a4 * 0x100 + (DAT_004826a0 >> 0x18);
  DAT_004826a0 = DAT_004826a0 * 0x100 + (_DAT_0048269c >> 0x18);
  _DAT_0048269c = _DAT_0048269c * 0x100 + (uint)*(byte *)(uVar11 + (int)DAT_0043a21c);
  uVar11 = uVar11 + 1 & DAT_004826bc;
  goto LAB_004170cd;
}

/* 00417410 | FUN_00417410 | verified
 * Seed binary predictors, escape probabilities and secondary estimators.
 */
// [UHARC function map]
// Original: FUN_00417410 @ 00417410
// Responsibility: Seed binary predictors, escape probabilities and secondary estimators.
// Module: ppm_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:19599: Loops over 32,128 and 8
// categories using priors 0x43e130/0x43e170/0x43e1b0/0x43e1d0 and constants 0x1000/0x800. Exact
// seed_prob_tables structure in ppm_model.c.
// [/UHARC function map]

void ppm_seed_probability_tables(void)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  int local_68;
  int local_64;
  int local_60;
  int local_5c;
  int local_58;
  int local_54;
  int local_48;
  int local_44;
  int local_40;
  int local_3c;
  
  uVar7 = 0;
  local_68 = 0;
  iVar5 = 0;
  do {
    iVar1 = 0;
    iVar2 = local_68;
    do {
      iVar4 = (*(int *)((int)&DAT_0043e130 + iVar1) + (uVar7 & 4) + (uint)(0xf < uVar7) * 8 &
              0x7ffff) << 7;
      iVar1 = iVar1 + 4;
      *(int *)(&DAT_0047d308 + iVar2) = iVar4;
      *(int *)(&DAT_00477e08 + iVar2) = iVar4;
      iVar2 = iVar2 + 4;
    } while (iVar1 != 0x40);
    uVar7 = uVar7 + 1;
    local_68 = local_68 + 0x40;
    *(undefined4 *)((int)&DAT_0047ce88 + iVar5) = 0x1000;
    *(int *)((int)&DAT_00478a08 + iVar5) = *(int *)((int)&DAT_0043e1f4 + iVar5) << 7;
    iVar5 = iVar5 + 4;
  } while (uVar7 < 0x20);
  uVar7 = 0;
  local_58 = 0;
  do {
    iVar2 = 0;
    iVar5 = local_58;
    do {
      iVar1 = (uint)(7 < uVar7) * 4;
      iVar4 = (uint)(0x3f < uVar7) * 4;
      if (uVar7 < 0x10) {
        *(uint *)(&DAT_00478608 + iVar5 * 4) =
             (*(int *)((int)&DAT_0043e170 + iVar2) + iVar1 & 0x7ffffU) << 7;
      }
      if (uVar7 < 0x20) {
        *(uint *)(&DAT_0047fb08 + iVar5 * 4) =
             (*(int *)((int)&DAT_0043e170 + iVar2) + (uint)(0xf < uVar7) * 4 & 0x7ffff) << 7;
      }
      if (uVar7 < 0x10) {
        *(uint *)(&DAT_0047aa88 + iVar5 * 4) =
             (*(int *)((int)&DAT_0043e170 + iVar2) + iVar1 & 0x7ffffU) << 7;
      }
      iVar1 = *(int *)((int)&DAT_0043e170 + iVar2);
      *(uint *)(&DAT_0047ae88 + iVar5 * 4) =
           (*(int *)((int)&DAT_0043e170 + iVar2) + iVar4 & 0x7ffffU) << 7;
      *(uint *)(&DAT_00478a88 + iVar5 * 4) = ((uint)(0xf < uVar7) + iVar1 + iVar4 & 0x7ffff) << 7;
      iVar2 = iVar2 + 4;
      *(uint *)(&DAT_0047db08 + iVar5 * 4) = (iVar4 + (uint)(0xf < uVar7) + iVar1 & 0x7ffff) << 7;
      iVar5 = iVar5 + 1;
    } while (iVar2 != 0x40);
    local_58 = local_58 + 0x10;
    uVar7 = uVar7 + 1;
  } while (uVar7 < 0x80);
  uVar7 = 0;
  local_54 = 0;
  local_64 = 0;
  local_5c = 0;
  local_60 = 0x400;
  do {
    uVar6 = 0;
    local_44 = uVar7 << 10;
    local_40 = local_54;
    local_48 = -local_54;
    local_3c = local_44;
    do {
      uVar3 = 0;
      iVar5 = local_3c;
      do {
        iVar2 = uVar3 * 4 + local_44;
        *(undefined4 *)(&DAT_00475a08 + iVar2) = 0x1000;
        if (uVar6 < uVar7) {
          *(int *)(&DAT_00475a08 + iVar2) =
               *(int *)(&DAT_00475a08 + iVar2) - *(int *)(&DAT_0043e1b0 + local_40);
        }
        if (uVar7 < uVar6) {
          *(int *)(&DAT_00475a08 + iVar5) =
               *(int *)(&DAT_00475a08 + iVar5) + *(int *)(&DAT_0043e1b0 + local_48);
        }
        uVar3 = uVar3 + 1;
        iVar5 = iVar5 + 4;
      } while (uVar3 < 0x20);
      uVar6 = uVar6 + 1;
      local_44 = local_44 + 0x80;
      local_40 = local_40 + -4;
      local_48 = local_48 + 4;
      local_3c = local_3c + 0x80;
    } while (uVar6 < 8);
    uVar6 = 0;
    iVar5 = local_64;
    do {
      uVar3 = uVar6 & 1;
      uVar6 = uVar6 + 1;
      *(uint *)(&DAT_00477a08 + iVar5) = ((&DAT_0043e1d0)[uVar3 + uVar7] & 0x7ffff) << 7;
      iVar5 = iVar5 + 4;
    } while (uVar6 < 0x20);
    uVar6 = 0;
    iVar5 = local_5c;
    do {
      uVar3 = uVar6 & 1;
      uVar6 = uVar6 + 1;
      *(uint *)(&DAT_0046da08 + iVar5) = ((&DAT_0043e1d0)[uVar3 + uVar7] & 0x7ffff) << 7;
      iVar5 = iVar5 + 4;
    } while (uVar6 < 0x400);
    iVar5 = uVar7 << 10;
    do {
      iVar2 = iVar5 + 4;
      *(undefined4 *)((int)&DAT_0046ba08 + iVar5) = 0x800;
      iVar5 = iVar2;
    } while (iVar2 != local_60);
    uVar7 = uVar7 + 1;
    local_54 = local_54 + 4;
    local_64 = local_64 + 0x80;
    local_5c = local_5c + 0x1000;
    local_60 = local_60 + 0x400;
  } while (uVar7 < 8);
  return;
}

/* 00417750 | FUN_00417750 | verified
 * Reset PPM block tables, apply boundary maintenance and select/read a class.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00417750 @ 00417750
// Responsibility: Reset PPM block tables, apply boundary maintenance and select/read a class.
// Module: ppm_model
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:19740: Resets context counters and
// predictor state, may rescale primary/secondary records, encoder calls selector 0x421be0 and
// decoder reads one of ten classes. Corresponds to ppm_block_reset_tables and block-reset routines
// in ppm_model.c.
// [/UHARC function map]

void __fastcall ppm_reset_block_model(undefined4 param_1)

{
  short *psVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  undefined4 extraout_ECX;
  uint uVar5;
  undefined4 extraout_ECX_00;
  uint extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  uint extraout_ECX_07;
  uint extraout_ECX_08;
  uint extraout_ECX_09;
  undefined4 extraout_ECX_10;
  uint extraout_ECX_11;
  int extraout_ECX_12;
  undefined4 extraout_ECX_13;
  undefined4 extraout_ECX_14;
  int iVar6;
  uint extraout_EDX;
  int extraout_EDX_00;
  int extraout_EDX_01;
  int extraout_EDX_02;
  byte bVar7;
  undefined4 *puVar8;
  undefined4 *puVar9;
  int iVar10;
  undefined8 uVar11;
  
  iVar6 = 0;
  do {
    iVar2 = iVar6 + 4;
    *(uint *)((int)&DAT_00480fe0 + iVar6) = (uint)DAT_00483936;
    iVar6 = iVar2;
  } while (iVar2 != 0x824);
  iVar6 = 0;
  do {
    iVar2 = iVar6 + 4;
    *(undefined4 *)((int)&DAT_004803dc + iVar6) = 0x4000;
    iVar6 = iVar2;
  } while (iVar2 != 0x824);
  uVar5 = 0;
  do {
    uVar3 = uVar5 + 1;
    (&DAT_0048362a)[uVar5] = 0xff;
    uVar5 = uVar3;
  } while (uVar3 < 0x209);
  uVar5 = 0;
  do {
    uVar3 = uVar5 + 1;
    (&DAT_00483329)[uVar5] = 0;
    uVar5 = uVar3;
  } while (uVar3 < 0x209);
  if (DAT_00483936 != 0) {
    crt_memset(param_1,1);
    crt_memset(extraout_ECX_13,0);
    param_1 = extraout_ECX_14;
  }
  crt_memset(param_1,0);
  crt_memset(extraout_ECX,0);
  iVar6 = 0x60200;
  do {
    puVar8 = (undefined4 *)&DAT_0043e4c0;
    puVar9 = (undefined4 *)(DAT_0043a25c + iVar6);
    iVar6 = iVar6 + 0x200;
    uVar5 = -(int)puVar9 & 3;
    uVar4 = 0x200 - uVar5;
    uVar3 = uVar4;
    if (uVar4 != 0 && uVar5 < 0x201) {
      for (; uVar5 != 0; uVar5 = uVar5 - 1) {
        *(undefined1 *)puVar9 = *(undefined1 *)puVar8;
        puVar8 = (undefined4 *)((int)puVar8 + 1);
        puVar9 = (undefined4 *)((int)puVar9 + 1);
      }
      uVar3 = uVar4 & 3;
      for (uVar4 = uVar4 >> 2; uVar5 = 0, uVar4 != 0; uVar4 = uVar4 - 1) {
        *puVar9 = *puVar8;
        puVar8 = puVar8 + 1;
        puVar9 = puVar9 + 1;
      }
    }
    for (iVar2 = uVar5 + uVar3; iVar2 != 0; iVar2 = iVar2 + -1) {
      *(undefined1 *)puVar9 = *(undefined1 *)puVar8;
      puVar8 = (undefined4 *)((int)puVar8 + 1);
      puVar9 = (undefined4 *)((int)puVar9 + 1);
    }
  } while (iVar6 != 0x61e00);
  iVar6 = 0;
  do {
    psVar1 = (short *)(DAT_0043a25c + 0x60200 + iVar6);
    iVar6 = iVar6 + 2;
    *(short *)(DAT_0043a25c + 0x601fe + iVar6) = *psVar1 << 3;
  } while (iVar6 != 0x1c00);
  puVar9 = (undefined4 *)&DAT_0046b358;
  crt_fill_words(0x290,DAT_0043a260 + 0x60200);
  puVar8 = (undefined4 *)&DAT_0043a2cc;
  crt_fill_words(extraout_ECX_00,DAT_0043a268);
  iVar6 = 0;
  uVar5 = extraout_ECX_01;
  if (0 < (int)extraout_ECX_01) {
    for (; iVar6 != 0; iVar6 = iVar6 + -1) {
      *(undefined1 *)puVar9 = *(undefined1 *)puVar8;
      puVar8 = (undefined4 *)((int)puVar8 + 1);
      puVar9 = (undefined4 *)((int)puVar9 + 1);
    }
    uVar5 = extraout_ECX_01 & 3;
    for (uVar3 = extraout_ECX_01 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
      *puVar9 = *puVar8;
      puVar8 = puVar8 + 1;
      puVar9 = puVar9 + 1;
    }
  }
  for (; uVar5 != 0; uVar5 = uVar5 - 1) {
    *(undefined1 *)puVar9 = *(undefined1 *)puVar8;
    puVar8 = (undefined4 *)((int)puVar8 + 1);
    puVar9 = (undefined4 *)((int)puVar9 + 1);
  }
  do {
    ppm_rescale_literal_context();
  } while (extraout_EDX < 0x301);
  ppm_rescale_secondary_records();
  DAT_00481c54 = 0;
  DAT_00481c50 = 0;
  DAT_00481c44 = 0;
  DAT_00481c58 = 0x1ff;
  DAT_00481c30 = &DAT_00482278;
  crt_memset(0,0);
  DAT_00481c2c = &DAT_00481c5c;
  crt_memset(extraout_ECX_02,0);
  crt_memset(extraout_ECX_03,0);
  crt_memset(extraout_ECX_04,0);
  crt_memset(extraout_ECX_05,0);
  DAT_00481c18 = 1;
  DAT_00481bf0 = 1;
  iVar6 = 0;
  DAT_00481c10 = extraout_ECX_06;
  DAT_00481c14 = extraout_ECX_06;
  do {
    iVar2 = iVar6 + 4;
    *(undefined4 *)((int)&DAT_0046a748 + iVar6) = 0x9240;
    iVar6 = iVar2;
  } while (iVar2 != 0x400);
  DAT_00481bf4 = 0xff;
  _DAT_0046ab48 = 0;
  _DAT_0046ab4c = 0;
  DAT_0046b350 = 0;
  DAT_0046b354 = 0;
  DAT_00481be4 = 0;
  DAT_00481bf8 = 0;
  DAT_00481be8 = 0x91adc0;
  if (DAT_004826cc == 0) {
    DAT_004826d0 = DAT_00483fc4;
  }
  else {
    DAT_004826d0 = DAT_004826d0 + (0x40000 >> (DAT_00483936 * '\x02' & 0x1f));
    if (DAT_00483fc4 < DAT_004826d0) {
      DAT_004826d0 = DAT_00483fc4;
    }
    iVar6 = DAT_004826e8 * 4;
    while (*(uint *)(DAT_004826cc + iVar6) < DAT_004826d0) {
      iVar6 = iVar6 + 4;
      DAT_004826e8 = DAT_004826e8 + 1;
      if ((DAT_004826e0 <= *(uint *)(DAT_004826cc + iVar6)) ||
         (DAT_004826c8 <= *(uint *)(DAT_004826cc + iVar6))) break;
    }
    DAT_004826d0 = *(uint *)(DAT_004826cc + DAT_004826e8 * 4);
  }
  if (DAT_004826e8 != 0) {
    iVar2 = DAT_004826e8 * 4 + DAT_004826cc;
    iVar6 = *(int *)(iVar2 + -4);
    iVar10 = DAT_004826d0 - iVar6;
    if (1 < DAT_004826e8) {
      iVar6 = iVar6 - *(int *)(iVar2 + -8);
    }
    if (DAT_0048392b == '\x01') {
      uVar5 = DAT_004826ac;
    }
    else {
      uVar5 = DAT_00483fd8;
    }
    if ((iVar6 == 0x8f4d0) && (iVar10 == 0x2d9a22)) {
      ppm_rescale_primary_records();
      ppm_rescale_primary_records();
      uVar5 = extraout_ECX_07;
      iVar6 = extraout_EDX_00;
    }
    if ((iVar6 == 0x75a45) && (iVar10 == 0x68302)) {
      ppm_rescale_primary_records();
      uVar5 = extraout_ECX_08;
      iVar6 = extraout_EDX_01;
    }
    if (((iVar6 == 0x17e5f8) && (iVar10 == 0x2cc640)) ||
       ((iVar6 == 0x2cc640 && (iVar10 == 0x6af80)))) {
      ppm_rescale_primary_records();
      ppm_rescale_secondary_records();
      uVar5 = extraout_ECX_09;
      iVar6 = extraout_EDX_02;
    }
    if (((iVar6 == 0x388dc2) && (iVar10 == 0x16dd2e)) ||
       (((iVar6 == 0x7d4c0 && (iVar10 == 0x3c41e)) ||
        (((iVar6 != 0xfb670 && (iVar10 == 0xfb670)) && (DAT_004826c8 <= uVar5)))))) {
      crt_memset(uVar5,0);
      crt_memset(extraout_ECX_10,0);
      if (DAT_004826c8 <= extraout_ECX_11) {
        DAT_00483939 = 10;
      }
    }
  }
  if (DAT_0048392b == '\x01') {
    ppm_select_block_class();
    return;
  }
  DAT_00481c20 = 10;
  DAT_0048935c = DAT_0048935c / 10;
  uVar4 = DAT_00489358 / DAT_0048935c;
  bVar7 = (byte)uVar4;
  DAT_00481c24 = uVar4 & 0xff;
  uVar4 = uVar4 & 0xff;
  DAT_00481c28 = uVar4 + 1;
  uVar3 = DAT_00489358 - DAT_00481c24 * DAT_0048935c;
  uVar5 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
  while (uVar5 < 0x1000000) {
    uVar11 = codec_read_byte(uVar3,uVar5);
    uVar3 = extraout_ECX_12 << 8 | (uint)uVar11 & 0xff;
    uVar5 = (int)((ulonglong)uVar11 >> 0x20) << 8;
  }
  DAT_00489358 = uVar3;
  DAT_0048935c = uVar5;
  if (bVar7 != DAT_00483934) {
    DAT_004803c4 = *(undefined4 *)(&DAT_0043b268 + uVar4 * 4);
    DAT_004803c8 = *(undefined4 *)(&DAT_0043b240 + uVar4 * 4);
    DAT_00483930 = (&DAT_0043b2b8)[uVar4];
    if ((bVar7 == 5) || (bVar7 == 6)) {
      DAT_00483931 = 1;
    }
    else {
      DAT_00483931 = 0;
    }
    DAT_004803d0 = 0;
    DAT_00483932 = 0;
    DAT_0048392f = 0;
    DAT_00483934 = bVar7;
    if (4 < bVar7) {
      ppm_reset_class_predictor();
      return;
    }
  }
  return;
}
