/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00418fc0 | FUN_00418fc0 | verified
 * Maintain window predictions, distance model, class context and rolling byte history after a symbol.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00418fc0 @ 00418fc0
// Responsibility: Maintain window predictions, distance model, class context and rolling byte
// history after a symbol.
// Module: ppm_symbol_state
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:20872: Stores four ring predictions,
// updates marker machine and distance history, increments positions, advances class-specific state
// through 0x423650/0x4232a0 and recomputes four ring addresses. Corresponds to
// ppm_post_symbol_maintenance and ppm_maint.c routines.
// [/UHARC function map]

void __fastcall ppm_advance_symbol_state(uint param_1,char param_2)

{
  uint uVar1;
  uint uVar2;
  byte in_AL;
  byte bVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  byte *pbVar7;
  char cVar9;
  uint3 uVar10;
  uint uVar8;
  char *pcVar11;
  ushort uVar12;
  byte bVar14;
  uint uVar13;
  
  uVar13 = (uint)in_AL;
  *DAT_004826f4 = in_AL;
  *DAT_004826f8 = in_AL;
  *DAT_004826fc = in_AL;
  *DAT_00482700 = in_AL;
  if (param_2 != '\0') {
    uVar12 = CONCAT11((undefined1)DAT_004803c0,in_AL) & 0x1ff;
    uVar13 = (uint)uVar12;
    bVar14 = (byte)(uVar12 >> 8);
    pcVar11 = &DAT_0048330e + bVar14;
    uVar10 = (uint3)(param_1 >> 8);
    uVar8 = CONCAT31(uVar10,*pcVar11 * '\x02') & 0xffffff0f;
    pbVar7 = &DAT_00483310 + bVar14;
    *pcVar11 = (char)uVar8;
    *pbVar7 = *pbVar7 * '\x02' & 0xf;
    param_1 = (uint)uVar10 << 8;
    DAT_00483944 = 0;
    bVar3 = (byte)uVar12;
    if (0x7f < bVar3) {
      if (bVar3 == 0xff) {
        *pbVar7 = *pbVar7 + 1;
        uVar13 = (uint)CONCAT11((&DAT_0048330e)[bVar14 == 0],0xff);
        if (((&DAT_0048330e)[bVar14 == 0] == '\x0f') && (*pbVar7 == 0xf)) {
          DAT_00483944 = 2;
        }
      }
      else if ((bVar3 < 0xe0) || ((0xf1 < bVar3 && (bVar3 < 0xf7)))) {
        cVar9 = *pcVar11 + '\x01';
        param_1 = (uint)CONCAT21((short)(uVar8 >> 0x10),cVar9) << 8;
        *pcVar11 = cVar9;
        uVar13 = (uint)CONCAT11((&DAT_00483310)[bVar14 == 0],bVar3);
        if (((&DAT_00483310)[bVar14 == 0] == '\x0f') && (cVar9 == '\x0f')) {
          DAT_00483944 = 1;
        }
      }
    }
  }
  uVar8 = DAT_00481c18;
  cVar9 = (char)uVar13;
  if ((cVar9 != '\0') && (cVar9 != -1)) {
    param_1 = *(uint *)(&DAT_0046ab50 + (uVar13 & 0xff) * 4);
    uVar4 = DAT_004826b4 - param_1 & DAT_004826bc;
    if ((0xff < uVar4) &&
       (uVar4 = DAT_004826b4 - *(int *)(&DAT_0046ab50 + (uint)(byte)(cVar9 - 1) * 4) & DAT_004826bc,
       0xff < uVar4)) {
      uVar4 = DAT_004826b4 - *(int *)(&DAT_0046ab50 + (uint)(byte)(cVar9 + 1) * 4) & DAT_004826bc;
    }
    uVar2 = DAT_00481c18;
    if (uVar4 != 0) {
      if (uVar4 < 0x100) {
        (&DAT_00469b48)[uVar4] = (&DAT_00469b48)[uVar4] + 1;
        uVar1 = DAT_0043a21c;
        uVar2 = DAT_00481c18;
        if (uVar4 != uVar8) {
          if (cVar9 == *(char *)(DAT_0043a21c + (DAT_004826b4 - uVar8 & DAT_004826bc))) {
            (&DAT_00469b48)[uVar8] = (&DAT_00469b48)[uVar8] + 1;
          }
          else {
            DAT_00481c10 = DAT_00481c10 + 2;
          }
          uVar2 = DAT_00481c18;
          if (uVar4 == DAT_00481c14) {
            param_1 = DAT_00481c18;
            if ((uint)(&DAT_00469b48)[DAT_00481c18] <= (uint)(&DAT_00469b48)[DAT_00481c14]) {
              DAT_00481c14 = DAT_00481c18;
              uVar2 = uVar4;
              if (1 < uVar4) {
                DAT_00481bf0 = uVar4;
              }
            }
          }
          else {
            param_1 = uVar1;
            DAT_00481c14 = uVar4;
          }
        }
      }
    }
    DAT_00481c18 = uVar2;
    DAT_00481c10 = DAT_00481c10 + 1;
    if (0x27 < DAT_00481c10) {
      iVar5 = 0;
      do {
        iVar6 = iVar5 + 4;
        *(uint *)((int)&DAT_00469b48 + iVar5) = *(uint *)((int)&DAT_00469b48 + iVar5) >> 1;
        uVar8 = DAT_00481c18;
        iVar5 = iVar6;
      } while (iVar6 != 0x400);
      param_1 = 0;
      DAT_00481c10 = 0;
      (&DAT_00469b48)[DAT_00481c18] = (&DAT_00469b48)[DAT_00481c18] + 1;
      if ((uVar8 == 1) && (DAT_00469b4c < 4)) {
        DAT_00469b4c = DAT_00469b4c + 1;
      }
    }
    *(int *)(&DAT_0046ab50 + (uVar13 & 0xff) * 4) = DAT_004826b4;
  }
  if (DAT_00483936 != '\0') {
    *(int *)(&DAT_0046a348 + (uVar13 & 0xff) * 4) = DAT_004826b4 + 0x40;
  }
  if (DAT_00483934 != 0) {
    bVar3 = cVar9 - DAT_0048392f;
    if (DAT_00483932 != '\0') {
      bVar3 = -bVar3;
    }
    if (0x7f < bVar3) {
      DAT_00483932 = DAT_00483932 == '\0';
    }
    uVar13 = (uint)CONCAT11(DAT_00483934,cVar9);
    if (DAT_00483934 == 1) {
      DAT_004803c4 = (uint)(byte)(&DAT_0043b6dc)[bVar3] +
                     (uint)(byte)(&DAT_0043b6cc)[DAT_004803c4 - 0x209U & 0xf] * 0x10 + 0x209;
    }
    else if (DAT_00483934 == 2) {
      DAT_004803c4 = (uint)(byte)(&DAT_0043b6dc)[bVar3] + DAT_004803d0 * 0x10 + 0x229;
    }
    else if (DAT_00483934 == 3) {
      if (DAT_0048392d != '\0') {
        bVar3 = cVar9 - (char)(_DAT_0048269c >> 0x10);
        DAT_00483932 = DAT_00483933;
        if (DAT_00483933 != '\0') {
          bVar3 = -bVar3;
        }
        if (0x7f < bVar3) {
          uVar13 = (uint)CONCAT11(DAT_00483933,cVar9);
          DAT_00483932 = DAT_00483933 == '\0';
        }
      }
      cVar9 = (&DAT_00482704)[DAT_0048392e];
      iVar5 = (uint)DAT_0048392e * 4;
      if ((char)uVar13 == cVar9) {
        *(int *)(&DAT_00468710 + iVar5) = *(int *)(&DAT_00468710 + iVar5) + 1;
      }
      else {
        *(uint *)(&DAT_00468710 + iVar5) = *(uint *)(&DAT_00468710 + iVar5) >> 1;
      }
      DAT_004803c4 = (uint)(byte)(&DAT_0043b7dc)[CONCAT11(cVar9,bVar3) & 0xff] + DAT_004803d0 * 0x20
                     + 0x249;
    }
    else if (DAT_00483934 == 4) {
      DAT_004803c4 = (uint)(byte)(&DAT_0043b6dc)[bVar3] + DAT_004803d0 * 0x10 + 0x2a9;
    }
    else {
      ppm_update_class_predictor(param_1,bVar3);
    }
  }
  uVar8 = DAT_004803d0;
  DAT_004803c0 = DAT_004803c0 + 1;
  DAT_00481c54 = DAT_00481c54 + 1;
  if (((DAT_00483936 == '\0') && (3 < (byte)uVar13)) && ((byte)uVar13 < 7)) {
    if (DAT_0048269c != -0x21) {
      DAT_004826a4 = DAT_004826a4 * 0x100 + (DAT_004826a0 >> 0x18);
      DAT_004826a0 = DAT_004826a0 * 0x100 + (_DAT_0048269c >> 0x18);
      _DAT_0048269c = _DAT_0048269c * 0x100 + 0xdf;
    }
  }
  else {
    DAT_004826a4 = DAT_004826a4 * 0x100 + (DAT_004826a0 >> 0x18);
    DAT_004826a0 = DAT_004826a0 * 0x100 + (_DAT_0048269c >> 0x18);
    _DAT_0048269c = _DAT_0048269c * 0x100 + (uVar13 & 0xff);
  }
  if (DAT_00483934 != 0) {
    DAT_004803d0 = DAT_004803c0 % DAT_004803c8;
    DAT_0048392f = (char)(_DAT_0048269c >> (DAT_00483930 & 0x1f));
    if (DAT_00483934 == 3) {
      uVar4 = DAT_004803c0 % 6;
      DAT_0048392e = (byte)uVar4;
      uVar13 = *(uint *)(&DAT_00468710 + uVar4 * 4);
      (&DAT_00482704)[uVar4] = (DAT_0048269c - (char)(_DAT_0048269c >> 0x18)) + DAT_0048392f;
      if ((uVar13 < 9) || (4 < DAT_004803bc)) {
        DAT_0048392d = '\0';
      }
      else {
        DAT_0048392d = '\x01';
      }
      if (DAT_0048392d != '\0') {
        DAT_00483933 = DAT_00483932;
        DAT_004803c4 = uVar8 * 0x20 + 0x259;
        DAT_0048392f = (&DAT_00482704)[DAT_0048392e];
        DAT_00483932 = '\0';
      }
      if (uVar13 < 9) {
        DAT_004803bc = 0;
      }
      else {
        DAT_004803bc = DAT_004803bc + 1;
      }
    }
    else if (4 < DAT_00483934) {
      ppm_predict_next_class_context();
    }
  }
  DAT_004826f4 = (byte *)(DAT_0043a238 + (_DAT_0048269c >> 0x10 & 0xff00) + (DAT_004826a0 >> 0x18));
  DAT_004826fc = (byte *)(DAT_0043a238 +
                         (_DAT_0048269c >> 8 & 0xff00) + 0x20000 + (_DAT_0048269c & 0xff));
  DAT_004826f8 = (byte *)(DAT_0043a238 + (_DAT_0048269c >> 8 & 0xffff) + 0x10000);
  DAT_00482700 = (byte *)(DAT_0043a238 +
                         (_DAT_0048269c & 0xff) * 0x100 + 0x30000 + (DAT_004826a0 & 0xff));
  return;
}
