/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00426b90 | FUN_00426b90 | verified
 * Install input and output buffer callbacks.
 */
// [UHARC function map]
// Original: FUN_00426b90 @ 00426b90
// Responsibility: Install input and output buffer callbacks.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30307: Stores incoming callback
// pointers in DAT_0043e6c0 and DAT_0043e6c4; used directly by refill/flush routines.
// [/UHARC function map]

void __fastcall codec_set_io_callbacks(undefined4 param_1,undefined4 param_2)

{
  undefined4 in_EAX;
  
  DAT_0043e6c0 = in_EAX;
  DAT_0043e6c4 = param_2;
  return;
}

/* 00426ba0 | FUN_00426ba0 | verified
 * Refill codec input buffer and update progress checkpoints.
 */
// [UHARC function map]
// Original: FUN_00426ba0 @ 00426ba0
// Responsibility: Refill codec input buffer and update progress checkpoints.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30319: Saves input/output progress,
// resets input cursor, invokes input callback 0x43e6c0 and sets codec error 3 when it returns zero.
// [/UHARC function map]

void __fastcall codec_refill_input(undefined4 param_1,undefined4 param_2)

{
  DAT_00449080 = DAT_00483fd4;
  DAT_00483fc8 = 0;
  DAT_00449084 = DAT_00483fd8;
  DAT_00483fd0 = (*DAT_0043e6c0)(param_2);
  if (DAT_00483fd0 == 0) {
    DAT_0043e4b0 = 3;
    return;
  }
  return;
}

/* 00426bf0 | FUN_00426bf0 | verified
 * Preserve unread bytes and fetch enough contiguous input for lookahead.
 */
// [UHARC function map]
// Original: FUN_00426bf0 @ 00426bf0
// Responsibility: Preserve unread bytes and fetch enough contiguous input for lookahead.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30335: Compares requested length to
// buffered remainder, moves unread bytes via 0x42d7e0, resets cursor and loops callback until
// enough data or error 3.
// [/UHARC function map]

void codec_ensure_input_lookahead(void)

{
  uint in_EAX;
  uint uVar1;
  int extraout_ECX;
  
  uVar1 = DAT_00483fd0 - DAT_00483fc8;
  if (in_EAX <= uVar1) {
    return;
  }
  crt_memmove(uVar1,(undefined4 *)(DAT_00483fc8 + DAT_0043e4b8));
  DAT_00449080 = DAT_00483fd4;
  DAT_00483fc8 = 0;
  DAT_00449084 = DAT_00483fd8;
  do {
    DAT_00483fd0 = uVar1;
    DAT_00483fd0 = (*DAT_0043e6c0)();
    if (DAT_00483fd0 == 0) {
      DAT_0043e4b0 = 3;
      return;
    }
    uVar1 = DAT_00483fd0 + extraout_ECX;
  } while (uVar1 < in_EAX);
  DAT_00483fd0 = uVar1;
  return;
}

/* 00426d00 | FUN_00426d00 | verified
 * Read a byte from buffered codec input.
 */
// [UHARC function map]
// Original: FUN_00426d00 @ 00426d00
// Responsibility: Read a byte from buffered codec input.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30365: Refills through 0x426ba0 at end,
// increments total input and cursor, returns byte from input base 0x43e4b8.
// [/UHARC function map]

undefined8 __fastcall codec_read_byte(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  
  if (DAT_00483fc8 == DAT_00483fd0) {
    codec_refill_input(param_1,param_2);
  }
  iVar1 = DAT_00483fc8;
  DAT_00483fd4 = DAT_00483fd4 + 1;
  DAT_00483fc8 = DAT_00483fc8 + 1;
  return CONCAT44(param_2,CONCAT31((int3)((uint)iVar1 >> 8),*(undefined1 *)(DAT_0043e4b8 + iVar1)));
}

/* 00426d40 | FUN_00426d40 | verified
 * Read a little-endian 16-bit value from codec input.
 */
// [UHARC function map]
// Original: FUN_00426d40 @ 00426d40
// Responsibility: Read a little-endian 16-bit value from codec input.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30381: Calls 0x426d00 twice,
// concatenates second byte as high and first as low.
// [/UHARC function map]

