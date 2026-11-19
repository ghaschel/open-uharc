/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00427660 | FUN_00427660 | verified
 * Allocate LZ78 dictionary and optional decoder stack for orders 2 through 7.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00427660 @ 00427660
// Responsibility: Allocate LZ78 dictionary and optional decoder stack for orders 2 through 7.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30933: Validates 2..7,
// capacity=1<<(order+8), allocates five-byte nodes and optional extra byte per slot; zeros
// bit-buffer state. Corresponds to allocation in src/lz78.c.
// [/UHARC function map]

undefined8 __fastcall lz78_initialize(undefined4 param_1,int param_2)

{
  char in_AL;
  undefined4 extraout_ECX;
  undefined4 uVar1;
  ulonglong uVar2;
  
  if ((param_2 < 2) || (7 < param_2)) {
    return CONCAT44(param_2,1);
  }
  DAT_0043e6d0 = 0;
  _DAT_0043e6d4 = 0;
  DAT_0043e6d8 = 0;
  DAT_00484004 = 1 << ((byte)(param_2 + 8U) & 0x1f);
  DAT_00449088 = DAT_00449088 + DAT_00484004 * 5;
  uVar2 = crt_malloc(param_2 + 8U & 0xff,DAT_00484004);
  uVar1 = (undefined4)(uVar2 >> 0x20);
  DAT_0043e6c8 = (int)uVar2;
  if (DAT_0043e6c8 == 0) {
    return CONCAT44(uVar1,2);
  }
  if (in_AL == '\0') {
    DAT_00449088 = DAT_00449088 + DAT_00484004;
    uVar2 = crt_malloc(extraout_ECX,uVar1);
    DAT_0043e6cc = (int)uVar2;
    if (DAT_0043e6cc == 0) {
      return CONCAT44((int)(uVar2 >> 0x20),2);
    }
  }
  return uVar2 & 0xffffffff00000000;
}

/* 00427700 | FUN_00427700 | verified
 * Release LZ78 dictionary and optional decoder stack.
 */
// [UHARC function map]
// Original: FUN_00427700 @ 00427700
// Responsibility: Release LZ78 dictionary and optional decoder stack.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30968: For orders 2..7 releases
// 0x43e6c8 and decoder-only 0x43e6cc through 0x40ca70.
// [/UHARC function map]

void __fastcall lz78_release(undefined4 param_1,int param_2)

{
  char in_AL;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  
  if ((1 < param_2) && (param_2 < 8)) {
    crt_free();
    DAT_0043e6c8 = extraout_EDX;
    if (in_AL == '\0') {
      crt_free();
      DAT_0043e6cc = extraout_EDX_00;
      return;
    }
  }
  return;
}

/* 00427740 | FUN_00427740 | verified
 * Reset decoder dictionary roots and code width.
 */
// [UHARC function map]
// Original: FUN_00427740 @ 00427740
// Responsibility: Reset decoder dictionary roots and code width.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30989: Seeds 0x102 five-byte nodes with
// child/parent sentinel 0x100 and byte labels, sets width 9, previous code 0x100, next code 0x101.
// Matches reset decoder path in src/lz78.c.
// [/UHARC function map]

void lz78_reset_decoder(void)

{
  uint uVar1;
  int iVar2;
  
  uVar1 = 0;
  iVar2 = 0;
  do {
    *(undefined4 *)(iVar2 + DAT_0043e6c8) = 0x1000100;
    *(char *)(iVar2 + 4 + DAT_0043e6c8) = (char)uVar1;
    uVar1 = uVar1 + 1;
    iVar2 = iVar2 + 5;
  } while (uVar1 < 0x102);
  DAT_00484010 = 9;
  DAT_00483ff0 = 0x100;
  DAT_0048400c = 0;
  DAT_00484008 = 0x101;
  return;
}

/* 004277a0 | FUN_004277a0 | verified
 * Read a requested number of MSB-first bits.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_004277a0 @ 004277a0
// Responsibility: Read a requested number of MSB-first bits.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31014: Refills accumulator by
// left-shift 8 and codec_read_byte, subtracts requested width and returns shifted masked bits.
// Corresponds to get_bits.
// [/UHARC function map]

undefined8 __fastcall lz78_read_bits(uint param_1,undefined4 param_2)

{
  byte bVar1;
  uint in_EAX;
  uint uVar2;
  undefined8 uVar3;
  
  uVar2 = _DAT_0043e6d4;
  while (_DAT_0043e6d4 < in_EAX) {
    uVar3 = codec_read_byte(param_1,uVar2);
    uVar2 = DAT_0043e6d0 * 0x100 + ((uint)uVar3 & 0xff);
    param_1 = _DAT_0043e6d4 + 8;
    DAT_0043e6d0 = uVar2;
    _DAT_0043e6d4 = param_1;
  }
  _DAT_0043e6d4 = _DAT_0043e6d4 - in_EAX;
  bVar1 = DAT_0043e6d4 & 0x1f;
  return CONCAT44(param_2,DAT_0043e6d0 >> bVar1 & (1 << ((byte)in_EAX & 0x1f)) - 1U);
}

/* 00427800 | FUN_00427800 | verified
 * Decode an extended repetition length and output its repeated byte.
 */
