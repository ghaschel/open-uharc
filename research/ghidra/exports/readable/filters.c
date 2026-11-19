/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00409000 | FUN_00409000 | verified
 * Detect supported media headers and encode interleaved byte deltas.
 */
// [UHARC function map]
// Original: FUN_00409000 @ 00409000
// Responsibility: Detect supported media headers and encode interleaved byte deltas.
// Module: filters
// Confidence: verified
// Evidence: Matches three header templates, reads channel/bit depth fields at 0x16/0x22, subtracts
// channel history with adaptive sign handling.;
// research/ghidra/exports/uharc-unpacked-decomp.c:8029; function index body size 537 bytes.
// [/UHARC function map]

void __fastcall filter_media_delta_encode(undefined4 param_1,int param_2)

{
  byte bVar1;
  byte *in_EAX;
  undefined3 uVar3;
  uint uVar2;
  uint uVar4;
  byte local_20;
  
  uVar2 = (uint)DAT_0044903f << 8;
  for (; (param_2 != 0 && (DAT_00448fd4 < 0x24)); DAT_00448fd4 = DAT_00448fd4 + 1) {
    if (DAT_0044903a != '\0') {
      bVar1 = (&DAT_00436d08)[DAT_00448fd4];
      uVar2 = CONCAT31((int3)(uVar2 >> 8),bVar1);
      if ((bVar1 != 0x3f) && (bVar1 != *in_EAX)) {
        DAT_0044903a = '\0';
      }
    }
    if (DAT_00449039 != '\0') {
      bVar1 = (&DAT_00436d50)[DAT_00448fd4];
      uVar2 = CONCAT31((int3)(uVar2 >> 8),bVar1);
      if ((bVar1 != 0x3f) && (bVar1 != *in_EAX)) {
        DAT_00449039 = '\0';
      }
    }
    if (DAT_0044903b != '\0') {
      bVar1 = (&DAT_00436d2c)[DAT_00448fd4];
      uVar2 = CONCAT31((int3)(uVar2 >> 8),bVar1);
      if ((bVar1 != 0x3f) && (bVar1 != *in_EAX)) {
        DAT_0044903b = '\0';
      }
    }
    if (((DAT_0044903a == '\0') && (DAT_00449039 == '\0')) && (DAT_0044903b == '\0')) {
      DAT_00448fbc = 0;
      goto LAB_004091b5;
    }
    if (DAT_00448fd4 == 0x16) {
      bVar1 = *in_EAX;
      DAT_00448fa8 = 0;
      DAT_00448fb8 = 0;
      DAT_00448fb9 = 0;
      uVar2 = (uint)bVar1 << 8;
      DAT_00448fbb = 0;
      DAT_00448fba = 0;
      if (((DAT_0044903b != '\0') && (bVar1 != 1)) && (bVar1 != 2)) {
        DAT_00448fbc = 0;
        goto LAB_004091b5;
      }
    }
    if (DAT_00448fd4 == 0x22) {
      uVar4 = uVar2;
      if (DAT_0044903a != '\0') {
        uVar4 = 0x300;
      }
      if (DAT_00449039 != '\0') {
        uVar4 = 0x100;
      }
      uVar2 = uVar4;
      if (DAT_0044903b != '\0') {
        bVar1 = *in_EAX;
        uVar2 = CONCAT31((int3)(uVar4 >> 8),bVar1);
        if (bVar1 == 0x10) {
          uVar2 = (uint)CONCAT11((char)(uVar4 >> 8) * '\x02',0x10);
        }
        else if (bVar1 != 8) {
          DAT_00448fbc = 0;
          goto LAB_004091b5;
        }
      }
      DAT_0044903c = (char)(uVar2 >> 8) * '\b' - 8;
    }
    in_EAX = in_EAX + 1;
    param_2 = param_2 + -1;
  }
LAB_00409027:
  do {
    if (param_2 == 0) {
LAB_004091b5:
      DAT_0044903f = (char)(uVar2 >> 8);
      return;
    }
    uVar4 = DAT_00448fd4 % (int)(uVar2 >> 8);
    uVar3 = (undefined3)(uVar2 >> 8);
    uVar2 = CONCAT31(uVar3,DAT_0044903c);
    local_20 = *in_EAX - (char)(DAT_00448fa8 >> (DAT_0044903c & 0x1f));
    DAT_00448fa8 = DAT_00448fa8 * 0x100 + (uint)*in_EAX;
    *in_EAX = local_20;
    DAT_00448fd4 = DAT_00448fd4 + 1;
    if ((&DAT_00448fb8)[uVar4 & 0xff] == '\0') {
      if (*in_EAX < 0x80) {
        in_EAX = in_EAX + 1;
        param_2 = param_2 + -1;
      }
      else {
LAB_004091fb:
        uVar4 = uVar4 & 0xff;
        uVar2 = CONCAT31(uVar3,(&DAT_00448fb8)[uVar4]);
        (&DAT_00448fb8)[uVar4] = (&DAT_00448fb8)[uVar4] == '\0';
        in_EAX = in_EAX + 1;
        param_2 = param_2 + -1;
      }
      goto LAB_00409027;
    }
    *in_EAX = -local_20;
    if (0x7f < *in_EAX) goto LAB_004091fb;
    in_EAX = in_EAX + 1;
    param_2 = param_2 + -1;
  } while( true );
}

