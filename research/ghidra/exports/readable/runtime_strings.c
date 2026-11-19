/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040c530 | FUN_0040c530 | verified
 * Convert ASCII lowercase letters to uppercase.
 */
// [UHARC function map]
// Original: FUN_0040c530 @ 0040c530
// Responsibility: Convert ASCII lowercase letters to uppercase.
// Module: runtime_strings
// Confidence: verified
// Evidence: Canonical PE instructions 0040c530..0040c53d compare EAX with 0x61 and 0x7a and
// subtract 0x20 only inside that range; the decompiler omits register-only return computation.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10473; function index body size 14 bytes.
// [/UHARC function map]

void crt_toupper_ascii(void)

{
  return;
}

/* 0040d040 | FUN_0040d040 | verified
 * Compare two NUL-terminated byte strings.
 */
// [UHARC function map]
// Original: FUN_0040d040 @ 0040d040
// Responsibility: Compare two NUL-terminated byte strings.
// Module: runtime_strings
// Confidence: verified
// Evidence: Word-at-a-time equality with 0xfefefeff/0x80808080 zero-byte detection then
// unsigned-byte ordering.; research/ghidra/exports/uharc-unpacked-decomp.c:11423; function index
// body size 161 bytes.
// [/UHARC function map]

uint __fastcall crt_strcmp(undefined4 param_1,uint *param_2)

{
  byte bVar1;
  uint *in_EAX;
  uint uVar2;
  byte bVar3;
  uint uVar4;
  bool bVar5;
  
  if (in_EAX != param_2) {
    do {
      uVar2 = *in_EAX;
      uVar4 = *param_2;
      if (uVar4 != uVar2) {
LAB_0040d0b9:
        bVar1 = (byte)uVar2;
        bVar5 = bVar1 < (byte)uVar4;
        if (bVar1 == (byte)uVar4) {
          if (bVar1 == 0) {
            return 0;
          }
          bVar1 = (byte)(uVar2 >> 8);
          bVar3 = (byte)(uVar4 >> 8);
          bVar5 = bVar1 < bVar3;
          if (bVar1 == bVar3) {
            if (bVar1 == 0) {
              return 0;
            }
            bVar1 = (byte)(uVar2 >> 0x10);
            bVar3 = (byte)(uVar4 >> 0x10);
            bVar5 = bVar1 < bVar3;
            if (bVar1 == bVar3) {
              if (bVar1 == 0) {
                return 0;
              }
              bVar5 = (byte)(uVar2 >> 0x18) < (byte)(uVar4 >> 0x18);
            }
          }
        }
        return -(uint)bVar5 | 1;
      }
      if ((uVar2 + 0xfefefeff & ~uVar4 & 0x80808080) != 0) {
        return 0;
      }
      uVar2 = in_EAX[1];
      uVar4 = param_2[1];
      if (uVar4 != uVar2) goto LAB_0040d0b9;
      if ((uVar2 + 0xfefefeff & ~uVar4 & 0x80808080) != 0) {
        return 0;
      }
      uVar2 = in_EAX[2];
      uVar4 = param_2[2];
      if (uVar4 != uVar2) goto LAB_0040d0b9;
      if ((uVar2 + 0xfefefeff & ~uVar4 & 0x80808080) != 0) {
        return 0;
      }
      uVar2 = in_EAX[3];
      uVar4 = param_2[3];
      if (uVar4 != uVar2) goto LAB_0040d0b9;
      in_EAX = in_EAX + 4;
      param_2 = param_2 + 4;
    } while ((uVar2 + 0xfefefeff & ~uVar4 & 0x80808080) == 0);
  }
  return 0;
}

/* 0040d3b0 | FUN_0040d3b0 | verified
 * Convert a decimal ASCII string to signed integer.
 */
// [UHARC function map]
// Original: FUN_0040d3b0 @ 0040d3b0
// Responsibility: Convert a decimal ASCII string to signed integer.
// Module: runtime_strings
// Confidence: verified
// Evidence: Skips ctype whitespace, optional +/- and accumulates digit*10 before applying sign.;
// research/ghidra/exports/uharc-unpacked-decomp.c:11719; function index body size 71 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_atoi(undefined4 param_1,undefined4 param_2)

{
  byte bVar1;
  byte bVar2;
  byte *in_EAX;
  int iVar3;
  
  while (bVar1 = *in_EAX, ((&DAT_0043e3ad)[bVar1] & 2) != 0) {
    in_EAX = in_EAX + 1;
  }
  if ((bVar1 == 0x2b) || (bVar1 == 0x2d)) {
    in_EAX = in_EAX + 1;
  }
  iVar3 = 0;
  while (bVar2 = *in_EAX, ((&DAT_0043e3ad)[bVar2] & 0x20) != 0) {
    in_EAX = in_EAX + 1;
    iVar3 = iVar3 * 10 + (uint)bVar2 + -0x30;
  }
  if (bVar1 == 0x2d) {
    iVar3 = -iVar3;
  }
  return CONCAT44(param_2,iVar3);
}

/* 0040d960 | FUN_0040d960 | verified
 * Find an environment-variable value.
 */
// [UHARC function map]
// Original: FUN_0040d960 @ 0040d960
// Responsibility: Find an environment-variable value.
// Module: runtime_strings
// Confidence: verified
// Evidence: Walks DAT_00489244, compares name and requires '=' then returns pointer after
// separator.; research/ghidra/exports/uharc-unpacked-decomp.c:12065; function index body size 90
// bytes.
// [/UHARC function map]

undefined8 __fastcall crt_getenv(undefined4 param_1,undefined4 param_2)

{
  byte bVar1;
  byte *in_EAX;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int extraout_ECX;
  int *piVar5;
  byte *pbVar6;
  
  if ((DAT_00489244 != (int *)0x0) && (in_EAX != (byte *)0x0)) {
    uVar4 = 0xffffffff;
    pbVar6 = in_EAX;
    do {
      if (uVar4 == 0) break;
      uVar4 = uVar4 - 1;
      bVar1 = *pbVar6;
      pbVar6 = pbVar6 + 1;
    } while (bVar1 != 0);
    for (piVar5 = DAT_00489244; *piVar5 != 0; piVar5 = piVar5 + 1) {
      uVar2 = crt_compare_multibyte_prefix(*piVar5,in_EAX);
      if ((uVar2 == 0) && (*(char *)(extraout_ECX + (~uVar4 - 1)) == '=')) {
        iVar3 = ~uVar4 + extraout_ECX;
        goto LAB_0040d9b3;
      }
    }
  }
  iVar3 = 0;
LAB_0040d9b3:
  return CONCAT44(param_2,iVar3);
}