// [UHARC function map]
// Original: FUN_00427800 @ 00427800
// Responsibility: Decode an extended repetition length and output its repeated byte.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31037: Reads nested selector/length
// fields through 0x4277a0 with bases 0x100/0x1000 and extended high word, then reads byte and calls
// repeated-byte writer. Mirrors write_run/get_bits decode path.
// [/UHARC function map]

void __fastcall lz78_read_long_run(uint param_1,undefined4 param_2)

{
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint uVar1;
  uint extraout_ECX_02;
  uint extraout_ECX_03;
  uint extraout_ECX_04;
  uint extraout_ECX_05;
  uint extraout_ECX_06;
  undefined4 uVar2;
  int iVar3;
  undefined8 uVar4;
  
  uVar4 = lz78_read_bits(param_1,param_2);
  uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
  if ((int)uVar4 == 0) {
    uVar4 = lz78_read_bits(extraout_ECX,uVar2);
    uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
    if ((int)uVar4 == 0) {
      uVar4 = lz78_read_bits(extraout_ECX_00,uVar2);
      uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
      if ((int)uVar4 == 0) {
        uVar4 = lz78_read_bits(extraout_ECX_03,uVar2);
        uVar4 = lz78_read_bits(extraout_ECX_05,(int)uVar4);
        iVar3 = (int)((ulonglong)uVar4 >> 0x20) + (int)uVar4 * 0x10000 + 0x1000;
        uVar1 = extraout_ECX_06;
      }
      else {
        uVar4 = lz78_read_bits(extraout_ECX_03,uVar2);
        iVar3 = (int)uVar4 + 0x1000;
        uVar1 = extraout_ECX_04;
      }
    }
    else {
      uVar4 = lz78_read_bits(extraout_ECX_00,uVar2);
      iVar3 = (int)uVar4;
      uVar1 = extraout_ECX_01;
    }
    iVar3 = iVar3 + 0x100;
  }
  else {
    uVar4 = lz78_read_bits(extraout_ECX,uVar2);
    iVar3 = (int)uVar4;
    uVar1 = extraout_ECX_02;
  }
  uVar4 = lz78_read_bits(uVar1,iVar3);
  codec_write_repeated_byte((int)((ulonglong)uVar4 >> 0x20) + 0x100,(char)uVar4);
  return;
}

/* 004278b0 | FUN_004278b0 | verified
 * Decode a dictionary symbol using adaptive truncated-binary coding.
 */
// [UHARC function map]
// Original: FUN_004278b0 @ 004278b0
// Responsibility: Decode a dictionary symbol using adaptive truncated-binary coding.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31092: Uses width, next-code boundary
// and literal bias 0x48400c; bias increases by 15 for literal branch and halves for dictionary
// branch. Corresponds to read_code in src/lz78.c.
// [/UHARC function map]

undefined8 __fastcall lz78_read_symbol(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  uint extraout_ECX;
  int extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  int extraout_ECX_03;
  undefined4 uVar4;
  int iVar5;
  undefined8 uVar6;
  
  uVar1 = 1 << (DAT_00484010 & 0x1f);
  if ((DAT_0048400c != 0) && (DAT_00484010 != 9)) {
    uVar6 = lz78_read_bits(uVar1,DAT_0048400c);
    uVar4 = (undefined4)((ulonglong)uVar6 >> 0x20);
    if ((int)uVar6 == 0) {
      uVar6 = lz78_read_bits(extraout_ECX_01,uVar4);
      DAT_0048400c = DAT_0048400c + 0xf;
      return CONCAT44(param_2,(int)uVar6);
    }
    uVar6 = lz78_read_bits(extraout_ECX_01,uVar4);
    iVar3 = (int)uVar6;
    iVar5 = iVar3;
    if (extraout_ECX_02 - (DAT_00484008 + 1) <= iVar3 + 1U) {
      uVar6 = lz78_read_bits(extraout_ECX_02,iVar3);
      iVar5 = (int)((ulonglong)uVar6 >> 0x20);
      if ((int)uVar6 != 0) {
        iVar5 = (extraout_ECX_03 + -1) - iVar3;
      }
    }
    DAT_0048400c = DAT_0048400c >> 1;
    return CONCAT44(param_2,iVar5 + 0x100);
  }
  uVar6 = lz78_read_bits(uVar1,DAT_0048400c);
  uVar2 = (uint)uVar6;
  uVar1 = uVar2;
  if (extraout_ECX - (DAT_00484008 + 1) <= uVar2 + 1) {
    uVar6 = lz78_read_bits(extraout_ECX,uVar2);
    uVar1 = (uint)((ulonglong)uVar6 >> 0x20);
    if ((int)uVar6 != 0) {
      uVar1 = (extraout_ECX_00 + -1) - uVar2;
    }
  }
  if ((uVar1 < 0x100) && (DAT_00484010 != 9)) {
    DAT_0048400c = 1;
    return CONCAT44(param_2,uVar1);
  }
  return CONCAT44(param_2,uVar1);
}

