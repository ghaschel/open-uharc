/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004104c0 | FUN_004104c0 | verified
 * Decode ALZ tokens and literals into output and history buffers.
 */
// [UHARC function map]
// Original: FUN_004104c0 @ 004104c0
// Responsibility: Decode ALZ tokens and literals into output and history buffers.
// Module: alz_decode
// Confidence: verified
// Evidence: Initializes range decoder, begins blocks, invokes match decoder 00410690 or literal
// 004111a0, emits output and polls progress.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14849; function index body size 459 bytes.
// [/UHARC function map]

void alz_decode_stream(void)

{
  int iVar1;
  byte bVar2;
  undefined2 uVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined3 uVar5;
  undefined4 uVar4;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined1 extraout_DL;
  uint extraout_EDX;
  undefined4 extraout_EDX_00;
  uint uVar6;
  uint extraout_EDX_01;
  uint extraout_EDX_02;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  longlong lVar7;
  char local_18 [4];
  
  range_decoder_initialize();
  uVar4 = extraout_ECX;
  uVar6 = extraout_EDX;
  do {
    if (DAT_0045dc88 <= DAT_00483fd8) {
      alz_reset_block_model(uVar4);
      uVar4 = extraout_ECX_03;
      uVar6 = extraout_EDX_02;
    }
    lVar7 = alz_decode_match_or_literal_tag(uVar4,uVar6);
    uVar6 = (uint)((ulonglong)lVar7 >> 0x20);
    uVar4 = extraout_ECX_00;
    if ((char)lVar7 == '\0') {
      DAT_0045dca4 = (undefined1 *)0x0;
      if (DAT_0045ecc0 == 0) {
        if (DAT_0045ecc8 == '\0') {
          bVar2 = alz_decode_literal_adaptive
                            (DAT_0045dca8 & 0xc0,((DAT_0045dca8 & 0xe0) >> 5) + 0x3f9);
          uVar4 = CONCAT31((int3)((uint)extraout_EDX_04 >> 8),bVar2);
        }
        else {
          bVar2 = alz_decode_literal_adaptive(extraout_ECX_00,0x401);
          uVar4 = CONCAT31((int3)((uint)extraout_EDX_03 >> 8),bVar2);
        }
      }
      else {
        local_18[0] = DAT_0045ecbf;
        uVar5 = (undefined3)((uint)local_18 >> 8);
        uVar4 = CONCAT31(uVar5,DAT_0045ecca);
        if (DAT_0045ecca != '\0') {
          if (DAT_0045ecc6 == '\0') {
            uVar4 = CONCAT31(uVar5,DAT_0045ecbf);
            DAT_0045eccb = DAT_0045eccb - DAT_0045ecbf;
          }
          else {
            uVar3 = CONCAT11(DAT_0045eccb,DAT_0045ecbf);
            DAT_0045eccb = DAT_0045ecbf - DAT_0045eccb;
            uVar4 = CONCAT31((int3)(CONCAT22((short)((uint)local_18 >> 0x10),uVar3) >> 8),
                             DAT_0045eccb);
          }
        }
        DAT_0045dca4 = local_18;
        bVar2 = alz_decode_literal_adaptive(uVar4,DAT_0045ecc0 + 0x402);
        uVar5 = (undefined3)((uint)extraout_EDX_00 >> 8);
        if (DAT_0045ecc6 == '\0') {
          uVar4 = CONCAT31(uVar5,local_18[0] + bVar2);
        }
        else {
          uVar4 = CONCAT31(uVar5,local_18[0] - bVar2);
        }
      }
      iVar1 = DAT_00483fcc + 1;
      *(char *)(DAT_0043e4bc + DAT_00483fcc) = (char)uVar4;
      DAT_00483fd8 = DAT_00483fd8 + 1;
      DAT_00483fcc = iVar1;
      if (iVar1 == DAT_00483fc0) {
        codec_flush_output(DAT_00483fd8,uVar4);
      }
      (*DAT_0045cb58)();
      *(undefined1 *)(DAT_004373bc + DAT_0045dcac) = extraout_DL;
      uVar6 = DAT_0045dcac + 1 & DAT_0045dcc4;
      DAT_0045ecca = '\0';
      uVar4 = extraout_ECX_01;
      DAT_0045dcac = uVar6;
    }
    if ((DAT_00483fd8 & 0xf) == 0) {
      codec_poll_progress();
      uVar4 = extraout_ECX_02;
      uVar6 = extraout_EDX_01;
    }
  } while ((DAT_00483fd8 < DAT_00483fc4) && (DAT_0043e4b0 == 0));
  return;
}