/* 0040d9ba | thunk_FUN_0042ab20 | verified
 * Thunk to allocate and copy a NUL-terminated string.
 */
// [UHARC function map]
// Original: thunk_FUN_0042ab20 @ 0040d9ba
// Responsibility: Thunk to allocate and copy a NUL-terminated string.
// Module: runtime_strings
// Confidence: verified
// Evidence: strlen loop, malloc through 0040def0 and byte copy including terminator.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12101; function index body size 5 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_strdup_thunk(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  char *in_EAX;
  char *pcVar2;
  uint uVar3;
  uint extraout_ECX;
  char *pcVar4;
  undefined8 uVar5;
  
  uVar3 = 0xffffffff;
  pcVar2 = in_EAX;
  do {
    if (uVar3 == 0) break;
    uVar3 = uVar3 - 1;
    cVar1 = *pcVar2;
    pcVar2 = pcVar2 + 1;
  } while (cVar1 != '\0');
  uVar5 = crt_malloc(~uVar3,param_2);
  pcVar2 = (char *)uVar5;
  if (pcVar2 != (char *)0x0) {
    pcVar4 = pcVar2;
    for (uVar3 = extraout_ECX >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
      *(undefined4 *)pcVar4 = *(undefined4 *)in_EAX;
      in_EAX = in_EAX + 4;
      pcVar4 = pcVar4 + 4;
    }
    for (uVar3 = extraout_ECX & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
      *pcVar4 = *in_EAX;
      in_EAX = in_EAX + 1;
      pcVar4 = pcVar4 + 1;
    }
  }
  return CONCAT44(param_2,pcVar2);
}

/* 0040d9c0 | FUN_0040d9c0 | verified
 * Tokenize a mutable string using a delimiter bitmap and per-thread cursor.
 */
// [UHARC function map]
// Original: FUN_0040d9c0 @ 0040d9c0
// Responsibility: Tokenize a mutable string using a delimiter bitmap and per-thread cursor.
// Module: runtime_strings
// Confidence: verified
// Evidence: Builds 32-byte delimiter bitmap, writes NUL at delimiter, stores next pointer in thread
// data +0x10.; research/ghidra/exports/uharc-unpacked-decomp.c:12140; function index body size 165
// bytes.
// [/UHARC function map]

byte * __fastcall crt_strtok(undefined4 param_1,undefined4 param_2)

{
  byte bVar1;
  byte *in_EAX;
  int iVar2;
  undefined4 extraout_ECX;
  byte *pbVar3;
  undefined8 uVar4;
  byte abStack_28 [32];
  undefined4 uStack_8;
  
  uStack_8 = param_1;
  if (in_EAX == (byte *)0x0) {
    uVar4 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
    param_2 = (undefined4)((ulonglong)uVar4 >> 0x20);
    in_EAX = *(byte **)((int)uVar4 + 0x10);
    param_1 = extraout_ECX;
    if (in_EAX == (byte *)0x0) {
      return (byte *)0x0;
    }
  }
  crt_build_character_bitmap(param_1,param_2);
  while ((bVar1 = *in_EAX, bVar1 != 0 &&
         ((abStack_28[bVar1 >> 3] & (&DAT_0043639c)[bVar1 & 7]) != 0))) {
    in_EAX = in_EAX + 1;
  }
  pbVar3 = (byte *)0x0;
  if (bVar1 != 0) {
    for (pbVar3 = in_EAX; bVar1 = *pbVar3, bVar1 != 0; pbVar3 = pbVar3 + 1) {
      if ((abStack_28[bVar1 >> 3] & (&DAT_0043639c)[bVar1 & 7]) != 0) {
        *pbVar3 = 0;
        uVar4 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
        *(int *)((int)uVar4 + 0x10) = (int)((ulonglong)uVar4 >> 0x20);
        goto LAB_0040da5d;
      }
    }
    iVar2 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
    *(undefined4 *)(iVar2 + 0x10) = 0;
LAB_0040da5d:
    pbVar3 = in_EAX;
  }
  return pbVar3;
}

/* 0040e408 | thunk_FUN_0042b340 | verified
 * Thunk for ASCII case-insensitive string comparison.
 */
// [UHARC function map]
// Original: thunk_FUN_0042b340 @ 0040e408
// Responsibility: Thunk for ASCII case-insensitive string comparison.
// Module: runtime_strings
// Confidence: verified
// Evidence: Folds A..Z to a..z then compares bytes to NUL.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12889; function index body size 5 bytes.
// [/UHARC function map]

int __fastcall crt_stricmp_thunk(undefined4 param_1,byte *param_2)

{
  byte bVar1;
  byte bVar2;
  byte *in_EAX;
  
  while( true ) {
    bVar1 = *in_EAX;
    bVar2 = *param_2;
    if ((0x40 < bVar1) && (bVar1 < 0x5b)) {
      bVar1 = bVar1 + 0x20;
    }
    if ((0x40 < bVar2) && (bVar2 < 0x5b)) {
      bVar2 = bVar2 + 0x20;
    }
    if ((bVar1 != bVar2) || (bVar2 == 0)) break;
    in_EAX = in_EAX + 1;
    param_2 = param_2 + 1;
  }
  return (uint)bVar1 - (uint)bVar2;
}

/* 0040e8c0 | FUN_0040e8c0 | verified
 * Locate a byte substring in a NUL-terminated string.
 */
// WARNING: Instruction at (ram,0x0040e94f) overlaps instruction at (ram,0x0040e94d)
// 
// [UHARC function map]
// Original: FUN_0040e8c0 @ 0040e8c0
// Responsibility: Locate a byte substring in a NUL-terminated string.
// Module: runtime_strings
// Confidence: verified
// Evidence: Empty needle, single-character fast path, length checks and repeated candidate
// substring comparisons.; research/ghidra/exports/uharc-unpacked-decomp.c:13280; function index
// body size 206 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_strstr(undefined4 param_1,byte *param_2)