undefined8 __fastcall codec_read_u16_le(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined8 uVar1;
  
  uVar1 = codec_read_byte(param_1,param_2);
  uVar1 = codec_read_byte(extraout_ECX,CONCAT31((int3)((ulonglong)uVar1 >> 0x28),(char)uVar1));
  return CONCAT44(param_2,CONCAT22((short)((ulonglong)uVar1 >> 0x30),
                                   CONCAT11((char)uVar1,(char)((ulonglong)uVar1 >> 0x20))));
}

/* 00426d60 | FUN_00426d60 | verified
 * Flush codec output through its callback and validate written length.
 */
// [UHARC function map]
// Original: FUN_00426d60 @ 00426d60
// Responsibility: Flush codec output through its callback and validate written length.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30395: Saves progress, invokes callback
// 0x43e6c4, compares returned count to 0x483fcc, resets pending count and sets error 4 on mismatch.
// [/UHARC function map]

void __fastcall codec_flush_output(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  
  DAT_00449080 = DAT_00483fd4;
  DAT_00449084 = DAT_00483fd8;
  iVar1 = (*DAT_0043e6c4)(param_2);
  if (iVar1 == DAT_00483fcc) {
    DAT_00483fcc = 0;
    return;
  }
  DAT_0043e4b0 = 4;
  DAT_00483fcc = 0;
  return;
}

/* 00426e40 | FUN_00426e40 | verified
 * Append one byte to codec output and flush at capacity.
 */
// [UHARC function map]
// Original: FUN_00426e40 @ 00426e40
// Responsibility: Append one byte to codec output and flush at capacity.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30414: Writes AL at output base+count,
// increments output total, calls 0x426d60 when pending reaches capacity.
// [/UHARC function map]

void codec_write_byte(void)

{
  int iVar1;
  undefined1 in_AL;
  
  iVar1 = DAT_00483fcc + 1;
  *(undefined1 *)(DAT_0043e4bc + DAT_00483fcc) = in_AL;
  DAT_00483fd8 = DAT_00483fd8 + 1;
  DAT_00483fcc = iVar1;
  if (iVar1 == DAT_00483fc0) {
    codec_flush_output(DAT_00483fc0,DAT_00483fd8);
    return;
  }
  return;
}

/* 00426e80 | FUN_00426e80 | verified
 * Append two repetitions of a byte.
 */
// [UHARC function map]
// Original: FUN_00426e80 @ 00426e80
// Responsibility: Append two repetitions of a byte.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30433: Ensures two-byte room, writes
// the same incoming byte at consecutive positions and increments total/count by 2.
// [/UHARC function map]

void __fastcall codec_write_byte_twice(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined1 in_AL;
  undefined4 uVar3;
  undefined4 extraout_EDX;
  
  uVar3 = CONCAT31((int3)((uint)param_2 >> 8),in_AL);
  if (DAT_00483fc0 - 2U <= DAT_00483fcc) {
    codec_flush_output(DAT_00483fcc,uVar3);
    uVar3 = extraout_EDX;
  }
  iVar2 = DAT_0043e4bc;
  iVar1 = DAT_00483fcc + 1;
  *(char *)(DAT_0043e4bc + DAT_00483fcc) = (char)uVar3;
  DAT_00483fcc = DAT_00483fcc + 2;
  *(char *)(iVar2 + iVar1) = (char)uVar3;
  DAT_00483fd8 = DAT_00483fd8 + 2;
  return;
}

/* 00426ee0 | FUN_00426ee0 | verified
 * Append three repetitions of a byte.
 */
// [UHARC function map]
// Original: FUN_00426ee0 @ 00426ee0
// Responsibility: Append three repetitions of a byte.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30458: Ensures three-byte room, writes
// the same byte at three consecutive positions and increments counters by 3.
// [/UHARC function map]