/* 004279c0 | FUN_004279c0 | verified
 * Decode LZ78 codes, expand phrases and maintain/prune the dictionary.
 */
// [UHARC function map]
// Original: FUN_004279c0 @ 004279c0
// Responsibility: Decode LZ78 codes, expand phrases and maintain/prune the dictionary.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31148: Starts decoder reset, reads
// symbols, handles reset/run markers, walks five-byte parent records, outputs expansion, grows
// width and calls 0x427ba0 at capacity. Corresponds to uha_lz78_decode.
// [/UHARC function map]

void lz78_decode_stream(void)

{
  uint uVar1;
  undefined1 uVar2;
  bool bVar3;
  uint uVar4;
  int iVar5;
  undefined4 *puVar6;
  undefined2 *puVar7;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 uVar8;
  uint uVar9;
  undefined4 extraout_ECX_05;
  uint extraout_ECX_06;
  uint extraout_EDX;
  uint uVar10;
  uint extraout_EDX_00;
  uint extraout_EDX_01;
  uint extraout_EDX_02;
  undefined8 uVar11;
  
  lz78_reset_decoder();
  uVar9 = extraout_ECX;
  uVar10 = extraout_EDX;
  if (DAT_00483fd8 < DAT_00483fc4) {
    while (DAT_0043e4b0 == 0) {
      uVar11 = lz78_read_symbol(uVar9,uVar10);
      uVar10 = (uint)((ulonglong)uVar11 >> 0x20);
      uVar4 = (uint)uVar11;
      uVar9 = extraout_ECX_00;
      if (uVar4 <= DAT_00484008) {
        if (uVar4 == 0x100) {
          lz78_reset_decoder();
          uVar9 = extraout_ECX_01;
          uVar10 = extraout_EDX_00;
        }
        else if (uVar4 == 0x101) {
          lz78_read_long_run(extraout_ECX_00,uVar10);
          uVar9 = extraout_ECX_02;
          uVar10 = extraout_EDX_01;
        }
        else {
          if ((uVar4 < DAT_00484008) || (DAT_00483ff0 == 0x100)) {
            bVar3 = true;
          }
          else {
            bVar3 = false;
          }
          if (bVar3) {
            uVar9 = uVar4;
          }
          else {
            uVar9 = DAT_00483ff0;
          }
          uVar10 = DAT_00484004;
          while( true ) {
            iVar5 = DAT_0043e6c8 + uVar9 * 5;
            uVar1 = uVar10 - 1;
            if (*(short *)(iVar5 + 2) == 0x100) break;
            *(undefined1 *)(uVar1 + DAT_0043e6cc) = *(undefined1 *)(iVar5 + 4);
            uVar9 = (uint)*(ushort *)(iVar5 + 2);
            uVar10 = uVar1;
          }
          uVar2 = *(undefined1 *)(iVar5 + 4);
          if (uVar10 == DAT_00484004) {
            codec_write_byte();
            uVar8 = extraout_ECX_05;
          }
          else {
            puVar6 = (undefined4 *)(DAT_0043e6cc + uVar1);
            iVar5 = DAT_00484004 - uVar1;
            *(undefined1 *)puVar6 = uVar2;
            codec_write_buffer(iVar5,puVar6);
            uVar8 = extraout_ECX_03;
          }
          if (!bVar3) {
            codec_write_byte();
            uVar8 = extraout_ECX_04;
          }
          if (DAT_00483ff0 != 0x100) {
            puVar7 = (undefined2 *)(DAT_0043e6c8 + DAT_00484008 * 5);
            *puVar7 = 0x100;
            *(undefined1 *)(puVar7 + 2) = uVar2;
            puVar7[1] = (undefined2)DAT_00483ff0;
          }
          uVar9 = CONCAT31((int3)((uint)uVar8 >> 8),DAT_00484010);
          DAT_00484008 = DAT_00484008 + 1;
          uVar10 = DAT_00484008;
          if (1 << (DAT_00484010 & 0x1f) == DAT_00484008) {
            DAT_00484010 = DAT_00484010 + 1;
            uVar10 = CONCAT31((int3)(DAT_00484008 >> 8),DAT_00484010);
          }
          DAT_00483ff0 = uVar4;
          if (DAT_00484008 == DAT_00484004) {
            uVar11 = lz78_prune_decoder_dictionary(uVar9,uVar10);
            uVar10 = (uint)((ulonglong)uVar11 >> 0x20);
            while (uVar9 = DAT_00484010 - 1, DAT_00484008 <= (uint)(1 << ((byte)uVar9 & 0x1f))) {
              DAT_00484010 = DAT_00484010 - 1;
            }
            DAT_00484008 = DAT_00484008 - 1;
            DAT_00483ff0 = 0x100;
          }
          if ((DAT_00483fd8 & 0xf) == 0) {
            codec_poll_progress();
            uVar9 = extraout_ECX_06;
            uVar10 = extraout_EDX_02;
          }
        }
      }
      if (DAT_00483fc4 <= DAT_00483fd8) {
        return;
      }
    }
  }
  return;
}