{
  byte bVar1;
  byte *in_EAX;
  int iVar2;
  byte *pbVar3;
  uint uVar4;
  byte *pbVar5;
  byte *pbVar6;
  byte *pbVar7;
  byte *pbVar8;
  byte *pbVar9;
  ushort in_DS;
  bool bVar10;
  bool bVar11;
  
  if (*param_2 == 0) {
    pbVar6 = param_2;
  }
  else {
    if (param_2[1] == 0) {
      bVar1 = *param_2;
      do {
        pbVar6 = in_EAX;
        if (*in_EAX == bVar1) goto LAB_0040e8f8;
        if (*in_EAX == 0) break;
        pbVar6 = in_EAX + 1;
        if (*pbVar6 == bVar1) goto LAB_0040e8f8;
        in_EAX = in_EAX + 2;
      } while (*pbVar6 != 0);
      pbVar6 = (byte *)0x0;
LAB_0040e8f8:
      return CONCAT44(CONCAT31((int3)((uint)param_2 >> 8),bVar1),pbVar6);
    }
    pbVar3 = (byte *)0xffffffff;
    bVar10 = true;
    pbVar6 = (byte *)(uint)in_DS;
    pbVar5 = in_EAX;
    do {
      pbVar8 = pbVar5;
      if (pbVar3 == (byte *)0x0) break;
      pbVar3 = pbVar3 + -1;
      pbVar8 = pbVar5 + 1;
      bVar10 = *pbVar5 == 0;
      pbVar5 = pbVar8;
    } while (!bVar10);
    if (!bVar10) {
      pbVar8 = pbVar3;
    }
    uVar4 = 0xffffffff;
    pbVar5 = param_2;
    do {
      if (uVar4 == 0) break;
      uVar4 = uVar4 - 1;
      bVar1 = *pbVar5;
      pbVar5 = pbVar5 + 1;
    } while (bVar1 != 0);
    pbVar5 = (byte *)(~uVar4 - 1);
    while( true ) {
      pbVar3 = pbVar8 + (-1 - (int)in_EAX);
      bVar10 = pbVar3 == pbVar5;
      if (pbVar3 < pbVar5) break;
      if (pbVar3 == (byte *)0x0) {
LAB_0040e94d_2:
        in_EAX = pbVar3;
      }
      else {
        do {
          pbVar6 = in_EAX;
          if (pbVar3 == (byte *)0x0) break;
          pbVar3 = pbVar3 + -1;
          pbVar6 = in_EAX + 1;
          bVar10 = *param_2 == *in_EAX;
          in_EAX = pbVar6;
        } while (!bVar10);
        in_EAX = pbVar6;
        if (!bVar10) goto LAB_0040e94d_2;
      }
      pbVar6 = in_EAX + -1;
      if (pbVar6 == (byte *)0x0) break;
      bVar10 = false;
      iVar2 = 0;
      bVar11 = true;
      pbVar3 = pbVar5;
      pbVar7 = pbVar6;
      pbVar9 = param_2;
      do {
        if (pbVar3 == (byte *)0x0) break;
        pbVar3 = pbVar3 + -1;
        bVar10 = *pbVar7 < *pbVar9;
        bVar11 = *pbVar7 == *pbVar9;
        pbVar7 = pbVar7 + 1;
        pbVar9 = pbVar9 + 1;
      } while (bVar11);
      if (!bVar11) {
        iVar2 = (1 - (uint)bVar10) - (uint)(bVar10 != 0);
      }
      if (iVar2 == 0) {
        return CONCAT44(pbVar6,pbVar6);
      }
    }
    in_EAX = (byte *)0x0;
  }
  return CONCAT44(pbVar6,in_EAX);
}

/* 004245d0 | FUN_004245d0 | verified
 * Copy a bounded string and pad the remaining destination with NUL bytes.
 */
// [UHARC function map]
// Original: FUN_004245d0 @ 004245d0
// Responsibility: Copy a bounded string and pad the remaining destination with NUL bytes.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27715: Loop copies source until NUL or
// count exhausted, then zero-fills remaining count; classic strncpy behavior with register ABI.
// [/UHARC function map]

void __fastcall crt_copy_string_padded(undefined4 param_1,char *param_2)

{
  char *in_EAX;
  int unaff_EBX;
  
  for (; (unaff_EBX != 0 && (*param_2 != '\0')); param_2 = param_2 + 1) {
    *in_EAX = *param_2;
    unaff_EBX = unaff_EBX + -1;
    in_EAX = in_EAX + 1;
  }
  for (; unaff_EBX != 0; unaff_EBX = unaff_EBX + -1) {
    *in_EAX = '\0';
    in_EAX = in_EAX + 1;
  }
  return;
}

/* 00425f54 | FUN_00425f54 | verified
 * Convert lowercase ASCII letters in a NUL-terminated string to uppercase in place.
 */
// [UHARC function map]
// Original: FUN_00425f54 @ 00425f54
// Responsibility: Convert lowercase ASCII letters in a NUL-terminated string to uppercase in place.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29326: Assembly loads each byte into
// EAX, calls 0x40c530, stores AL and advances until NUL. Canonical PE 0x40c530 tests 0x61..0x7a and
// subtracts 0x20; its missing decompiled return is a register-recovery artifact.
// [/UHARC function map]

void crt_uppercase_ascii_string_in_place(void)

{
  char cVar1;
  undefined1 uVar2;
  char *in_EAX;
  undefined1 *extraout_EDX;
  
  cVar1 = *in_EAX;
  while (cVar1 != '\0') {
    uVar2 = crt_toupper_ascii();
    *extraout_EDX = uVar2;
    cVar1 = extraout_EDX[1];
  }
  return;
}

/* 004269a0 | FUN_004269a0 | verified
 * Count complete multibyte characters within a byte budget.
 */
// [UHARC function map]
// Original: FUN_004269a0 @ 004269a0
// Responsibility: Count complete multibyte characters within a byte budget.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30144: Checks NUL/incomplete sequence
// through 0x42d740, consumes width from 0x426ae0, increments count until next character exceeds
// remaining bytes.
// [/UHARC function map]

int __fastcall crt_count_multibyte_characters(undefined4 param_1,uint param_2)

{
  uint uVar1;
  int iVar2;
  int extraout_ECX;
  int extraout_ECX_00;
  uint extraout_EDX;
  longlong lVar3;
  
  iVar2 = 0;
  while( true ) {
    lVar3 = crt_multibyte_terminator_width(iVar2,param_2);
    if (((int)lVar3 != 0) || ((int)((ulonglong)lVar3 >> 0x20) == 0)) break;
    uVar1 = crt_multibyte_character_width();
    if (extraout_EDX < uVar1) {
      return extraout_ECX_00;
    }
    iVar2 = extraout_ECX_00 + 1;
    param_2 = extraout_EDX - uVar1;
  }
  return extraout_ECX;
}

/* 004269d0 | FUN_004269d0 | verified
 * Copy a bounded number of multibyte characters.
 */