/* 00410690 | FUN_00410690 | verified
 * Decode token type and either signal a literal or copy a decoded match.
 */
// [UHARC function map]
// Original: FUN_00410690 @ 00410690
// Responsibility: Decode token type and either signal a literal or copy a decoded match.
// Module: alz_decode
// Confidence: verified
// Evidence: Five-symbol cumulative token decision, literal return zero, 00410a30 distance/length
// decoding, ring-buffer match copy and recent-distance update.;
// research/ghidra/exports/uharc-unpacked-decomp.c:14948; function index body size 915 bytes.
// [/UHARC function map]

longlong __fastcall alz_decode_match_or_literal_tag(undefined4 param_1,uint param_2)

{
  undefined1 uVar1;
  short sVar2;
  uint *puVar3;
  ushort *puVar4;
  int iVar5;
  uint *puVar7;
  uint *puVar6;
  uint uVar8;
  uint uVar9;
  int extraout_ECX;
  undefined1 *puVar10;
  undefined1 *extraout_ECX_00;
  byte extraout_DL;
  byte bVar11;
  char extraout_DL_00;
  ushort uVar12;
  undefined2 extraout_DX;
  uint uVar13;
  ushort *puVar14;
  undefined1 *puVar15;
  undefined8 uVar16;
  byte local_1c;
  
  if (DAT_0045dcb8 == 0) {
    local_1c = DAT_0045ecc9;
  }
  else {
    local_1c = (2 < DAT_0045dcb8) + 0x40;
  }
  if ((local_1c < 0x10) &&
     (DAT_004373e4 = (byte *)(DAT_004373e0 + (DAT_0045dca8 & 0xffff)), (*DAT_004373e4 & 0x38) != 0))
  {
    local_1c = (char)((int)(uint)*DAT_004373e4 >> 3) + 0x20;
  }
  while( true ) {
    DAT_0048935c = DAT_0048935c / *(ushort *)(&DAT_0045c312 + (uint)local_1c * 0x10);
    bVar11 = 5;
    puVar4 = (ushort *)(&DAT_0045c312 + (uint)local_1c * 0x10);
    do {
      puVar14 = puVar4;
      bVar11 = bVar11 - 1;
      puVar4 = puVar14 + -1;
    } while ((ushort)(DAT_00489358 / DAT_0048935c) < puVar14[-1]);
    DAT_0045dc80 = (uint)puVar14[-1];
    DAT_0045dc84 = (uint)*puVar14;
    uVar9 = DAT_00489358 - DAT_0045dc80 * DAT_0048935c;
    uVar13 = (DAT_0045dc84 - DAT_0045dc80) * DAT_0048935c;
    while (DAT_0045ecb9 = bVar11, uVar13 < 0x1000000) {
      uVar16 = codec_read_byte(uVar9,uVar13);
      uVar9 = extraout_ECX << 8 | (uint)uVar16 & 0xff;
      bVar11 = DAT_0045ecb9;
      uVar13 = (int)((ulonglong)uVar16 >> 0x20) << 8;
    }
    DAT_00489358 = uVar9;
    DAT_0048935c = uVar13;
    if (bVar11 != 0) break;
    alz_decode_literal_class();
  }
  iVar5 = (uint)local_1c * 0x10;
  if (((bVar11 < 4) &&
      (*(short *)(&DAT_0045c310 + iVar5) = *(short *)(&DAT_0045c310 + iVar5) + 0x58, bVar11 < 3)) &&
     (*(short *)(&DAT_0045c30e + iVar5) = *(short *)(&DAT_0045c30e + iVar5) + 0x58, bVar11 < 2)) {
    *(short *)(&DAT_0045c30c + iVar5) = *(short *)(&DAT_0045c30c + iVar5) + 0x58;
  }
  sVar2 = *(short *)(&DAT_0045c312 + iVar5);
  *(ushort *)(&DAT_0045c312 + iVar5) = sVar2 + 0x58U;
  if (0x3fff < (ushort)(sVar2 + 0x58U)) {
    alz_rescale_token_type();
    bVar11 = extraout_DL;
  }
  bVar11 = bVar11 - 1;
  uVar13 = (uint)bVar11;
  if (DAT_004373e4 != (byte *)0x0) {
    if ((int)(uint)*DAT_004373e4 >> 6 == uVar13) {
      uVar12 = CONCAT11(*DAT_004373e4,bVar11) & 0x3fff;
      uVar13 = (uint)uVar12;
      if ((char)(uVar12 >> 8) != '?') {
        *DAT_004373e4 = *DAT_004373e4 + 1;
      }
    }
    else {
      uVar13 = (uint)CONCAT11(bVar11 * '@',bVar11);
      *DAT_004373e4 = bVar11 * '@';
    }
    DAT_004373e4 = (byte *)0x0;
  }
  DAT_0045ecc9 = (&DAT_00437404)[(uint)DAT_0045ecc9 + (uVar13 & 0xff) * 0x20];
  if (DAT_0045ecb9 == 4) {
    DAT_0045dcb8 = 0;
    return (ulonglong)param_2 << 0x20;
  }
  alz_decode_match_distance_length();
  bVar11 = DAT_0045ecbe;
  puVar3 = DAT_00439904;
  uVar13 = DAT_0045dcc4 & DAT_0045dcac - DAT_0045cb8c;
  if (((1 < DAT_0045cb8c) || (1 < DAT_0045dcb8)) && (uVar9 = (uint)DAT_0045ecbb, uVar9 != 0)) {
    if (uVar9 == 0xff) {
      uVar9 = 0xb;
    }
    puVar6 = DAT_00439904 + uVar9;
    do {
      puVar7 = puVar6 + -1;
      *puVar6 = *puVar7;
      puVar6 = puVar7;
    } while (puVar7 != puVar3);
    *puVar3 = DAT_0045cb8c;
  }
  DAT_0045ecca = bVar11 != 0xff;
  if ((bool)DAT_0045ecca) {
    DAT_0045dcb8 = 0;
  }
  else {
    DAT_0045dcb8 = DAT_0045dcb8 + 1;
  }
  uVar9 = (uint)bVar11;
  if ((DAT_0045dcc4 < uVar13 + uVar9) || (uVar8 = DAT_0045dcac + uVar9, DAT_0045dcc4 < uVar8)) {
    do {
      codec_write_byte();
      (*DAT_0045cb58)();
      *(char *)(DAT_004373bc + DAT_0045dcac) = (char)((ushort)extraout_DX >> 8);
      DAT_0045dcac = DAT_0045dcac + 1 & DAT_0045dcc4;
      uVar8 = DAT_0045dcc4;
    } while ((char)extraout_DX != '\x01');
  }
  else {
    puVar15 = (undefined1 *)(DAT_004373bc + DAT_0045dcac);
    puVar10 = (undefined1 *)(DAT_004373bc + uVar13);
    DAT_0045dcac = uVar8;
    if (DAT_0045ecc0 == '\0') {
      DAT_0045dc9c = DAT_0045dc9c + uVar9;
      do {
        uVar1 = *puVar10;
        DAT_0045dca8 = CONCAT31((int3)DAT_0045dca8,uVar1);
        puVar10 = puVar10 + 1;
        *puVar15 = uVar1;
        bVar11 = bVar11 - 1;
        puVar15 = puVar15 + 1;
      } while (bVar11 != 0);
    }
    else {
      do {
        *puVar15 = *puVar10;
        puVar15 = puVar15 + 1;
        alz_advance_literal_context(puVar10 + 1);
        puVar10 = extraout_ECX_00;
      } while (extraout_DL_00 != '\x01');
    }
    uVar8 = codec_write_buffer(puVar10,(undefined4 *)(DAT_004373bc + uVar13));
  }
  if (DAT_0045ecca != '\0') {
    DAT_0045eccb = *(undefined1 *)(DAT_004373bc + (uVar13 + uVar9 & DAT_0045dcc4));
    uVar8 = CONCAT31((int3)((uint)DAT_004373bc >> 8),DAT_0045eccb);
  }
  return CONCAT44(param_2,CONCAT31((int3)(uVar8 >> 8),1));
}