/* 00427ba0 | FUN_00427ba0 | verified
 * Prune unused decoder leaves, compact nodes and rebuild parent links.
 */
// [UHARC function map]
// Original: FUN_00427ba0 @ 00427ba0
// Responsibility: Prune unused decoder leaves, compact nodes and rebuild parent links.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31273: Marks leaf/parent state using
// sentinel 0x100, reconstructs child/sibling lists, relocates five-byte nodes into holes, then
// restores parent references. Matches rebuild_decoder/compact in src/lz78.c.
// [/UHARC function map]

undefined8 __fastcall lz78_prune_decoder_dictionary(undefined4 param_1,undefined4 param_2)

{
  short *psVar1;
  ushort uVar2;
  int iVar3;
  undefined4 *puVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  undefined4 *puVar9;
  undefined2 *puVar10;
  
  uVar7 = DAT_00484008 - 1;
  if (0x101 < uVar7) {
    iVar3 = uVar7 * 5;
    do {
      uVar8 = (uint)*(ushort *)(DAT_0043e6c8 + iVar3 + 2);
      psVar1 = (short *)(DAT_0043e6c8 + uVar8 * 5);
      if (*psVar1 == 0x100) {
        *psVar1 = 0;
      }
      psVar1 = (short *)(DAT_0043e6c8 + iVar3);
      if (*psVar1 == 0x100) {
        *psVar1 = 0;
        if (uVar7 < DAT_00484008) {
          DAT_00484008 = uVar7;
        }
      }
      else {
        if (*psVar1 == 0) {
          *psVar1 = 0x100;
        }
        psVar1 = (short *)(DAT_0043e6c8 + uVar8 * 5);
        if (*psVar1 == 0) {
          *psVar1 = 0x100;
        }
        puVar10 = (undefined2 *)(uVar8 * 5 + DAT_0043e6c8);
        *(undefined2 *)(DAT_0043e6c8 + iVar3 + 2) = *puVar10;
        *puVar10 = (short)uVar7;
      }
      uVar7 = uVar7 - 1;
      iVar3 = iVar3 + -5;
    } while (0x101 < uVar7);
  }
  iVar3 = 0;
  do {
    if (*(short *)(DAT_0043e6c8 + iVar3) == 0) {
      *(short *)(DAT_0043e6c8 + iVar3) = 0x100;
    }
    iVar3 = iVar3 + 5;
  } while (iVar3 != 0x50a);
  uVar8 = 0;
  uVar7 = 0x50a;
  if (DAT_00484008 != 0) {
    iVar3 = 0;
    do {
      uVar7 = (uint)*(ushort *)(DAT_0043e6c8 + iVar3);
      if ((uVar7 != 0x100) && (DAT_00484008 < uVar7)) {
        puVar4 = (undefined4 *)(uVar7 * 5 + DAT_0043e6c8);
        puVar9 = (undefined4 *)(DAT_00484008 * 5 + DAT_0043e6c8);
        *puVar9 = *puVar4;
        *(undefined1 *)(puVar9 + 1) = *(undefined1 *)(puVar4 + 1);
        *(ushort *)(DAT_0043e6c8 + iVar3) = (ushort)DAT_00484008;
        *(undefined2 *)puVar4 = 0;
        iVar5 = DAT_00484008 * 5;
        do {
          psVar1 = (short *)(DAT_0043e6c8 + 5 + iVar5);
          DAT_00484008 = DAT_00484008 + 1;
          iVar5 = iVar5 + 5;
        } while (*psVar1 != 0);
      }
      uVar6 = (uint)*(ushort *)(DAT_0043e6c8 + iVar3 + 2);
      uVar7 = DAT_0043e6c8;
      if ((uVar6 != 0x100) && (DAT_00484008 < uVar6)) {
        puVar4 = (undefined4 *)(uVar6 * 5 + DAT_0043e6c8);
        puVar9 = (undefined4 *)(DAT_00484008 * 5 + DAT_0043e6c8);
        *puVar9 = *puVar4;
        *(undefined1 *)(puVar9 + 1) = *(undefined1 *)(puVar4 + 1);
        *(ushort *)(DAT_0043e6c8 + iVar3 + 2) = (ushort)DAT_00484008;
        uVar7 = DAT_00484008;
        *(undefined2 *)puVar4 = 0;
        uVar7 = uVar7 * 5;
        do {
          DAT_00484008 = DAT_00484008 + 1;
          psVar1 = (short *)(DAT_0043e6c8 + 5 + uVar7);
          uVar7 = uVar7 + 5;
        } while (*psVar1 != 0);
      }
      uVar8 = uVar8 + 1;
      iVar3 = iVar3 + 5;
    } while (uVar8 < DAT_00484008);
  }
  uVar8 = 0;
  if (DAT_00484008 != 0) {
    iVar3 = 0;
    do {
      uVar2 = *(ushort *)(DAT_0043e6c8 + iVar3);
      *(undefined2 *)(DAT_0043e6c8 + iVar3) = 0x100;
      uVar7 = DAT_00484008;
      while (DAT_00484008 = uVar7, uVar2 != 0x100) {
        iVar5 = DAT_0043e6c8 + (uint)uVar2 * 5;
        uVar2 = *(ushort *)(iVar5 + 2);
        *(short *)(iVar5 + 2) = (short)uVar8;
        uVar7 = DAT_00484008;
      }
      uVar8 = uVar8 + 1;
      iVar3 = iVar3 + 5;
    } while (uVar8 < uVar7);
  }
  return CONCAT44(param_2,uVar7);
}