void __fastcall codec_write_byte_three_times(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined1 in_AL;
  undefined1 uVar2;
  undefined4 uVar3;
  undefined4 extraout_EDX;
  
  uVar3 = CONCAT31((int3)((uint)param_2 >> 8),in_AL);
  if (DAT_00483fc0 - 3U <= DAT_00483fcc) {
    codec_flush_output(param_1,uVar3);
    uVar3 = extraout_EDX;
  }
  iVar1 = DAT_0043e4bc;
  uVar2 = (undefined1)uVar3;
  *(undefined1 *)(DAT_00483fcc + DAT_0043e4bc) = uVar2;
  *(undefined1 *)(DAT_00483fcc + 1 + iVar1) = uVar2;
  *(undefined1 *)(DAT_00483fcc + 2 + iVar1) = uVar2;
  DAT_00483fcc = DAT_00483fcc + 3;
  DAT_00483fd8 = DAT_00483fd8 + 3;
  return;
}

/* 00426f40 | FUN_00426f40 | verified
 * Write an arbitrary repetition count while flushing full buffers.
 */
// [UHARC function map]
// Original: FUN_00426f40 @ 00426f40
// Responsibility: Write an arbitrary repetition count while flushing full buffers.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30484: Splits count by remaining/output
// capacity, fills each chunk with 0x40e3f0, updates output total and flushes through 0x426d60.
// [/UHARC function map]

void __fastcall codec_write_repeated_byte(undefined4 param_1,undefined1 param_2)

{
  uint in_EAX;
  int extraout_ECX;
  undefined4 extraout_ECX_00;
  uint extraout_ECX_01;
  int extraout_ECX_02;
  uint extraout_ECX_03;
  int extraout_ECX_04;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  uint uVar1;
  
  uVar1 = DAT_00483fc0 - DAT_00483fcc;
  if (uVar1 < in_EAX) {
    crt_memset(in_EAX - uVar1,param_2);
    DAT_00483fd8 = DAT_00483fd8 + uVar1;
    DAT_00483fcc = DAT_00483fc0;
    codec_flush_output(extraout_ECX_00,extraout_EDX_00);
    uVar1 = extraout_ECX_01;
    if (DAT_00483fc0 <= extraout_ECX_01) {
      do {
        crt_memset(uVar1,param_2);
        DAT_00483fcc = DAT_00483fc0;
        DAT_00483fd8 = DAT_00483fd8 + DAT_00483fc0;
        codec_flush_output(extraout_ECX_02 - DAT_00483fc0,DAT_00483fd8);
        uVar1 = extraout_ECX_03;
      } while (DAT_00483fc0 <= extraout_ECX_03);
    }
    if (uVar1 != 0) {
      crt_memset(uVar1,param_2);
      DAT_00483fcc = extraout_ECX_04;
      DAT_00483fd8 = DAT_00483fd8 + extraout_ECX_04;
      return;
    }
  }
  else {
    crt_memset(in_EAX,param_2);
    DAT_00483fcc = DAT_00483fcc + extraout_ECX;
    DAT_00483fd8 = DAT_00483fd8 + extraout_ECX;
    if (DAT_00483fcc == DAT_00483fc0) {
      codec_flush_output(extraout_ECX,extraout_EDX);
    }
  }
  return;
}

/* 00427080 | FUN_00427080 | verified
 * Copy an input memory span to codec output across buffer boundaries.
 */
// [UHARC function map]
// Original: FUN_00427080 @ 00427080
// Responsibility: Copy an input memory span to codec output across buffer boundaries.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30534: Copies aligned words/bytes into
// available output space, flushes full chunks and updates output count/total.
// [/UHARC function map]

void __fastcall codec_write_buffer(undefined4 param_1,undefined4 *param_2)

