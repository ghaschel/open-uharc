/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00427300 | FUN_00427300 | verified
 * Decode moving-escape run-length data.
 */
// [UHARC function map]
// Original: FUN_00427300 @ 00427300
// Responsibility: Decode moving-escape run-length data.
// Module: rle
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30729: Initial escape byte 0xed,
// recognizes escape/escape+1; dispatches one/two/three-byte literals and 8/16-bit repetition
// counts, changes escape by -0x40. Matches uha_rle_decode in src/rle.c.
// [/UHARC function map]

void __fastcall rle_decode_stream(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  byte bVar2;
  int iVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 uVar4;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_EDX;
  undefined4 uVar5;
  char cVar6;
  uint uVar7;
  undefined8 uVar8;
  
  uVar7 = 0xed;
  do {
    if (DAT_00483fc8 == DAT_00483fd0) {
      codec_refill_input(param_1,param_2);
    }
    DAT_00483fd4 = DAT_00483fd4 + 1;
    pbVar1 = (byte *)(DAT_0043e4b8 + DAT_00483fc8);
    cVar6 = (char)uVar7;
    iVar3 = (int)(*pbVar1 - uVar7) >> 1;
    if ((char)iVar3 == '\0') {
      DAT_00483fc8 = DAT_00483fc8 + 1;
      uVar8 = codec_read_byte(iVar3,CONCAT31((int3)((uint)DAT_0043e4b8 >> 8),*pbVar1));
      uVar5 = (undefined4)((ulonglong)uVar8 >> 0x20);
      bVar2 = (byte)uVar8;
      uVar4 = CONCAT31((int3)((uint)extraout_ECX_00 >> 8),bVar2);
      if ((char)((ulonglong)uVar8 >> 0x20) == cVar6) {
        codec_write_byte_three_times(uVar4,uVar5);
      }
      else if (bVar2 < 2) {
        codec_write_byte();
        uVar7 = (uint)(byte)(cVar6 - 0x40);
      }
      else if ((bVar2 < 3) || (bVar2 < 4)) {
        codec_write_byte_twice(uVar4,uVar5);
        uVar7 = (uint)(byte)(cVar6 - 0x40);
      }
      else if (bVar2 == 0xff) {
        uVar8 = codec_read_u16_le(uVar4,uVar5);
        uVar8 = codec_read_byte((int)uVar8,0);
        codec_write_repeated_byte(extraout_ECX_01,(char)uVar8);
      }
      else {
        uVar8 = codec_read_byte(uVar4,0);
        codec_write_repeated_byte(extraout_ECX_02,(char)uVar8);
      }
    }
    else {
      DAT_00483fc8 = DAT_00483fc8 + 1;
      codec_write_byte();
    }
    codec_poll_progress();
  } while ((DAT_00483fd8 < DAT_00483fc4) &&
          (param_1 = extraout_ECX, param_2 = extraout_EDX, DAT_0043e4b0 == 0));
  return;
}

/* 00427410 | FUN_00427410 | verified
 * Encode byte runs with a moving escape marker.
 */
// [UHARC function map]
// Original: FUN_00427410 @ 00427410
// Responsibility: Encode byte runs with a moving escape marker.
// Module: rle
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30794: Scans equal bytes, splits runs
// beyond 0xffff, emits 0xff plus 16-bit count for long runs, handles one/two/three-byte cases and
// escape shifts of -0x40. Matches uha_rle_encode in src/rle.c.
// [/UHARC function map]

void __fastcall rle_encode_stream(undefined4 param_1,undefined4 param_2)