/* 00427db0 | FUN_00427db0 | verified
 * Reset encoder dictionary, code width and compression-rate counters.
 */
// [UHARC function map]
// Original: FUN_00427db0 @ 00427db0
// Responsibility: Reset encoder dictionary, code width and compression-rate counters.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31389: Same 0x102 root records as
// decoder, width=9, next=0x102, mask=0xff, clears bit/rate counters. Matches encoder reset path.
// [/UHARC function map]

void lz78_reset_encoder(void)

{
  uint uVar1;
  int iVar2;
  
  uVar1 = 0;
  iVar2 = 0;
  do {
    *(undefined4 *)(iVar2 + DAT_0043e6c8) = 0x1000100;
    *(char *)(iVar2 + 4 + DAT_0043e6c8) = (char)uVar1;
    uVar1 = uVar1 + 1;
    iVar2 = iVar2 + 5;
  } while (uVar1 < 0x102);
  DAT_00484010 = 9;
  DAT_00483ff4 = 0xff;
  DAT_00483ff8 = 0;
  DAT_00483ffc = 0;
  DAT_0048400c = 0;
  DAT_00484008 = 0x102;
  return;
}

/* 00427e20 | FUN_00427e20 | verified
 * Encode a long repeated-byte run with an extended length and value.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00427e20 @ 00427e20
// Responsibility: Encode a long repeated-byte run with an extended length and value.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31416: Writes run symbol through
// 0x427fc0, chooses 9/14/19/extended-bit length using offsets 0x100/0x200/0x1200, appends repeated
// byte and updates rate counters. Matches write_run.
// [/UHARC function map]

void __fastcall lz78_write_long_run(undefined4 param_1,int param_2)

{
  uint in_EAX;
  uint uVar1;
  uint extraout_EDX;
  uint extraout_EDX_00;
  uint uVar2;
  
  lz78_write_symbol();
  DAT_00483ffc = DAT_00483ffc + 0x100;
  if (in_EAX - 0x100 < 0x100) {
    uVar1 = 9;
  }
  else if (in_EAX - 0x200 < 0x1000) {
    uVar1 = 0xe;
    in_EAX = in_EAX + 0xe00;
  }
  else {
    uVar2 = in_EAX - 0x1200;
    if (uVar2 < 0x10000) {
      uVar1 = 0x13;
      in_EAX = in_EAX + 0xee00;
    }
    else {
      _DAT_0043e6d4 = _DAT_0043e6d4 + 0x13;
      DAT_00483ff8 = DAT_00483ff8 + 0x13;
      DAT_0043e6d0 = DAT_0043e6d0 * 0x80000 + (uVar2 & 0xffff);
      while (7 < _DAT_0043e6d4) {
        _DAT_0043e6d4 = _DAT_0043e6d4 - 8;
        codec_write_byte();
      }
      uVar1 = 0x10;
      in_EAX = uVar2 >> 0x10;
    }
  }
  DAT_0043e6d0 = (DAT_0043e6d0 << (sbyte)uVar1) + in_EAX;
  _DAT_0043e6d4 = _DAT_0043e6d4 + uVar1;
  while (7 < _DAT_0043e6d4) {
    _DAT_0043e6d4 = _DAT_0043e6d4 - 8;
    codec_write_byte();
    uVar1 = extraout_EDX;
  }
  DAT_0043e6d0 = DAT_0043e6d0 * 0x100 + param_2;
  _DAT_0043e6d4 = _DAT_0043e6d4 + 8;
  while (7 < _DAT_0043e6d4) {
    _DAT_0043e6d4 = _DAT_0043e6d4 - 8;
    codec_write_byte();
    uVar1 = extraout_EDX_00;
  }
  DAT_00483ff8 = DAT_00483ff8 + (uVar1 & 0xff) + 8;
  return;
}

/* 00427fc0 | FUN_00427fc0 | verified
 * Encode a dictionary symbol using adaptive truncated-binary coding.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00427fc0 @ 00427fc0
// Responsibility: Encode a dictionary symbol using adaptive truncated-binary coding.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31474: Mirrors read_symbol's
// width/free-code boundary and literal bias transitions, packs code into bit accumulator and emits
// full bytes. Corresponds to write_code.
// [/UHARC function map]

void lz78_write_symbol(void)

{
  uint in_EAX;
  uint uVar1;
  byte bVar2;
  uint uVar3;
  uint uVar4;
  
  uVar3 = 1 << (DAT_00484010 & 0x1f);
  if ((DAT_0048400c == 0) || (DAT_00484010 == 9)) {
    if ((in_EAX < 0x100) && (DAT_00484010 != 9)) {
      DAT_0048400c = 1;
    }
    bVar2 = DAT_00484010 - 1;
    if (uVar3 - DAT_00484008 <= in_EAX + 1) {
      if (uVar3 >> 1 <= in_EAX) {
        in_EAX = ((uVar3 - 1) - in_EAX) + (uVar3 >> 1);
      }
      in_EAX = (in_EAX >> (DAT_00484010 - 1 & 0x1f)) + (DAT_00483ff4 & in_EAX) * 2;
      bVar2 = DAT_00484010;
    }
  }
  else if (in_EAX < 0x100) {
    DAT_0048400c = DAT_0048400c + 0xf;
    bVar2 = 9;
  }
  else {
    DAT_0048400c = DAT_0048400c >> 1;
    uVar1 = in_EAX - 0x100;
    uVar4 = uVar3 >> 1;
    if (in_EAX - 0xff < uVar3 - DAT_00484008) {
      in_EAX = uVar1 + uVar4;
      bVar2 = DAT_00484010;
    }
    else {
      if (uVar4 <= uVar1) {
        uVar1 = ((uVar3 - 1) - uVar1) + uVar4;
      }
      in_EAX = (uVar1 >> (DAT_00484010 - 1 & 0x1f)) + (DAT_00483ff4 & uVar1) * 2 + uVar3;
      bVar2 = DAT_00484010 + 1;
    }
  }
  _DAT_0043e6d4 = _DAT_0043e6d4 + bVar2;
  DAT_00483ff8 = DAT_00483ff8 + (uint)bVar2;
  DAT_0043e6d0 = (DAT_0043e6d0 << (bVar2 & 0x1f)) + in_EAX;
  while (7 < _DAT_0043e6d4) {
    _DAT_0043e6d4 = _DAT_0043e6d4 - 8;
    codec_write_byte();
  }
  return;
}

/* 00428110 | FUN_00428110 | verified
 * Encode source bytes into LZ78 phrases and long runs with adaptive resets.
 */
