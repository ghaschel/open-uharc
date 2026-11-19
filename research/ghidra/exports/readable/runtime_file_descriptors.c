/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0042c1e0 | FUN_0042c1e0 | verified
 * Grow the file-descriptor to OS-handle table.
 */
// [UHARC function map]
// Original: FUN_0042c1e0 @ 0042c1e0
// Responsibility: Grow the file-descriptor to OS-handle table.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: malloc/realloc DAT_0044715c, fills new slots with 0xffffffff, updates capacity
// DAT_00447158 under handle lock.; research/ghidra/exports/uharc-unpacked-decomp.c:34819; function
// index body size 145 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_grow_os_handle_table(undefined4 param_1,undefined4 param_2)

{
  uint in_EAX;
  int *piVar1;
  int iVar2;
  undefined4 *puVar3;
  int extraout_ECX;
  uint extraout_ECX_00;
  uint extraout_ECX_01;
  uint uVar4;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined8 uVar5;
  
  if (DAT_00447158 < in_EAX) {
    (*(code *)PTR_crt_noop_thread_hook_0043e2f0)();
    if (DAT_0044715c == 0) {
      uVar5 = crt_malloc(extraout_ECX,extraout_EDX);
      uVar4 = extraout_ECX_00;
    }
    else {
      piVar1 = crt_realloc(extraout_ECX,extraout_ECX * 4);
      uVar5 = CONCAT44(extraout_EDX_00,piVar1);
      uVar4 = extraout_ECX_01;
    }
    iVar2 = (int)uVar5;
    if (iVar2 == 0) {
      crt_set_errno(uVar4,(int)((ulonglong)uVar5 >> 0x20));
    }
    else {
      if (DAT_00447158 < uVar4) {
        puVar3 = (undefined4 *)(DAT_00447158 * 4 + iVar2);
        do {
          *puVar3 = 0xffffffff;
          puVar3 = puVar3 + 1;
        } while (puVar3 < (undefined4 *)(uVar4 * 4 + iVar2));
      }
      DAT_00447158 = uVar4;
      DAT_0044715c = iVar2;
    }
    (*(code *)PTR_crt_noop_thread_hook_0043e2f4)();
  }
  return CONCAT44(param_2,DAT_00447158);
}

/* 0042c274 | FUN_0042c274 | verified
 * Allocate a free descriptor slot for an OS handle.
 */
// [UHARC function map]
// Original: FUN_0042c274 @ 0042c274
// Responsibility: Allocate a free descriptor slot for an OS handle.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Scans DAT_0044715c for -1, grows handle and flag tables as needed, stores incoming
// HANDLE.; research/ghidra/exports/uharc-unpacked-decomp.c:34867; function index body size 166
// bytes.
// [/UHARC function map]

undefined8 __fastcall crt_allocate_file_descriptor(undefined4 param_1,undefined4 param_2)

{
  undefined4 in_EAX;
  int iVar1;
  int iVar2;
  int extraout_ECX;
  uint uVar3;
  uint extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined8 uVar4;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2f0)();
  uVar3 = 0;
  iVar2 = extraout_ECX;
  if (DAT_00447158 != 0) {
    iVar2 = DAT_00447158 * 4;
    iVar1 = 0;
    do {
      if (*(int *)(DAT_0044715c + iVar1) == -1) break;
      iVar1 = iVar1 + 4;
      uVar3 = uVar3 + 1;
    } while (iVar1 < iVar2);
  }
  if (DAT_00447158 <= uVar3) {
    uVar4 = crt_grow_os_handle_table(iVar2,uVar3);
    uVar3 = (uint)((ulonglong)uVar4 >> 0x20);
    if (DAT_0044716c < DAT_00447158) {
      crt_grow_descriptor_flags_table();
      uVar3 = extraout_EDX;
    }
    for (iVar2 = uVar3 * 4;
        (iVar2 < (int)(DAT_00447158 * 4) && (*(int *)(DAT_0044715c + iVar2) != -1));
        iVar2 = iVar2 + 4) {
      uVar3 = uVar3 + 1;
    }
  }
  if (uVar3 < DAT_00447158) {
    *(undefined4 *)(DAT_0044715c + uVar3 * 4) = in_EAX;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2f4)();
  return CONCAT44(param_2,extraout_EDX_00);
}

/* 0042c31c | FUN_0042c31c | verified
 * Mark a file-descriptor slot unused.
 */
// [UHARC function map]
// Original: FUN_0042c31c @ 0042c31c
// Responsibility: Mark a file-descriptor slot unused.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Writes 0xffffffff to DAT_0044715c[index].;
// research/ghidra/exports/uharc-unpacked-decomp.c:34913; function index body size 22 bytes.
// [/UHARC function map]

