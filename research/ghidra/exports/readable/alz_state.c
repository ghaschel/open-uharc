/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040f2a0 | FUN_0040f2a0 | verified
 * Set ALZ option bytes before initialization.
 */
// [UHARC function map]
// Original: FUN_0040f2a0 @ 0040f2a0
// Responsibility: Set ALZ option bytes before initialization.
// Module: alz_state
// Confidence: verified
// Evidence: Updates DAT_00439711/00439712/00439908 only while DAT_00439710 active flag is zero.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14003; function index body size 32 bytes.
// [/UHARC function map]

undefined1 __fastcall alz_configure_before_init(undefined4 param_1,undefined1 param_2)

{
  undefined1 in_AL;
  undefined1 unaff_BL;
  
  if (DAT_00439710 == '\0') {
    DAT_00439711 = in_AL;
    DAT_00439712 = param_2;
    DAT_00439908 = unaff_BL;
    return 1;
  }
  return 0;
}

/* 0040f2c0 | FUN_0040f2c0 | verified
 * Allocate and initialize ALZ dictionaries, model tables, match state and selected method class.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0040f2c0 @ 0040f2c0
// Responsibility: Allocate and initialize ALZ dictionaries, model tables, match state and selected
// method class.
// Module: alz_state
// Confidence: verified
// Evidence: Accepts method ranges 0x28..0x57, derives dictionary 1<<(method%16+10), allocates model
// arrays and seeds Fenwick/probability tables.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14022; function index body size 1972 bytes.
// [/UHARC function map]

undefined4 __fastcall alz_initialize(undefined4 param_1,int param_2)

{
  short *psVar1;
  undefined2 *puVar2;
  char in_AL;
  int iVar3;
  uint uVar4;
  uint uVar5;
  undefined2 extraout_CX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 uVar6;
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
  uint uVar7;
  int extraout_ECX_24;
  undefined1 extraout_DL;
  int extraout_EDX;
  undefined4 uVar8;
  int iVar9;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 *puVar10;
  undefined4 *puVar11;
  undefined4 *puVar12;
  undefined8 uVar13;
  
  DAT_0045ecbc = 0;
  if ((0x27 < param_2) && (param_2 < 0x38)) {
    DAT_0045ecbc = 1;
  }
  if ((0x37 < param_2) && (param_2 < 0x48)) {
    DAT_0045ecbc = 2;
  }
  if ((param_2 < 0x48) || (0x57 < param_2)) {
    if (DAT_0045ecbc == 0) {
      return 1;
    }
  }
  else {
    DAT_0045ecbc = 3;
  }
  DAT_00439710 = 1;
  DAT_0045ecba = in_AL;
  codec_expand_cumulative_lookup_table();
  iVar9 = extraout_EDX % 0x10 + 10;
  DAT_0045dcc0 = 1 << ((byte)iVar9 & 0x1f);
  DAT_0045dcc4 = DAT_0045dcc0 + -1;
  DAT_0045dcbc = DAT_0045dcc0 + -0xff;
  DAT_0045dc98 = 0;
  DAT_0045dcac = 0;
  DAT_00449088 = DAT_00449088 + DAT_0045dcc0 + 0x17007;
  DAT_0045dc90 = 0;
  uVar13 = crt_malloc(iVar9,extraout_EDX % 0x10);
  DAT_004373bc = (int)uVar13;
  if (DAT_004373bc != 0) {
    DAT_00449088 = DAT_00449088 + 0x81800;
    uVar13 = crt_malloc(extraout_ECX,(int)((ulonglong)uVar13 >> 0x20));
    DAT_004373c8 = (int)uVar13;
    if (DAT_004373c8 != 0) {
      DAT_00449088 = DAT_00449088 + 0x81800;
      uVar13 = crt_malloc(extraout_ECX_00,DAT_00449088);
      DAT_004373cc = (int)uVar13;
      if (DAT_004373cc != 0) {
        DAT_00449088 = DAT_00449088 + 0x7f2;
        uVar13 = crt_malloc(DAT_00449088,(int)((ulonglong)uVar13 >> 0x20));
        DAT_004373d4 = (int)uVar13;
        if (DAT_004373d4 != 0) {
          DAT_00449088 = DAT_00449088 + 0x25800;
          uVar13 = crt_malloc(extraout_ECX_01,(int)((ulonglong)uVar13 >> 0x20));
          DAT_0045cb84 = (int)uVar13;
          if (DAT_0045cb84 != 0) {
            DAT_00449088 = DAT_00449088 + 0x12c00;
            uVar13 = crt_malloc(extraout_ECX_02,(int)((ulonglong)uVar13 >> 0x20));
            DAT_0045cb60 = (int)uVar13;
            if (DAT_0045cb60 != 0) {
              DAT_00449088 = DAT_00449088 + 0x12c00;
              uVar13 = crt_malloc(extraout_ECX_03,(int)((ulonglong)uVar13 >> 0x20));
              DAT_0045cb7c = (int)uVar13;
              if (DAT_0045cb7c != 0) {
                uVar8 = CONCAT31((int3)((ulonglong)uVar13 >> 0x28),DAT_0045ecba);
                uVar13 = CONCAT44(uVar8,DAT_004373dc);
                _DAT_0045cb68 = 0;
                DAT_0045cb5c = 0;
                uVar6 = extraout_ECX_04;
                if (DAT_0045ecba == '\x01') {
                  if (DAT_00439711 != '\0') {
                    DAT_00449088 = DAT_00449088 + DAT_0045dcc0 * 8;
                    uVar13 = crt_malloc(extraout_ECX_04,DAT_00449088);
                    DAT_004373c4 = (int)uVar13;
                    if (DAT_004373c4 == 0) {
                      return 2;
                    }
                    iVar9 = CONCAT22((short)((ulonglong)uVar13 >> 0x30),DAT_00449088._2_2_) + 0x10;
                    DAT_00449088 = CONCAT22((short)iVar9,(undefined2)DAT_00449088);
                    uVar13 = crt_malloc(extraout_ECX_05,iVar9);
                    DAT_004373c0 = (int)uVar13;
                    if (DAT_004373c0 == 0) {
                      return 2;
                    }
                    crt_memset(extraout_ECX_06,0xff);
                    uVar6 = extraout_ECX_07;
                    uVar8 = extraout_EDX_00;
                  }
                  DAT_00449088 = CONCAT22(DAT_00449088._2_2_ + 4,(undefined2)DAT_00449088);
                  uVar13 = crt_malloc(uVar6,uVar8);
                  DAT_004373d0 = (int)uVar13;
                  if (DAT_004373d0 == 0) {
                    return 2;
                  }
                  DAT_00449088 = DAT_00449088 + 0x400;
                  uVar13 = crt_malloc(DAT_00449088,(int)((ulonglong)uVar13 >> 0x20));
                  DAT_004373d8 = (int)uVar13;
                  if (DAT_004373d8 == 0) {
                    return 2;
                  }
                  DAT_00449088 = DAT_00449088 + 0x400;
                  uVar13 = crt_malloc(extraout_ECX_08,(int)((ulonglong)uVar13 >> 0x20));
                  uVar6 = extraout_ECX_09;
                  if ((int)uVar13 == 0) {
                    DAT_004373dc = (int)uVar13;
                    return 2;
                  }
                }
                DAT_004373dc = (int)uVar13;
                iVar9 = CONCAT22((short)((uint)uVar6 >> 0x10),DAT_00449088._2_2_) + 1;
                DAT_00449088 = CONCAT22((short)iVar9,(undefined2)DAT_00449088);
                uVar13 = crt_malloc(iVar9,(int)((ulonglong)uVar13 >> 0x20));
                DAT_004373e0 = (int)uVar13;
                if (DAT_004373e0 != 0) {
                  crt_memset(extraout_ECX_10,0);
                  DAT_00449088 = CONCAT22(DAT_00449088._2_2_ + 4,(undefined2)DAT_00449088);
                  uVar13 = crt_malloc(extraout_ECX_11,extraout_EDX_01);
                  DAT_004373e8 = (int)uVar13;
                  if (DAT_004373e8 != 0) {
                    crt_memset(extraout_ECX_12,0);
                    DAT_00449088 = DAT_00449088 + 0x30;
                    uVar13 = crt_malloc(extraout_ECX_13,extraout_EDX_02);
                    DAT_00439904 = (int)uVar13;
                    if (DAT_00439904 != 0) {
                      crt_memset(extraout_ECX_14,0xff);
                      crt_memset(extraout_ECX_15,0);
                      crt_memset(extraout_ECX_16,0);
                      crt_memset(extraout_ECX_17,0);
                      crt_fill_words(extraout_ECX_18,DAT_004373d4 + 0x602);
                      iVar9 = 0;
                      do {
                        iVar3 = iVar9 + 4;
                        *(undefined4 *)((int)&DAT_0045cc94 + iVar9) = 0x4000;
                        iVar9 = iVar3;
                      } while (iVar3 != 0xfe4);
                      crt_fill_words(extraout_ECX_19,&DAT_0045e4c0);
                      crt_fill_words(extraout_ECX_20,&DAT_0045dcce);
                      crt_fill_words(extraout_ECX_21,&DAT_0045dcce);
                      crt_fill_words(extraout_ECX_22,&DAT_0045eca2);
                      crt_fill_words(extraout_ECX_23,&DAT_0045e490);
                      iVar9 = 0x7f200;
                      _DAT_0045e2ce = 6;
                      do {
                        puVar11 = (undefined4 *)&DAT_0043e4c0;
                        puVar12 = (undefined4 *)(DAT_004373c8 + iVar9);
                        iVar9 = iVar9 + 0x200;
                        uVar7 = -(int)puVar12 & 3;
                        uVar4 = 0x200 - uVar7;
                        uVar5 = uVar4;
                        if (uVar4 != 0 && uVar7 < 0x201) {
                          for (; uVar7 != 0; uVar7 = uVar7 - 1) {
                            *(undefined1 *)puVar12 = *(undefined1 *)puVar11;
                            puVar11 = (undefined4 *)((int)puVar11 + 1);
                            puVar12 = (undefined4 *)((int)puVar12 + 1);
                          }
                          uVar5 = uVar4 & 3;
                          for (uVar4 = uVar4 >> 2; uVar7 = 0, uVar4 != 0; uVar4 = uVar4 - 1) {
                            *puVar12 = *puVar11;
                            puVar11 = puVar11 + 1;
                            puVar12 = puVar12 + 1;
                          }
                        }
                        for (iVar3 = uVar7 + uVar5; iVar3 != 0; iVar3 = iVar3 + -1) {
                          *(undefined1 *)puVar12 = *(undefined1 *)puVar11;
                          puVar11 = (undefined4 *)((int)puVar11 + 1);
                          puVar12 = (undefined4 *)((int)puVar12 + 1);
                        }
                      } while (iVar9 != 0x81800);
                      iVar9 = 0;
                      do {
                        psVar1 = (short *)(DAT_004373c8 + 0x7f200 + iVar9);
                        iVar9 = iVar9 + 2;
                        *(short *)(DAT_004373c8 + 0x7f1fe + iVar9) = *psVar1 << 2;
                      } while (iVar9 != 0x1000);
                      crt_fill_words(0,DAT_004373cc + 0x7f200);
                      iVar3 = 0;
                      iVar9 = extraout_ECX_24;
                      do {
                        puVar2 = (undefined2 *)(DAT_004373c8 + 0x80200 + iVar3);
                        iVar3 = iVar3 + 2;
                        iVar9 = CONCAT22((short)((uint)iVar9 >> 0x10),*puVar2) << 3;
                        *(short *)(DAT_004373c8 + 0x801fe + iVar3) = (short)iVar9;
                      } while (iVar3 != 0x1600);
                      crt_fill_words(iVar9,DAT_004373cc + 0x80200);
                      puVar11 = &DAT_0045c308;
                      do {
                        puVar10 = puVar11 + 4;
                        puVar12 = (undefined4 *)&DAT_004373ec;
                        for (iVar9 = 0; iVar9 != 0; iVar9 = iVar9 + -1) {
                          *(undefined1 *)puVar11 = *(undefined1 *)puVar12;
                          puVar12 = (undefined4 *)((int)puVar12 + 1);
                          puVar11 = (undefined4 *)((int)puVar11 + 1);
                        }
                        for (iVar9 = 3; iVar9 != 0; iVar9 = iVar9 + -1) {
                          *puVar11 = *puVar12;
                          puVar12 = puVar12 + 1;
                          puVar11 = puVar11 + 1;
                        }
                        for (iVar9 = 0; iVar9 != 0; iVar9 = iVar9 + -1) {
                          *(undefined1 *)puVar11 = *(undefined1 *)puVar12;
                          puVar12 = (undefined4 *)((int)puVar12 + 1);
                          puVar11 = (undefined4 *)((int)puVar11 + 1);
                        }
                        puVar11 = puVar10;
                      } while (puVar10 != &DAT_0045c708);
                      puVar11 = &DAT_0045c708;
                      do {
                        puVar10 = puVar11 + 4;
                        puVar12 = (undefined4 *)&DAT_004373f8;
                        for (iVar9 = 0; iVar9 != 0; iVar9 = iVar9 + -1) {
                          *(undefined1 *)puVar11 = *(undefined1 *)puVar12;
                          puVar12 = (undefined4 *)((int)puVar12 + 1);
                          puVar11 = (undefined4 *)((int)puVar11 + 1);
                        }
                        for (iVar9 = 3; iVar9 != 0; iVar9 = iVar9 + -1) {
                          *puVar11 = *puVar12;
                          puVar12 = puVar12 + 1;
                          puVar11 = puVar11 + 1;
                        }
                        for (iVar9 = 0; iVar9 != 0; iVar9 = iVar9 + -1) {
                          *(undefined1 *)puVar11 = *(undefined1 *)puVar12;
                          puVar12 = (undefined4 *)((int)puVar12 + 1);
                          puVar11 = (undefined4 *)((int)puVar11 + 1);
                        }
                        puVar11 = puVar10;
                      } while (puVar10 != &DAT_0045c728);
                      iVar9 = 0;
                      do {
                        iVar3 = iVar9 + 4;
                        *(undefined4 *)((int)&DAT_0045cbcc + iVar9) = 0x800;
                        iVar9 = iVar3;
                      } while (iVar3 != 0xb4);
                      iVar9 = 0;
                      do {
                        iVar3 = iVar9 + 4;
                        *(undefined4 *)((int)&DAT_0045c728 + iVar9) = 0x800;
                        iVar9 = iVar3;
                      } while (iVar3 != 0x30);
                      iVar9 = 0;
                      do {
                        iVar3 = iVar9 + 4;
                        *(undefined4 *)((int)&DAT_00454308 + iVar9) = 0x800;
                        iVar9 = iVar3;
                      } while (iVar3 != 0x8000);
                      _DAT_0045dc8c = 0xffffffff;
                      DAT_0045dcb8 = 0;
                      DAT_0045ecca = 0;
                      DAT_0045dcb0 = codec_get_progress_boundaries();
                      DAT_0045dc88 = 0;
                      DAT_0045dca0 = 0;
                      DAT_0045dca8 = 0;
                      DAT_0045dc9c = 0;
                      DAT_0045cc84 = 0;
                      DAT_0045cb98 = 0;
                      _DAT_00451af0 = 0;
                      _DAT_00451af4 = 0;
                      _DAT_00451af8 = 0;
                      _DAT_00451afc = 0;
                      _DAT_00451b00 = 0;
                      _DAT_00451b04 = 0;
                      DAT_0045cb94 = 0;
                      DAT_0045cb80 = 0;
                      DAT_0045cb88 = 0;
                      DAT_0045cb90 = 0x800;
                      DAT_0045ecc8 = 0;
                      DAT_0045ecc7 = 0;
                      DAT_0045ecc5 = 0;
                      DAT_0045dccc = 0;
                      DAT_0045dccd = 0;
                      DAT_0045ecbf = 0;
                      DAT_0045ecc9 = (undefined1)extraout_CX;
                      DAT_0045dccb = 0;
                      DAT_0045ecc4 = (undefined1)((ushort)extraout_CX >> 8);
                      DAT_0045ecc1 = 0;
                      DAT_0045ecc2 = 0;
                      DAT_0045ecc6 = 0;
                      DAT_0045dcc8 = 0;
                      DAT_0045dcc9 = 0;
                      DAT_0045ecc3 = 0;
                      DAT_0045ecbd = 0;
                      DAT_0045cb8c = 0xffffffff;
                      DAT_0045ecbe = 0;
                      DAT_0045ecbb = 0xff;
                      DAT_0045ecb7 = 0;
                      DAT_0045ecb4 = 0;
                      DAT_0045ecb9 = 1;
                      DAT_0045cb6c = 0xffffffff;
                      DAT_0045ecb3 = 0xff;
                      DAT_0045ecb2 = 1;
                      DAT_0045ecb5 = 0;
                      DAT_0045ecb6 = 0;
                      DAT_0045cb58 = &LAB_00410490;
                      DAT_0045cb64 = (uint)DAT_0045ecbc * 2 + 0x439907;
                      uVar7 = 0xfffff800;
                      DAT_0045dcca = extraout_DL;
                      DAT_0045ecc0 = extraout_DL;
                      do {
                        uVar5 = uVar7 & 0xfff;
                        iVar9 = -uVar7;
                        uVar7 = uVar7 + 1;
                        (&DAT_004494b0)[uVar5] = iVar9;
                      } while ((int)uVar7 < 0);
                      uVar7 = 0;
                      do {
                        (&DAT_004494b0)[uVar7 & 0xfff] = uVar7;
                        uVar7 = uVar7 + 1;
                      } while ((int)uVar7 < 0x800);
                      return 0;
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  return 2;
}

/* 0040fa80 | FUN_0040fa80 | verified
 * Release ALZ-owned allocations and reset active state.
 */