// [UHARC function map]
// Original: FUN_004269d0 @ 004269d0
// Responsibility: Copy a bounded number of multibyte characters.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30170: Computes source byte length for
// character count via 0x4269f0 then calls multibyte-aware bounded copy 0x42d780.
// [/UHARC function map]

undefined4 __fastcall crt_copy_multibyte_characters(undefined4 param_1,char *param_2)

{
  undefined4 in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  int unaff_EBX;
  
  crt_measure_multibyte_prefix(in_EAX,unaff_EBX);
  crt_mbsnbcpy(extraout_ECX,param_2);
  return extraout_ECX_00;
}

/* 004269f0 | FUN_004269f0 | verified
 * Compute byte length of up to a requested number of multibyte characters.
 */
// [UHARC function map]
// Original: FUN_004269f0 @ 004269f0
// Responsibility: Compute byte length of up to a requested number of multibyte characters.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30185: Tests NUL and incomplete lead
// byte, accumulates one or two bytes, advances pointer through 0x426a90 and decrements character
// count.
// [/UHARC function map]

int __fastcall crt_measure_multibyte_prefix(undefined4 param_1,int param_2)

{
  byte *in_EAX;
  int iVar1;
  int extraout_ECX;
  int extraout_ECX_00;
  int iVar2;
  int extraout_ECX_01;
  uint uVar3;
  int extraout_EDX;
  longlong lVar4;
  undefined8 uVar5;
  
  uVar3 = 0;
  while( true ) {
    lVar4 = crt_multibyte_terminator_width(param_2,uVar3);
    iVar1 = (int)((ulonglong)lVar4 >> 0x20);
    if (((int)lVar4 != 0) || (extraout_ECX == 0)) break;
    if ((DAT_00489b00 == 0) || (((&DAT_00489b11)[*in_EAX] & 1) == 0)) {
      iVar1 = iVar1 + 1;
      iVar2 = extraout_ECX;
    }
    else {
      if (in_EAX[1] == 0) {
        return iVar1;
      }
      iVar1 = crt_multibyte_character_width();
      iVar1 = extraout_EDX + iVar1;
      iVar2 = extraout_ECX_00;
    }
    uVar5 = crt_next_multibyte_character(iVar2,iVar1);
    uVar3 = (uint)((ulonglong)uVar5 >> 0x20);
    in_EAX = (byte *)uVar5;
    param_2 = extraout_ECX_01 + -1;
  }
  return iVar1;
}

/* 00426a50 | FUN_00426a50 | verified
 * Read one byte or a lead/trail pair as an integer.
 */
// [UHARC function map]
// Original: FUN_00426a50 @ 00426a50
// Responsibility: Read one byte or a lead/trail pair as an integer.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30226: Uses lead-byte table 0x489b11
// and returns one byte or CONCAT11(first,second).
// [/UHARC function map]

undefined8 __fastcall crt_read_multibyte_character(undefined4 param_1,undefined4 param_2)

{
  byte *in_EAX;
  
  if ((DAT_00489b00 == 0) || (((&DAT_00489b11)[*in_EAX] & 1) == 0)) {
    return CONCAT44(param_2,(uint)*in_EAX);
  }
  return CONCAT44(param_2,(uint)CONCAT11(*in_EAX,in_EAX[1]));
}

/* 00426a90 | FUN_00426a90 | verified
 * Advance one complete multibyte character.
 */
// [UHARC function map]
// Original: FUN_00426a90 @ 00426a90
// Responsibility: Advance one complete multibyte character.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30239: Returns pointer+1 for ordinary
// byte or terminal lead byte, otherwise pointer+2 according to table 0x489b11.
// [/UHARC function map]

undefined8 __fastcall crt_next_multibyte_character(undefined4 param_1,undefined4 param_2)

{
  byte *in_EAX;
  
  if (((DAT_00489b00 == 0) || (((&DAT_00489b11)[*in_EAX] & 1) == 0)) || (in_EAX[1] == 0)) {
    return CONCAT44(param_2,in_EAX + 1);
  }
  return CONCAT44(param_2,in_EAX + 2);
}

/* 00426ac0 | FUN_00426ac0 | verified
 * Store a one- or two-byte character value.
 */
// [UHARC function map]
// Original: FUN_00426ac0 @ 00426ac0
// Responsibility: Store a one- or two-byte character value.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30252: Writes low byte alone when high
// byte is zero; otherwise writes high then low byte.
// [/UHARC function map]

void __fastcall crt_write_multibyte_character(undefined4 param_1,char *param_2)

{
  undefined4 in_EAX;
  char cVar1;
  
  cVar1 = (char)((uint)in_EAX >> 8);
  if (cVar1 == '\0') {
    *param_2 = (char)in_EAX;
    return;
  }
  param_2[1] = (char)in_EAX;
  *param_2 = cVar1;
  return;
}

/* 00426ae0 | FUN_00426ae0 | verified
 * Return whether the next encoded character occupies one or two bytes.
 */
// [UHARC function map]
// Original: FUN_00426ae0 @ 00426ae0
// Responsibility: Return whether the next encoded character occupies one or two bytes.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30270: Tests active multibyte mode and
// lead-byte table 0x489b11; returns 1 or 2.
// [/UHARC function map]

undefined4 crt_multibyte_character_width(void)

{
  byte *in_EAX;
  
  if ((DAT_00489b00 == 0) || (((&DAT_00489b11)[*in_EAX] & 1) == 0)) {
    return 1;
  }
  return 2;
}

/* 00426b10 | FUN_00426b10 | verified
 * Find the preceding character boundary within a multibyte string.
 */
// [UHARC function map]
// Original: FUN_00426b10 @ 00426b10
// Responsibility: Find the preceding character boundary within a multibyte string.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30283: Walks backward through lead-byte
// runs, resolves parity, and returns previous one/two-byte boundary or null at start.
// [/UHARC function map]

byte * __fastcall crt_previous_multibyte_character(undefined4 param_1,byte *param_2)

{
  byte *in_EAX;
  byte *pbVar1;
  
  if (in_EAX < param_2) {
    pbVar1 = param_2 + -1;
    if ((DAT_00489b00 != 0) && (((&DAT_00489b11)[*pbVar1] & 1) != 0)) {
      return param_2 + -2;
    }
    while (pbVar1 = pbVar1 + -1, in_EAX <= pbVar1) {
      if ((DAT_00489b00 == 0) || (((&DAT_00489b11)[*pbVar1] & 1) == 0)) break;
    }
    pbVar1 = param_2 + (-1 - ((int)param_2 - (int)pbVar1) % 2);
  }
  else {
    pbVar1 = (byte *)0x0;
  }
  return pbVar1;
}