void crt_release_file_descriptor(void)

{
  int in_EAX;
  
  *(undefined4 *)(in_EAX * 4 + DAT_0044715c) = 0xffffffff;
  return;
}

/* 0042c348 | FUN_0042c348 | verified
 * Replace a descriptor's OS handle and synchronize standard handles.
 */
// [UHARC function map]
// Original: FUN_0042c348 @ 0042c348
// Responsibility: Replace a descriptor's OS handle and synchronize standard handles.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Descriptors 0/1/2 call SetStdHandle(-10/-11/-12); stores handle if index within
// capacity.; research/ghidra/exports/uharc-unpacked-decomp.c:34924; function index body size 74
// bytes.
// [/UHARC function map]

uint __fastcall crt_set_os_handle(undefined4 param_1,HANDLE param_2)

{
  uint in_EAX;
  DWORD nStdHandle;
  
  if (in_EAX == 0) {
    nStdHandle = 0xfffffff6;
  }
  else if (in_EAX < 2) {
    nStdHandle = 0xfffffff5;
  }
  else {
    if (in_EAX != 2) goto LAB_0042c375;
    nStdHandle = 0xfffffff4;
  }
  SetStdHandle(nStdHandle,param_2);
LAB_0042c375:
  if (in_EAX < DAT_00447158) {
    *(HANDLE *)(DAT_0044715c + in_EAX * 4) = param_2;
  }
  else {
    in_EAX = 0xffffffff;
  }
  return in_EAX;
}

/* 0042c394 | FUN_0042c394 | probable
 * Create and track a placeholder event for a missing standard handle.
 */
// [UHARC function map]
// Original: FUN_0042c394 @ 0042c394
// Responsibility: Create and track a placeholder event for a missing standard handle.
// Module: runtime_file_descriptors
// Confidence: probable
// Evidence: CreateEventA, grows DAT_00447160 array with realloc and updates counts; 0042c3fc calls
// it for null/invalid standard handles.; research/ghidra/exports/uharc-unpacked-decomp.c:34953;
// function index body size 103 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_create_placeholder_standard_handle(undefined4 param_1,undefined4 param_2)

{
  HANDLE pvVar1;
  undefined4 extraout_ECX;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2f0)(param_2,param_1);
  pvVar1 = CreateEventA((LPSECURITY_ATTRIBUTES)0x0,0,0,(LPCSTR)0x0);
  if (pvVar1 == (HANDLE)0x0) {
    DAT_00447168 = DAT_00447168 + 1;
  }
  else {
    DAT_00447160 = crt_realloc(pvVar1,(DAT_00447164 + 1) * 4);
    DAT_00447160[DAT_00447164] = (int)pvVar1;
    DAT_00447164 = DAT_00447164 + 1;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2f4)();
  return CONCAT44(param_2,extraout_ECX);
}

/* 0042c3fc | FUN_0042c3fc | verified
 * Initialize descriptors for stdin, stdout, and stderr.
 */
// [UHARC function map]
// Original: FUN_0042c3fc @ 0042c3fc
// Responsibility: Initialize descriptors for stdin, stdout, and stderr.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: GetStdHandle for -10/-11/-12, substitutes placeholder events, registers each with
// 0042c274.; research/ghidra/exports/uharc-unpacked-decomp.c:34975; function index body size 105
// bytes.
// [/UHARC function map]

undefined8 __fastcall crt_initialize_standard_handles(undefined4 param_1,undefined4 param_2)

{
  HANDLE pvVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 uVar2;
  undefined8 uVar3;
  
  crt_grow_os_handle_table(param_1,param_2);
  pvVar1 = GetStdHandle(0xfffffff6);
  if ((pvVar1 == (HANDLE)0x0) || (uVar2 = extraout_ECX, pvVar1 == (HANDLE)0xffffffff)) {
    uVar3 = crt_create_placeholder_standard_handle(extraout_ECX,pvVar1);
    pvVar1 = (HANDLE)((ulonglong)uVar3 >> 0x20);
    uVar2 = extraout_ECX_00;
  }
  crt_allocate_file_descriptor(uVar2,pvVar1);
  pvVar1 = GetStdHandle(0xfffffff5);
  if ((pvVar1 == (HANDLE)0x0) || (uVar2 = extraout_ECX_01, pvVar1 == (HANDLE)0xffffffff)) {
    uVar3 = crt_create_placeholder_standard_handle(extraout_ECX_01,pvVar1);
    pvVar1 = (HANDLE)((ulonglong)uVar3 >> 0x20);
    uVar2 = extraout_ECX_02;
  }
  crt_allocate_file_descriptor(uVar2,pvVar1);
  pvVar1 = GetStdHandle(0xfffffff4);
  if ((pvVar1 == (HANDLE)0x0) || (uVar2 = extraout_ECX_03, pvVar1 == (HANDLE)0xffffffff)) {
    uVar3 = crt_create_placeholder_standard_handle(extraout_ECX_03,pvVar1);
    pvVar1 = (HANDLE)((ulonglong)uVar3 >> 0x20);
    uVar2 = extraout_ECX_04;
  }
  uVar3 = crt_allocate_file_descriptor(uVar2,pvVar1);
  return CONCAT44(param_2,(int)uVar3);
}

