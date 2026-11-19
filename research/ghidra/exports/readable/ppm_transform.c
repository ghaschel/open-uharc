/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00419e00 | FUN_00419e00 | verified
 * Convert a decoded internal byte back to original text bytes.
 */
// [UHARC function map]
// Original: FUN_00419e00 @ 00419e00
// Responsibility: Convert a decoded internal byte back to original text bytes.
// Module: ppm_transform
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:21423: Complements AL; handles pending
// escape flag, 0xfe marker and token class tables 0x43dcc0/0x43d7f4, writes expanded output through
// 0x426e40. Matches ppm_detr_emit in ppm_core.c.
// [/UHARC function map]

void ppm_emit_detransformed_symbol(void)

{
  byte bVar1;
  byte in_AL;
  byte bVar2;
  char cVar3;
  
  bVar2 = ~in_AL;
  if (DAT_0048393f == '\x01') {
    DAT_0048393f = 0;
    if (DAT_00483fd8 < DAT_004826c8) {
      codec_write_byte();
      return;
    }
    if (bVar2 == 0xfe) {
      codec_write_byte();
      return;
    }
    codec_write_byte();
    codec_write_byte();
    codec_write_byte();
    codec_write_byte();
    codec_write_byte();
    return;
  }
  if ((DAT_004826c8 <= DAT_00483fd8) && (bVar2 == 0xfe)) {
    DAT_0048393f = 1;
    return;
  }
  if ((DAT_0043731c <= DAT_00483fd8) || ((bVar2 < 0x80 && (DAT_0048393f == '\0')))) {
    codec_write_byte();
    return;
  }
  bVar1 = (&DAT_0043dcc0)[bVar2];
  if (199 < bVar1) {
    codec_write_byte();
    DAT_0048393f = 0;
    return;
  }
  if (bVar1 == 100) {
    DAT_00483942 = bVar2;
    DAT_0048393f = 1;
    return;
  }
  if (bVar1 == 99) {
    DAT_0048393f = 0x20;
    return;
  }
  cVar3 = (&DAT_0043d7f4)[bVar1];
  if (DAT_0048393f != '\0') {
    codec_write_byte();
    cVar3 = cVar3 + -1;
    DAT_0048393f = '\0';
  }
  do {
    codec_write_byte();
    cVar3 = cVar3 + -1;
  } while (cVar3 != '\0');
  return;
}

/* 00420c20 | FUN_00420c20 | verified
 * Transform source text into the next complemented internal PPM window symbol.
 */
// [UHARC function map]
// Original: FUN_00420c20 @ 00420c20
// Responsibility: Transform source text into the next complemented internal PPM window symbol.
// Module: ppm_transform
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:25192: Consumes input, recognizes
// dictionary/escape sequences using 0x43d858/0x43db5c and related tables, records original-byte
// weight at 0x46b608, stores complemented byte and advances prefetch ring. Corresponds to
// ppm_detr_forward and ppm_prefetch_next.
// [/UHARC function map]

void __fastcall ppm_transform_and_prefetch_symbol(undefined4 param_1,undefined4 param_2)

