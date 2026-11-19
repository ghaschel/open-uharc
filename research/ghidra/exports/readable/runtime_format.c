/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00425120 | FUN_00425120 | verified
 * Parse a printf-style format and emit characters through a callback.
 */
// WARNING: Removing unreachable block (ram,0x0042548b)
// WARNING: Removing unreachable block (ram,0x004254ab)
// WARNING: Removing unreachable block (ram,0x004251ba)
// WARNING: Removing unreachable block (ram,0x004251de)
// WARNING: Removing unreachable block (ram,0x004252cf)
// WARNING: Removing unreachable block (ram,0x004252ec)
// WARNING: Removing unreachable block (ram,0x004251e7)
// WARNING: Removing unreachable block (ram,0x00425204)
// WARNING: Removing unreachable block (ram,0x004251bf)
// WARNING: Removing unreachable block (ram,0x004251d9)
// WARNING: Removing unreachable block (ram,0x004253de)
// WARNING: Removing unreachable block (ram,0x00425212)
// WARNING: Removing unreachable block (ram,0x00425242)
// WARNING: Removing unreachable block (ram,0x00425271)
// WARNING: Removing unreachable block (ram,0x0042528f)
// WARNING: Removing unreachable block (ram,0x00425247)
// WARNING: Removing unreachable block (ram,0x00425265)
// WARNING: Removing unreachable block (ram,0x00425217)
// WARNING: Removing unreachable block (ram,0x00425236)
// WARNING: Removing unreachable block (ram,0x004252a0)
// WARNING: Removing unreachable block (ram,0x004252be)
// [UHARC function map]
// Original: FUN_00425120 @ 00425120
// Responsibility: Parse a printf-style format and emit characters through a callback.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28405: Scans percent specifiers, calls
// 0x4254c8 parser and 0x425940 conversion dispatcher, emits padding and data via callback;
// recognizes n, s and S conversions.
// [/UHARC function map]

undefined4 __fastcall crt_format_to_callback(undefined *param_1,byte *param_2)

{
  byte bVar1;
  undefined4 *puVar2;
  byte *pbVar3;
  undefined4 *puVar4;
  undefined4 *extraout_ECX;
  undefined4 *extraout_ECX_00;
  undefined4 *extraout_ECX_01;
  undefined4 *extraout_ECX_02;
  undefined4 *extraout_ECX_03;
  undefined4 *extraout_ECX_04;
  undefined4 *extraout_ECX_05;
  undefined4 *extraout_ECX_06;
  undefined4 *extraout_ECX_07;
  int *unaff_EBX;
  int iStack_7c;
  char cStack_6a;
  int iStack_60;
  int iStack_5c;
  undefined4 *puStack_58;
  int iStack_54;
  undefined4 *puStack_50;
  int iStack_4c;
  int iStack_20;
  int iStack_1c;
  byte *local_18;
  undefined1 local_14 [4];
  
  puVar4 = (undefined4 *)0x64;
  local_14[0] = 0;
  local_18 = param_2;
  if (*param_2 == 0) {
    return 0;
  }
  do {
    while( true ) {
      if (*local_18 == 0x25) break;
      local_18 = local_18 + 1;
      (*(code *)param_1)();
      puVar4 = extraout_ECX;
LAB_00425492:
      if (*local_18 == 0) {
        return 0;
      }
    }
    iStack_20 = *unaff_EBX;
    pbVar3 = crt_parse_format_specifier
                       (CONCAT22((short)((uint)puVar4 >> 0x10),CONCAT11(*local_18,(char)puVar4)),
                        &iStack_20);
    local_18 = pbVar3 + 1;
    *unaff_EBX = iStack_20;
    bVar1 = *pbVar3;
    if (bVar1 == 0) {
      return 0;
    }
    if (bVar1 != 0x6e) {
      iStack_1c = *unaff_EBX;
      crt_convert_format_argument(local_14,&iStack_1c);
      *unaff_EBX = iStack_1c;
      iStack_7c = iStack_7c -
                  ((int)puStack_50 + (int)puStack_58 + iStack_4c + iStack_54 + iStack_60 + iStack_5c
                  );
      puVar4 = puStack_50;
      if (cStack_6a == ' ') {
        for (; 0 < iStack_7c; iStack_7c = iStack_7c + -1) {
          (*(code *)param_1)();
          puVar4 = extraout_ECX_00;
        }
      }
      for (; 0 < iStack_60; iStack_60 = iStack_60 + -1) {
        (*(code *)param_1)();
        puVar4 = extraout_ECX_01;
      }
      for (; 0 < iStack_5c; iStack_5c = iStack_5c + -1) {
        (*(code *)param_1)();
        puVar4 = extraout_ECX_02;
      }
      if (bVar1 == 0x73) {
        for (; 0 < (int)puStack_58; puStack_58 = (undefined4 *)((int)puStack_58 + -1)) {
          (*(code *)param_1)();
          puVar4 = extraout_ECX_03;
        }
      }
      else if (bVar1 == 0x53) {
        crt_emit_wide_format_string(param_1);
        puVar4 = extraout_ECX_04;
      }
      else {
        while (0 < (int)puStack_58) {
          (*(code *)param_1)();
          puVar4 = (undefined4 *)((int)puStack_58 + -1);
          puStack_58 = puVar4;
        }
      }
      for (; 0 < iStack_54; iStack_54 = iStack_54 + -1) {
        (*(code *)param_1)();
        puVar4 = extraout_ECX_05;
      }
      for (; 0 < (int)puStack_50; puStack_50 = (undefined4 *)((int)puStack_50 + -1)) {
        (*(code *)param_1)();
        puVar4 = extraout_ECX_06;
      }
      for (; 0 < iStack_4c; iStack_4c = iStack_4c + -1) {
        (*(code *)param_1)();
        puVar4 = extraout_ECX_07;
      }
      goto LAB_00425492;
    }
    puVar2 = (undefined4 *)*unaff_EBX;
    puVar4 = puVar2 + 1;
    *unaff_EBX = (int)puVar4;
    *(undefined4 *)*puVar2 = 0;
    if (*local_18 == 0) {
      return 0;
    }
  } while( true );
}