{
  uint in_EAX;
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int extraout_ECX;
  int extraout_EDX;
  undefined4 *extraout_EDX_00;
  undefined4 *puVar6;
  undefined4 *puVar7;
  undefined4 *puVar8;
  
  uVar4 = DAT_00483fc0 - DAT_00483fcc;
  if (uVar4 < in_EAX) {
    puVar7 = (undefined4 *)((int)DAT_0043e4bc + DAT_00483fcc);
    uVar2 = -(int)puVar7 & 3;
    uVar3 = uVar4 - uVar2;
    uVar1 = uVar3;
    puVar6 = param_2;
    if (uVar3 != 0 && (int)uVar2 <= (int)uVar4) {
      for (; uVar2 != 0; uVar2 = uVar2 - 1) {
        *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
        puVar6 = (undefined4 *)((int)puVar6 + 1);
        puVar7 = (undefined4 *)((int)puVar7 + 1);
      }
      uVar1 = uVar3 & 3;
      for (uVar3 = uVar3 >> 2; uVar2 = 0, uVar3 != 0; uVar3 = uVar3 - 1) {
        *puVar7 = *puVar6;
        puVar6 = puVar6 + 1;
        puVar7 = puVar7 + 1;
      }
    }
    for (iVar5 = uVar2 + uVar1; iVar5 != 0; iVar5 = iVar5 + -1) {
      *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar7 = (undefined4 *)((int)puVar7 + 1);
    }
    DAT_00483fcc = DAT_00483fc0;
    DAT_00483fd8 = DAT_00483fd8 + uVar4;
    uVar2 = in_EAX - uVar4;
    codec_flush_output(uVar4,param_2);
    puVar6 = (undefined4 *)(extraout_EDX + extraout_ECX);
    if (DAT_00483fc0 <= uVar2) {
      do {
        uVar4 = -(int)DAT_0043e4bc & 3;
        uVar3 = DAT_00483fc0 - uVar4;
        uVar1 = uVar3;
        puVar7 = puVar6;
        puVar8 = DAT_0043e4bc;
        if (uVar3 != 0 && (int)uVar4 <= (int)DAT_00483fc0) {
          for (; uVar4 != 0; uVar4 = uVar4 - 1) {
            *(undefined1 *)puVar8 = *(undefined1 *)puVar7;
            puVar7 = (undefined4 *)((int)puVar7 + 1);
            puVar8 = (undefined4 *)((int)puVar8 + 1);
          }
          uVar1 = uVar3 & 3;
          for (uVar3 = uVar3 >> 2; uVar4 = 0, uVar3 != 0; uVar3 = uVar3 - 1) {
            *puVar8 = *puVar7;
            puVar7 = puVar7 + 1;
            puVar8 = puVar8 + 1;
          }
        }
        for (iVar5 = uVar4 + uVar1; iVar5 != 0; iVar5 = iVar5 + -1) {
          *(undefined1 *)puVar8 = *(undefined1 *)puVar7;
          puVar7 = (undefined4 *)((int)puVar7 + 1);
          puVar8 = (undefined4 *)((int)puVar8 + 1);
        }
        DAT_00483fcc = DAT_00483fc0;
        DAT_00483fd8 = DAT_00483fd8 + DAT_00483fc0;
        uVar2 = uVar2 - DAT_00483fc0;
        codec_flush_output(0,(undefined1 *)((int)puVar6 + DAT_00483fc0));
        puVar6 = extraout_EDX_00;
      } while (DAT_00483fc0 <= uVar2);
    }
    if (uVar2 != 0) {
      uVar4 = -(int)DAT_0043e4bc & 3;
      uVar3 = uVar2 - uVar4;
      uVar1 = uVar3;
      puVar7 = DAT_0043e4bc;
      if (uVar3 != 0 && (int)uVar4 <= (int)uVar2) {
        for (; uVar4 != 0; uVar4 = uVar4 - 1) {
          *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
          puVar6 = (undefined4 *)((int)puVar6 + 1);
          puVar7 = (undefined4 *)((int)puVar7 + 1);
        }
        uVar1 = uVar3 & 3;
        for (uVar3 = uVar3 >> 2; uVar4 = 0, uVar3 != 0; uVar3 = uVar3 - 1) {
          *puVar7 = *puVar6;
          puVar6 = puVar6 + 1;
          puVar7 = puVar7 + 1;
        }
      }
      for (iVar5 = uVar4 + uVar1; iVar5 != 0; iVar5 = iVar5 + -1) {
        *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
        puVar6 = (undefined4 *)((int)puVar6 + 1);
        puVar7 = (undefined4 *)((int)puVar7 + 1);
      }
      DAT_00483fcc = uVar2;
      DAT_00483fd8 = DAT_00483fd8 + uVar2;
      return;
    }
  }
  else {
    puVar6 = (undefined4 *)((int)DAT_0043e4bc + DAT_00483fcc);
    uVar4 = -(int)puVar6 & 3;
    uVar1 = in_EAX - uVar4;
    uVar2 = uVar1;
    if (uVar1 != 0 && (int)uVar4 <= (int)in_EAX) {
      for (; uVar4 != 0; uVar4 = uVar4 - 1) {
        *(undefined1 *)puVar6 = *(undefined1 *)param_2;
        param_2 = (undefined4 *)((int)param_2 + 1);
        puVar6 = (undefined4 *)((int)puVar6 + 1);
      }
      uVar2 = uVar1 & 3;
      for (uVar1 = uVar1 >> 2; uVar4 = 0, uVar1 != 0; uVar1 = uVar1 - 1) {
        *puVar6 = *param_2;
        param_2 = param_2 + 1;
        puVar6 = puVar6 + 1;
      }
    }
    for (iVar5 = uVar4 + uVar2; iVar5 != 0; iVar5 = iVar5 + -1) {
      *(undefined1 *)puVar6 = *(undefined1 *)param_2;
      param_2 = (undefined4 *)((int)param_2 + 1);
      puVar6 = (undefined4 *)((int)puVar6 + 1);
    }
    DAT_00483fcc = DAT_00483fcc + in_EAX;
    DAT_00483fd8 = DAT_00483fd8 + in_EAX;
    if (DAT_00483fcc == DAT_00483fc0) {
      codec_flush_output(DAT_00483fd8,DAT_00483fcc);
    }
  }
  return;
}

