/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040cc80 | thunk_FUN_004267c0 | verified
 * Thunk to DeleteFileA-based file removal.
 */
// [UHARC function map]
// Original: thunk_FUN_004267c0 @ 0040cc80
// Responsibility: Thunk to DeleteFileA-based file removal.
// Module: runtime_filesystem
// Confidence: verified
// Evidence: Export resolves thunk_FUN_004267c0 to DeleteFileA and Win32-error conversion.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10991; function index body size 5 bytes.
// [/UHARC function map]

longlong __fastcall crt_remove_file_thunk(undefined4 param_1,uint param_2)

{
  LPCSTR in_EAX;
  BOOL BVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined8 uVar2;
  
  BVar1 = DeleteFileA(in_EAX);
  if (BVar1 == 0) {
    uVar2 = crt_fail_with_last_error(extraout_ECX,extraout_EDX);
    return CONCAT44(param_2,(int)uVar2);
  }
  return (ulonglong)param_2 << 0x20;
}

/* 0040dfe0 | FUN_0040dfe0 | verified
 * Start a DOS-style file search with attribute filtering.
 */
// [UHARC function map]
// Original: FUN_0040dfe0 @ 0040dfe0
// Responsibility: Start a DOS-style file search with attribute filtering.
// Module: runtime_filesystem
// Confidence: verified
// Evidence: FindFirstFileA, 0042b2e4 attribute matcher, stores HANDLE and mask, converts result
// with 0042b2a8.; research/ghidra/exports/uharc-unpacked-decomp.c:12567; function index body size
// 133 bytes.
// [/UHARC function map]

DWORD __fastcall crt_dos_findfirst(undefined4 param_1,uint param_2)

{
  LPCSTR in_EAX;
  HANDLE hFindFile;
  DWORD DVar1;
  int iVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 *unaff_EBX;
  _WIN32_FIND_DATAA _Stack_150;
  
  hFindFile = FindFirstFileA(in_EAX,&_Stack_150);
  if (hFindFile == (HANDLE)0xffffffff) {
    *unaff_EBX = 0xffffffff;
    DVar1 = GetLastError();
    crt_map_win32_error(extraout_ECX_00,extraout_EDX);
  }
  else {
    iVar2 = crt_find_next_matching_attributes(extraout_ECX,param_2);
    if (iVar2 == 0) {
      DVar1 = GetLastError();
      crt_map_win32_error(extraout_ECX_02,extraout_EDX_00);
      *unaff_EBX = 0xffffffff;
      FindClose(hFindFile);
      return DVar1;
    }
    *unaff_EBX = hFindFile;
    unaff_EBX[1] = param_2;
    crt_convert_find_record(extraout_ECX_01,(undefined1 *)&_Stack_150);
    DVar1 = 0;
  }
  return DVar1;
}

/* 0040e068 | FUN_0040e068 | verified
 * Advance a DOS-style file search.
 */
// [UHARC function map]
// Original: FUN_0040e068 @ 0040e068
// Responsibility: Advance a DOS-style file search.
// Module: runtime_filesystem
// Confidence: verified
// Evidence: FindNextFileA, attribute filtering and find-data conversion.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12608; function index body size 112 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_dos_findnext(undefined4 param_1,undefined4 param_2)

{
  undefined4 *in_EAX;
  BOOL BVar1;
  DWORD DVar2;
  int iVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  _WIN32_FIND_DATAA _Stack_150;
  
  BVar1 = FindNextFileA((HANDLE)*in_EAX,&_Stack_150);
  if (BVar1 == 0) {
    DVar2 = GetLastError();
    crt_map_win32_error(extraout_ECX_00,extraout_EDX);
  }
  else {
    iVar3 = crt_find_next_matching_attributes(extraout_ECX,in_EAX[1]);
    if (iVar3 == 0) {
      DVar2 = GetLastError();
      crt_map_win32_error(extraout_ECX_02,extraout_EDX_00);
      return CONCAT44(param_2,DVar2);
    }
    crt_convert_find_record(extraout_ECX_01,(undefined1 *)&_Stack_150);
    DVar2 = 0;
  }
  return CONCAT44(param_2,DVar2);
}