/* 004254c8 | FUN_004254c8 | verified
 * Parse printf flags, width, precision and argument-size modifiers.
 */
// [UHARC function map]
// Original: FUN_004254c8 @ 004254c8
// Responsibility: Parse printf flags, width, precision and argument-size modifiers.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28526: Calls flag parser, handles
// numeric/star width and precision, negative width, and h/l/L/I64/F/N/w modifiers into format-state
// fields.
// [/UHARC function map]

byte * __fastcall crt_parse_format_specifier(undefined4 param_1,int *param_2)

{
  byte *pbVar1;
  byte bVar2;
  int *piVar3;
  int iVar4;
  byte *pbVar5;
  int unaff_EBX;
  
  *(undefined1 *)(unaff_EBX + 0x16) = 0x20;
  pbVar5 = (byte *)crt_parse_format_flags(param_1,unaff_EBX);
  *(undefined4 *)(unaff_EBX + 4) = 0;
  if (*pbVar5 == 0x2a) {
    piVar3 = (int *)*param_2;
    *param_2 = (int)(piVar3 + 1);
    iVar4 = *piVar3;
    *(int *)(unaff_EBX + 4) = iVar4;
    if (iVar4 < 0) {
      *(int *)(unaff_EBX + 4) = -iVar4;
      *(byte *)(unaff_EBX + 0x1e) = *(byte *)(unaff_EBX + 0x1e) | 8;
    }
    pbVar5 = pbVar5 + 1;
  }
  else {
    for (; (0x2f < *pbVar5 && (*pbVar5 < 0x3a)); pbVar5 = pbVar5 + 1) {
      *(uint *)(unaff_EBX + 4) = *(int *)(unaff_EBX + 4) * 10 + (*pbVar5 - 0x30);
    }
  }
  *(undefined4 *)(unaff_EBX + 8) = 0xffffffff;
  if (*pbVar5 == 0x2e) {
    *(undefined4 *)(unaff_EBX + 8) = 0;
    if (pbVar5[1] == 0x2a) {
      piVar3 = (int *)*param_2;
      *param_2 = (int)(piVar3 + 1);
      iVar4 = *piVar3;
      *(int *)(unaff_EBX + 8) = iVar4;
      if (iVar4 < 0) {
        *(undefined4 *)(unaff_EBX + 8) = 0xffffffff;
      }
      pbVar5 = pbVar5 + 2;
    }
    else {
      while( true ) {
        pbVar5 = pbVar5 + 1;
        if ((*pbVar5 < 0x30) || (0x39 < *pbVar5)) break;
        *(uint *)(unaff_EBX + 8) = *(int *)(unaff_EBX + 8) * 10 + (*pbVar5 - 0x30);
      }
    }
  }
  bVar2 = *pbVar5;
  pbVar1 = pbVar5 + 1;
  if (bVar2 < 0x4e) {
    if (bVar2 < 0x49) {
      if (bVar2 == 0x46) {
        *(byte *)(unaff_EBX + 0x1e) = *(byte *)(unaff_EBX + 0x1e) | 0x80;
        return pbVar1;
      }
      return pbVar5;
    }
    if (0x49 < bVar2) {
      if (bVar2 == 0x4c) {
        *(byte *)(unaff_EBX + 0x1f) = *(byte *)(unaff_EBX + 0x1f) | 1;
        return pbVar1;
      }
      return pbVar5;
    }
    if ((pbVar5[1] == 0x36) && (pbVar5[2] == 0x34)) {
      *(byte *)(unaff_EBX + 0x1f) = *(byte *)(unaff_EBX + 0x1f) | 1;
      return pbVar5 + 3;
    }
  }
  else {
    if (bVar2 < 0x4f) {
      *(byte *)(unaff_EBX + 0x1e) = *(byte *)(unaff_EBX + 0x1e) | 0x40;
    }
    else {
      if (0x6b < bVar2) {
        if ((bVar2 < 0x6d) || (bVar2 == 0x77)) {
          *(byte *)(unaff_EBX + 0x1e) = *(byte *)(unaff_EBX + 0x1e) | 0x20;
          return pbVar5 + 1;
        }
        return pbVar5;
      }
      if (bVar2 != 0x68) {
        return pbVar5;
      }
      *(byte *)(unaff_EBX + 0x1e) = *(byte *)(unaff_EBX + 0x1e) | 0x10;
    }
    pbVar5 = pbVar1;
  }
  return pbVar5;
}

/* 00425614 | FUN_00425614 | verified
 * Parse printf alignment, sign, alternate-form and zero-fill flags.
 */
// [UHARC function map]
// Original: FUN_00425614 @ 00425614
// Responsibility: Parse printf alignment, sign, alternate-form and zero-fill flags.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28622: Loops over -, #, +, space and 0,
// setting bits in state+0x1e and padding byte +0x16.
// [/UHARC function map]

void __fastcall crt_parse_format_flags(undefined4 param_1,int param_2)

