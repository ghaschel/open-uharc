/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004050c0 | FUN_004050c0 | verified
 * Update the global archive CRC32 over a byte buffer.
 */
// [UHARC function map]
// Original: FUN_004050c0 @ 004050c0
// Responsibility: Update the global archive CRC32 over a byte buffer.
// Module: crc32
// Confidence: verified
// Evidence: DAT_00448fe0 shifted by eight and XORed with 256-entry table DAT_00436660; eight-byte
// unrolling and scalar remainder.; research/ghidra/exports/uharc-unpacked-decomp.c:5206; function
// index body size 267 bytes.
// [/UHARC function map]

void __fastcall crc32_update_archive_state(undefined4 param_1,uint param_2)

{
  byte *pbVar1;
  byte bVar2;
  byte *in_EAX;
  uint uVar3;
  
  for (; 7 < param_2; param_2 = param_2 - 8) {
    uVar3 = DAT_00448fe0 >> 8 ^
            *(uint *)(&DAT_00436660 + (uint)(byte)(*in_EAX ^ (byte)DAT_00448fe0) * 4);
    uVar3 = uVar3 >> 8 ^ *(uint *)(&DAT_00436660 + (uint)(byte)(in_EAX[1] ^ (byte)uVar3) * 4);
    uVar3 = uVar3 >> 8 ^ *(uint *)(&DAT_00436660 + (uint)(byte)(in_EAX[2] ^ (byte)uVar3) * 4);
    uVar3 = uVar3 >> 8 ^ *(uint *)(&DAT_00436660 + (uint)(byte)(in_EAX[3] ^ (byte)uVar3) * 4);
    uVar3 = uVar3 >> 8 ^ *(uint *)(&DAT_00436660 + (uint)(byte)(in_EAX[4] ^ (byte)uVar3) * 4);
    uVar3 = uVar3 >> 8 ^ *(uint *)(&DAT_00436660 + (uint)(byte)(in_EAX[5] ^ (byte)uVar3) * 4);
    pbVar1 = in_EAX + 7;
    uVar3 = uVar3 >> 8 ^ *(uint *)(&DAT_00436660 + (uint)(byte)(in_EAX[6] ^ (byte)uVar3) * 4);
    in_EAX = in_EAX + 8;
    DAT_00448fe0 = uVar3 >> 8 ^ *(uint *)(&DAT_00436660 + (uint)(byte)(*pbVar1 ^ (byte)uVar3) * 4);
  }
  for (; param_2 != 0; param_2 = param_2 - 1) {
    bVar2 = *in_EAX;
    in_EAX = in_EAX + 1;
    DAT_00448fe0 = DAT_00448fe0 >> 8 ^
                   *(uint *)(&DAT_00436660 + (uint)(byte)(bVar2 ^ (byte)DAT_00448fe0) * 4);
  }
  return;
}