// [UHARC function map]
// Original: FUN_0040fa80 @ 0040fa80
// Responsibility: Release ALZ-owned allocations and reset active state.
// Module: alz_state
// Confidence: verified
// Evidence: Repeated free calls clear all pointers allocated by 0040f2c0 and reset DAT_00439710.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14384; function index body size 187 bytes.
// [/UHARC function map]

void alz_release(void)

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
  
  crt_free();
  DAT_00439904 = 0;
  crt_free();
  DAT_004373dc = extraout_EDX;
  crt_free();
  DAT_004373d8 = extraout_EDX_00;
  crt_free();
  DAT_004373d0 = extraout_EDX_01;
  crt_free();
  DAT_004373c0 = extraout_EDX_02;
  crt_free();
  DAT_004373c4 = extraout_EDX_03;
  crt_free();
  DAT_0045cb84 = extraout_EDX_04;
  crt_free();
  DAT_004373d4 = extraout_EDX_05;
  crt_free();
  DAT_004373cc = extraout_EDX_06;
  crt_free();
  DAT_004373c8 = extraout_EDX_07;
  crt_free();
  DAT_004373bc = extraout_EDX_08;
  DAT_00439710 = 0;
  return;
}

/* 0040fb40 | FUN_0040fb40 | verified
 * Age ALZ models and select the next block's prediction/filter mode.
 */