{
  byte bVar1;
  char *in_EAX;
  char cVar2;
  
  *(undefined2 *)(param_2 + 0x1e) = 0;
  cVar2 = *in_EAX;
  if (cVar2 != '-') goto LAB_00425629;
  *(byte *)(param_2 + 0x1e) = *(byte *)(param_2 + 0x1e) | 8;
  while( true ) {
    while( true ) {
      while( true ) {
        while( true ) {
          while( true ) {
            in_EAX = in_EAX + 1;
            cVar2 = *in_EAX;
            if (cVar2 != '-') break;
            *(byte *)(param_2 + 0x1e) = *(byte *)(param_2 + 0x1e) | 8;
          }
LAB_00425629:
          if (cVar2 != '#') break;
          *(byte *)(param_2 + 0x1e) = *(byte *)(param_2 + 0x1e) | 1;
        }
        if (cVar2 != '+') break;
        bVar1 = *(byte *)(param_2 + 0x1e);
        *(byte *)(param_2 + 0x1e) = bVar1 | 4;
        *(byte *)(param_2 + 0x1e) = bVar1 & 0xfd | 4;
      }
      if (cVar2 != ' ') break;
      if ((*(byte *)(param_2 + 0x1e) & 4) == 0) {
        *(byte *)(param_2 + 0x1e) = *(byte *)(param_2 + 0x1e) | 2;
      }
    }
    if (cVar2 != '0') break;
    *(undefined1 *)(param_2 + 0x16) = 0x30;
  }
  return;
}

/* 0042567c | FUN_0042567c | verified
 * Measure a byte string up to a supplied bound.
 */
// [UHARC function map]
// Original: FUN_0042567c @ 0042567c
// Responsibility: Measure a byte string up to a supplied bound.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28665: Byte loop advances until NUL or
// count equals incoming bound; result returned in register despite decompiler void signature.
// [/UHARC function map]

void crt_bounded_string_length(void)

{
  char cVar1;
  char *in_EAX;
  int iVar2;
  int unaff_EBX;
  
  for (iVar2 = 0; (cVar1 = *in_EAX, in_EAX = in_EAX + 1, cVar1 != '\0' && (iVar2 != unaff_EBX));
      iVar2 = iVar2 + 1) {
  }
  return;
}

/* 004256a0 | FUN_004256a0 | verified
 * Measure encoded byte length of a wide string for formatting.
 */
// [UHARC function map]
// Original: FUN_004256a0 @ 004256a0
// Responsibility: Measure encoded byte length of a wide string for formatting.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28681: Walks ushort string and calls
// wide-character conversion 0x42d3f0, accumulates converted byte widths and honors limit.
// [/UHARC function map]

void crt_wide_string_multibyte_length(void)

{
  ushort uVar1;
  ushort *in_EAX;
  int iVar2;
  int iVar3;
  int extraout_ECX;
  int extraout_ECX_00;
  int unaff_EBX;
  
  iVar3 = 0;
  if (unaff_EBX == -1) {
    while (uVar1 = *in_EAX, uVar1 != 0) {
      in_EAX = in_EAX + 1;
      iVar2 = crt_wctomb(iVar3,(uint)uVar1);
      iVar3 = extraout_ECX;
      if (iVar2 != -1) {
        iVar3 = extraout_ECX + iVar2;
      }
    }
  }
  else {
    while ((*in_EAX != 0 && (iVar3 <= unaff_EBX))) {
      uVar1 = *in_EAX;
      in_EAX = in_EAX + 1;
      iVar2 = crt_wctomb(iVar3,(uint)uVar1);
      iVar3 = extraout_ECX_00;
      if (iVar2 != -1) {
        iVar3 = extraout_ECX_00 + iVar2;
      }
    }
  }
  return;
}

/* 0042570c | FUN_0042570c | verified
 * Convert integer digits and left-pad them with zeroes to fixed width.
 */
// [UHARC function map]
// Original: FUN_0042570c @ 0042570c
// Responsibility: Convert integer digits and left-pad them with zeroes to fixed width.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28719: Calls integer conversion
// 0x42d47c, measures produced string, shifts digits right and fills leading positions with 0 before
// NUL.
// [/UHARC function map]

void __fastcall crt_format_zero_padded_integer(undefined4 param_1,char *param_2)

{
  char *pcVar1;
  char cVar2;
  int iVar3;
  uint uVar4;
  char *pcVar5;
  int unaff_EBX;
  char *pcVar6;
  
  crt_itoa(param_1,param_2);
  uVar4 = 0xffffffff;
  pcVar5 = param_2;
  do {
    if (uVar4 == 0) break;
    uVar4 = uVar4 - 1;
    cVar2 = *pcVar5;
    pcVar5 = pcVar5 + 1;
  } while (cVar2 != '\0');
  iVar3 = unaff_EBX + -1;
  if (~uVar4 - 1 != 0) {
    pcVar5 = param_2 + (~uVar4 - 1);
    pcVar6 = param_2 + iVar3;
    do {
      pcVar1 = pcVar5 + -1;
      pcVar5 = pcVar5 + -1;
      iVar3 = iVar3 + -1;
      *pcVar6 = *pcVar1;
      pcVar6 = pcVar6 + -1;
    } while (pcVar5 != param_2);
  }
  pcVar5 = param_2 + iVar3;
  for (; -1 < iVar3; iVar3 = iVar3 + -1) {
    *pcVar5 = '0';
    pcVar5 = pcVar5 + -1;
  }
  param_2[unaff_EBX] = '\0';
  return;
}

/* 00425770 | FUN_00425770 | verified
 * Format signed 16.16 fixed-point data as rounded decimal text.
 */
// [UHARC function map]
// Original: FUN_00425770 @ 00425770
// Responsibility: Format signed 16.16 fixed-point data as rounded decimal text.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28762: Writes sign, converts integer
// part, repeatedly multiplies low 16-bit fraction by 10 and emits high-16 digits; rounds on
// fractional bit 0x8000 with carry propagation.
// [/UHARC function map]