/* 0042aaa0 | FUN_0042aaa0 | probable
 * Compare bounded multibyte character sequences.
 */
// [UHARC function map]
// Original: FUN_0042aaa0 @ 0042aaa0
// Responsibility: Compare bounded multibyte character sequences.
// Module: runtime_strings
// Confidence: probable
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33412: Calls end/incomplete check
// 0x42d740, per-character comparison 0x42db00, advances both via 0x426a90, decrements count. The
// exact public case/collation contract is not inferred.
// [/UHARC function map]

uint __fastcall crt_compare_multibyte_prefix(undefined4 param_1,byte *param_2)

{
  undefined4 in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  byte *extraout_ECX_03;
  byte *extraout_ECX_04;
  byte *pbVar1;
  uint uVar2;
  int unaff_EBX;
  longlong lVar3;
  undefined8 uVar4;
  
  uVar2 = 0;
  for (; unaff_EBX != 0; unaff_EBX = unaff_EBX + -1) {
    lVar3 = crt_multibyte_terminator_width(in_EAX,uVar2);
    uVar2 = (uint)((ulonglong)lVar3 >> 0x20);
    in_EAX = extraout_ECX;
    if ((int)lVar3 != 0) break;
    lVar3 = crt_multibyte_terminator_width(extraout_ECX,uVar2);
    uVar2 = (uint)((ulonglong)lVar3 >> 0x20);
    in_EAX = extraout_ECX_00;
    if ((int)lVar3 != 0) break;
    uVar2 = crt_compare_multibyte_char_case_insensitive(extraout_ECX_00,param_2);
    if (uVar2 != 0) {
      return uVar2;
    }
    uVar4 = crt_next_multibyte_character(extraout_ECX_01,0);
    uVar4 = crt_next_multibyte_character((int)uVar4,(int)((ulonglong)uVar4 >> 0x20));
    uVar2 = (uint)((ulonglong)uVar4 >> 0x20);
    param_2 = (byte *)uVar4;
    in_EAX = extraout_ECX_02;
  }
  if (unaff_EBX != 0) {
    lVar3 = crt_multibyte_terminator_width(in_EAX,uVar2);
    pbVar1 = extraout_ECX_03;
    if ((int)lVar3 == 0) {
      lVar3 = crt_multibyte_terminator_width(extraout_ECX_03,(uint)((ulonglong)lVar3 >> 0x20));
      pbVar1 = extraout_ECX_04;
      if ((int)lVar3 == 0) {
        return (uint)((ulonglong)lVar3 >> 0x20);
      }
    }
    uVar2 = (uint)*pbVar1 - (uint)*param_2;
  }
  return uVar2;
}

/* 0042ab20 | FUN_0042ab20 | verified
 * Allocate and copy a NUL-terminated byte string.
 */
// [UHARC function map]
// Original: FUN_0042ab20 @ 0042ab20
// Responsibility: Allocate and copy a NUL-terminated byte string.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33465: Scans string length, allocates
// length including NUL with 0x40def0 and copies words plus byte remainder.
// [/UHARC function map]

undefined8 __fastcall crt_duplicate_string(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  char *in_EAX;
  char *pcVar2;
  uint uVar3;
  uint extraout_ECX;
  char *pcVar4;
  undefined8 uVar5;
  
  uVar3 = 0xffffffff;
  pcVar2 = in_EAX;
  do {
    if (uVar3 == 0) break;
    uVar3 = uVar3 - 1;
    cVar1 = *pcVar2;
    pcVar2 = pcVar2 + 1;
  } while (cVar1 != '\0');
  uVar5 = crt_malloc(~uVar3,param_2);
  pcVar2 = (char *)uVar5;
  if (pcVar2 != (char *)0x0) {
    pcVar4 = pcVar2;
    for (uVar3 = extraout_ECX >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
      *(undefined4 *)pcVar4 = *(undefined4 *)in_EAX;
      in_EAX = in_EAX + 4;
      pcVar4 = pcVar4 + 4;
    }
    for (uVar3 = extraout_ECX & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
      *pcVar4 = *in_EAX;
      in_EAX = in_EAX + 1;
      pcVar4 = pcVar4 + 1;
    }
  }
  return CONCAT44(param_2,pcVar2);
}

/* 0042ab70 | FUN_0042ab70 | verified
 * Build a 256-bit membership bitmap from a NUL-terminated character set.
 */
// [UHARC function map]
// Original: FUN_0042ab70 @ 0042ab70
// Responsibility: Build a 256-bit membership bitmap from a NUL-terminated character set.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33504: Clears destination then sets
// bitmap[ch>>3] using bit masks 0x43639c[ch&7].
// [/UHARC function map]

void __fastcall crt_build_character_bitmap(undefined4 param_1,undefined4 param_2)

{
  byte bVar1;
  int in_EAX;
  byte *extraout_ECX;
  byte *pbVar2;
  
  crt_memset(param_2,0);
  bVar1 = *extraout_ECX;
  pbVar2 = extraout_ECX;
  if (bVar1 == 0) {
    return;
  }
  do {
    pbVar2 = pbVar2 + 1;
    *(byte *)(((int)(uint)bVar1 >> 3) + in_EAX) =
         *(byte *)(((int)(uint)bVar1 >> 3) + in_EAX) | (&DAT_0043639c)[bVar1 & 7];
    bVar1 = *pbVar2;
  } while (bVar1 != 0);
  return;
}

/* 0042abd0 | FUN_0042abd0 | verified
 * Convert one uppercase ASCII character to lowercase, preserving other integer inputs.
 */
// [UHARC function map]
// Original: FUN_0042abd0 @ 0042abd0
// Responsibility: Convert one uppercase ASCII character to lowercase, preserving other integer
// inputs.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33529: Canonical PE assembly is CMP
// EAX,0x41; JL return; CMP EAX,0x5a; JG return; ADD EAX,0x20; RET. Ghidra exported an empty body
// because the EAX input/result was not recovered. Caller 0x40d960 uses this character conversion.
// [/UHARC function map]

void crt_lowercase_ascii_character(void)

{
  return;
}

/* 0042b340 | FUN_0042b340 | verified
 * Compare ASCII strings without letter case.
 */
// [UHARC function map]
// Original: FUN_0042b340 @ 0042b340
// Responsibility: Compare ASCII strings without letter case.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34111: Converts A..Z to lowercase by
// adding 0x20 in both inputs, compares until mismatch/NUL and returns unsigned-byte difference.
// [/UHARC function map]