{
  bool bVar1;
  char cVar2;
  byte bVar3;
  char cVar4;
  ushort uVar5;
  undefined4 extraout_ECX;
  undefined4 uVar6;
  undefined4 extraout_ECX_00;
  uint uVar7;
  uint extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int extraout_ECX_04;
  int extraout_ECX_05;
  byte bVar8;
  undefined4 uVar9;
  undefined4 extraout_EDX;
  uint uVar10;
  undefined4 extraout_EDX_00;
  undefined2 extraout_var;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined8 uVar11;
  char local_30;
  char local_2c;
  byte local_28;
  char local_20;
  
  local_2c = -0x13;
  uVar11 = codec_read_byte(param_1,param_2);
  uVar9 = (undefined4)((ulonglong)uVar11 >> 0x20);
  local_30 = (char)uVar11;
  uVar6 = extraout_ECX;
  do {
    cVar2 = local_30;
    bVar1 = true;
    cVar4 = local_30;
    if (DAT_00483fd4 < DAT_00483fc4) {
      uVar11 = codec_read_byte(uVar6,CONCAT31((int3)((uint)uVar9 >> 8),1));
      uVar10 = CONCAT22((short)((ulonglong)uVar11 >> 0x30),
                        CONCAT11(local_30,(char)((ulonglong)uVar11 >> 0x20)));
      cVar4 = (char)uVar11;
      if (cVar4 == local_30) {
        uVar11 = CONCAT44(uVar10,DAT_00483fd4);
        bVar1 = false;
        uVar7 = 2;
        if (DAT_00483fd4 < DAT_00483fc4) {
          do {
            uVar11 = codec_read_byte(uVar7,uVar10);
            cVar4 = (char)uVar11;
            uVar7 = extraout_ECX_01;
            if (cVar4 != local_30) break;
            uVar11 = CONCAT44(DAT_00483fc4,DAT_00483fd4);
            uVar7 = extraout_ECX_01 + 1;
            uVar10 = DAT_00483fc4;
          } while (DAT_00483fd4 < DAT_00483fc4);
        }
        local_30 = cVar4;
        uVar6 = (undefined4)((ulonglong)uVar11 >> 0x20);
        local_28 = cVar2 - local_2c;
        local_20 = local_2c + '\x01';
        do {
          while (cVar4 = local_30, 0xffff < uVar7) {
            uVar10 = 0xffff;
LAB_00427518:
            codec_write_byte_pair(uVar7,0xff);
            codec_write_u16_le();
            uVar7 = uVar10;
LAB_0042752f:
            codec_write_byte();
            uVar7 = extraout_ECX_02 - (uVar7 & 0xffff);
            uVar6 = extraout_EDX_00;
joined_r0x00427638:
            if (uVar7 == 0) goto LAB_00427450;
          }
          uVar5 = (ushort)uVar7;
          if (1 < uVar5) {
            if (uVar5 < 3) {
              if ((char)((int)(uint)local_28 >> 1) == '\0') {
                codec_write_byte_pair(uVar7,local_28 + 2);
                local_28 = local_28 + 0x40;
                local_2c = local_2c + -0x40;
                local_20 = local_20 + -0x40;
                uVar6 = CONCAT22(extraout_var,CONCAT11(local_20,local_28));
                uVar7 = extraout_ECX_03 - (uVar7 & 0xffff);
              }
              else {
                codec_write_byte_twice(uVar7,uVar6);
                uVar7 = extraout_ECX_04 - (uVar7 & 0xffff);
                uVar6 = extraout_EDX_01;
              }
            }
            else {
              if (uVar5 != 3) goto LAB_004275e0;
              codec_write_byte_pair(uVar7,cVar2);
              uVar7 = extraout_ECX_05 - (uVar7 & 0xffff);
              uVar6 = extraout_EDX_02;
            }
            goto joined_r0x00427638;
          }
          if (uVar5 != 1) {
LAB_004275e0:
            uVar10 = uVar7;
            if (0xfe < uVar5) goto LAB_00427518;
            codec_write_byte_pair(uVar7,(char)uVar7);
            goto LAB_0042752f;
          }
          bVar1 = true;
          uVar7 = uVar7 - (uVar7 & 0xffff);
        } while (uVar7 != 0);
      }
    }
LAB_00427450:
    local_30 = cVar4;
    if (bVar1) {
      bVar3 = cVar2 - local_2c;
      if ((char)((int)(uint)bVar3 >> 1) == '\0') {
        bVar8 = local_2c + 1;
        local_2c = local_2c + -0x40;
        codec_write_byte_pair((uint)bVar8,bVar3);
      }
      else {
        codec_write_byte();
      }
    }
    codec_poll_progress();
    if ((local_30 == cVar2) || (uVar6 = extraout_ECX_00, uVar9 = extraout_EDX, DAT_0043e4b0 != 0)) {
      return;
    }
  } while( true );
}