{
  char *pcVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  int iVar5;
  char cVar6;
  uint uVar7;
  byte *pbVar8;
  uint uVar9;
  byte *pbVar10;
  byte *extraout_EDX;
  int local_30;
  byte local_24;
  byte local_20;
  
  if ((DAT_00483fc4 <= DAT_00483fd4) && (DAT_0048393f == '\0')) {
    return;
  }
  local_30 = 1;
  local_24 = DAT_00483942;
  if (DAT_0048393f == '\x01') {
    DAT_0048393f = '\0';
  }
  else {
    if (DAT_0048393f == '\0') {
      if (DAT_00483fc8 == DAT_00483fd0) {
        codec_refill_input(1,CONCAT31((int3)((uint)param_2 >> 8),DAT_0048393f));
      }
      DAT_00483fd4 = DAT_00483fd4 + 1;
      local_24 = *(byte *)(DAT_0043e4b8 + DAT_00483fc8);
      DAT_00483fc8 = DAT_00483fc8 + 1;
    }
    else {
      DAT_0048393f = '\0';
    }
    uVar7 = DAT_00483fd0 - DAT_00483fc8;
    if (DAT_004826c8 <= DAT_00483fd4) {
      if (local_24 == 0) {
        if (4 < DAT_00483fc4 - DAT_00483fd4) {
          if (uVar7 < 5) {
            codec_ensure_input_lookahead();
          }
          pcVar1 = (char *)(DAT_00483fc8 + DAT_0043e4b8);
          if ((((*pcVar1 == '\0') && (pcVar1[1] == '\x03')) && (pcVar1[2] == '\x03')) &&
             (pcVar1[3] != -2)) {
            DAT_00483fc8 = DAT_00483fc8 + 3;
            local_24 = 0xfe;
            local_30 = 4;
            DAT_00483fd4 = DAT_00483fd4 + 3;
            DAT_004803cc = DAT_004803cc + -3;
          }
        }
      }
      else if (local_24 == 0xfe) {
        DAT_0048393f = '\x01';
        DAT_004803cc = DAT_004803cc + 1;
        local_30 = 0;
        DAT_00483942 = 0xfe;
      }
      goto LAB_00420c6d;
    }
    if (DAT_0043731c < DAT_00483fd4) goto LAB_00420c6d;
    bVar2 = (&DAT_0043d8bc)[local_24];
    uVar9 = DAT_0043731c - DAT_00483fd4;
    local_20 = bVar2;
    if (bVar2 == 0) {
      if (3 < uVar9) {
        pbVar8 = (byte *)(DAT_00483fc8 + DAT_0043e4b8);
        if (uVar7 < 4) {
          codec_ensure_input_lookahead();
          pbVar8 = extraout_EDX;
        }
        if (local_24 == 10) {
          if ((&DAT_0043de2e)[*pbVar8] == '\x02') {
            local_24 = 0x60;
            local_20 = 0x60;
          }
        }
        else if ((local_24 == 0xd) && (*pbVar8 == 10)) {
          if ((&DAT_0043de2e)[pbVar8[1]] == '\x02') {
            local_24 = 0x61;
            local_20 = 0x61;
          }
          else if ((pbVar8[1] == 0x20) && (pbVar8[2] != 0x20)) {
            local_24 = 0x62;
            local_20 = 0x62;
          }
        }
        else if (((&DAT_0043de2e)[local_24] == '\x01') && ((&DAT_0043de2e)[*pbVar8] == '\x02')) {
          DAT_0048393f = ' ';
          DAT_004803cc = DAT_004803cc + 1;
          DAT_00483942 = local_24 + 0x20;
          local_24 = 99;
          local_20 = 99;
          local_30 = 0;
        }
      }
    }
    else if (local_24 == 0x20) {
      if (0x1f < uVar9) {
        if (uVar7 < 0x20) {
          codec_ensure_input_lookahead();
        }
        do {
          if (*(char *)((uint)local_20 + DAT_00483fc8 + DAT_0043e4b8 + -1) != ' ') break;
          local_20 = local_20 + 1;
        } while (local_20 != 0x20);
        if (1 < local_20) {
          if (local_20 == 0x20) {
            local_24 = 0;
          }
          else {
            if (0x10 < local_20) {
              local_20 = 0x10;
            }
            local_24 = 0x11 - local_20;
          }
        }
      }
    }
    else if (3 < uVar9) {
      if (uVar7 < 4) {
        codec_ensure_input_lookahead();
      }
      local_20 = 0;
      if (bVar2 != 0) {
        do {
          bVar3 = *(byte *)((uint)local_20 + (uint)local_24 * 0x10 + 0x43d3ac);
          cVar6 = (&DAT_0043d858)[bVar3];
          pbVar10 = (&PTR_DAT_0043d664)[bVar3];
          pbVar8 = (byte *)(DAT_00483fc8 + DAT_0043e4b8);
          do {
            pbVar10 = pbVar10 + 1;
            bVar4 = *pbVar8;
            pbVar8 = pbVar8 + 1;
            if (bVar4 != (byte)~*pbVar10) break;
            cVar6 = cVar6 + -1;
          } while (cVar6 != '\0');
          if (cVar6 == '\0') {
            local_24 = bVar3;
            break;
          }
          local_20 = local_20 + 1;
        } while (local_20 < bVar2);
      }
    }
    if (bVar2 == local_20) {
      if (0x7f < local_24) {
        uVar7 = (uint)local_24;
        if ((&DAT_0043dbc0)[uVar7] != 0) {
          local_24 = (&DAT_0043db40)[uVar7];
          DAT_0048393f = '\x01';
          DAT_004803cc = DAT_004803cc + 1;
          local_30 = 0;
          DAT_00483942 = (&DAT_0043dbc0)[uVar7];
        }
      }
      goto LAB_00420c6d;
    }
    uVar7 = (uint)(byte)(&DAT_0043d858)[local_24];
    local_30 = local_30 + uVar7;
    DAT_00483fc8 = DAT_00483fc8 + uVar7;
    DAT_00483fd4 = DAT_00483fd4 + uVar7;
    DAT_004803cc = DAT_004803cc - uVar7;
    local_24 = (&DAT_0043db5c)[local_24];
  }
LAB_00420c6d:
  (&DAT_0046b608)[DAT_004826e4 & 0xff] = local_30;
  uVar7 = DAT_004826e4;
  iVar5 = DAT_0043a21c;
  *(byte *)(DAT_0043a21c + DAT_004826e4) = ~local_24;
  if (uVar7 < 0x100) {
    *(byte *)(iVar5 + uVar7 + DAT_004826b0) = ~local_24;
  }
  DAT_004826e4 = DAT_004826e4 + 1 & DAT_004826bc;
  return;
}