/* 00427220 | FUN_00427220 | verified
 * Append two distinct byte arguments to output.
 */
// [UHARC function map]
// Original: FUN_00427220 @ 00427220
// Responsibility: Append two distinct byte arguments to output.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30674: Ensures capacity, writes
// incoming AL then DL and increments counters by 2.
// [/UHARC function map]

void __fastcall codec_write_byte_pair(undefined4 param_1,undefined1 param_2)

{
  int iVar1;
  int iVar2;
  undefined1 in_AL;
  
  if (DAT_00483fc0 - 2U <= DAT_00483fcc) {
    codec_flush_output(param_1,DAT_00483fcc);
  }
  iVar2 = DAT_0043e4bc;
  iVar1 = DAT_00483fcc + 1;
  *(undefined1 *)(DAT_0043e4bc + DAT_00483fcc) = in_AL;
  DAT_00483fcc = DAT_00483fcc + 2;
  *(undefined1 *)(iVar2 + iVar1) = param_2;
  DAT_00483fd8 = DAT_00483fd8 + 2;
  return;
}

/* 00427280 | FUN_00427280 | verified
 * Write a little-endian 16-bit value through codec output.
 */
// [UHARC function map]
// Original: FUN_00427280 @ 00427280
// Responsibility: Write a little-endian 16-bit value through codec output.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30695: Canonical PE preserves EDX,
// copies incoming EAX to EDX, emits DL through 0x426e40 then DH through 0x426e40. This verifies
// low-byte-first order obscured by decompilation; RLE encoder uses it for long run lengths.
// [/UHARC function map]

void codec_write_u16_le(void)

{
  codec_write_byte();
  codec_write_byte();
  return;
}

/* 004272a0 | FUN_004272a0 | verified
 * Copy an uncompressed stream through codec I/O callbacks.
 */
// [UHARC function map]
// Original: FUN_004272a0 @ 004272a0
// Responsibility: Copy an uncompressed stream through codec I/O callbacks.
// Module: codec_io
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30705: Refills, assigns input length as
// output pending count, advances input/output totals equally, flushes and reports progress until
// target/error.
// [/UHARC function map]

void __fastcall codec_copy_stored_stream(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  
  do {
    codec_refill_input(param_1,param_2);
    DAT_00483fcc = DAT_00483fd0;
    DAT_00483fd4 = DAT_00483fd4 + DAT_00483fd0;
    DAT_00483fd8 = DAT_00483fd8 + DAT_00483fd0;
    codec_flush_output(DAT_00483fd8,DAT_00483fd4);
    codec_poll_progress();
    if (DAT_00483fc4 <= DAT_00483fd4) {
      return;
    }
    param_1 = extraout_ECX;
    param_2 = extraout_EDX;
  } while (DAT_0043e4b0 == 0);
  return;
}
