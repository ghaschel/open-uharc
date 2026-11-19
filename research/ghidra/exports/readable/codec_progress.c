/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040e990 | FUN_0040e990 | verified
 * Set progress callback, timer interval, and boundary list.
 */
// [UHARC function map]
// Original: FUN_0040e990 @ 0040e990
// Responsibility: Set progress callback, timer interval, and boundary list.
// Module: codec_progress
// Confidence: verified
// Evidence: Stores callback DAT_0043738c, interval*10, boundary pointer DAT_00437390 and flags
// 4/8.; research/ghidra/exports/uharc-unpacked-decomp.c:13389; function index body size 57 bytes.
// [/UHARC function map]

void __fastcall codec_configure_progress_callback(undefined4 param_1,int param_2)

{
  int in_EAX;
  int unaff_EBX;
  
  DAT_0043738c = in_EAX;
  DAT_004373ac = 0;
  DAT_00437394 = param_2 * 10;
  if (in_EAX != 0) {
    if (param_2 * 10 != 0) {
      DAT_004373ac = 4;
    }
    if (unaff_EBX != 0) {
      DAT_004373ac = DAT_004373ac | 8;
    }
  }
  DAT_00437390 = unaff_EBX;
  return;
}

/* 0040e9d0 | FUN_0040e9d0 | verified
 * Return the configured progress boundary list.
 */
// [UHARC function map]
// Original: FUN_0040e9d0 @ 0040e9d0
// Responsibility: Return the configured progress boundary list.
// Module: codec_progress
// Confidence: verified
// Evidence: Returns DAT_00437390, assigned by 0040e990 and consumed by ALZ block setup.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13412; function index body size 6 bytes.
// [/UHARC function map]

undefined4 codec_get_progress_boundaries(void)

{
  return DAT_00437390;
}

/* 0040e9e0 | FUN_0040e9e0 | verified
 * Initialize callback timing and boundary reporting; honor cancellation.
 */
// [UHARC function map]
// Original: FUN_0040e9e0 @ 0040e9e0
// Responsibility: Initialize callback timing and boundary reporting; honor cancellation.
// Module: codec_progress
// Confidence: verified
// Evidence: Invokes callback, advances zero boundaries, sets GetTickCount deadline and error 6 on
// cancellation.; research/ghidra/exports/uharc-unpacked-decomp.c:13420; function index body size
// 254 bytes.
// [/UHARC function map]

void codec_begin_progress_reporting(void)

{
  char cVar1;
  DWORD DVar2;
  int iVar3;
  int extraout_ECX;
  
  if (DAT_004373ac == 0) {
    return;
  }
  cVar1 = (*DAT_0043738c)();
  if (cVar1 == '\0') {
    if ((DAT_004373ac & 8) != 0) {
      DAT_00437398 = 0;
      cVar1 = (*DAT_0043738c)();
      if (cVar1 == '\0') {
        iVar3 = 0;
        do {
          if (iVar3 != *(int *)(DAT_00437390 + DAT_00437398 * 4)) goto LAB_0040eaa5;
          DAT_00437398 = DAT_00437398 + 1;
          cVar1 = (*DAT_0043738c)();
          iVar3 = extraout_ECX;
        } while (cVar1 == '\0');
      }
      DAT_0043e4b0 = 6;
    }
LAB_0040eaa5:
    if ((DAT_004373ac & 4) == 0) {
      DAT_004373a8 = -1;
    }
    else {
      DVar2 = GetTickCount();
      DAT_004373a8 = DVar2 + DAT_00437394;
    }
  }
  else {
    DAT_0043e4b0 = 6;
  }
  DAT_0043739c = 0x100;
  DAT_004373a0 = 0x100;
  DAT_004373a4 = 0;
  return;
}

/* 0040eae0 | FUN_0040eae0 | verified
 * Issue final progress callback and record cancellation.
 */
// [UHARC function map]
// Original: FUN_0040eae0 @ 0040eae0
// Responsibility: Issue final progress callback and record cancellation.
// Module: codec_progress
// Confidence: verified
// Evidence: Invokes DAT_0043738c when enabled; nonzero result sets DAT_0043e4b0=6.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13467; function index body size 66 bytes.
// [/UHARC function map]

void __fastcall codec_finish_progress_reporting(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  
  if ((DAT_004373ac == '\0') || (cVar1 = (*DAT_0043738c)(param_2), cVar1 == '\0')) {
    return;
  }
  DAT_0043e4b0 = 6;
  return;
}

/* 0040eb30 | FUN_0040eb30 | verified
 * Issue progress callbacks at byte boundaries or adaptive time intervals.
 */
// [UHARC function map]
// Original: FUN_0040eb30 @ 0040eb30
// Responsibility: Issue progress callbacks at byte boundaries or adaptive time intervals.
// Module: codec_progress
// Confidence: verified
// Evidence: Compares byte count with configured boundaries and GetTickCount deadline, updates
// polling stride, sets error 6 on cancellation.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13481; function index body size 254 bytes.
// [/UHARC function map]

void codec_poll_progress(void)

{
  bool bVar1;
  char cVar2;
  uint in_EAX;
  DWORD DVar3;
  DWORD extraout_ECX;
  
  bVar1 = false;
  if ((DAT_004373ac & 8) != 0) {
    do {
      if (in_EAX <= *(uint *)(DAT_00437390 + DAT_00437398 * 4)) goto LAB_0040eb8d;
      DAT_00437398 = DAT_00437398 + 1;
      bVar1 = true;
      cVar2 = (*DAT_0043738c)();
    } while (cVar2 == '\0');
    DAT_0043e4b0 = 6;
  }
LAB_0040eb8d:
  if (((DAT_004373ac & 4) != 0) && ((bVar1 || (DAT_004373a0 < in_EAX)))) {
    DVar3 = GetTickCount();
    if ((bVar1) || (DAT_004373a8 <= DVar3)) {
      if (!bVar1) {
        cVar2 = (*DAT_0043738c)();
        if (cVar2 != '\0') {
          DAT_0043e4b0 = 6;
        }
        DAT_0043739c = in_EAX - DAT_004373a4 >> 2;
        DVar3 = extraout_ECX;
      }
      DAT_004373a8 = DVar3 + DAT_00437394;
      DAT_004373a4 = in_EAX;
    }
    DAT_004373a0 = in_EAX + DAT_0043739c;
  }
  return;
}