int __fastcall crt_compare_ascii_case_insensitive(undefined4 param_1,byte *param_2)

{
  byte bVar1;
  byte bVar2;
  byte *in_EAX;
  
  while( true ) {
    bVar1 = *in_EAX;
    bVar2 = *param_2;
    if ((0x40 < bVar1) && (bVar1 < 0x5b)) {
      bVar1 = bVar1 + 0x20;
    }
    if ((0x40 < bVar2) && (bVar2 < 0x5b)) {
      bVar2 = bVar2 + 0x20;
    }
    if ((bVar1 != bVar2) || (bVar2 == 0)) break;
    in_EAX = in_EAX + 1;
    param_2 = param_2 + 1;
  }
  return (uint)bVar1 - (uint)bVar2;
}

/* 0042b8c0 | FUN_0042b8c0 | verified
 * Return a runtime error message by code.
 */
// [UHARC function map]
// Original: FUN_0042b8c0 @ 0042b8c0
// Responsibility: Return a runtime error message by code.
// Module: runtime_strings
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34548: Bounds checks index against
// 0x43f0a8 and indexes message table 0x43f0ac; out-of-range returns literal unknown error.
// [/UHARC function map]

char * crt_error_string(void)

{
  int in_EAX;
  
  if ((in_EAX < 0) || (DAT_0043f0a8 <= in_EAX)) {
    return s_unknown_error_0043621c;
  }
  return (&PTR_s_No_error_0043f0ac)[in_EAX];
}

/* 0042d2e0 | FUN_0042d2e0 | probable
 * Allocate and copy a UTF-16 string.
 */
// [UHARC function map]
// Original: FUN_0042d2e0 @ 0042d2e0
// Responsibility: Allocate and copy a UTF-16 string.
// Module: runtime_strings
// Confidence: probable
// Evidence: Calls 0042efc0 wcslen, 0040def0 allocation and 0042efe0 memory copy; size arithmetic
// carried in unrecovered registers.; research/ghidra/exports/uharc-unpacked-decomp.c:35652;
// function index body size 42 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_wcsdup(undefined4 param_1,undefined4 param_2)

{
  undefined4 in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 uVar1;
  undefined8 uVar2;
  
  uVar2 = crt_wcslen(param_1,in_EAX);
  uVar2 = crt_malloc(extraout_ECX,(int)((ulonglong)uVar2 >> 0x20));
  uVar1 = 0;
  if ((int)uVar2 != 0) {
    crt_memcpy((int)uVar2,(undefined4 *)((ulonglong)uVar2 >> 0x20));
    uVar1 = extraout_ECX_00;
  }
  return CONCAT44(param_2,uVar1);
}

/* 0042d3f0 | FUN_0042d3f0 | verified
 * Convert one wide character to the configured multibyte code page.
 */
// [UHARC function map]
// Original: FUN_0042d3f0 @ 0042d3f0
// Responsibility: Convert one wide character to the configured multibyte code page.
// Module: runtime_strings
// Confidence: verified
// Evidence: WideCharToMultiByte with DAT_004473c8, one UTF-16 character and maximum two output
// bytes.; research/ghidra/exports/uharc-unpacked-decomp.c:35746; function index body size 58 bytes.
// [/UHARC function map]

void __fastcall crt_wctomb(undefined4 param_1,undefined4 param_2)

{
  LPSTR in_EAX;
  undefined4 local_8;
  undefined4 uStack_4;
  
  if (in_EAX != (LPSTR)0x0) {
    local_8 = param_2;
    uStack_4 = param_1;
    WideCharToMultiByte(DAT_004473c8,0x200,(LPCWSTR)&local_8,1,in_EAX,2,(LPCSTR)0x0,(LPBOOL)0x0);
  }
  return;
}

/* 0042d430 | FUN_0042d430 | verified
 * Format an unsigned 32-bit integer in an arbitrary radix.
 */
// [UHARC function map]
// Original: FUN_0042d430 @ 0042d430
// Responsibility: Format an unsigned 32-bit integer in an arbitrary radix.
// Module: runtime_strings
// Confidence: verified
// Evidence: Repeated division/remainder using digit alphabet 0123456789abcdefghijklmnopqrstuv and
// reversal into destination.; research/ghidra/exports/uharc-unpacked-decomp.c:35763; function index
// body size 75 bytes.
// [/UHARC function map]

char * __fastcall crt_utoa(undefined4 param_1,char *param_2)

{
  char cVar1;
  uint in_EAX;
  uint uVar2;
  char *pcVar3;
  uint unaff_EBX;
  char *pcVar4;
  char local_37 [35];
  
  pcVar3 = local_37;
  do {
    uVar2 = in_EAX / unaff_EBX;
    *pcVar3 = s_0123456789abcdefghijklmnopqrstuv_004471d0[in_EAX % unaff_EBX];
    pcVar3 = pcVar3 + 1;
    in_EAX = uVar2;
    pcVar4 = param_2;
  } while (uVar2 != 0);
  do {
    cVar1 = pcVar3[-1];
    pcVar3 = pcVar3 + -1;
    *pcVar4 = cVar1;
    pcVar4 = pcVar4 + 1;
  } while (cVar1 != '\0');
  return param_2;
}

/* 0042d47c | FUN_0042d47c | verified
 * Format a signed 32-bit integer, adding a minus sign in base ten.
 */
// [UHARC function map]
// Original: FUN_0042d47c @ 0042d47c
// Responsibility: Format a signed 32-bit integer, adding a minus sign in base ten.
// Module: runtime_strings
// Confidence: verified
// Evidence: Checks radix 10 and negative input, writes '-' then delegates to 0042d430.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35793; function index body size 27 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_itoa(undefined4 param_1,char *param_2)

{
  int in_EAX;
  undefined4 extraout_ECX;
  char *pcVar1;
  int unaff_EBX;
  
  pcVar1 = param_2;
  if ((unaff_EBX == 10) && (in_EAX < 0)) {
    *param_2 = '-';
    pcVar1 = param_2 + 1;
  }
  crt_utoa(param_2,pcVar1);
  return extraout_ECX;
}

/* 0042d4c0 | FUN_0042d4c0 | verified
 * Format an unsigned 64-bit integer in an arbitrary radix.
 */
// [UHARC function map]
// Original: FUN_0042d4c0 @ 0042d4c0
// Responsibility: Format an unsigned 64-bit integer in an arbitrary radix.
// Module: runtime_strings
// Confidence: verified
// Evidence: Loads 64-bit input, repeatedly divides with 0042f1f9, emits digit alphabet and reverses
// result.; research/ghidra/exports/uharc-unpacked-decomp.c:35821; function index body size 151
// bytes.
// [/UHARC function map]