/* 00409220 | FUN_00409220 | verified
 * Detect executable data and transform relative branch addresses for compression.
 */
// [UHARC function map]
// Original: FUN_00409220 @ 00409220
// Responsibility: Detect executable data and transform relative branch addresses for compression.
// Module: filters
// Confidence: verified
// Evidence: Recognizes MZ/ZM/MQ and ELF 0x464c457f; handles E8/E9 opcodes and buffered file
// lookahead.; research/ghidra/exports/uharc-unpacked-decomp.c:8142; function index body size 1566
// bytes.
// [/UHARC function map]

void __fastcall filter_executable_encode(undefined4 param_1,uint param_2)

{
  uint *puVar1;
  byte *pbVar2;
  undefined1 *puVar3;
  byte bVar4;
  int *in_EAX;
  uint uVar5;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  int iVar6;
  undefined1 *puVar7;
  uint uVar8;
  short sVar9;
  uint uVar10;
  int iVar11;
  byte *pbVar12;
  undefined8 uVar13;
  int local_1c;
  
  uVar10 = (DAT_00448fb0 - 0xf) - DAT_00448fd4;
  if (DAT_00448fd4 == 0) {
    sVar9 = (short)*in_EAX;
    if (((sVar9 == 0x5a4d) || (sVar9 == 0x4d5a)) || (sVar9 == 0x514d)) {
      DAT_0044903e = '\x01';
    }
    else {
      DAT_0044903e = '\0';
    }
    DAT_0044903d = *in_EAX == 0x464c457f;
  }
  if ((((DAT_00448fd4 != 0) || (*in_EAX == 0x564f4246)) ||
      ((DAT_0044903e != '\0' || (DAT_0044903d != '\0')))) && (0 < (int)uVar10)) {
    DAT_00448fbc = 0;
    if (param_2 < uVar10) {
      uVar10 = param_2;
    }
    iVar11 = uVar10 + DAT_00448fd4;
    uVar10 = DAT_00448fd4 + DAT_00448fd0;
    pbVar12 = (byte *)((int)in_EAX + DAT_00448fd0);
    if (DAT_0044903d != '\0') {
      for (; ((int)uVar10 < 0x14 && ((int)uVar10 < iVar11)); uVar10 = uVar10 + 1) {
        if (((uVar10 == 0x12) && (*pbVar12 != 3)) || ((uVar10 == 0x13 && (*pbVar12 != 0)))) {
          DAT_00448fb0 = 0;
          DAT_00448fbc = 0;
          return;
        }
        pbVar12 = pbVar12 + 1;
      }
    }
    while (((DAT_0044903e != '\0' && ((int)uVar10 < 0x1a)) && ((int)uVar10 < iVar11))) {
      if (uVar10 == 6) {
        DAT_00448fb4 = (uint)*pbVar12;
      }
      if (uVar10 == 7) {
        DAT_00448fb4 = DAT_00448fb4 + (uint)*pbVar12 * 0x100;
        DAT_00448fcc = 0;
        if ((DAT_00448fb4 < 0x10) || (0x2000 < DAT_00448fb4)) {
          DAT_0044903e = '\0';
        }
        else {
          DAT_0044903e = '\x01';
        }
      }
      if (uVar10 == 0x18) {
        DAT_00448f9c = (uint)*pbVar12;
      }
      if (uVar10 == 0x19) {
        DAT_00448f9c = DAT_00448f9c + (uint)*pbVar12 * 0x100;
        DAT_00448fb4 = DAT_00448f9c + DAT_00448fb4 * 4;
        if ((DAT_00448f9c < 0x1c) || (DAT_00448fb0 <= DAT_00448fb4)) {
          DAT_0044903e = '\0';
          uVar10 = 0x1a;
          pbVar12 = pbVar12 + 1;
        }
        else {
          DAT_0044903e = '\x01';
          uVar10 = 0x1a;
          pbVar12 = pbVar12 + 1;
        }
      }
      else {
        uVar10 = uVar10 + 1;
        pbVar12 = pbVar12 + 1;
      }
    }
    if ((DAT_0044903e != '\0') && (0x19 < (int)uVar10)) {
      if (DAT_00448fcc == 0) {
        uVar5 = DAT_00448fb4 - DAT_00448f9c;
        uVar13 = crt_ftell(0,DAT_00448f9c);
        crt_fseek(extraout_ECX,DAT_00448f9c);
        crt_fread(DAT_00448ff0,1);
        crt_fseek(extraout_ECX_00,(uint)uVar13);
        uVar8 = (uVar5 >> 1) - 1;
        if (1 < uVar8) {
          iVar6 = uVar8 * 2;
          do {
            uVar8 = uVar8 - 1;
            *(short *)(iVar6 + DAT_00448fc4) =
                 *(short *)(iVar6 + DAT_00448fc4) - *(short *)(iVar6 + -4 + DAT_00448fc4);
            iVar6 = iVar6 + -2;
          } while (1 < uVar8);
        }
        uVar8 = 0;
        if (uVar5 != 0) {
          do {
            puVar7 = (undefined1 *)(DAT_00448fc4 + uVar8);
            uVar8 = uVar8 + 4;
            puVar3 = (undefined1 *)(DAT_00448f98 + DAT_00448fcc);
            DAT_00448fcc = DAT_00448fcc + 1;
            *puVar3 = *puVar7;
          } while (uVar8 < uVar5);
        }
        uVar8 = 1;
        if (1 < uVar5) {
          do {
            puVar3 = (undefined1 *)(DAT_00448fc4 + uVar8);
            puVar7 = (undefined1 *)(DAT_00448f98 + DAT_00448fcc);
            uVar8 = uVar8 + 4;
            DAT_00448fcc = DAT_00448fcc + 1;
            *puVar7 = *puVar3;
          } while (uVar8 < uVar5);
        }
        uVar8 = 2;
        if (2 < uVar5) {
          do {
            puVar3 = (undefined1 *)(DAT_00448fc4 + uVar8);
            puVar7 = (undefined1 *)(DAT_00448fcc + DAT_00448f98);
            uVar8 = uVar8 + 4;
            DAT_00448fcc = DAT_00448fcc + 1;
            *puVar7 = *puVar3;
          } while (uVar8 < uVar5);
        }
        uVar8 = 3;
        if (3 < uVar5) {
          do {
            puVar7 = (undefined1 *)(DAT_00448fc4 + uVar8);
            uVar8 = uVar8 + 4;
            puVar3 = (undefined1 *)(DAT_00448f98 + DAT_00448fcc);
            DAT_00448fcc = DAT_00448fcc + 1;
            *puVar3 = *puVar7;
          } while (uVar8 < uVar5);
        }
        DAT_00448fcc = 0;
      }
      for (; (uVar10 < DAT_00448f9c && ((int)uVar10 < iVar11)); uVar10 = uVar10 + 1) {
        pbVar12 = pbVar12 + 1;
      }
      for (; (uVar10 < DAT_00448fb4 && ((int)uVar10 < iVar11)); uVar10 = uVar10 + 1) {
        pbVar2 = (byte *)(DAT_00448f98 + DAT_00448fcc);
        DAT_00448fcc = DAT_00448fcc + 1;
        *pbVar12 = *pbVar2;
        pbVar12 = pbVar12 + 1;
      }
      DAT_0044903e = uVar10 < DAT_00448fb4;
    }
LAB_00409406:
    do {
      if (iVar11 <= (int)uVar10) goto LAB_00409807;
      if ((*pbVar12 != 0xe8) && (*pbVar12 != 0xe9)) {
        uVar10 = uVar10 + 1;
        pbVar12 = pbVar12 + 1;
        goto LAB_00409406;
      }
      puVar1 = (uint *)(pbVar12 + 1);
      local_1c = 4;
      uVar5 = *puVar1;
      if (uVar5 != 0) {
        iVar6 = uVar5 + uVar10;
        if ((iVar6 < 0) || ((int)DAT_00448fb0 <= iVar6)) {
          if (((int)uVar5 < 1) || ((int)DAT_00448fb0 <= (int)uVar5)) {
            sVar9 = *(short *)(pbVar12 + 3);
            if (((sVar9 != 0) && (sVar9 != (short)(DAT_00448fb0 - 1 >> 0x10))) &&
               (sVar9 != (short)(-uVar10 >> 0x10))) {
              sVar9 = (ushort)*puVar1 + (short)uVar10;
              bVar4 = 0;
              do {
                if (sVar9 == (&DAT_00448040)[bVar4]) break;
                bVar4 = bVar4 + 1;
              } while (bVar4 < 0x80);
              if (bVar4 == 0x80) {
                while (uVar5 = (ushort)*puVar1 - 0x8000, uVar5 < 0x80) {
                  *(short *)puVar1 = (&DAT_00448040)[uVar5] - (short)uVar10;
                }
                bVar4 = 0x80;
                if (-0x7f81 < sVar9) {
                  while (bVar4 = bVar4 - 1, bVar4 != 0) {
                    (&DAT_00448040)[bVar4] = *(undefined2 *)(&DAT_0044803e + (uint)bVar4 * 2);
                  }
                  DAT_00448040 = sVar9;
                }
              }
              else {
                *(ushort *)puVar1 = CONCAT11(0x80,bVar4);
                if (bVar4 != 0) {
                  do {
                    uVar5 = (uint)bVar4;
                    bVar4 = bVar4 - 1;
                    (&DAT_00448040)[uVar5] = *(undefined2 *)(&DAT_0044803e + uVar5 * 2);
                  } while (bVar4 != 0);
                  DAT_00448040 = sVar9;
                }
              }
            }
          }
          else {
            local_1c = 5;
            *puVar1 = uVar5 - DAT_00448fb0;
          }
        }
        else {
          if (iVar6 == 0) {
            uVar5 = 0;
          }
          *puVar1 = uVar5 + uVar10;
          local_1c = 5;
        }
        if (DAT_00449037 != '\0') {
          uVar5 = *puVar1;
          uVar8 = (uVar5 & 0xff) * 0x10000 + ((int)uVar5 >> 0x10 & 0xffU) + (uVar5 & 0xff00ff00);
          if (((int)uVar5 < (int)-uVar10) || ((int)DAT_00448fb0 <= (int)uVar5)) {
            if ((int)uVar8 < (int)-uVar10) goto LAB_0040942f;
            if ((int)DAT_00448fb0 <= (int)uVar8) {
              uVar10 = uVar10 + local_1c;
              pbVar12 = pbVar12 + local_1c;
              goto LAB_00409406;
            }
          }
          *puVar1 = uVar8;
          uVar10 = uVar10 + 5;
          pbVar12 = pbVar12 + 5;
          goto LAB_00409406;
        }
      }
LAB_0040942f:
      uVar10 = uVar10 + local_1c;
      pbVar12 = pbVar12 + local_1c;
    } while( true );
  }
  DAT_00448fb0 = 0;
LAB_00409367:
  return;
LAB_00409807:
  iVar11 = uVar10 - iVar11;
  DAT_00448fd4 = DAT_00448fd4 + param_2;
  DAT_00448fd0 = iVar11;
  if (iVar11 != 0) {
    do {
      pbVar2 = pbVar12 + -1;
      pbVar12 = pbVar12 + -1;
      *(byte *)((int)&DAT_00448fa8 + iVar11 + 3) = *pbVar2;
      iVar11 = iVar11 + -1;
    } while (iVar11 != 0);
    return;
  }
  goto LAB_00409367;
}