// WARNING: Removing unreachable block (ram,0x0042829c)
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00428110 @ 00428110
// Responsibility: Encode source bytes into LZ78 phrases and long runs with adaptive resets.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31532: Starts encoder reset, follows
// child/sibling dictionary, emits symbols/runs, grows width, prunes via 0x428450 and resets based
// on compression-rate ratio. Corresponds to uha_lz78_encode.
// [/UHARC function map]

void lz78_encode_stream(void)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  undefined4 extraout_ECX;
  uint extraout_ECX_00;
  uint uVar7;
  uint extraout_ECX_01;
  uint extraout_ECX_02;
  undefined4 extraout_EDX;
  uint uVar8;
  uint extraout_EDX_00;
  uint extraout_EDX_01;
  uint uVar9;
  uint uVar10;
  bool bVar11;
  undefined8 uVar12;
  uint local_20;
  uint local_1c;
  
  lz78_reset_encoder();
  uVar12 = codec_read_byte(extraout_ECX,extraout_EDX);
  uVar10 = 0x100;
  uVar8 = DAT_00483ffc + 1;
  DAT_00483ffc = uVar8;
  uVar6 = (uint)uVar12 & 0xff;
  uVar7 = DAT_0043e4b0;
  uVar5 = DAT_0043e6d8;
  uVar3 = local_20;
joined_r0x00428140:
  DAT_0043e6d8 = uVar5;
  uVar2 = uVar6;
  if (DAT_0043e4b0 == 0) {
    uVar9 = uVar10;
    local_20 = uVar3;
    if (uVar10 == 0x100) goto code_r0x0042814e;
    goto LAB_00428212;
  }
