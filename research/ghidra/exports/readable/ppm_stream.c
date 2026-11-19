/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00419650 | FUN_00419650 | verified
 * Run PPM decoding with model promotions, block resets, matches and literals.
 */
// [UHARC function map]
// Original: FUN_00419650 @ 00419650
// Responsibility: Run PPM decoding with model promotions, block resets, matches and literals.
// Module: ppm_stream
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:21094: Initializes range decoder, reads
// header 0x423f00, calls 0x416e60/0x417750 at boundaries, tries 0x4196c0 and otherwise 0x41a1b0
// until output target. Matches uha_ppm_decode.
// [/UHARC function map]

void ppm_decode_stream(void)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 uVar1;
  undefined4 extraout_ECX_04;
  uint extraout_EDX;
  uint extraout_EDX_00;
  uint uVar2;
  uint extraout_EDX_01;
  uint extraout_EDX_02;
  uint extraout_EDX_03;
  longlong lVar3;
  
  range_decoder_initialize();
  ppm_read_stream_header();
  uVar1 = extraout_ECX;
  uVar2 = extraout_EDX;
  do {
    if (DAT_004826e0 <= DAT_00483fd8) {
      ppm_promote_binary_model();
      uVar1 = extraout_ECX_04;
      uVar2 = extraout_EDX_03;
    }
    if (DAT_004826d0 <= DAT_00483fd8) {
      ppm_reset_block_model(uVar1);
      uVar1 = extraout_ECX_00;
      uVar2 = extraout_EDX_00;
    }
    lVar3 = ppm_decode_predicted_match(uVar1,uVar2);
    uVar2 = (uint)((ulonglong)lVar3 >> 0x20);
    uVar1 = extraout_ECX_01;
    if ((char)lVar3 == '\0') {
      ppm_decode_literal_cascade();
      uVar1 = extraout_ECX_02;
      uVar2 = extraout_EDX_01;
    }
    if ((DAT_00483fd8 & 0xf) == 0) {
      codec_poll_progress();
      uVar1 = extraout_ECX_03;
      uVar2 = extraout_EDX_02;
    }
  } while ((DAT_00483fd8 < DAT_00483fc4) && (DAT_0043e4b0 == 0));
  return;
}

/* 00421ab0 | FUN_00421ab0 | verified
 * Run PPM text transform, block selection, match/literal encoding and final flush.
 */
// [UHARC function map]
// Original: FUN_00421ab0 @ 00421ab0
// Responsibility: Run PPM text transform, block selection, match/literal encoding and final flush.
// Module: ppm_stream
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:25752: Initializes encoder, emits
// header 0x424100, prefetches 256 symbols, maintains promotions/reset boundaries, dispatches match
// encoder 0x421150 or literal cascade 0x41e850, and flushes five bytes. Matches uha_ppm_encode.
// [/UHARC function map]

void ppm_encode_stream(void)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 uVar1;
  uint extraout_ECX_06;
  uint extraout_ECX_07;
  uint uVar2;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 uVar3;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  char cVar4;
  int iVar5;
  int iVar6;
  ulonglong uVar7;
  
  range_encoder_initialize();
  ppm_write_stream_header();
  uVar1 = extraout_ECX;
  uVar3 = extraout_EDX;
  while ((DAT_004826e4 < 0x100 && ((DAT_00483fd4 < DAT_00483fc4 || (DAT_0048393f != '\0'))))) {
    ppm_transform_and_prefetch_symbol(uVar1,uVar3);
    uVar1 = extraout_ECX_00;
    uVar3 = extraout_EDX_00;
  }
  do {
    if (DAT_004826e0 <= DAT_004826ac) {
      ppm_promote_binary_model();
      uVar1 = extraout_ECX_01;
      uVar3 = extraout_EDX_01;
    }
    if (DAT_004826d0 <= DAT_004826ac) {
      ppm_reset_block_model(uVar1);
      uVar1 = extraout_ECX_02;
      uVar3 = extraout_EDX_02;
    }
    uVar7 = ppm_encode_predicted_match(uVar1,uVar3);
    uVar3 = (undefined4)(uVar7 >> 0x20);
    uVar1 = extraout_ECX_03;
    if ((char)uVar7 == '\0') {
      ppm_encode_literal_cascade();
      uVar1 = extraout_ECX_04;
      uVar3 = extraout_EDX_03;
    }
    if ((DAT_004826ac & 0xf) == 0) {
      codec_poll_progress();
      uVar1 = extraout_ECX_05;
      uVar3 = extraout_EDX_04;
    }
  } while ((DAT_004826ac < DAT_00483fc4) && (DAT_0043e4b0 == 0));
  if (DAT_0043e4b0 != 0) {
    return;
  }
  cVar4 = '\x05';
  uVar2 = DAT_00489354;
  iVar5 = DAT_00489350;
  iVar6 = DAT_00489364;
  do {
    if ((iVar6 != 0) || (uVar2 < 0xff000000)) {
      codec_write_byte();
      uVar2 = extraout_ECX_06;
      for (; iVar5 != 0; iVar5 = iVar5 + -1) {
        codec_write_byte();
        uVar2 = extraout_ECX_07;
      }
      iVar5 = -1;
      DAT_00489360 = uVar2 >> 0x18;
    }
    uVar2 = uVar2 << 8;
    iVar5 = iVar5 + 1;
    iVar6 = 0;
    cVar4 = cVar4 + -1;
  } while (cVar4 != '\0');
  DAT_00489354 = uVar2;
  DAT_00489364 = 0;
  DAT_00489350 = iVar5;
  return;
}