void __fastcall crt_format_fixed16_decimal(undefined4 param_1,uint param_2)

{
  char cVar1;
  undefined1 *in_EAX;
  int iVar2;
  undefined1 *puVar3;
  char *extraout_ECX;
  char *pcVar4;
  char *pcVar5;
  uint uVar6;
  int unaff_EBX;
  undefined4 local_14;
  
  puVar3 = in_EAX;
  local_14 = param_2;
  if ((int)param_2 < 0) {
    local_14 = -param_2;
    puVar3 = in_EAX + 1;
    *in_EAX = 0x2d;
  }
  if (*(int *)(unaff_EBX + 8) == -1) {
    *(undefined4 *)(unaff_EBX + 8) = 4;
  }
  crt_itoa(puVar3,puVar3);
  cVar1 = *extraout_ECX;
  pcVar4 = extraout_ECX;
  while (cVar1 != '\0') {
    pcVar5 = pcVar4 + 1;
    pcVar4 = pcVar4 + 1;
    cVar1 = *pcVar5;
  }
  if (*(int *)(unaff_EBX + 8) != 0) {
    *pcVar4 = '.';
    iVar2 = 0;
    pcVar4 = pcVar4 + 1;
    if (0 < *(int *)(unaff_EBX + 8)) {
      do {
        local_14 = local_14 & 0xffff;
        uVar6 = local_14 * 10;
        local_14._2_1_ = (char)(uVar6 >> 0x10);
        *pcVar4 = local_14._2_1_ + '0';
        iVar2 = iVar2 + 1;
        pcVar4 = pcVar4 + 1;
        local_14 = uVar6;
      } while (iVar2 < *(int *)(unaff_EBX + 8));
    }
    *pcVar4 = '\0';
  }
  if ((local_14 & 0x8000) == 0) {
    return;
  }
  while( true ) {
    if (pcVar4 == extraout_ECX) {
      pcVar4 = extraout_ECX + 1;
      *extraout_ECX = '1';
      cVar1 = *pcVar4;
      while (cVar1 == '0') {
        pcVar5 = pcVar4 + 1;
        pcVar4 = pcVar4 + 1;
        cVar1 = *pcVar5;
      }
      if (*pcVar4 == '.') {
        *pcVar4 = '0';
        pcVar4[1] = '.';
        pcVar5 = pcVar4 + 2;
        pcVar4 = pcVar4 + 2;
        cVar1 = *pcVar5;
        while (cVar1 == '0') {
          pcVar5 = pcVar4 + 1;
          pcVar4 = pcVar4 + 1;
          cVar1 = *pcVar5;
        }
      }
      *pcVar4 = '0';
      pcVar4[1] = '\0';
      return;
    }
    pcVar5 = pcVar4 + -1;
    if (pcVar4[-1] == '.') {
      pcVar5 = pcVar4 + -2;
    }
    if (*pcVar5 != '9') break;
    *pcVar5 = '0';
    pcVar4 = pcVar5;
  }
  *pcVar5 = *pcVar5 + '\x01';
  return;
}

/* 0042586c | FUN_0042586c | probable
 * Invoke the installed floating-point formatter with adjusted format state.
 */
// [UHARC function map]
// Original: FUN_0042586c @ 0042586c
// Responsibility: Invoke the installed floating-point formatter with adjusted format state.
// Module: runtime_format
// Confidence: probable
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28854: Copies flags, temporarily sets
// state+0x17 to 0xff, invokes pointer 0x4471f8, restores prior value. Called from generic
// conversion dispatcher; exact format mode ABI remains obscured.
// [/UHARC function map]

void __fastcall crt_dispatch_float_format(undefined4 param_1)

{
  int extraout_ECX;
  int unaff_EBX;
  undefined1 uVar1;
  
  uVar1 = *(undefined1 *)(unaff_EBX + 0x17);
  *(undefined1 *)(unaff_EBX + 0x14) = *(undefined1 *)(unaff_EBX + 0x1e);
  *(undefined1 *)(unaff_EBX + 0x17) = 0xff;
  (*(code *)PTR_crt_report_fatal_runtime_failure_004471f8)(uVar1,param_1);
  *(undefined1 *)(extraout_ECX + 0x17) = uVar1;
  return;
}

/* 00425898 | FUN_00425898 | verified
 * Adjust zero-padding count to fill the requested field width.
 */
// [UHARC function map]
// Original: FUN_00425898 @ 00425898
// Responsibility: Adjust zero-padding count to fill the requested field width.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28871: Checks no left alignment and pad
// character 0; subtracts all formatted component lengths from width and adds remaining padding.
// [/UHARC function map]

void crt_apply_format_zero_padding(void)

{
  int in_EAX;
  int iVar1;
  
  if (((*(byte *)(in_EAX + 0x1e) & 8) == 0) && (*(char *)(in_EAX + 0x16) == '0')) {
    iVar1 = (((((*(int *)(in_EAX + 4) - *(int *)(in_EAX + 0x20)) - *(int *)(in_EAX + 0x24)) -
              *(int *)(in_EAX + 0x28)) - *(int *)(in_EAX + 0x2c)) - *(int *)(in_EAX + 0x30)) -
            *(int *)(in_EAX + 0x34);
    if (0 < iVar1) {
      *(int *)(in_EAX + 0x24) = *(int *)(in_EAX + 0x24) + iVar1;
    }
  }
  return;
}

/* 004258dc | FUN_004258dc | verified
 * Emit a wide string as multibyte characters through the formatting callback.
 */