/* 0042c540 | FUN_0042c540 | verified
 * Map read/write mode to Windows access and file attributes.
 */
// [UHARC function map]
// Original: FUN_0042c540 @ 0042c540
// Responsibility: Map read/write mode to Windows access and file attributes.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Maps modes 0/1/2 to GENERIC_READ 0x80000000, GENERIC_WRITE 0x40000000 or both and
// attribute defaults.; research/ghidra/exports/uharc-unpacked-decomp.c:35015; function index body
// size 49 bytes.
// [/UHARC function map]

void __fastcall crt_map_open_access_flags(undefined4 param_1,undefined4 *param_2)

{
  int in_EAX;
  undefined4 *unaff_EBX;
  
  if (in_EAX == 2) {
    *param_2 = 0xc0000000;
    *unaff_EBX = 0x80;
    return;
  }
  if (in_EAX == 1) {
    *param_2 = 0x40000000;
    *unaff_EBX = 0x80;
    return;
  }
  *param_2 = 0x80000000;
  *unaff_EBX = 1;
  return;
}

/* 0042c574 | FUN_0042c574 | verified
 * Map runtime sharing mode bits to Windows FILE_SHARE flags.
 */
// [UHARC function map]
// Original: FUN_0042c574 @ 0042c574
// Responsibility: Map runtime sharing mode bits to Windows FILE_SHARE flags.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Switches mode &0x70 and produces share masks 0,1,2,3, including read-only default
// behavior.; research/ghidra/exports/uharc-unpacked-decomp.c:35038; function index body size 88
// bytes.
// [/UHARC function map]

void __fastcall crt_map_open_sharing_flags(undefined4 param_1,byte *param_2)

{
  uint in_EAX;
  uint uVar1;
  
  uVar1 = in_EAX & 0x70;
  if (uVar1 < 0x20) {
    if (uVar1 != 0) {
      if (uVar1 == 0x10) {
        param_2[0] = 0;
        param_2[1] = 0;
        param_2[2] = 0;
        param_2[3] = 0;
        return;
      }
      return;
    }
    param_2[0] = 1;
    param_2[1] = 0;
    param_2[2] = 0;
    param_2[3] = 0;
    if ((in_EAX & 7) == 0) {
      *param_2 = *param_2 | 2;
      return;
    }
  }
  else {
    if (uVar1 < 0x21) {
      param_2[0] = 1;
      param_2[1] = 0;
      param_2[2] = 0;
      param_2[3] = 0;
      return;
    }
    if (0x2f < uVar1) {
      if (uVar1 < 0x31) {
        param_2[0] = 2;
        param_2[1] = 0;
        param_2[2] = 0;
        param_2[3] = 0;
        return;
      }
      if (uVar1 != 0x40) {
        return;
      }
      param_2[0] = 3;
      param_2[1] = 0;
      param_2[2] = 0;
      param_2[3] = 0;
    }
  }
  return;
}