/* 00410a30 | FUN_00410a30 | verified
 * Decode new/repeated match distance and context-coded match length.
 */
// [UHARC function map]
// Original: FUN_00410a30 @ 00410a30
// Responsibility: Decode new/repeated match distance and context-coded match length.
// Module: alz_decode
// Confidence: verified
// Evidence: Uses recent-distance DAT_00439904, distance base/range tables, adaptive binary models
// and length trees; sets DAT_0045cb8c and DAT_0045ecbe.;
// research/ghidra/exports/uharc-unpacked-decomp.c:15109; function index body size 1561 bytes.
// [/UHARC function map]

void alz_decode_match_distance_length(void)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  int extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  int extraout_ECX_02;
  uint uVar4;
  int extraout_ECX_03;
  uint uVar5;
  uint *puVar6;
  undefined *puVar7;
  uint uVar8;
  uint uVar9;
  int iVar10;
  undefined8 uVar11;
  uint local_34;
  uint local_30;
  byte *local_2c;
  undefined4 *local_24;
  uint local_20;
  uint local_1c;
  
  if (DAT_0045ecb9 == '\x02') {
    DAT_0045cb8c = *DAT_00439904;
    DAT_0045ecbb = 0;
    goto LAB_00410d5d;
  }
  if (DAT_0045ecb9 == '\x01') {
    puVar7 = &DAT_00437484;
    uVar8 = 0x10;
    uVar9 = 0x2c;
    local_24 = &DAT_0045cbcc;
  }
  else {
    puVar7 = &DAT_004374de;
    uVar8 = 1;
    uVar9 = 0xb;
    local_24 = &DAT_0045c728;
  }
  do {
    puVar6 = local_24 + uVar8;
    DAT_0048935c = DAT_0048935c >> 0xc;
    local_34 = *puVar6;
    if ((DAT_00489358 / DAT_0048935c & 0xffff) < local_34) {
      local_34 = 0;
      local_30 = *puVar6;
      *puVar6 = *puVar6 + (0x1000 - *puVar6 >> 6);
      uVar9 = uVar8;
    }
    else {
      local_30 = 0x1000;
      *puVar6 = *puVar6 - (*puVar6 >> 6);
    }
    uVar3 = DAT_00489358 - local_34 * DAT_0048935c;
    uVar5 = (local_30 - local_34) * DAT_0048935c;
    while (uVar5 < 0x1000000) {
      uVar11 = codec_read_byte(uVar3,uVar5);
      uVar3 = extraout_ECX << 8 | (uint)uVar11 & 0xff;
      uVar5 = (int)((ulonglong)uVar11 >> 0x20) << 8;
    }
    uVar8 = (uint)(byte)puVar7[uVar8 * 2 + (uint)(uVar8 < uVar9)];
    DAT_00489358 = uVar3;
    DAT_0048935c = uVar5;
  } while (uVar8 != 0);
  if (DAT_0045ecb9 != '\x01') {
    DAT_0045ecbb = (undefined1)uVar9;
    DAT_0045cb8c = DAT_00439904[uVar9];
    goto LAB_00410d5d;
  }
  iVar1 = uVar9 - 1;
  DAT_0045cb8c = (&DAT_004377a8)[iVar1];
  if (iVar1 != 0) {
    uVar9 = (&DAT_004376f8)[iVar1];
    uVar8 = 0xffffffff;
    iVar10 = 0;
    if (DAT_0045dc9c < (DAT_0045cb8c + uVar9) - 1) {
      uVar9 = (DAT_0045dc9c - (&DAT_004377a8)[iVar1]) + 1;
    }
    if (3 < uVar9) {
      DAT_0048935c = uVar5 >> 0xc;
      uVar8 = (uint)(DAT_0045cb90 <= (uVar3 / DAT_0048935c & 0xffff));
      if (uVar8 == 0) {
        uVar5 = 0x1000 - DAT_0045cb90 >> 6;
        local_34 = 0;
        local_30 = DAT_0045cb90;
      }
      else {
        uVar5 = -(DAT_0045cb90 >> 6);
        local_30 = 0x1000;
        local_34 = DAT_0045cb90;
      }
      DAT_0045cb90 = DAT_0045cb90 + uVar5;
      uVar3 = uVar3 - local_34 * DAT_0048935c;
      uVar5 = (local_30 - local_34) * DAT_0048935c;
      while (uVar5 < 0x1000000) {
        uVar11 = codec_read_byte(uVar3,uVar5);
        uVar3 = extraout_ECX_00 << 8 | (uint)uVar11 & 0xff;
        uVar5 = (int)((ulonglong)uVar11 >> 0x20) << 8;
      }
      uVar9 = uVar9 >> 1;
      DAT_00489358 = uVar3;
      DAT_0048935c = uVar5;
    }
    if (uVar9 < 0x801) {
LAB_00410cc9:
      if (1 < uVar9) goto LAB_00410cce;
    }
    else {
      uVar2 = (uVar9 - 1 >> 0xb) + 1;
      DAT_0048935c = DAT_0048935c / uVar2;
      uVar4 = DAT_00489358 / DAT_0048935c & 0xffff;
      iVar10 = uVar4 * 0x800;
      uVar3 = DAT_00489358 - uVar4 * DAT_0048935c;
      uVar5 = ((uVar4 + 1) - uVar4) * DAT_0048935c;
      while (uVar5 < 0x1000000) {
        uVar11 = codec_read_byte(uVar3,uVar5);
        uVar3 = extraout_ECX_01 << 8 | (uint)uVar11 & 0xff;
        uVar5 = (int)((ulonglong)uVar11 >> 0x20) << 8;
      }
      DAT_00489358 = uVar3;
      if (uVar2 == uVar4 + 1) {
        uVar9 = uVar9 + uVar4 * -0x800;
        DAT_0048935c = uVar5;
        goto LAB_00410cc9;
      }
      uVar9 = 0x800;
      DAT_0048935c = uVar5;
LAB_00410cce:
      uVar9 = DAT_0048935c / uVar9;
      uVar5 = DAT_00489358 / uVar9 & 0xffff;
      iVar10 = iVar10 + uVar5;
      uVar5 = DAT_00489358 - uVar5 * uVar9;
      DAT_0048935c = uVar9;
      while (uVar9 < 0x1000000) {
        uVar11 = codec_read_byte(uVar5,uVar9);
        uVar5 = extraout_ECX_02 << 8 | (uint)uVar11 & 0xff;
        uVar9 = (int)((ulonglong)uVar11 >> 0x20) << 8;
      }
      DAT_00489358 = uVar5;
      DAT_0048935c = uVar9;
    }
    if (uVar8 != 0xffffffff) {
      iVar10 = iVar10 * 2 + uVar8;
    }
    DAT_0045cb8c = DAT_0045cb8c + iVar10;
  }
  DAT_0045ecbb = 0xff;