// [UHARC function map]
// Original: FUN_004258dc @ 004258dc
// Responsibility: Emit a wide string as multibyte characters through the formatting callback.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28890: Converts ushort characters with
// 0x42d3f0, respects remaining byte precision and emits each converted byte through callback.
// [/UHARC function map]

void __fastcall crt_emit_wide_format_string(undefined *param_1)

{
  ushort uVar1;
  int iVar2;
  ushort *in_EAX;
  undefined *puVar3;
  undefined *extraout_ECX;
  int unaff_EBX;
  
  iVar2 = *(int *)(unaff_EBX + 0x28);
  puVar3 = param_1;
  do {
    if (iVar2 < 1) {
      return;
    }
    uVar1 = *in_EAX;
    in_EAX = in_EAX + 1;
    puVar3 = (undefined *)crt_wctomb(puVar3,(uint)uVar1);
    if (puVar3 != (undefined *)0xffffffff) {
      if (*(int *)(unaff_EBX + 0x28) < (int)puVar3) {
        *(undefined4 *)(unaff_EBX + 0x28) = 0;
        return;
      }
      while (puVar3 = puVar3 + -1, puVar3 != (undefined *)0xffffffff) {
        (*(code *)param_1)();
        *(int *)(unaff_EBX + 0x28) = *(int *)(unaff_EBX + 0x28) + -1;
        puVar3 = extraout_ECX;
      }
    }
    iVar2 = *(int *)(unaff_EBX + 0x28);
  } while( true );
}

/* 00425940 | FUN_00425940 | verified
 * Convert one printf argument into formatted pieces and lengths.
 */
// [UHARC function map]
// Original: FUN_00425940 @ 00425940
// Responsibility: Convert one printf argument into formatted pieces and lengths.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28926: Large conversion dispatcher
// called by 0x425120; reads varargs, handles integer/floating/character/string conversions,
// width/precision and invokes specialized helpers including 0x425770/0x42586c.
// [/UHARC function map]

ulonglong __fastcall crt_convert_format_argument(undefined4 param_1,int *param_2)