char * __fastcall crt_uint64_to_string(undefined4 param_1,char *param_2)

{
  char cVar1;
  undefined8 *in_EAX;
  int unaff_EBX;
  char *pcVar2;
  bool bVar3;
  char local_57 [35];
  undefined8 local_24;
  char *local_18;
  
  pcVar2 = local_57;
  local_24 = *in_EAX;
  do {
    do {
      local_24 = crt_uint64_divide(0,local_24._4_4_);
      *pcVar2 = s_0123456789abcdefghijklmnopqrstuv_00447200[unaff_EBX];
      pcVar2 = pcVar2 + 1;
      bVar3 = (int)local_24 != 0;
    } while (bVar3);
    local_24._4_4_ = (uint)((ulonglong)local_24 >> 0x20);
    bVar3 = local_24._4_4_ != 0;
    local_18 = param_2;
  } while (bVar3);
  do {
    cVar1 = pcVar2[-1];
    pcVar2 = pcVar2 + -1;
    *local_18 = cVar1;
    local_18 = local_18 + 1;
  } while (cVar1 != '\0');
  return param_2;
}

/* 0042d5b0 | FUN_0042d5b0 | probable
 * Format an unsigned long in an arbitrary radix.
 */
// [UHARC function map]
// Original: FUN_0042d5b0 @ 0042d5b0
// Responsibility: Format an unsigned long in an arbitrary radix.
// Module: runtime_strings
// Confidence: probable
// Evidence: Independent 32-bit repeated-division/digit-reversal implementation matching 0042d430;
// Win32 unsigned long is 32 bits.; research/ghidra/exports/uharc-unpacked-decomp.c:35857; function
// index body size 76 bytes.
// [/UHARC function map]

char * __fastcall crt_ultoa(undefined4 param_1,char *param_2)

{
  char cVar1;
  uint in_EAX;
  uint uVar2;
  char *pcVar3;
  char *pcVar4;
  uint unaff_EBX;
  char *pcVar5;
  char local_37 [35];
  
  pcVar3 = local_37;
  do {
    uVar2 = in_EAX / unaff_EBX;
    pcVar4 = pcVar3 + 1;
    *pcVar3 = s_0123456789abcdefghijklmnopqrstuv_00447228[in_EAX % unaff_EBX];
    in_EAX = uVar2;
    pcVar3 = pcVar4;
    pcVar5 = param_2;
  } while (uVar2 != 0);
  do {
    cVar1 = pcVar4[-1];
    pcVar4 = pcVar4 + -1;
    *pcVar5 = cVar1;
    pcVar5 = pcVar5 + 1;
  } while (cVar1 != '\0');
  return param_2;
}

/* 0042d740 | FUN_0042d740 | probable
 * Report the terminating width of an empty or incomplete multibyte sequence.
 */
// [UHARC function map]
// Original: FUN_0042d740 @ 0042d740
// Responsibility: Report the terminating width of an empty or incomplete multibyte sequence.
// Module: runtime_strings
// Confidence: probable
// Evidence: Returns 1 for NUL, 2 for a lead byte followed by NUL, otherwise 0; uses DAT_00489b11
// lead-byte table.; research/ghidra/exports/uharc-unpacked-decomp.c:35931; function index body size
// 60 bytes.
// [/UHARC function map]

longlong __fastcall crt_multibyte_terminator_width(undefined4 param_1,uint param_2)

{
  byte *in_EAX;
  
  if (*in_EAX == 0) {
    return CONCAT44(param_2,1);
  }
  if (((DAT_00489b00 == 0) || (((&DAT_00489b11)[*in_EAX] & 1) == 0)) || (in_EAX[1] != 0)) {
    return (ulonglong)param_2 << 0x20;
  }
  return CONCAT44(param_2,2);
}

/* 0042d780 | FUN_0042d780 | verified
 * Copy a bounded multibyte string and avoid leaving an incomplete lead byte.
 */
// [UHARC function map]
// Original: FUN_0042d780 @ 0042d780
// Responsibility: Copy a bounded multibyte string and avoid leaving an incomplete lead byte.
// Module: runtime_strings
// Confidence: verified
// Evidence: Copies at most byte count, removes truncated DBCS lead byte, zero-fills remaining
// destination.; research/ghidra/exports/uharc-unpacked-decomp.c:35947; function index body size 89
// bytes.
// [/UHARC function map]

void __fastcall crt_mbsnbcpy(undefined4 param_1,char *param_2)

{
  char *pcVar1;
  char *in_EAX;
  int unaff_EBX;
  
  pcVar1 = in_EAX;
  for (; (unaff_EBX != 0 && (*param_2 != '\0')); param_2 = param_2 + 1) {
    param_1 = CONCAT31((int3)((uint)param_1 >> 8),*param_2);
    unaff_EBX = unaff_EBX + -1;
    *pcVar1 = *param_2;
    pcVar1 = pcVar1 + 1;
  }
  if ((((*param_2 != '\0') && (in_EAX < pcVar1)) && (DAT_00489b00 != 0)) &&
     (((&DAT_00489b11)[(byte)param_2[-1]] & 1) != 0)) {
    pcVar1[-1] = '\0';
  }
  if (unaff_EBX != 0) {
    crt_memset(param_1,0);
  }
  return;
}

/* 0042db00 | FUN_0042db00 | probable
 * Compare two multibyte characters after uppercase conversion.
 */
// [UHARC function map]
// Original: FUN_0042db00 @ 0042db00
// Responsibility: Compare two multibyte characters after uppercase conversion.
// Module: runtime_strings
// Confidence: probable
// Evidence: Copies each character with 0042f490, terminates temporary buffers, calls CharUpperA
// wrappers then 0042f4f0 comparison.; research/ghidra/exports/uharc-unpacked-decomp.c:36123;
// function index body size 87 bytes.
// [/UHARC function map]

void __fastcall crt_compare_multibyte_char_case_insensitive(undefined4 param_1,undefined4 param_2)

{
  byte *in_EAX;
  int iVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined1 extraout_DL;
  undefined1 extraout_DH;
  byte *extraout_EDX;
  undefined1 auStack_10 [4];
  undefined1 local_c [4];
  undefined4 uStack_8;
  
  uStack_8 = param_1;
  crt_copy_multibyte_character(param_2,in_EAX);
  iVar1 = crt_multibyte_character_width();
  auStack_10[iVar1] = extraout_DL;
  crt_copy_multibyte_character(extraout_ECX,(byte *)extraout_ECX);
  iVar1 = crt_multibyte_character_width();
  local_c[iVar1] = extraout_DH;
  crt_uppercase_multibyte_string();
  crt_uppercase_multibyte_string();
  crt_compare_multibyte_character(extraout_ECX_00,extraout_EDX);
  return;
}