/* 0040a450 | FUN_0040a450 | verified
 * Reverse media delta preprocessing while tracking channel history.
 */
// [UHARC function map]
// Original: FUN_0040a450 @ 0040a450
// Responsibility: Reverse media delta preprocessing while tracking channel history.
// Module: filters
// Confidence: verified
// Evidence: Mirrors 00409000 header/channel logic, then adds predicted history back to each encoded
// byte.; research/ghidra/exports/uharc-unpacked-decomp.c:8767; function index body size 510 bytes.
// [/UHARC function map]

void __fastcall filter_media_delta_decode(undefined4 param_1,int param_2)

{
  byte bVar1;
  char cVar2;
  byte *in_EAX;
  uint uVar3;
  uint uVar4;
  
  uVar3 = (uint)DAT_0044903f << 8;
  do {
    if ((param_2 == 0) || (0x23 < DAT_00448fd4)) {
      for (; param_2 != 0; param_2 = param_2 + -1) {
        bVar1 = *in_EAX;
        uVar4 = DAT_00448fd4 % (int)(uVar3 >> 8);
        DAT_00448fd4 = DAT_00448fd4 + 1;
        cVar2 = (&DAT_00448fb8)[uVar4 & 0xff];
        if (cVar2 != '\0') {
          *in_EAX = -bVar1;
        }
        if (0x7f < bVar1) {
          uVar4 = CONCAT11(cVar2,(char)uVar4) & 0xff;
          (&DAT_00448fb8)[uVar4] = (&DAT_00448fb8)[uVar4] == '\0';
        }
        uVar3 = CONCAT31((int3)(uVar3 >> 8),DAT_0044903c);
        *in_EAX = *in_EAX + (char)(DAT_00448fa8 >> (DAT_0044903c & 0x1f));
        DAT_00448fa8 = DAT_00448fa8 * 0x100 + (uint)*in_EAX;
        in_EAX = in_EAX + 1;
      }
LAB_0040a5f5:
      DAT_0044903f = (char)(uVar3 >> 8);
      return;
    }
    if ((DAT_0044903a != '\0') &&
       (((&DAT_00436d08)[DAT_00448fd4] != 0x3f && ((&DAT_00436d08)[DAT_00448fd4] != *in_EAX)))) {
      DAT_0044903a = '\0';
    }
    if (((DAT_00449039 != '\0') && ((&DAT_00436d50)[DAT_00448fd4] != 0x3f)) &&
       ((&DAT_00436d50)[DAT_00448fd4] != *in_EAX)) {
      DAT_00449039 = '\0';
    }
    if (((DAT_0044903b != '\0') && ((&DAT_00436d2c)[DAT_00448fd4] != 0x3f)) &&
       ((&DAT_00436d2c)[DAT_00448fd4] != *in_EAX)) {
      DAT_0044903b = '\0';
    }
    if (((DAT_0044903a == '\0') && (DAT_00449039 == '\0')) && (DAT_0044903b == '\0')) {
      DAT_00448fbc = 0;
      goto LAB_0040a5f5;
    }
    if (DAT_00448fd4 == 0x16) {
      bVar1 = *in_EAX;
      DAT_00448fa8 = 0;
      DAT_00448fb8 = 0;
      uVar3 = (uint)bVar1 << 8;
      DAT_00448fb9 = 0;
      DAT_00448fba = DAT_00448fb9;
      DAT_00448fbb = DAT_00448fb9;
      if (((DAT_0044903b != '\0') && (bVar1 != 1)) && (bVar1 != 2)) {
        DAT_00448fbc = 0;
        goto LAB_0040a5f5;
      }
    }
    if (DAT_00448fd4 == 0x22) {
      if (DAT_0044903a != '\0') {
        uVar3 = 0x300;
      }
      if (DAT_00449039 != '\0') {
        uVar3 = 0x100;
      }
      if (DAT_0044903b != '\0') {
        if (*in_EAX == 0x10) {
          uVar3 = (uint)(byte)((char)(uVar3 >> 8) * '\x02') << 8;
        }
        else if (*in_EAX != 8) {
          DAT_00448fbc = 0;
          goto LAB_0040a5f5;
        }
      }
      DAT_0044903c = (char)(uVar3 >> 8) * '\b' - 8;
    }
    in_EAX = in_EAX + 1;
    param_2 = param_2 + -1;
    DAT_00448fd4 = DAT_00448fd4 + 1;
  } while( true );
}