{
  byte bVar1;
  int *piVar2;
  uint *puVar3;
  undefined4 *puVar4;
  int iVar5;
  ushort *puVar6;
  uint uVar7;
  byte *in_EAX;
  int iVar8;
  byte *pbVar9;
  int iVar10;
  undefined4 uVar11;
  int extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int extraout_ECX_04;
  int extraout_ECX_05;
  int extraout_ECX_06;
  int extraout_ECX_07;
  int extraout_ECX_08;
  int extraout_ECX_09;
  int unaff_EBX;
  uint uVar12;
  short in_DS;
  uint local_20;
  undefined2 local_1c;
  undefined1 uStack_1a;
  byte bStack_19;
  short local_18;
  short sStack_16;
  byte local_14;
  byte local_13;
  
  uVar12 = CONCAT22(sStack_16,local_18);
  *(undefined4 *)(unaff_EBX + 0x20) = 0;
  *(undefined4 *)(unaff_EBX + 0x24) = 0;
  *(undefined4 *)(unaff_EBX + 0x28) = 0;
  *(undefined4 *)(unaff_EBX + 0x2c) = 0;
  *(undefined4 *)(unaff_EBX + 0x30) = 0;
  bVar1 = *(byte *)(unaff_EBX + 0x15);
  *(undefined4 *)(unaff_EBX + 0x34) = 0;
  if (bVar1 < 0x69) {
    uVar12 = CONCAT22(sStack_16,local_18);
    if (0x57 < bVar1) {
      if (bVar1 < 0x59) goto LAB_004259b3;
      uVar12 = CONCAT22(sStack_16,local_18);
      if (bVar1 == 100) goto LAB_00425a1a;
    }
    goto LAB_00425af7;
  }
  if (bVar1 < 0x6a) {
LAB_00425a1a:
    if ((*(byte *)(unaff_EBX + 0x1f) & 1) == 0) {
      if ((*(byte *)(unaff_EBX + 0x1e) & 0x20) == 0) {
        puVar4 = (undefined4 *)*param_2;
        *param_2 = (int)(puVar4 + 1);
        uVar11 = *puVar4;
        local_18 = (short)uVar11;
        sStack_16 = (short)((uint)uVar11 >> 0x10);
        if ((*(byte *)(unaff_EBX + 0x1e) & 0x10) == 0) goto LAB_00425a70;
        iVar10 = (int)local_18;
      }
      else {
        piVar2 = (int *)*param_2;
        *param_2 = (int)(piVar2 + 1);
        iVar10 = *piVar2;
      }
      local_18 = (short)iVar10;
      sStack_16 = (short)((uint)iVar10 >> 0x10);
    }
    else {
      puVar3 = (uint *)*param_2;
      *param_2 = (int)(puVar3 + 1);
      local_20 = *puVar3;
      puVar4 = (undefined4 *)*param_2;
      *param_2 = (int)(puVar4 + 1);
      uVar11 = *puVar4;
      local_1c = (undefined2)uVar11;
      uStack_1a = (undefined1)((uint)uVar11 >> 0x10);
      bStack_19 = (byte)((uint)uVar11 >> 0x18);
    }
LAB_00425a70:
    if ((*(byte *)(unaff_EBX + 0x1f) & 1) == 0) {
      if (-1 < sStack_16) goto LAB_00425ad0;
    }
    else if ((bStack_19 & 0x80) == 0) {
LAB_00425ad0:
      if ((*(byte *)(unaff_EBX + 0x1e) & 4) == 0) {
        uVar12 = CONCAT22(sStack_16,local_18);
        if ((*(byte *)(unaff_EBX + 0x1e) & 2) != 0) {
          iVar10 = *(int *)(unaff_EBX + 0x20);
          *(int *)(unaff_EBX + 0x20) = iVar10 + 1;
          in_EAX[iVar10] = 0x20;
          uVar12 = CONCAT22(sStack_16,local_18);
        }
      }
      else {
        iVar10 = *(int *)(unaff_EBX + 0x20);
        *(int *)(unaff_EBX + 0x20) = iVar10 + 1;
        in_EAX[iVar10] = 0x2b;
        uVar12 = CONCAT22(sStack_16,local_18);
      }
      goto LAB_00425af7;
    }
    iVar10 = *(int *)(unaff_EBX + 0x20);
    *(int *)(unaff_EBX + 0x20) = iVar10 + 1;
    in_EAX[iVar10] = 0x2d;
    if ((*(byte *)(unaff_EBX + 0x1f) & 1) == 0) {
      uVar12 = -CONCAT22(sStack_16,local_18);
    }
    else {
      uVar12 = ~CONCAT13(bStack_19,CONCAT12(uStack_1a,local_1c));
      local_20 = ~local_20 + 1;
      if (local_20 == 0) {
        uVar12 = uVar12 + 1;
      }
      local_1c = (undefined2)uVar12;
      uStack_1a = (undefined1)(uVar12 >> 0x10);
      bStack_19 = (byte)(uVar12 >> 0x18);
      uVar12 = CONCAT22(sStack_16,local_18);
    }
  }
  else if (bVar1 < 0x75) {
    uVar12 = CONCAT22(sStack_16,local_18);
    if (bVar1 == 0x6f) goto LAB_004259b3;
  }
  else if ((bVar1 < 0x76) || (bVar1 == 0x78)) {
LAB_004259b3:
    if ((*(byte *)(unaff_EBX + 0x1f) & 1) == 0) {
      if ((*(byte *)(unaff_EBX + 0x1e) & 0x20) == 0) {
        puVar3 = (uint *)*param_2;
        *param_2 = (int)(puVar3 + 1);
        uVar12 = *puVar3;
        if ((*(byte *)(unaff_EBX + 0x1e) & 0x10) != 0) {
          uVar12 = uVar12 & 0xffff;
        }
      }
      else {
        puVar3 = (uint *)*param_2;
        *param_2 = (int)(puVar3 + 1);
        uVar12 = *puVar3;
      }
    }
    else {
      puVar3 = (uint *)*param_2;
      *param_2 = (int)(puVar3 + 1);
      local_20 = *puVar3;
      puVar4 = (undefined4 *)*param_2;
      *param_2 = (int)(puVar4 + 1);
      uVar11 = *puVar4;
      local_1c = (undefined2)uVar11;
      uStack_1a = (undefined1)((uint)uVar11 >> 0x10);
      bStack_19 = (byte)((uint)uVar11 >> 0x18);
      uVar12 = CONCAT22(sStack_16,local_18);
    }
  }
LAB_00425af7:
  bVar1 = *(byte *)(unaff_EBX + 0x15);
  if (99 < bVar1) {
    if (100 < bVar1) {
      if (bVar1 < 0x6f) {
        if (bVar1 < 0x66) goto LAB_00425bea;
        if (bVar1 < 0x67) goto LAB_00425bb5;
        if (bVar1 < 0x68) goto LAB_00425bea;
        if (bVar1 == 0x69) goto LAB_00425d14;
      }
      else {
        if (bVar1 < 0x70) {
LAB_00425cf4:
          if ((*(char *)(unaff_EBX + 0x15) == 'o') && ((*(byte *)(unaff_EBX + 0x1e) & 1) != 0)) {
            iVar10 = *(int *)(unaff_EBX + 0x20);
            *(int *)(unaff_EBX + 0x20) = iVar10 + 1;
            in_EAX[iVar10] = 0x30;
          }
          goto LAB_00425d14;
        }
        if (bVar1 < 0x73) {
          if (bVar1 == 0x70) goto LAB_00425dd5;
        }
        else {
          if (bVar1 < 0x74) goto LAB_00425c0d;
          if (0x74 < bVar1) {
            if (bVar1 < 0x76) goto LAB_00425d14;
            if (bVar1 == 0x78) goto LAB_00425caf;
          }
        }
      }
LAB_00425f35:
      *(undefined4 *)(unaff_EBX + 4) = 0;
      *in_EAX = *(byte *)(unaff_EBX + 0x15);
      *(undefined4 *)(unaff_EBX + 0x20) = 1;
      goto LAB_00425f48;
    }
LAB_00425d14:
    if (*(int *)(unaff_EBX + 8) != -1) {
      *(undefined1 *)(unaff_EBX + 0x16) = 0x20;
    }
    pbVar9 = in_EAX + *(int *)(unaff_EBX + 0x20);
    if ((*(byte *)(unaff_EBX + 0x1f) & 1) == 0) {
      if ((*(int *)(unaff_EBX + 8) != 0) || (uVar12 != 0)) {
        crt_ultoa(unaff_EBX,(char *)(in_EAX + *(int *)(unaff_EBX + 0x20)));
        if (*(char *)(extraout_ECX_03 + 0x15) == 'X') {
          crt_uppercase_ascii_string_in_place();
        }
        goto LAB_00425d97;
      }
      *pbVar9 = 0;
      iVar10 = 0;
    }
    else if (((*(int *)(unaff_EBX + 8) == 0) && (local_20 == 0)) &&
            (CONCAT13(bStack_19,CONCAT12(uStack_1a,local_1c)) == 0)) {
      *pbVar9 = 0;
      iVar10 = 0;
    }
    else {
      crt_uint64_to_string(unaff_EBX,(char *)(in_EAX + *(int *)(unaff_EBX + 0x20)));
      if (*(char *)(extraout_ECX_02 + 0x15) == 'X') {
        crt_uppercase_ascii_string_in_place();
      }
LAB_00425d97:
      iVar10 = crt_bounded_string_length();
      unaff_EBX = extraout_ECX_04;
    }
    *(int *)(unaff_EBX + 0x28) = iVar10;
    if (iVar10 < *(int *)(unaff_EBX + 8)) {
      *(int *)(unaff_EBX + 0x24) = *(int *)(unaff_EBX + 8) - iVar10;
    }
    in_EAX = pbVar9;
    if (*(int *)(unaff_EBX + 8) == -1) {
      crt_apply_format_zero_padding();
      return (ulonglong)CONCAT24(in_DS,pbVar9);
    }
    goto LAB_00425f48;
  }
  if (bVar1 < 0x47) {
    if (0x44 < bVar1) {
      if (bVar1 < 0x46) goto LAB_00425bea;
LAB_00425bb5:
      if ((*(byte *)(unaff_EBX + 0x1e) & 0x10) == 0) {
LAB_00425bea:
        crt_dispatch_float_format(unaff_EBX);
        crt_apply_format_zero_padding();
        return (ulonglong)CONCAT24(in_DS,in_EAX + 1);
      }
      puVar3 = (uint *)*param_2;
      *param_2 = (int)(puVar3 + 1);
      crt_format_fixed16_decimal(unaff_EBX,*puVar3);
      uVar11 = crt_bounded_string_length();
      *(undefined4 *)(extraout_ECX + 0x28) = uVar11;
      goto LAB_00425f48;
    }
    if (bVar1 == 0x43) {
      puVar6 = (ushort *)*param_2;
      *param_2 = (int)(puVar6 + 2);
      iVar10 = crt_wctomb(unaff_EBX,(uint)*puVar6);
      if (iVar10 == -1) {
        *(undefined4 *)(extraout_ECX_09 + 0x20) = 0;
        return (ulonglong)CONCAT24(in_DS,in_EAX);
      }
      *(int *)(extraout_ECX_09 + 0x20) = iVar10;
      return (ulonglong)CONCAT24(in_DS,in_EAX);
    }
    goto LAB_00425f35;
  }
  if (bVar1 < 0x48) goto LAB_00425bea;
  if (bVar1 < 0x53) {
    if (bVar1 == 0x50) {
LAB_00425dd5:
      if (*(int *)(unaff_EBX + 4) == 0) {
        if ((*(byte *)(unaff_EBX + 0x1e) & 0x80) == 0) {
          *(undefined4 *)(unaff_EBX + 4) = 8;
        }
        else {
          *(undefined4 *)(unaff_EBX + 4) = 0xd;
        }
      }
      *(byte *)(unaff_EBX + 0x1e) = *(byte *)(unaff_EBX + 0x1e) & 0xf9;
      iVar10 = *param_2;
      *param_2 = iVar10 + 4;
      if ((*(byte *)(unaff_EBX + 0x1e) & 0x80) == 0) {
        pbVar9 = in_EAX;
      }
      else {
        *param_2 = iVar10 + 8;
        crt_format_zero_padded_integer(unaff_EBX,(char *)in_EAX);
        in_EAX[4] = 0x3a;
        unaff_EBX = extraout_ECX_05;
        pbVar9 = in_EAX + 5;
      }
      crt_format_zero_padded_integer(unaff_EBX,(char *)pbVar9);
      if (*(char *)(extraout_ECX_06 + 0x15) == 'P') {
        crt_uppercase_ascii_string_in_place();
      }
      uVar11 = crt_bounded_string_length();
      *(undefined4 *)(extraout_ECX_07 + 0x20) = uVar11;
      return (ulonglong)CONCAT24(in_DS,in_EAX);
    }
    goto LAB_00425f35;
  }
  if (0x53 < bVar1) {
    if (0x57 < bVar1) {
      if (bVar1 < 0x59) {
LAB_00425caf:
        if ((*(byte *)(unaff_EBX + 0x1e) & 1) == 0) goto LAB_00425cf4;
        uVar7 = uVar12;
        if ((*(byte *)(unaff_EBX + 0x1f) & 1) == 0) {
joined_r0x00425ccf:
          if (uVar7 == 0) goto LAB_00425cf4;
        }
        else if (local_20 == 0) {
          uVar7 = CONCAT13(bStack_19,CONCAT12(uStack_1a,local_1c));
          goto joined_r0x00425ccf;
        }
        iVar10 = *(int *)(unaff_EBX + 0x20);
        *(int *)(unaff_EBX + 0x20) = iVar10 + 1;
        in_EAX[iVar10] = 0x30;
        iVar10 = *(int *)(unaff_EBX + 0x20);
        *(int *)(unaff_EBX + 0x20) = iVar10 + 1;
        in_EAX[iVar10] = *(byte *)(unaff_EBX + 0x15);
        goto LAB_00425cf4;
      }
      if (bVar1 == 99) {
        *(undefined4 *)(unaff_EBX + 0x20) = 1;
        if ((*(byte *)(unaff_EBX + 0x1e) & 0x20) == 0) {
          pbVar9 = (byte *)*param_2;
          *param_2 = (int)(pbVar9 + 4);
          *in_EAX = *pbVar9;
          return (ulonglong)CONCAT24(in_DS,in_EAX);
        }
        puVar6 = (ushort *)*param_2;
        *param_2 = (int)(puVar6 + 2);
        iVar8 = crt_wctomb(unaff_EBX,(uint)*puVar6);
        iVar10 = DAT_00489b00;
        if (((iVar8 != -1) && (*in_EAX = local_14, iVar10 != 0)) &&
           (((&DAT_00489b11)[local_14] & 1) != 0)) {
          in_EAX[1] = local_13;
          *(int *)(extraout_ECX_08 + 0x20) = *(int *)(extraout_ECX_08 + 0x20) + 1;
          return (ulonglong)CONCAT24(in_DS,in_EAX);
        }
        goto LAB_00425f48;
      }
    }
    goto LAB_00425f35;
  }
LAB_00425c0d:
  *in_EAX = 0;
  if ((*(byte *)(unaff_EBX + 0x1e) & 0x80) == 0) {
    if ((*(byte *)(unaff_EBX + 0x1e) & 0x40) == 0) {
      puVar4 = (undefined4 *)*param_2;
      *param_2 = (int)(puVar4 + 1);
      pbVar9 = (byte *)*puVar4;
    }
    else {
      puVar4 = (undefined4 *)*param_2;
      *param_2 = (int)(puVar4 + 1);
      pbVar9 = (byte *)*puVar4;
    }
    if (pbVar9 != (byte *)0x0) {
      in_EAX = pbVar9;
    }
  }
  else {
    puVar4 = (undefined4 *)*param_2;
    *param_2 = (int)(puVar4 + 2);
    if ((byte *)*puVar4 == (byte *)0x0) {
      if (*(short *)(puVar4 + 1) == 0) goto LAB_00425c5c;
    }
    in_EAX = (byte *)*puVar4;
    in_DS = *(short *)(puVar4 + 1);
  }
LAB_00425c5c:
  if (*(char *)(unaff_EBX + 0x15) == 'S') {
    if ((*(byte *)(unaff_EBX + 0x1e) & 0x10) != 0) goto LAB_00425c7e;
LAB_00425c70:
    iVar8 = crt_wide_string_multibyte_length();
    iVar10 = extraout_ECX_00;
  }
  else {
    if ((*(byte *)(unaff_EBX + 0x1e) & 0x20) != 0) goto LAB_00425c70;
LAB_00425c7e:
    iVar8 = crt_bounded_string_length();
    iVar10 = extraout_ECX_01;
  }
  iVar5 = *(int *)(iVar10 + 8);
  *(int *)(iVar10 + 0x28) = iVar8;
  if ((-1 < iVar5) && (iVar5 < iVar8)) {
    *(int *)(iVar10 + 0x28) = iVar5;
    return (ulonglong)CONCAT24(in_DS,in_EAX);
  }
LAB_00425f48:
  return (ulonglong)CONCAT24(in_DS,in_EAX);
}