/* 0042c5d0 | FUN_0042c5d0 | verified
 * Allocate or resize descriptor-mode flags and zero newly available slots.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0042c5d0 @ 0042c5d0
// Responsibility: Allocate or resize descriptor-mode flags and zero newly available slots.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Migrates static DAT_00447170 to allocated PTR_DAT_004471c0 or reallocates it; tracks
// DAT_0044716c.; research/ghidra/exports/uharc-unpacked-decomp.c:35097; function index body size
// 187 bytes.
// [/UHARC function map]

void crt_grow_descriptor_flags_table(void)

{
  undefined8 uVar1;
  uint in_EAX;
  int *piVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  uint uVar3;
  int iVar4;
  undefined4 extraout_ECX_01;
  undefined4 uVar5;
  undefined4 extraout_EDX;
  undefined4 *puVar6;
  undefined1 *puVar7;
  undefined4 *puVar8;
  undefined1 *puVar9;
  undefined8 uVar10;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d0)();
  if (PTR_DAT_004471c0 == &DAT_00447170) {
    _DAT_00489370 = DAT_0044716c;
    uVar10 = crt_malloc(extraout_ECX,&DAT_00447170);
    uVar5 = extraout_ECX_00;
    if ((int)uVar10 != 0) {
      uVar3 = DAT_0044716c & 0x3fffffff;
      uVar1 = uVar10;
      while( true ) {
        puVar6 = (undefined4 *)((ulonglong)uVar1 >> 0x20);
        puVar8 = (undefined4 *)uVar1;
        if (uVar3 == 0) break;
        uVar3 = uVar3 - 1;
        uVar1 = CONCAT44(puVar6 + 1,puVar8 + 1);
        *puVar8 = *puVar6;
      }
      iVar4 = 0;
      while( true ) {
        puVar7 = (undefined1 *)((ulonglong)uVar1 >> 0x20);
        puVar9 = (undefined1 *)uVar1;
        if (iVar4 == 0) break;
        iVar4 = iVar4 + -1;
        uVar1 = CONCAT44(puVar7 + 1,puVar9 + 1);
        *puVar9 = *puVar7;
      }
      uVar5 = 0;
    }
  }
  else {
    piVar2 = crt_realloc(extraout_ECX,in_EAX << 2);
    uVar10 = CONCAT44(extraout_EDX,piVar2);
    uVar5 = extraout_ECX_01;
  }
  if ((undefined *)uVar10 == (undefined *)0x0) {
    crt_set_errno(uVar5,(int)((ulonglong)uVar10 >> 0x20));
  }
  else {
    crt_memset(DAT_0044716c,0);
    DAT_0044716c = in_EAX;
    PTR_DAT_004471c0 = (undefined *)uVar10;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
  return;
}

/* 0042c6c8 | FUN_0042c6c8 | verified
 * Return descriptor flags after lazy terminal detection for standard streams.
 */
// [UHARC function map]
// Original: FUN_0042c6c8 @ 0042c6c8
// Responsibility: Return descriptor flags after lazy terminal detection for standard streams.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Checks table capacity, calls 0042db60 isatty once for descriptors below 3, sets bits
// 0x4000/0x2000.; research/ghidra/exports/uharc-unpacked-decomp.c:35163; function index body size
// 87 bytes.
// [/UHARC function map]

longlong __fastcall crt_get_descriptor_flags(undefined4 param_1,uint param_2)

{
  int iVar1;
  byte bVar2;
  uint in_EAX;
  uint uVar3;
  longlong lVar4;
  
  if (DAT_0044716c <= in_EAX) {
    return (ulonglong)param_2 << 0x20;
  }
  if (in_EAX < 3) {
    iVar1 = in_EAX * 4;
    bVar2 = PTR_DAT_004471c0[iVar1 + 1];
    if ((bVar2 & 0x40) == 0) {
      uVar3 = CONCAT22((short)((uint)param_1 >> 0x10),CONCAT11(bVar2,bVar2)) | 0x4000;
      PTR_DAT_004471c0[iVar1 + 1] = (char)(uVar3 >> 8);
      lVar4 = crt_isatty(uVar3,in_EAX);
      in_EAX = (uint)((ulonglong)lVar4 >> 0x20);
      if ((int)lVar4 != 0) {
        PTR_DAT_004471c0[iVar1 + 1] = PTR_DAT_004471c0[iVar1 + 1] | 0x20;
      }
    }
  }
  return CONCAT44(param_2,*(undefined4 *)(PTR_DAT_004471c0 + in_EAX * 4));
}

/* 0042c720 | FUN_0042c720 | verified
 * Set file-descriptor mode flags, growing the table if required.
 */
// [UHARC function map]
// Original: FUN_0042c720 @ 0042c720
// Responsibility: Set file-descriptor mode flags, growing the table if required.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Calls 0042c5d0 when out of capacity, stores zero or param_2|0x4000.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35193; function index body size 90 bytes.
// [/UHARC function map]

uint __fastcall crt_set_descriptor_flags(undefined4 param_1,uint param_2)

{
  uint in_EAX;
  uint extraout_EDX;
  uint uVar1;
  
  if (DAT_0044716c <= in_EAX) {
    crt_grow_descriptor_flags_table();
    param_2 = extraout_EDX;
  }
  if (DAT_0044716c <= in_EAX) {
    return 0xffffffff;
  }
  if (param_2 == 0) {
    uVar1 = 0;
  }
  else {
    uVar1 = param_2 | 0x4000;
  }
  *(uint *)(PTR_DAT_004471c0 + in_EAX * 4) = uVar1;
  return in_EAX;
}