LAB_00428187:
  if (DAT_0043e4b0 == 0) {
    if (uVar2 != 0xffffffff) {
      lz78_write_symbol();
    }
    if (_DAT_0043e6d4 != 0) {
      DAT_0043e6d0 = DAT_0043e6d0 << (8U - (char)_DAT_0043e6d4 & 0x1f);
      _DAT_0043e6d4 = 8;
      do {
        _DAT_0043e6d4 = _DAT_0043e6d4 - 8;
        codec_write_byte();
      } while (7 < _DAT_0043e6d4);
    }
  }
  return;
code_r0x0042814e:
  local_20 = 0xffffffff;
  if (DAT_00483fd4 < DAT_00483fc4) {
    uVar12 = codec_read_byte(uVar7,uVar8);
    uVar8 = (uint)((ulonglong)uVar12 >> 0x20);
    local_20 = (uint)(byte)uVar12;
    uVar7 = extraout_ECX_00;
  }
  uVar5 = DAT_0043e6d8 + 1;
  uVar6 = uVar2;
  if (local_20 != uVar2) {
    bVar11 = 0xff < DAT_0043e6d8;
    DAT_0043e6d8 = uVar5;
    if (bVar11) {
      lz78_write_long_run(uVar7,uVar2);
      DAT_0043e6d8 = 1;
    }
    uVar9 = uVar2;
LAB_00428212:
    DAT_0043e6d8 = DAT_0043e6d8 - 1;
    if (DAT_0043e6d8 == 0) {
      uVar9 = local_20;
      uVar10 = 0x100;
    }
    else {
      uVar10 = uVar9;
    }
    if (uVar9 == 0xffffffff) goto LAB_00428187;
    DAT_00483ffc = DAT_00483ffc + 1;
    uVar6 = (uint)*(ushort *)(DAT_0043e6c8 + uVar2 * 5);
    uVar8 = 0x100;
    local_1c = 0x100;
    uVar5 = uVar6;
    uVar7 = DAT_0043e6d8;
    uVar3 = local_20;
    if (uVar6 == 0x100) {
LAB_00428272:
      uVar5 = DAT_0043e6d8;
      if (uVar6 != 0x100) goto joined_r0x00428140;
    }
    else {
      do {
        uVar6 = uVar5;
        uVar8 = uVar6 * 5 + DAT_0043e6c8;
        uVar7 = (uint)*(byte *)(uVar8 + 4);
        if (uVar7 == uVar9) goto LAB_00428272;
        uVar5 = (uint)*(ushort *)(uVar8 + 2);
        local_1c = uVar6;
      } while (*(ushort *)(uVar8 + 2) != 0x100);
    }
    lz78_write_symbol();
    iVar4 = DAT_0043e6c8;
    if (DAT_00484008 < DAT_00484004) {
      iVar1 = DAT_00484008 * 5;
      *(undefined4 *)(iVar1 + DAT_0043e6c8) = 0x1000100;
      *(char *)(iVar1 + 4 + iVar4) = (char)uVar9;
      if (local_1c == 0x100) {
        *(undefined2 *)(uVar2 * 5 + iVar4) = (undefined2)DAT_00484008;
      }
      else {
        *(undefined2 *)(local_1c * 5 + iVar4 + 2) = (undefined2)DAT_00484008;
      }
      uVar8 = 1 << (DAT_00484010 & 0x1f);
      uVar6 = DAT_00484008 + 1;
      uVar7 = uVar6;
      if (DAT_00484008 == uVar8) {
        DAT_00484010 = DAT_00484010 + 1;
        if (DAT_00484010 == 10) {
          DAT_00484000 = (DAT_00483ff8 << 2) / DAT_00483ffc;
          uVar8 = (DAT_00483ff8 << 2) % DAT_00483ffc;
          if (0x20 < DAT_00484000) {
            DAT_00484000 = 0x20;
          }
        }
        uVar7 = DAT_00484010 - 1;
        DAT_00483ff4 = (1 << ((byte)uVar7 & 0x1f)) + -1;
      }
      DAT_00484008 = uVar6;
      if (9 < DAT_00484010) {
        if ((uVar6 & 0x7f) == 0) {
          DAT_00483ff8 = DAT_00483ff8 >> 1;
          DAT_00483ffc = DAT_00483ffc >> 1;
        }
        uVar8 = (DAT_00483ff8 << 2) % DAT_00483ffc;
        uVar7 = DAT_00483ffc;
        if (DAT_00484000 < (DAT_00483ff8 << 2) / DAT_00483ffc) {
          lz78_write_symbol();
          lz78_reset_encoder();
          uVar7 = extraout_ECX_01;
          uVar8 = extraout_EDX_00;
        }
      }
    }
    else {
      lz78_prune_encoder_dictionary();
      while( true ) {
        uVar7 = DAT_00484010 - 1;
        uVar8 = 1 << ((byte)uVar7 & 0x1f);
        if (uVar8 < DAT_00484008) break;
        DAT_00484010 = DAT_00484010 - 1;
      }
      DAT_00483ff4 = uVar8 - 1;
      uVar8 = DAT_00483ffc * 0x50;
      if (uVar8 < DAT_00483ff8 * DAT_00484000) {
        DAT_00484000 = DAT_00484000 - 1;
      }
    }
    uVar6 = uVar9;
    uVar5 = DAT_0043e6d8;
    if ((DAT_00483fd4 & 0xf) == 0) {
      codec_poll_progress();
      uVar8 = extraout_EDX_01;
      uVar7 = extraout_ECX_02;
      uVar5 = DAT_0043e6d8;
    }
  }
  goto joined_r0x00428140;
}