/* 00425f94 | FUN_00425f94 | verified
 * Format into a string buffer and append NUL.
 */
// [UHARC function map]
// Original: FUN_00425f94 @ 00425f94
// Responsibility: Format into a string buffer and append NUL.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29345: Calls generic formatter 0x425120
// using buffer-output callback LAB_00425f80, writes terminator at destination+returned length.
// [/UHARC function map]

void __fastcall crt_format_to_string(undefined4 param_1,byte *param_2)

{
  int in_EAX;
  int iVar1;
  
  iVar1 = crt_format_to_callback(&LAB_00425f80,param_2);
  *(undefined1 *)(in_EAX + iVar1) = 0;
  return;
}

/* 00425fc4 | FUN_00425fc4 | verified
 * Format to a locked runtime stream while managing buffering flags.
 */
// [UHARC function map]
// Original: FUN_00425fc4 @ 00425fc4
// Responsibility: Format to a locked runtime stream while managing buffering flags.
// Module: runtime_format
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29358: Validates stream state,
// allocates buffer if needed, invokes 0x425120 with stream callback LAB_00425fb0, conditionally
// flushes and restores flags.
// [/UHARC function map]

undefined4 crt_format_to_stream(void)

{
  int iVar1;
  uint uVar2;
  int in_EAX;
  undefined4 uVar3;
  byte bVar4;
  undefined4 extraout_ECX;
  byte *extraout_EDX;
  byte *extraout_EDX_00;
  byte *pbVar5;
  undefined4 extraout_EDX_01;
  bool bVar6;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  iVar1 = *(int *)(*(int *)(in_EAX + 8) + 0xc);
  if (iVar1 != 1) {
    if (iVar1 != 0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
      return 0;
    }
    *(undefined4 *)(*(int *)(in_EAX + 8) + 0xc) = 1;
  }
  uVar2 = *(uint *)(in_EAX + 0xc);
  *(byte *)(in_EAX + 0xc) = *(byte *)(in_EAX + 0xc) & 0xcf;
  pbVar5 = extraout_EDX;
  if (*(int *)(*(int *)(in_EAX + 8) + 8) == 0) {
    crt_allocate_stream_buffer(0);
    pbVar5 = extraout_EDX_00;
  }
  bVar6 = (*(byte *)(in_EAX + 0xd) & 4) != 0;
  if (bVar6) {
    bVar4 = *(byte *)(in_EAX + 0xd) & 0xfa;
    *(byte *)(in_EAX + 0xd) = bVar4;
    *(byte *)(in_EAX + 0xd) = bVar4 | 1;
  }
  uVar3 = crt_format_to_callback(&LAB_00425fb0,pbVar5);
  if (bVar6) {
    bVar4 = *(byte *)(in_EAX + 0xd) & 0xfa;
    *(byte *)(in_EAX + 0xd) = bVar4;
    *(byte *)(in_EAX + 0xd) = bVar4 | 4;
    crt_flush_stream(extraout_ECX,uVar3);
  }
  *(uint *)(in_EAX + 0xc) = *(uint *)(in_EAX + 0xc) | uVar2 & 0x30;
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  return extraout_EDX_01;
}