/* 0042c780 | FUN_0042c780 | verified
 * Close an OS file handle and release its descriptor.
 */
// [UHARC function map]
// Original: FUN_0042c780 @ 0042c780
// Responsibility: Close an OS file handle and release its descriptor.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: CloseHandle or runtime callback, 0042c31c slot release, 0042c720 flags reset.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35219; function index body size 32 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_close(undefined4 param_1,undefined4 param_2)

{
  HANDLE hObject;
  int iVar1;
  BOOL BVar2;
  uint in_EAX;
  int iVar3;
  int extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_EDX;
  undefined4 uVar4;
  undefined8 uVar5;
  
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(param_1,param_2);
    return 0xffffffff;
  }
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(param_1,param_2);
    return 0xffffffff;
  }
  iVar3 = 0;
  uVar4 = 0;
  hObject = *(HANDLE *)(DAT_0044715c + in_EAX * 4);
  if ((DAT_0043e284 == (code *)0x0) || (iVar1 = (*DAT_0043e278)(), iVar3 = extraout_ECX, iVar1 == 0)
     ) {
    if ((iVar3 == 0) && (BVar2 = CloseHandle(hObject), BVar2 == 0)) {
      uVar5 = crt_fail_with_last_error(extraout_ECX_00,extraout_EDX);
      uVar4 = (undefined4)uVar5;
    }
  }
  else {
    (*DAT_0043e27c)();
    (*DAT_0043e284)();
  }
  crt_release_file_descriptor();
  crt_set_descriptor_flags(extraout_ECX_01,0);
  return uVar4;
}

/* 0042c7ac | FUN_0042c7ac | probable
 * Return the per-thread DOS/Win32 error storage address.
 */
// [UHARC function map]
// Original: FUN_0042c7ac @ 0042c7ac
// Responsibility: Return the per-thread DOS/Win32 error storage address.
// Module: runtime_file_descriptors
// Confidence: probable
// Evidence: Returns thread-data pointer +8; neighboring errno handling uses thread offset +4.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35263; function index body size 10 bytes.
// [/UHARC function map]

int crt_doserrno_pointer(void)

{
  int iVar1;
  
  iVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  return iVar1 + 8;
}

/* 0042d640 | FUN_0042d640 | verified
 * Flush a file descriptor's OS buffers.
 */
// [UHARC function map]
// Original: FUN_0042d640 @ 0042d640
// Responsibility: Flush a file descriptor's OS buffers.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: Validates descriptor then FlushFileBuffers on DAT_0044715c[index], reports errors.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35889; function index body size 73 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_commit(undefined4 param_1,undefined4 param_2)

{
  uint in_EAX;
  BOOL BVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined4 uVar2;
  
  uVar2 = 0;
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(param_1,param_2);
    return CONCAT44(param_2,0xffffffff);
  }
  BVar1 = FlushFileBuffers(*(HANDLE *)(DAT_0044715c + in_EAX * 4));
  if (BVar1 == 0) {
    crt_fail_with_last_error(extraout_ECX,extraout_EDX);
    uVar2 = 0xffffffff;
  }
  return CONCAT44(param_2,uVar2);
}

/* 0042db60 | FUN_0042db60 | verified
 * Check whether a file descriptor refers to a character device.
 */
// [UHARC function map]
// Original: FUN_0042db60 @ 0042db60
// Responsibility: Check whether a file descriptor refers to a character device.
// Module: runtime_file_descriptors
// Confidence: verified
// Evidence: GetFileType(handle)==FILE_TYPE_CHAR (2), with runtime-redirection callback
// alternative.; research/ghidra/exports/uharc-unpacked-decomp.c:36152; function index body size 65
// bytes.
// [/UHARC function map]

longlong __fastcall crt_isatty(undefined4 param_1,uint param_2)

{
  int in_EAX;
  DWORD DVar1;
  undefined8 uVar2;
  
  if (DAT_0043e278 != (code *)0x0) {
    uVar2 = (*DAT_0043e278)(param_2,param_1);
    in_EAX = (int)((ulonglong)uVar2 >> 0x20);
    if ((int)uVar2 != 0) {
      return CONCAT44(param_2,1);
    }
  }
  DVar1 = GetFileType(*(HANDLE *)(DAT_0044715c + in_EAX * 4));
  if (DVar1 == 2) {
    return CONCAT44(param_2,1);
  }
  return (ulonglong)param_2 << 0x20;
}