/* 0040a650 | FUN_0040a650 | verified
 * Reverse executable branch-address preprocessing and write restored bytes.
 */
// [UHARC function map]
// Original: FUN_0040a650 @ 0040a650
// Responsibility: Reverse executable branch-address preprocessing and write restored bytes.
// Module: filters
// Confidence: verified
// Evidence: Recognizes MZ/ELF and E8/E9; inverse of 00409220; calls CRC32 and fwrite wrappers for
// restored spans.; research/ghidra/exports/uharc-unpacked-decomp.c:8855; function index body size
// 1718 bytes.
// [/UHARC function map]

void __fastcall filter_executable_decode(undefined4 param_1,uint param_2)

{
  uint *puVar1;
  byte bVar2;
  int *in_EAX;
  uint uVar3;
  int iVar4;
  uint uVar5;
  byte *pbVar6;
  undefined1 *puVar7;
  undefined1 *puVar8;
  uint uVar9;
  int iVar10;
  short sVar11;
  ushort uVar12;
  uint uVar13;
  byte *pbVar14;
  int local_2c;
  uint local_28;
  
  local_28 = (DAT_00448fb0 - 0xf) - DAT_00448fd4;
  if (DAT_00448fd4 == 0) {
    sVar11 = (short)*in_EAX;
    if (((sVar11 == 0x5a4d) || (sVar11 == 0x4d5a)) || (sVar11 == 0x514d)) {
      DAT_0044903e = '\x01';
    }
    else {
      DAT_0044903e = '\0';
    }
    DAT_0044903d = *in_EAX == 0x464c457f;
  }
  if ((((DAT_00448fd4 == 0) && (*in_EAX != 0x564f4246)) &&
      ((DAT_0044903e == '\0' && (DAT_0044903d == '\0')))) || ((int)local_28 < 1)) {
    DAT_00448fb0 = 0;
    return;
  }
  DAT_00448fbc = 0;
  if (param_2 < local_28) {
    local_28 = param_2;
  }
  iVar4 = local_28 + DAT_00448fd4;
  pbVar14 = (byte *)((int)in_EAX + DAT_00448fd0);
  uVar13 = DAT_00448fd4 + DAT_00448fd0;
  if (DAT_0044903d != '\0') {
    for (; ((int)uVar13 < 0x14 && ((int)uVar13 < iVar4)); uVar13 = uVar13 + 1) {
      if (((uVar13 == 0x12) && (*pbVar14 != 3)) || ((uVar13 == 0x13 && (*pbVar14 != 0)))) {
        DAT_00448fb0 = 0;
        DAT_00448fbc = 0;
        return;
      }
      pbVar14 = pbVar14 + 1;
    }
  }
  while (((DAT_0044903e != '\0' && ((int)uVar13 < 0x1a)) && ((int)uVar13 < iVar4))) {
    if (uVar13 == 6) {
      DAT_00448fb4 = (uint)*pbVar14;
    }
    if (uVar13 == 7) {
      DAT_00448fb4 = DAT_00448fb4 + (uint)*pbVar14 * 0x100;
      DAT_00448fcc = 0;
      if ((DAT_00448fb4 < 0x10) || (0x2000 < DAT_00448fb4)) {
        DAT_0044903e = '\0';
      }
      else {
        DAT_0044903e = '\x01';
      }
    }
    if (uVar13 == 0x18) {
      DAT_00448f9c = (uint)*pbVar14;
    }
    if (uVar13 == 0x19) {
      DAT_00448f9c = DAT_00448f9c + (uint)*pbVar14 * 0x100;
      DAT_00448fb4 = DAT_00448f9c + DAT_00448fb4 * 4;
      if ((DAT_00448f9c < 0x1c) || (DAT_00448fb0 <= DAT_00448fb4)) {
        DAT_0044903e = '\0';
        uVar13 = 0x1a;
        pbVar14 = pbVar14 + 1;
      }
      else {
        DAT_0044903e = '\x01';
        uVar13 = 0x1a;
        pbVar14 = pbVar14 + 1;
      }
    }
    else {
      uVar13 = uVar13 + 1;
      pbVar14 = pbVar14 + 1;
    }
  }
  if ((DAT_0044903e != '\0') && (0x19 < (int)uVar13)) {
    for (; (uVar13 < DAT_00448f9c && ((int)uVar13 < iVar4)); uVar13 = uVar13 + 1) {
      pbVar14 = pbVar14 + 1;
    }
    if ((uVar13 == DAT_00448f9c) && (uVar3 = DAT_00448f9c - DAT_00448fd4, uVar3 != 0)) {
      crc32_update_archive_state(DAT_00448f9c,uVar3);
      if ((DAT_00436fe7 == '\0') && (uVar9 = crt_fwrite(DAT_00448ff0,1), uVar9 != uVar3)) {
        DAT_00448fc8 = 1;
      }
      DAT_00448f90 = DAT_00448f90 + uVar3;
      DAT_00448f94 = DAT_00448f94 + uVar3;
    }
    for (; (uVar13 < DAT_00448fb4 && ((int)uVar13 < iVar4)); uVar13 = uVar13 + 1) {
      pbVar6 = (byte *)(DAT_00448f98 + DAT_00448fcc);
      DAT_00448fcc = DAT_00448fcc + 1;
      *pbVar6 = *pbVar14;
      pbVar14 = pbVar14 + 1;
    }
    if (uVar13 == DAT_00448fb4) {
      uVar3 = DAT_00448fb4 - DAT_00448f9c;
      DAT_00448fcc = 0;
      uVar9 = 0;
      if (uVar3 != 0) {
        do {
          puVar7 = (undefined1 *)(DAT_00448fcc + DAT_00448f98);
          uVar9 = uVar9 + 4;
          DAT_00448fcc = DAT_00448fcc + 1;
          *(undefined1 *)(DAT_00448fc4 + -4 + uVar9) = *puVar7;
        } while (uVar9 < uVar3);
      }
      uVar9 = 1;
      if (1 < uVar3) {
        do {
          puVar7 = (undefined1 *)(DAT_00448f98 + DAT_00448fcc);
          puVar8 = (undefined1 *)(DAT_00448fc4 + uVar9);
          uVar9 = uVar9 + 4;
          DAT_00448fcc = DAT_00448fcc + 1;
          *puVar8 = *puVar7;
        } while (uVar9 < uVar3);
      }
      uVar9 = 2;
      if (2 < uVar3) {
        do {
          puVar7 = (undefined1 *)(DAT_00448f98 + DAT_00448fcc);
          puVar8 = (undefined1 *)(DAT_00448fc4 + uVar9);
          uVar9 = uVar9 + 4;
          DAT_00448fcc = DAT_00448fcc + 1;
          *puVar8 = *puVar7;
        } while (uVar9 < uVar3);
      }
      uVar9 = 3;
      if (3 < uVar3) {
        do {
          puVar7 = (undefined1 *)(DAT_00448f98 + DAT_00448fcc);
          puVar8 = (undefined1 *)(DAT_00448fc4 + uVar9);
          uVar9 = uVar9 + 4;
          DAT_00448fcc = DAT_00448fcc + 1;
          *puVar8 = *puVar7;
        } while (uVar9 < uVar3);
      }
      uVar5 = 2;
      uVar9 = (uVar3 >> 1) - 1;
      iVar10 = 4;
      if (1 < uVar9) {
        do {
          uVar5 = uVar5 + 1;
          *(short *)(iVar10 + DAT_00448fc4) =
               *(short *)(iVar10 + DAT_00448fc4) + *(short *)(iVar10 + -4 + DAT_00448fc4);
          iVar10 = iVar10 + 2;
        } while (uVar5 <= uVar9);
      }
      crc32_update_archive_state(uVar5,uVar3);
      if ((DAT_00436fe7 == '\0') && (uVar9 = crt_fwrite(DAT_00448ff0,1), uVar9 != uVar3)) {
        DAT_00448fc8 = 1;
      }
      if (uVar13 - DAT_00448fd4 < uVar3) {
        uVar3 = uVar13 - DAT_00448fd4;
      }
      DAT_00448f90 = DAT_00448f90 + uVar3;
      DAT_00448f94 = DAT_00448f94 + uVar3;
      DAT_0044903e = '\0';
    }
    else {
      uVar3 = uVar13 - DAT_00448fd4;
      if (DAT_00448fcc < uVar13 - DAT_00448fd4) {
        uVar3 = DAT_00448fcc;
      }
      DAT_00448f90 = DAT_00448f90 + uVar3;
    }
  }
LAB_0040a84c:
  while( true ) {
    while( true ) {
      while( true ) {
        if (iVar4 <= (int)uVar13) {
          iVar4 = uVar13 - iVar4;
          DAT_00448fd4 = DAT_00448fd4 + param_2;
          DAT_00448fd0 = iVar4;
          if (iVar4 == 0) {
            return;
          }
          do {
            pbVar6 = pbVar14 + -1;
            pbVar14 = pbVar14 + -1;
            *(byte *)((int)&DAT_00448fa8 + iVar4 + 3) = *pbVar6;
            iVar4 = iVar4 + -1;
          } while (iVar4 != 0);
          return;
        }
        if ((*pbVar14 == 0xe8) || (*pbVar14 == 0xe9)) break;
        uVar13 = uVar13 + 1;
        pbVar14 = pbVar14 + 1;
      }
      puVar1 = (uint *)(pbVar14 + 1);
      uVar3 = *puVar1;
      local_2c = 4;
      if (uVar3 == 0) goto LAB_0040a879;
      if ((DAT_00449037 != '\0') &&
         (((uVar9 = (uVar3 & 0xff) * 0x10000 + (uVar3 & 0xff00ff00) + ((int)uVar3 >> 0x10 & 0xffU),
           (int)-uVar13 <= (int)uVar3 && ((int)uVar3 < (int)DAT_00448fb0)) ||
          (((int)-uVar13 <= (int)uVar9 && ((int)uVar9 < (int)DAT_00448fb0)))))) {
        *puVar1 = uVar9;
        local_2c = 5;
        uVar3 = uVar9;
      }
      if ((0 < (int)uVar3) && ((int)uVar3 < (int)DAT_00448fb0)) goto code_r0x0040ab63;
      if ((-1 < (int)uVar3) || ((int)uVar3 < (int)-uVar13)) break;
      *puVar1 = uVar3 + DAT_00448fb0;
      uVar13 = uVar13 + 5;
      pbVar14 = pbVar14 + 5;
    }
    sVar11 = *(short *)(pbVar14 + 3);
    if ((sVar11 == 0) ||
       ((sVar11 == (short)(DAT_00448fb0 - 1 >> 0x10) || (sVar11 == (short)(-uVar13 >> 0x10)))))
    break;
    uVar9 = (uint)(ushort)*puVar1;
    uVar3 = uVar9 - 0x8000;
    if (0x7f < uVar3) {
      do {
        sVar11 = (short)uVar9 + (short)uVar13;
        uVar3 = 0;
        do {
          if (sVar11 == (&DAT_00448040)[uVar3]) break;
          bVar2 = (char)uVar3 + 1;
          uVar3 = (uint)bVar2;
        } while (bVar2 < 0x80);
        if ((char)uVar3 == -0x80) goto LAB_0040ac93;
        uVar12 = CONCAT11(0x80,(char)uVar3);
        uVar9 = (uint)uVar12;
        *(ushort *)puVar1 = uVar12;
      } while( true );
    }
    sVar11 = (&DAT_00448040)[uVar3];
    *(short *)puVar1 = sVar11 - (short)uVar13;
    iVar10 = uVar3 * 2;
    if (uVar3 == 0) break;
    do {
      uVar3 = uVar3 - 1;
      *(undefined2 *)((int)&DAT_00448040 + iVar10) = *(undefined2 *)(&DAT_0044803e + iVar10);
      iVar10 = iVar10 + -2;
    } while (uVar3 != 0);
    uVar13 = uVar13 + local_2c;
    pbVar14 = pbVar14 + local_2c;
    DAT_00448040 = sVar11;
  }
LAB_0040a879:
  uVar13 = uVar13 + local_2c;
  pbVar14 = pbVar14 + local_2c;
  goto LAB_0040a84c;
code_r0x0040ab63:
  if (uVar3 == uVar13) {
    uVar3 = uVar3 ^ uVar13;
  }
  *puVar1 = uVar3 - uVar13;
  uVar13 = uVar13 + 5;
  pbVar14 = pbVar14 + 5;
  goto LAB_0040a84c;
LAB_0040ac93:
  if (-0x7f81 < sVar11) {
    while( true ) {
      bVar2 = (char)uVar3 - 1;
      uVar3 = (uint)bVar2;
      if (bVar2 == 0) break;
      (&DAT_00448040)[bVar2] = *(undefined2 *)(&DAT_0044803e + (uint)bVar2 * 2);
    }
    uVar13 = uVar13 + local_2c;
    pbVar14 = pbVar14 + local_2c;
    DAT_00448040 = sVar11;
    goto LAB_0040a84c;
  }
  goto LAB_0040a879;
}