/* 0040e0d8 | FUN_0040e0d8 | verified
 * Close a DOS-style file search.
 */
// [UHARC function map]
// Original: FUN_0040e0d8 @ 0040e0d8
// Responsibility: Close a DOS-style file search.
// Module: runtime_filesystem
// Confidence: verified
// Evidence: FindClose unless handle -1; converts Win32 error on failure.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12643; function index body size 45 bytes.
// [/UHARC function map]

longlong __fastcall crt_dos_findclose(undefined4 param_1,uint param_2)

{
  undefined4 *in_EAX;
  BOOL BVar1;
  DWORD DVar2;
  undefined4 extraout_ECX;
  undefined8 uVar3;
  
  if ((HANDLE)*in_EAX != (HANDLE)0xffffffff) {
    BVar1 = FindClose((HANDLE)*in_EAX);
    if (BVar1 == 0) {
      DVar2 = GetLastError();
      uVar3 = crt_map_win32_error(extraout_ECX,DVar2);
      return CONCAT44(param_2,(int)((ulonglong)uVar3 >> 0x20));
    }
  }
  return (ulonglong)param_2 << 0x20;
}

/* 0040e40e | thunk_FUN_0042b5f0 | verified
 * Thunk for checking file existence and write accessibility.
 */
// [UHARC function map]
// Original: thunk_FUN_0042b5f0 @ 0040e40e
// Responsibility: Thunk for checking file existence and write accessibility.
// Module: runtime_filesystem
// Confidence: verified
// Evidence: GetFileAttributesA, missing-file error, and read-only bit check when mode &2.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12914; function index body size 5 bytes.
// [/UHARC function map]

longlong __fastcall crt_access_thunk(undefined4 param_1,uint param_2)

{
  LPCSTR in_EAX;
  DWORD DVar1;
  undefined4 extraout_ECX;
  uint extraout_EDX;
  longlong lVar2;
  
  DVar1 = GetFileAttributesA(in_EAX);
  if (DVar1 == 0xffffffff) {
    lVar2 = crt_fail_with_last_error(extraout_ECX,extraout_EDX);
    return lVar2;
  }
  if (((param_2 & 2) == 0) || ((DVar1 & 1) == 0)) {
    return (ulonglong)extraout_EDX << 0x20;
  }
  lVar2 = crt_map_win32_error(extraout_ECX,extraout_EDX);
  return lVar2;
}

/* 0040e800 | FUN_0040e800 | verified
 * Rename or move a file.
 */
// [UHARC function map]
// Original: FUN_0040e800 @ 0040e800
// Responsibility: Rename or move a file.
// Module: runtime_filesystem
// Confidence: verified
// Evidence: MoveFileA followed by runtime Win32-error conversion.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13197; function index body size 25 bytes.
// [/UHARC function map]

longlong __fastcall crt_rename(undefined4 param_1,LPCSTR param_2)

{
  LPCSTR in_EAX;
  BOOL BVar1;
  undefined4 extraout_ECX;
  uint extraout_EDX;
  longlong lVar2;
  
  BVar1 = MoveFileA(in_EAX,param_2);
  if (BVar1 == 0) {
    lVar2 = crt_fail_with_last_error(extraout_ECX,extraout_EDX);
    return lVar2;
  }
  return (ulonglong)extraout_EDX << 0x20;
}

/* 0042d690 | FUN_0042d690 | verified
 * Return the current process identifier.
 */
// [UHARC function map]
// Original: FUN_0042d690 @ 0042d690
// Responsibility: Return the current process identifier.
// Module: runtime_filesystem
// Confidence: verified
// Evidence: Direct GetCurrentProcessId wrapper; decompiler drops register return annotation.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35913; function index body size 12 bytes.
// [/UHARC function map]

void crt_getpid(void)

{
  GetCurrentProcessId();
  return;
}