/* 00423f00 | FUN_00423f00 | verified
 * Decode PPM text/binary mode and optional transform boundary.
 */
// [UHARC function map]
// Original: FUN_00423f00 @ 00423f00
// Responsibility: Decode PPM text/binary mode and optional transform boundary.
// Module: ppm_transform
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27374: First decodes binary flag using
// total 2, then when text mode decodes 11-bit chunks and continuation bits into 0x43731c and
// promotion threshold. Matches ppm_read_block_header.
// [/UHARC function map]

void ppm_read_stream_header(void)

{
  byte bVar1;
  uint uVar2;
  uint uVar3;
  int extraout_ECX;
  int extraout_ECX_00;
  uint uVar4;
  int extraout_ECX_01;
  uint uVar5;
  undefined8 uVar6;
  
  DAT_00481c20 = 2;
  DAT_0048935c = DAT_0048935c / 2;
  uVar2 = DAT_00489358 / DAT_0048935c;
  DAT_00483936 = (char)uVar2;
  DAT_00481c24 = uVar2 & 0xff;
  DAT_00481c28 = (uVar2 & 0xff) + 1;
  uVar3 = DAT_00489358 - DAT_00481c24 * DAT_0048935c;
  uVar2 = (DAT_00481c28 - DAT_00481c24) * DAT_0048935c;
  while (uVar2 < 0x1000000) {
    uVar6 = codec_read_byte(uVar3,uVar2);
    uVar3 = extraout_ECX << 8 | (uint)uVar6 & 0xff;
    uVar2 = (int)((ulonglong)uVar6 >> 0x20) << 8;
  }
  DAT_00489358 = uVar3;
  DAT_0048935c = uVar2;
  if (DAT_00483936 == '\0') {
    bVar1 = 0;
    do {
      DAT_00481c20 = 0x800;
      DAT_0048935c = DAT_0048935c / 0x800;
      uVar4 = DAT_00489358 / DAT_0048935c & 0xffff;
      DAT_00481c28 = uVar4 + 1;
      uVar3 = DAT_00489358 - uVar4 * DAT_0048935c;
      uVar2 = (DAT_00481c28 - uVar4) * DAT_0048935c;
      DAT_00481c24 = uVar4;
      while (uVar2 < 0x1000000) {
        uVar6 = codec_read_byte(uVar3,uVar2);
        uVar3 = extraout_ECX_00 << 8 | (uint)uVar6 & 0xff;
        uVar2 = (int)((ulonglong)uVar6 >> 0x20) << 8;
      }
      DAT_00481c20 = 2;
      DAT_0043731c = DAT_0043731c + (uVar4 << (bVar1 & 0x1f));
      DAT_0048935c = uVar2 / 2;
      uVar5 = uVar3 / DAT_0048935c & 0xffff;
      DAT_00481c28 = uVar5 + 1;
      uVar4 = uVar3 - uVar5 * DAT_0048935c;
      uVar2 = (DAT_00481c28 - uVar5) * DAT_0048935c;
      DAT_00489358 = uVar3;
      DAT_00481c24 = uVar5;
      while (uVar2 < 0x1000000) {
        uVar6 = codec_read_byte(uVar4,uVar2);
        uVar4 = extraout_ECX_01 << 8 | (uint)uVar6 & 0xff;
        uVar2 = (int)((ulonglong)uVar6 >> 0x20) << 8;
      }
      DAT_00489358 = uVar4;
      DAT_0048935c = uVar2;
      bVar1 = bVar1 + 0xb;
    } while (uVar5 != 0);
    DAT_004826e0 = DAT_0043731c;
  }
  return;
}

/* 00424100 | FUN_00424100 | verified
 * Encode PPM text/binary mode and optional transform boundary.
 */