/* 00428450 | FUN_00428450 | verified
 * Remove unused encoder leaves and compact child/sibling references.
 */
// [UHARC function map]
// Original: FUN_00428450 @ 00428450
// Responsibility: Remove unused encoder leaves and compact child/sibling references.
// Module: lz78
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:31711: Prunes five-byte nodes whose
// child is sentinel 0x100, finds holes from index 0x102, relocates live nodes and rewrites both
// links. Corresponds to rebuild_encoder/compact in src/lz78.c.
// [/UHARC function map]

void lz78_prune_encoder_dictionary(void)

{
  short *psVar1;
  ushort uVar2;
  undefined4 *puVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  undefined4 *puVar8;
  
  uVar7 = 0;
  if (DAT_00484008 != 0) {
    iVar5 = 0;
    do {
      uVar6 = (uint)*(ushort *)(DAT_0043e6c8 + iVar5);
      if (uVar6 != 0) {
        while ((uVar6 != 0x100 && (psVar1 = (short *)(DAT_0043e6c8 + uVar6 * 5), *psVar1 == 0x100)))
        {
          *psVar1 = 0;
          uVar6 = (uint)(ushort)psVar1[1];
        }
        *(short *)(iVar5 + DAT_0043e6c8) = (short)uVar6;
        uVar2 = *(ushort *)(iVar5 + 2 + DAT_0043e6c8);
        while ((uVar2 != 0x100 &&
               (psVar1 = (short *)(DAT_0043e6c8 + (uint)uVar2 * 5), *psVar1 == 0x100))) {
          uVar2 = psVar1[1];
          *psVar1 = 0;
        }
        *(ushort *)(iVar5 + 2 + DAT_0043e6c8) = uVar2;
      }
      uVar7 = uVar7 + 1;
      iVar5 = iVar5 + 5;
    } while (uVar7 < DAT_00484008);
  }
  DAT_00484008 = 0x102;
  for (iVar5 = 0x50a; *(short *)(iVar5 + DAT_0043e6c8) != 0; iVar5 = iVar5 + 5) {
    DAT_00484008 = DAT_00484008 + 1;
  }
  uVar7 = 0;
  if (DAT_00484008 != 0) {
    iVar5 = 0;
    do {
      uVar6 = (uint)*(ushort *)(DAT_0043e6c8 + iVar5);
      if ((uVar6 != 0x100) && (DAT_00484008 < uVar6)) {
        puVar3 = (undefined4 *)(uVar6 * 5 + DAT_0043e6c8);
        puVar8 = (undefined4 *)(DAT_00484008 * 5 + DAT_0043e6c8);
        *puVar8 = *puVar3;
        *(undefined1 *)(puVar8 + 1) = *(undefined1 *)(puVar3 + 1);
        *(ushort *)(DAT_0043e6c8 + iVar5) = (ushort)DAT_00484008;
        *(undefined2 *)puVar3 = 0;
        iVar4 = DAT_00484008 * 5;
        do {
          psVar1 = (short *)(DAT_0043e6c8 + 5 + iVar4);
          DAT_00484008 = DAT_00484008 + 1;
          iVar4 = iVar4 + 5;
        } while (*psVar1 != 0);
      }
      uVar6 = (uint)*(ushort *)(DAT_0043e6c8 + iVar5 + 2);
      if ((uVar6 != 0x100) && (DAT_00484008 < uVar6)) {
        puVar3 = (undefined4 *)(uVar6 * 5 + DAT_0043e6c8);
        puVar8 = (undefined4 *)(DAT_00484008 * 5 + DAT_0043e6c8);
        *puVar8 = *puVar3;
        *(undefined1 *)(puVar8 + 1) = *(undefined1 *)(puVar3 + 1);
        *(ushort *)(DAT_0043e6c8 + iVar5 + 2) = (ushort)DAT_00484008;
        *(undefined2 *)puVar3 = 0;
        iVar4 = DAT_00484008 * 5;
        do {
          DAT_00484008 = DAT_00484008 + 1;
          psVar1 = (short *)(DAT_0043e6c8 + 5 + iVar4);
          iVar4 = iVar4 + 5;
        } while (*psVar1 != 0);
      }
      uVar7 = uVar7 + 1;
      iVar5 = iVar5 + 5;
    } while (uVar7 < DAT_00484008);
  }
  return;
}
