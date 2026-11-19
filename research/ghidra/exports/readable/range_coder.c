/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0042c170 | FUN_0042c170 | verified
 * Initialize the range decoder and read its five-byte prefix.
 */
// [UHARC function map]
// Original: FUN_0042c170 @ 0042c170
// Responsibility: Initialize the range decoder and read its five-byte prefix.
// Module: range_coder
// Confidence: verified
// Evidence: Sets DAT_00489358=0 and range DAT_0048935c=0xffffffff, reads five bytes through
// 00426d00 and shifts code by eight.; research/ghidra/exports/uharc-unpacked-decomp.c:34786;
// function index body size 54 bytes.
// [/UHARC function map]

void range_decoder_initialize(void)

{
  undefined4 extraout_ECX;
  uint uVar1;
  undefined8 uVar2;
  
  uVar1 = 0;
  DAT_00489358 = 0;
  DAT_0048935c = 0xffffffff;
  do {
    uVar2 = codec_read_byte(0,uVar1);
    DAT_00489358 = DAT_00489358 << 8 | CONCAT31((int3)((uint)extraout_ECX >> 8),(char)uVar2);
    uVar1 = (int)((ulonglong)uVar2 >> 0x20) + 1;
  } while (uVar1 < 5);
  return;
}

/* 0042c1b0 | FUN_0042c1b0 | verified
 * Initialize range encoder low/cache/carry state.
 */
// [UHARC function map]
// Original: FUN_0042c1b0 @ 0042c1b0
// Responsibility: Initialize range encoder low/cache/carry state.
// Module: range_coder
// Confidence: verified
// Evidence: Zeros DAT_00489350/354/360/364 and initializes shared range DAT_0048935c to 0xffffffff;
// symmetric with decoder initializer.; research/ghidra/exports/uharc-unpacked-decomp.c:34806;
// function index body size 42 bytes.
// [/UHARC function map]

void range_encoder_initialize(void)

{
  DAT_00489354 = 0;
  DAT_00489364 = 0;
  DAT_00489350 = 0;
  DAT_00489360 = 0;
  DAT_0048935c = 0xffffffff;
  return;
}