LAB_00410d5d:
  uVar9 = 2;
  local_2c = (byte *)0x0;
  if (DAT_0045ecb9 == '\x01') {
    uVar8 = 0;
    if ((((0xff < DAT_0045cb8c) && (uVar8 = 1, 0xfff < DAT_0045cb8c)) &&
        (uVar8 = 2, 0xffff < DAT_0045cb8c)) && (uVar8 = 3, 0xfffff < DAT_0045cb8c)) {
      uVar8 = 4;
    }
    uVar9 = uVar8 + 3;
  }
  else {
    uVar8 = 5;
    if (DAT_0045dcb8 != 0) {
      uVar8 = (2 < DAT_0045dcb8) + 6;
    }
  }
  uVar5 = 0;
  local_20 = 0;
  if ((uVar8 < 6) && (1 < DAT_0045cb8c)) {
    uVar5 = (uint)CONCAT11(*(undefined1 *)
                            ((DAT_0045dcac - DAT_0045cb8c & DAT_0045dcc4) + DAT_004373bc),
                           *(undefined1 *)
                            (DAT_004373bc + ((DAT_0045dcac - DAT_0045cb8c) + 1 & DAT_0045dcc4)));
    if (uVar8 == 5) {
      uVar5 = uVar5 + 0x10000;
    }
    local_2c = (byte *)(DAT_004373e8 + uVar5);
    local_20 = (uint)*local_2c;
    uVar5 = (uint)local_2c[0x20000];
    local_2c[0x20000] = *local_2c;
  }
  uVar3 = 10;
  do {
    local_1c = uVar3 + 1;
    if (uVar9 < local_1c) {
      puVar6 = &DAT_00454308 +
               uVar8 * 0x400 +
               (uint)(local_20 <= uVar3) * 0x100 + (uint)(uVar5 <= uVar3) * 0x200 + uVar3;
      DAT_0048935c = DAT_0048935c >> 0xc;
      local_34 = *puVar6;
      if ((DAT_00489358 / DAT_0048935c & 0xffff) < local_34) {
        local_34 = 0;
        local_30 = *puVar6;
        *puVar6 = *puVar6 + (0x1000 - *puVar6 >> 5);
        local_1c = uVar3;
      }
      else {
        local_30 = 0x1000;
        *puVar6 = *puVar6 - (*puVar6 >> 5);
      }
      uVar4 = DAT_00489358 - local_34 * DAT_0048935c;
      uVar2 = (local_30 - local_34) * DAT_0048935c;
      while (uVar2 < 0x1000000) {
        uVar11 = codec_read_byte(uVar4,uVar2);
        uVar4 = extraout_ECX_03 << 8 | (uint)uVar11 & 0xff;
        uVar2 = (int)((ulonglong)uVar11 >> 0x20) << 8;
      }
      DAT_00489358 = uVar4;
      DAT_0048935c = uVar2;
    }
    uVar3 = (uint)*(byte *)(uVar3 * 2 + 0x4374f6 + (uint)(uVar3 < local_1c));
  } while (uVar3 != 0);
  DAT_0045ecbe = (byte)local_1c;
  if (local_2c == (byte *)0x0) {
    return;
  }
  *local_2c = (byte)local_1c;
  return;
}