// [UHARC function map]
// Original: FUN_0040fb40 @ 0040fb40
// Responsibility: Age ALZ models and select the next block's prediction/filter mode.
// Module: alz_state
// Confidence: verified
// Evidence: Calls master/escape rescales, refreshes cumulative model state and boundary position,
// reads 11-way mode symbol or calls encode mode selector.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14426; function index body size 838 bytes.
// [/UHARC function map]

void __fastcall alz_reset_block_model(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  int extraout_ECX_01;
  uint uVar4;
  int extraout_ECX_02;
  int extraout_EDX;
  uint extraout_EDX_00;
  uint extraout_EDX_01;
  uint extraout_EDX_02;
  undefined8 uVar5;
  byte local_1c;
  
  iVar2 = 0;
  do {
    iVar1 = iVar2 + 4;
    *(undefined4 *)((int)&DAT_0045cc94 + iVar2) = 0x4000;
    iVar2 = iVar1;
  } while (iVar1 != 0xc04);
  crt_memset(param_1,0);
  crt_memset(extraout_ECX,0);
  crt_fill_words(extraout_ECX_00,DAT_004373d4);
  do {
    alz_rescale_token_type();
  } while (extraout_EDX != extraout_ECX_01);
  do {
    alz_rescale_literal_context();
  } while (extraout_EDX_00 < 0x3f9);
  do {
    alz_rescale_fallback_context();
  } while (extraout_EDX_01 < 0x40c);
  iVar2 = 0;
  do {
    iVar1 = iVar2 + 4;
    *(undefined4 *)((int)&DAT_0045c758 + iVar2) = 0x9240;
    iVar2 = iVar1;
  } while (iVar1 != 0x400);
  DAT_0045dc78 = 0xff;
  DAT_0045cc80 = 0x91adc0;
  DAT_0045cc90 = 0;
  DAT_0045cc8c = 0;
  if (DAT_0045dcb0 == 0) {
    DAT_0045dc88 = DAT_00483fc4;
  }
  else {
    uVar3 = DAT_0045dc88 + 0x20000;
    if (DAT_00483fc4 < DAT_0045dc88 + 0x20000) {
      uVar3 = DAT_00483fc4;
    }
    for (iVar2 = DAT_0045dca0 * 4; *(uint *)(iVar2 + DAT_0045dcb0) < uVar3; iVar2 = iVar2 + 4) {
      DAT_0045dca0 = DAT_0045dca0 + 1;
    }
    DAT_0045dc88 = *(uint *)(iVar2 + DAT_0045dcb0);
  }
  if (DAT_0045ecba == '\x01') {
    alz_select_block_literal_class();
  }
  else {
    DAT_0045dc7c = 0xb;
    DAT_0048935c = DAT_0048935c / 0xb;
    uVar3 = DAT_00489358 / DAT_0048935c;
    local_1c = (byte)uVar3;
    DAT_0045dc80 = uVar3 & 0xff;
    DAT_0045dc84 = (uVar3 & 0xff) + 1;
    uVar4 = DAT_00489358 - DAT_0045dc80 * DAT_0048935c;
    uVar3 = (DAT_0045dc84 - DAT_0045dc80) * DAT_0048935c;
    while (uVar3 < 0x1000000) {
      uVar5 = codec_read_byte(uVar4,uVar3);
      uVar4 = extraout_ECX_02 << 8 | (uint)uVar5 & 0xff;
      uVar3 = (int)((ulonglong)uVar5 >> 0x20) << 8;
    }
    DAT_00489358 = uVar4;
    DAT_0048935c = uVar3;
    if (local_1c == DAT_0045ecc0) {
      DAT_0045ecc8 = local_1c ^ DAT_0045ecc0;
      return;
    }
    DAT_0045ecc8 = local_1c == 10;
    if ((bool)DAT_0045ecc8) {
      do {
        alz_rescale_literal_context();
      } while (extraout_EDX_02 < 0x300);
      local_1c = 0;
    }
    uVar3 = (uint)local_1c;
    DAT_0045ecc0 = local_1c;
    DAT_0045cb9c = (&DAT_0043785c)[uVar3];
    DAT_0045cbc8 = (&DAT_00437884)[uVar3];
    DAT_0045ecc7 = (&DAT_004378d4)[uVar3];
    if ((local_1c == 5) || (local_1c == 6)) {
      DAT_0045ecc4 = 1;
    }
    else {
      DAT_0045ecc4 = 0;
    }
    DAT_0045cb98 = 0;
    DAT_0045ecc6 = 0;
    DAT_0045ecbf = 0;
    if (4 < local_1c) {
      alz_reset_class_predictor();
    }
    if (DAT_0045ecc0 == 0) {
      DAT_0045cb58 = (code *)&LAB_00410490;
      return;
    }
    DAT_0045cb58 = alz_advance_literal_context;
  }
  return;
}