/* 0040b000 | FUN_0040b000 | verified
 * Transpose the special image bitplanes back to bytes and write the restored image.
 */
// [UHARC function map]
// Original: FUN_0040b000 @ 0040b000
// Responsibility: Transpose the special image bitplanes back to bytes and write the restored image.
// Module: filters
// Confidence: verified
// Evidence: Eight bitplanes at stride 0x6c0 for 0x948 rows yield 0x7d4c0 bytes; updates CRC and
// optionally fwrite.; research/ghidra/exports/uharc-unpacked-decomp.c:9320; function index body
// size 357 bytes.
// [/UHARC function map]

ulonglong __fastcall filter_restore_bitplane_image_and_write(undefined4 param_1,undefined4 param_2)

{
  byte bVar1;
  int iVar2;
  uint uVar3;
  uint local_28;
  int local_20;
  
  local_20 = 0;
  local_28 = 0;
  iVar2 = local_20;
  do {
    local_20 = iVar2;
    bVar1 = '\x01' << (7 - ((byte)local_28 & 7) & 0x1f);
    uVar3 = 0;
    iVar2 = local_20;
    do {
      local_20 = iVar2;
      iVar2 = (local_28 >> 3) * 0x6c0 + uVar3;
      uVar3 = uVar3 + 8;
      *(char *)(local_20 + DAT_00448fa0) =
           ((*(byte *)(DAT_00448fc0 + iVar2 + 1) & bVar1) != 0) * '@' +
           ((*(byte *)(DAT_00448fc0 + iVar2) & bVar1) != 0) * -0x80 +
           ((bVar1 & *(byte *)(DAT_00448fc0 + iVar2 + 2)) != 0) * ' ' +
           ((*(byte *)(DAT_00448fc0 + iVar2 + 3) & bVar1) != 0) * '\x10' +
           ((*(byte *)(DAT_00448fc0 + iVar2 + 4) & bVar1) != 0) * '\b' +
           ((*(byte *)(DAT_00448fc0 + iVar2 + 5) & bVar1) != 0) * '\x04' +
           ((bVar1 & *(byte *)(DAT_00448fc0 + iVar2 + 6)) != 0) * '\x02' +
           ((*(byte *)(DAT_00448fc0 + 1 + iVar2 + 6) & bVar1) != 0);
      iVar2 = local_20 + 1;
    } while (uVar3 < 0x6c0);
    local_28 = local_28 + 1;
  } while (local_28 < 0x948);
  iVar2 = crc32_update_archive_state(local_20,0x7d4c0);
  if (DAT_00436fe7 == '\0') {
    iVar2 = crt_fwrite(DAT_00448ff0,1);
    if (iVar2 != 0x7d4c0) {
      return CONCAT44(param_2,iVar2) & 0xffffffffffffff00;
    }
  }
  return CONCAT44(param_2,CONCAT31((int3)((uint)iVar2 >> 8),1));
}