// [UHARC function map]
// Original: FUN_00424100 @ 00424100
// Responsibility: Encode PPM text/binary mode and optional transform boundary.
// Module: ppm_transform
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27442: Encodes whether 0x43731c is
// zero, then serializes remaining transform boundary in 0x800-way chunks with binary continuation.
// Matches ppm_write_block_header.
// [/UHARC function map]

void ppm_write_stream_header(void)

{
  uint uVar1;
  uint uVar2;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  uint uVar3;
  uint uVar4;
  uint extraout_ECX_03;
  uint extraout_ECX_04;
  uint uVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  
  DAT_00483936 = DAT_0043731c == 0;
  DAT_00481c24 = (uint)(byte)DAT_00483936;
  DAT_00481c28 = (byte)DAT_00483936 + 1;
  DAT_00481c20 = 2;
  uVar1 = DAT_00481c24 * (DAT_0048935c / 2);
  uVar2 = uVar1 + DAT_00489354;
  iVar7 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
  uVar5 = DAT_0043731c;
  iVar6 = DAT_00489350;
  for (uVar1 = (DAT_0048935c / 2) * (DAT_00481c28 - DAT_00481c24); DAT_0043731c = uVar5,
      uVar1 < 0x1000000; uVar1 = uVar1 << 8) {
    if ((iVar7 != 0) || (uVar2 < 0xff000000)) {
      codec_write_byte();
      uVar2 = extraout_ECX;
      for (; iVar6 != 0; iVar6 = iVar6 + -1) {
        codec_write_byte();
        uVar2 = extraout_ECX_00;
      }
      iVar6 = -1;
      DAT_00489360 = uVar2 >> 0x18;
    }
    iVar6 = iVar6 + 1;
    uVar2 = uVar2 << 8;
    iVar7 = 0;
    uVar5 = DAT_0043731c;
  }
  DAT_00489350 = iVar6;
  DAT_00489354 = uVar2;
  DAT_0048935c = uVar1;
  DAT_00489364 = iVar7;
  if (DAT_00483936 == '\0') {
    DAT_004826e0 = uVar5;
    do {
      DAT_00481c24 = uVar5 & 0x7ff;
      DAT_00481c28 = DAT_00481c24 + 1;
      DAT_00481c20 = 0x800;
      uVar1 = DAT_00481c24 * (DAT_0048935c / 0x800);
      uVar2 = uVar1 + DAT_00489354;
      iVar7 = DAT_00489364 + (uint)CARRY4(uVar1,DAT_00489354);
      iVar6 = DAT_00489350;
      for (uVar1 = (DAT_0048935c / 0x800) * (DAT_00481c28 - DAT_00481c24); uVar1 < 0x1000000;
          uVar1 = uVar1 << 8) {
        if ((iVar7 != 0) || (uVar2 < 0xff000000)) {
          codec_write_byte();
          uVar2 = extraout_ECX_01;
          for (; iVar6 != 0; iVar6 = iVar6 + -1) {
            codec_write_byte();
            uVar2 = extraout_ECX_02;
          }
          iVar6 = -1;
          DAT_00489360 = uVar2 >> 0x18;
        }
        iVar6 = iVar6 + 1;
        uVar2 = uVar2 << 8;
        iVar7 = 0;
      }
      uVar5 = uVar5 >> 0xb;
      DAT_00481c20 = 2;
      DAT_00481c24 = (uint)(uVar5 != 0);
      DAT_00481c28 = (uVar5 != 0) + 1;
      uVar3 = DAT_00481c24 * (uVar1 / 2);
      uVar4 = uVar3 + uVar2;
      iVar8 = iVar7 + (uint)CARRY4(uVar3,uVar2);
      DAT_00489354 = uVar2;
      DAT_0048935c = uVar1;
      DAT_00489350 = iVar6;
      DAT_00489364 = iVar7;
      for (uVar3 = (uVar1 / 2) * (DAT_00481c28 - DAT_00481c24); uVar3 < 0x1000000;
          uVar3 = uVar3 << 8) {
        if ((iVar8 != 0) || (uVar4 < 0xff000000)) {
          codec_write_byte();
          uVar4 = extraout_ECX_03;
          for (; iVar6 != 0; iVar6 = iVar6 + -1) {
            codec_write_byte();
            uVar4 = extraout_ECX_04;
          }
          iVar6 = -1;
          DAT_00489360 = uVar4 >> 0x18;
        }
        iVar6 = iVar6 + 1;
        uVar4 = uVar4 << 8;
        iVar8 = 0;
      }
      DAT_00489350 = iVar6;
      DAT_00489354 = uVar4;
      DAT_0048935c = uVar3;
      DAT_00489364 = iVar8;
    } while (uVar5 != 0);
  }
  return;
}