/* 0042efc0 | FUN_0042efc0 | verified
 * Count UTF-16 code units before NUL.
 */
// [UHARC function map]
// Original: FUN_0042efc0 @ 0042efc0
// Responsibility: Count UTF-16 code units before NUL.
// Module: runtime_strings
// Confidence: verified
// Evidence: Walks 16-bit values to zero and returns byte-distance divided by two.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37265; function index body size 29 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_wcslen(undefined4 param_1,undefined4 param_2)

{
  short *psVar1;
  short sVar2;
  short *in_EAX;
  short *psVar3;
  
  sVar2 = *in_EAX;
  psVar3 = in_EAX;
  while (sVar2 != 0) {
    psVar1 = psVar3 + 1;
    psVar3 = psVar3 + 1;
    sVar2 = *psVar1;
  }
  return CONCAT44(param_2,(int)psVar3 - (int)in_EAX >> 1);
}

/* 0042f490 | FUN_0042f490 | verified
 * Copy one single-byte or DBCS character.
 */
// [UHARC function map]
// Original: FUN_0042f490 @ 0042f490
// Responsibility: Copy one single-byte or DBCS character.
// Module: runtime_strings
// Confidence: verified
// Evidence: Lead-byte table DAT_00489b11 determines one- or two-byte copy.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37417; function index body size 49 bytes.
// [/UHARC function map]

void __fastcall crt_copy_multibyte_character(undefined4 param_1,byte *param_2)

{
  byte *in_EAX;
  
  if ((DAT_00489b00 == 0) || (((&DAT_00489b11)[*param_2] & 1) == 0)) {
    *in_EAX = *param_2;
    return;
  }
  *in_EAX = *param_2;
  in_EAX[1] = param_2[1];
  return;
}

/* 0042f4d0 | FUN_0042f4d0 | verified
 * Uppercase a multibyte string using the OS locale rules.
 */
// [UHARC function map]
// Original: FUN_0042f4d0 @ 0042f4d0
// Responsibility: Uppercase a multibyte string using the OS locale rules.
// Module: runtime_strings
// Confidence: verified
// Evidence: Direct CharUpperA wrapper.; research/ghidra/exports/uharc-unpacked-decomp.c:37433;
// function index body size 19 bytes.
// [/UHARC function map]

void crt_uppercase_multibyte_string(void)

{
  LPSTR in_EAX;
  
  CharUpperA(in_EAX);
  return;
}

/* 0042f4f0 | FUN_0042f4f0 | verified
 * Compare one single-byte or DBCS character.
 */
// [UHARC function map]
// Original: FUN_0042f4f0 @ 0042f4f0
// Responsibility: Compare one single-byte or DBCS character.
// Module: runtime_strings
// Confidence: verified
// Evidence: Compares first bytes and, for a lead byte, second bytes; returns unsigned-byte
// difference.; research/ghidra/exports/uharc-unpacked-decomp.c:37444; function index body size 88
// bytes.
// [/UHARC function map]

int __fastcall crt_compare_multibyte_character(undefined4 param_1,byte *param_2)

{
  byte *in_EAX;
  
  if (*in_EAX != *param_2) {
    return (uint)*in_EAX - (uint)*param_2;
  }
  if ((DAT_00489b00 != 0) && (((&DAT_00489b11)[*in_EAX] & 1) != 0)) {
    if (in_EAX[1] != param_2[1]) {
      return (uint)in_EAX[1] - (uint)param_2[1];
    }
  }
  return 0;
}

/* 0042f760 | FUN_0042f760 | verified
 * Convert a wide string to the configured multibyte encoding.
 */
// [UHARC function map]
// Original: FUN_0042f760 @ 0042f760
// Responsibility: Convert a wide string to the configured multibyte encoding.
// Module: runtime_strings
// Confidence: verified
// Evidence: Iterates UTF-16 characters through 0042d3f0, supports null destination sizing and
// bounded output.; research/ghidra/exports/uharc-unpacked-decomp.c:37589; function index body size
// 183 bytes.
// [/UHARC function map]

int __fastcall crt_wcstombs(undefined4 param_1,ushort *param_2)

{
  ushort uVar1;
  undefined4 *in_EAX;
  uint uVar2;
  int iVar3;
  uint uVar4;
  undefined4 extraout_ECX;
  uint unaff_EBX;
  int iVar5;
  undefined4 *puVar6;
  undefined4 *puVar7;
  undefined4 *local_18;
  undefined4 local_14;
  
  iVar5 = 0;
  local_18 = in_EAX;
  if (in_EAX == (undefined4 *)0x0) {
    for (; *param_2 != 0; param_2 = param_2 + 1) {
      iVar3 = crt_wctomb(param_1,(uint)*param_2);
      if (iVar3 == -1) {
        return -1;
      }
      iVar5 = iVar5 + iVar3;
      param_1 = extraout_ECX;
    }
  }
  else {
    for (; unaff_EBX != 0; unaff_EBX = unaff_EBX - uVar2) {
      uVar1 = *param_2;
      if (uVar1 == 0) {
        *(undefined1 *)local_18 = 0;
        return iVar5;
      }
      uVar2 = crt_wctomb(CONCAT22((short)((uint)param_1 >> 0x10),uVar1),(uint)uVar1);
      if (uVar2 == 0xffffffff) {
        return -1;
      }
      if (unaff_EBX < uVar2) {
        return iVar5;
      }
      puVar6 = &local_14;
      puVar7 = local_18;
      for (uVar4 = uVar2 >> 2; uVar4 != 0; uVar4 = uVar4 - 1) {
        *puVar7 = *puVar6;
        puVar6 = puVar6 + 1;
        puVar7 = puVar7 + 1;
      }
      for (uVar4 = uVar2 & 3; uVar4 != 0; uVar4 = uVar4 - 1) {
        *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
        puVar6 = (undefined4 *)((int)puVar6 + 1);
        puVar7 = (undefined4 *)((int)puVar7 + 1);
      }
      param_2 = param_2 + 1;
      iVar5 = iVar5 + uVar2;
      local_18 = (undefined4 *)((int)local_18 + uVar2);
      param_1 = 0;
    }
  }
  return iVar5;
}
