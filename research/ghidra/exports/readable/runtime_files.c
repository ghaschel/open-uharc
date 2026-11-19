/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004243a0 | FUN_004243a0 | verified
 * Read a file's attributes using a find record.
 */
// [UHARC function map]
// Original: FUN_004243a0 @ 004243a0
// Responsibility: Read a file's attributes using a find record.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27554: Calls FindFirstFileA, copies
// dwFileAttributes to the result and FindClose; failures pass GetLastError to 0x42b20c.
// [/UHARC function map]

undefined4 __fastcall crt_get_file_attributes(undefined4 param_1,DWORD *param_2)

{
  LPCSTR in_EAX;
  HANDLE hFindFile;
  DWORD DVar1;
  undefined4 uVar2;
  undefined4 extraout_ECX;
  undefined8 uVar3;
  _WIN32_FIND_DATAA local_148;
  undefined4 uStack_8;
  
  uStack_8 = param_1;
  hFindFile = FindFirstFileA(in_EAX,&local_148);
  if (hFindFile == (HANDLE)0xffffffff) {
    DVar1 = GetLastError();
    uVar3 = crt_map_win32_error(extraout_ECX,DVar1);
    uVar2 = (undefined4)((ulonglong)uVar3 >> 0x20);
  }
  else {
    *param_2 = local_148.dwFileAttributes;
    FindClose(hFindFile);
    uVar2 = 0;
  }
  return uVar2;
}

/* 004243f0 | FUN_004243f0 | verified
 * Set Win32 file attributes with zero converted to normal.
 */
// [UHARC function map]
// Original: FUN_004243f0 @ 004243f0
// Responsibility: Set Win32 file attributes with zero converted to normal.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27583: Maps zero to 0x80, calls
// SetFileAttributesA and maps GetLastError.
// [/UHARC function map]

undefined4 __fastcall crt_set_file_attributes(undefined4 param_1,DWORD param_2)

{
  LPCSTR in_EAX;
  BOOL BVar1;
  DWORD DVar2;
  undefined4 extraout_ECX;
  undefined8 uVar3;
  
  if (param_2 == 0) {
    param_2 = 0x80;
  }
  BVar1 = SetFileAttributesA(in_EAX,param_2);
  if (BVar1 == 0) {
    DVar2 = GetLastError();
    uVar3 = crt_map_win32_error(extraout_ECX,DVar2);
    return (int)((ulonglong)uVar3 >> 0x20);
  }
  return 0;
}

/* 00424420 | FUN_00424420 | verified
 * Open an existing file into the runtime descriptor table.
 */
// [UHARC function map]
// Original: FUN_00424420 @ 00424420
// Responsibility: Open an existing file into the runtime descriptor table.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27606: Reserves descriptor with
// 0x42c274, translates access/share flags, calls CreateFileA with OPEN_EXISTING=3, associates
// handle and installs descriptor mode.
// [/UHARC function map]

DWORD __fastcall crt_open_existing_file(undefined4 param_1,undefined4 param_2)

{
  LPCSTR in_EAX;
  int iVar1;
  DWORD DVar2;
  HANDLE pvVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_EDX;
  int *unaff_EBX;
  uint unaff_EBP;
  uint uVar4;
  ulonglong uVar5;
  DWORD local_28;
  DWORD local_24;
  DWORD local_20;
  LPCSTR local_1c;
  int local_18;
  
  local_1c = in_EAX;
  uVar5 = crt_allocate_file_descriptor(param_2,param_2);
  uVar4 = (uint)(uVar5 >> 0x20);
  iVar1 = (int)uVar5;
  local_18 = iVar1;
  if (iVar1 == -1) {
    crt_map_win32_error(extraout_ECX,uVar4);
    DVar2 = 8;
  }
  else {
    uVar4 = uVar4 & 7;
    crt_map_open_access_flags(extraout_ECX,&local_24);
    DVar2 = 0;
    crt_map_open_sharing_flags(extraout_ECX_00,(byte *)&local_20);
    pvVar3 = CreateFileA(local_1c,local_24,local_20,(LPSECURITY_ATTRIBUTES)0x0,3,local_28,
                         (HANDLE)0x0);
    if (pvVar3 == (HANDLE)0xffffffff) {
      DVar2 = GetLastError();
      crt_map_win32_error(extraout_ECX_02,extraout_EDX);
      crt_release_file_descriptor();
    }
    else {
      crt_set_os_handle(extraout_ECX_01,pvVar3);
      *unaff_EBX = iVar1;
      if (uVar4 == 2) {
        unaff_EBP = 3;
      }
      if ((uVar5 & 0x700000000) == 0) {
        unaff_EBP = 1;
      }
      if (uVar4 == 1) {
        unaff_EBP = 2;
      }
      crt_set_descriptor_flags(extraout_ECX_03,unaff_EBP);
    }
  }
  return DVar2;
}

/* 004244f8 | FUN_004244f8 | verified
 * Close a runtime descriptor and return its stored OS error.
 */
// [UHARC function map]
// Original: FUN_004244f8 @ 004244f8
// Responsibility: Close a runtime descriptor and return its stored OS error.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27670: Assembly calls descriptor close
// 0x42c780, calls 0x42c7ac to get the per-thread OS-error address, then MOV EAX,[EAX]; RET. This
// confirms the returned slot value despite the hidden-register ABI.
// [/UHARC function map]

undefined4 __fastcall crt_close_file_os_error(undefined4 param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  
  crt_close(param_1,param_2);
  puVar1 = (undefined4 *)crt_doserrno_pointer();
  return *puVar1;
}

/* 00424560 | FUN_00424560 | verified
 * Set file access/write timestamps from a DOS timestamp.
 */
// [UHARC function map]
// Original: FUN_00424560 @ 00424560
// Responsibility: Set file access/write timestamps from a DOS timestamp.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27682: Fetches current file times,
// converts supplied DOS date/time with 0x42b278, and calls SetFileTime retaining creation time.
// [/UHARC function map]

DWORD __fastcall crt_set_file_dos_timestamp(undefined4 param_1,undefined4 param_2)

{
  HANDLE hFile;
  int in_EAX;
  BOOL BVar1;
  DWORD DVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_EDX;
  WORD unaff_BX;
  _FILETIME _Stack_28;
  _FILETIME local_20;
  _FILETIME local_18;
  undefined4 local_10;
  
  hFile = *(HANDLE *)(DAT_0044715c + in_EAX * 4);
  local_10 = param_2;
  BVar1 = GetFileTime(hFile,&local_18,&local_20,&_Stack_28);
  if (BVar1 != 0) {
    crt_dos_datetime_to_filetime(extraout_ECX,unaff_BX);
    BVar1 = SetFileTime(hFile,&local_18,&_Stack_28,&_Stack_28);
    if (BVar1 != 0) {
      return 0;
    }
  }
  DVar2 = GetLastError();
  crt_map_win32_error(extraout_ECX_00,extraout_EDX);
  return DVar2;
}

/* 00424600 | FUN_00424600 | verified
 * Create a directory and translate failures to runtime error.
 */
// [UHARC function map]
// Original: FUN_00424600 @ 00424600
// Responsibility: Create a directory and translate failures to runtime error.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27735: Direct CreateDirectoryA call
// with null security attributes; failure goes through 0x42b238.
// [/UHARC function map]

longlong __fastcall crt_make_directory(undefined4 param_1,uint param_2)

{
  LPCSTR in_EAX;
  BOOL BVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined8 uVar2;
  
  BVar1 = CreateDirectoryA(in_EAX,(LPSECURITY_ATTRIBUTES)0x0);
  if (BVar1 == 0) {
    uVar2 = crt_fail_with_last_error(extraout_ECX,extraout_EDX);
    return CONCAT44(param_2,(int)uVar2);
  }
  return (ulonglong)param_2 << 0x20;
}

/* 00426580 | FUN_00426580 | verified
 * Seek a runtime file descriptor.
 */
// [UHARC function map]
// Original: FUN_00426580 @ 00426580
// Responsibility: Seek a runtime file descriptor.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29827: Checks descriptor bounds,
// resolves HANDLE table at 0x44715c, updates descriptor flags and calls SetFilePointer; maps
// failure.
// [/UHARC function map]

DWORD __fastcall crt_seek_descriptor(undefined4 param_1,uint param_2)

{
  uint in_EAX;
  DWORD DVar1;
  int extraout_ECX;
  int extraout_ECX_00;
  int iVar2;
  undefined4 extraout_ECX_01;
  undefined4 extraout_EDX;
  DWORD unaff_EBX;
  ulonglong uVar3;
  undefined8 uVar4;
  
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(in_EAX,param_2);
    return 0xffffffff;
  }
  uVar3 = crt_get_descriptor_flags(in_EAX,param_2);
  iVar2 = extraout_ECX;
  if ((0 < (int)param_2) && ((uVar3 & 0x80) == 0)) {
    crt_set_descriptor_flags(extraout_ECX,(uint)uVar3 | 0x8000);
    iVar2 = extraout_ECX_00;
  }
  DVar1 = SetFilePointer(*(HANDLE *)(DAT_0044715c + iVar2 * 4),param_2,(PLONG)0x0,unaff_EBX);
  if (DVar1 == 0xffffffff) {
    uVar4 = crt_fail_with_last_error(extraout_ECX_01,extraout_EDX);
    DVar1 = (DWORD)uVar4;
  }
  return DVar1;
}

/* 004265e0 | FUN_004265e0 | verified
 * Close a runtime descriptor including custom device handling.
 */
// [UHARC function map]
// Original: FUN_004265e0 @ 004265e0
// Responsibility: Close a runtime descriptor including custom device handling.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29861: Checks bounds, obtains HANDLE,
// calls device close hook or CloseHandle, then releases descriptor and clears mode via
// 0x42c31c/0x42c720.
// [/UHARC function map]

undefined8 __fastcall crt_close_descriptor(undefined4 param_1,undefined4 param_2)

{
  HANDLE hObject;
  uint in_EAX;
  undefined4 uVar1;
  int iVar2;
  BOOL BVar3;
  int iVar4;
  int extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_EDX;
  undefined8 uVar5;
  
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(param_1,param_2);
    uVar1 = 0xffffffff;
    goto LAB_00426663;
  }
  iVar4 = 0;
  uVar1 = 0;
  hObject = *(HANDLE *)(DAT_0044715c + in_EAX * 4);
  if (DAT_0043e284 == (code *)0x0) {
LAB_0042663a:
    if (iVar4 == 0) {
      BVar3 = CloseHandle(hObject);
      if (BVar3 == 0) {
        uVar5 = crt_fail_with_last_error(extraout_ECX_00,extraout_EDX);
        uVar1 = (undefined4)uVar5;
      }
    }
  }
  else {
    iVar2 = (*DAT_0043e278)();
    iVar4 = extraout_ECX;
    if (iVar2 == 0) goto LAB_0042663a;
    (*DAT_0043e27c)();
    (*DAT_0043e284)();
  }
  crt_release_file_descriptor();
  crt_set_descriptor_flags(extraout_ECX_01,0);
LAB_00426663:
  return CONCAT44(param_2,uVar1);
}

/* 00426670 | FUN_00426670 | verified
 * Choose a temporary-file directory and append a separator.
 */
// [UHARC function map]
// Original: FUN_00426670 @ 00426670
// Responsibility: Choose a temporary-file directory and append a separator.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29909: Tries environment names through
// 0x43e394 and getenv-like 0x40d960; canonical PE table resolves to TMP, TEMP, TMPDIR, TEMPDIR and
// an empty fallback. Falls back to current directory 0x42b380 and ensures a trailing separator.
// [/UHARC function map]

void __fastcall crt_choose_temp_directory(uint param_1,char *param_2)

{
  char cVar1;
  char *in_EAX;
  int iVar2;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint uVar3;
  undefined **ppuVar4;
  char *pcVar5;
  undefined8 uVar6;
  
  *in_EAX = '\0';
  for (ppuVar4 = &PTR_DAT_0043e394; **ppuVar4 != '\0'; ppuVar4 = ppuVar4 + 1) {
    uVar6 = crt_getenv(param_1,param_2);
    param_2 = (char *)uVar6;
    param_1 = extraout_ECX;
    if (param_2 != (char *)0x0) {
      uVar3 = 0xffffffff;
      pcVar5 = param_2;
      do {
        if (uVar3 == 0) break;
        uVar3 = uVar3 - 1;
        cVar1 = *pcVar5;
        pcVar5 = pcVar5 + 1;
      } while (cVar1 != '\0');
      param_1 = ~uVar3 - 1;
      if (param_1 < 0x104) {
        crt_fullpath(param_1,param_2);
        param_1 = extraout_ECX_00;
        break;
      }
    }
  }
  if (*in_EAX == '\0') {
    crt_get_current_directory(param_1,0x103);
  }
  uVar3 = 0xffffffff;
  pcVar5 = in_EAX;
  do {
    if (uVar3 == 0) break;
    uVar3 = uVar3 - 1;
    cVar1 = *pcVar5;
    pcVar5 = pcVar5 + 1;
  } while (cVar1 != '\0');
  iVar2 = 0;
  if (~uVar3 != 1) {
    iVar2 = ~uVar3 - 2;
  }
  if ((in_EAX[iVar2] != '\\') && (in_EAX[iVar2] != '/')) {
    in_EAX[iVar2 + 1] = '\\';
    in_EAX[iVar2 + 2] = '\0';
  }
  return;
}

/* 0042670c | FUN_0042670c | verified
 * Convert a small integer to lowercase hexadecimal digit.
 */
// [UHARC function map]
// Original: FUN_0042670c @ 0042670c
// Responsibility: Convert a small integer to lowercase hexadecimal digit.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29968: Adds 0x30, or 0x57 when result
// exceeds 0x39.
// [/UHARC function map]

int crt_hex_digit(void)

{
  int in_EAX;
  int iVar1;
  
  iVar1 = in_EAX + 0x30;
  if (0x39 < iVar1) {
    iVar1 = in_EAX + 0x57;
  }
  return iVar1;
}

/* 00426718 | FUN_00426718 | verified
 * Construct a temporary filename in a selected directory.
 */
// [UHARC function map]
// Original: FUN_00426718 @ 00426718
// Responsibility: Construct a temporary filename in a selected directory.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29983: Uses 0x426670, emits prefix t,
// hexadecimal digits via 0x42670c and extension .t followed by two digits; terminates at offset 12.
// [/UHARC function map]

void crt_generate_temp_name(void)

{
  int in_EAX;
  undefined4 *puVar1;
  int iVar2;
  uint extraout_ECX;
  int extraout_ECX_00;
  int extraout_EDX;
  undefined1 *puVar3;
  
  crt_getpid();
  puVar1 = (undefined4 *)crt_get_temp_name_buffer();
  iVar2 = crt_choose_temp_directory(extraout_ECX,(char *)*puVar1);
  puVar3 = (undefined1 *)(in_EAX + iVar2);
  *puVar3 = 0x74;
  do {
    iVar2 = crt_hex_digit();
    *(char *)(extraout_EDX + 1) = (char)iVar2;
  } while (extraout_EDX != extraout_ECX_00);
  puVar3[8] = 0x2e;
  puVar3[9] = 0x74;
  iVar2 = crt_hex_digit();
  puVar3[10] = (char)iVar2;
  iVar2 = crt_hex_digit();
  puVar3[0xc] = 0;
  puVar3[0xb] = (char)iVar2;
  return;
}

/* 00426788 | FUN_00426788 | verified
 * Generate a temporary name from stream metadata and delete that path.
 */
// [UHARC function map]
// Original: FUN_00426788 @ 00426788
// Responsibility: Generate a temporary name from stream metadata and delete that path.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30015: Assembly reads the
// temporary-file byte from pointer at stream+8 then +0x14, supplies it to 0x426718 with a stack
// path buffer, and calls delete thunk 0x40cc80 to 0x4267c0. The latter calls DeleteFileA.
// [/UHARC function map]

undefined8 __fastcall crt_delete_generated_temp_file(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  uint extraout_EDX;
  longlong lVar1;
  
  crt_generate_temp_name();
  lVar1 = crt_remove_file_thunk(extraout_ECX,extraout_EDX);
  return CONCAT44(param_2,(int)lVar1);
}

/* 004267c0 | FUN_004267c0 | verified
 * Delete a file and translate Win32 errors.
 */
// [UHARC function map]
// Original: FUN_004267c0 @ 004267c0
// Responsibility: Delete a file and translate Win32 errors.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30029: Direct DeleteFileA followed by
// 0x42b238 on failure.
// [/UHARC function map]

longlong __fastcall crt_delete_file(undefined4 param_1,uint param_2)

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

/* 0042ac04 | FUN_0042ac04 | verified
 * Gather variadic open-mode arguments and dispatch file opening.
 */
// [UHARC function map]
// Original: FUN_0042ac04 @ 0042ac04
// Responsibility: Gather variadic open-mode arguments and dispatch file opening.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33538: Forms pointer to stack argument
// param_6 and calls open core 0x42ac2c with flags param_4.
// [/UHARC function map]

void __fastcall
crt_open_variadic(undefined4 param_1,undefined4 param_2,undefined4 param_3,uint param_4,
                 undefined4 param_5,undefined1 param_6)

{
  undefined1 *local_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  local_10 = &param_6;
  uStack_c = param_2;
  uStack_8 = param_1;
  crt_open_descriptor(&local_10,param_4);
  return;
}

/* 0042ac2c | FUN_0042ac2c | verified
 * Open/create a file with runtime access, sharing, creation and text flags.
 */
// [UHARC function map]
// Original: FUN_0042ac2c @ 0042ac2c
// Responsibility: Open/create a file with runtime access, sharing, creation and text flags.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33555: Allocates descriptor, builds
// SECURITY_ATTRIBUTES, resolves create/exclusive/truncate flags, calls CreateFileA and installs
// HANDLE/mode; optional device hook branch.
// [/UHARC function map]

int __fastcall crt_open_descriptor(undefined4 param_1,uint param_2)

{
  uint *puVar1;
  LPCSTR in_EAX;
  int iVar2;
  int iVar3;
  DWORD dwCreationDisposition;
  HANDLE pvVar4;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  int *extraout_ECX_01;
  int *extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  int *piVar5;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 uVar6;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 extraout_EDX;
  uint extraout_EDX_00;
  undefined4 extraout_EDX_01;
  uint extraout_EDX_02;
  uint uVar7;
  DWORD dwFlagsAndAttributes;
  uint uVar8;
  ulonglong uVar9;
  undefined8 uVar10;
  longlong lVar11;
  _SECURITY_ATTRIBUTES local_30;
  DWORD local_24;
  DWORD local_20;
  uint local_1c;
  DWORD local_14;
  
  uVar9 = crt_allocate_file_descriptor(param_1,param_2);
  iVar2 = (int)uVar9;
  if (iVar2 == -1) {
    return -1;
  }
  uVar8 = (uint)(uVar9 >> 0x20) & 7;
  crt_map_open_access_flags(extraout_ECX,&local_20);
  dwFlagsAndAttributes = 0x80;
  crt_map_open_sharing_flags(extraout_ECX_00,(byte *)&local_24);
  local_30.lpSecurityDescriptor = (LPVOID)0x0;
  local_30.nLength = 0xc;
  local_30.bInheritHandle = (BOOL)((param_2 & 0x80) == 0);
  piVar5 = extraout_ECX_01;
  if ((DAT_0043e280 == (code *)0x0) ||
     (iVar3 = crt_compare_ascii_case_insensitive(extraout_ECX_01,&DAT_00435ee0),
     piVar5 = extraout_ECX_02, iVar3 != 0)) {
    if ((param_2 & 0x20) == 0) {
      if ((param_2 & 0x40) == 0) {
        dwCreationDisposition = 3;
      }
      else {
        dwCreationDisposition = 5;
      }
    }
    else {
      puVar1 = (uint *)*piVar5;
      *piVar5 = (int)(puVar1 + 1);
      local_1c = *puVar1;
      *piVar5 = 0;
      local_1c = local_1c & ~DAT_00447250;
      if (((local_1c & 0x100) != 0) && ((local_1c & 0x80) == 0)) {
        dwFlagsAndAttributes = 1;
      }
      if ((param_2 & 0x400) == 0) {
        if ((param_2 & 0x40) == 0) {
          dwCreationDisposition = 3;
          local_14 = 4;
        }
        else {
          local_14 = 2;
          dwCreationDisposition = 1;
        }
      }
      else {
        local_14 = 1;
        dwCreationDisposition = 1;
      }
    }
    pvVar4 = CreateFileA(in_EAX,local_20,local_24,&local_30,dwCreationDisposition,
                         dwFlagsAndAttributes,(HANDLE)0x0);
    uVar6 = extraout_ECX_05;
    if (pvVar4 == (HANDLE)0xffffffff) {
      if ((param_2 & 0x20) != 0) {
        pvVar4 = CreateFileA(in_EAX,local_20,local_24,(LPSECURITY_ATTRIBUTES)0x0,local_14,
                             dwFlagsAndAttributes,(HANDLE)0x0);
        uVar6 = extraout_ECX_06;
      }
      if (pvVar4 == (HANDLE)0xffffffff) {
        crt_release_file_descriptor();
        uVar10 = crt_fail_with_last_error(extraout_ECX_07,extraout_EDX_01);
        return (int)uVar10;
      }
    }
    crt_set_os_handle(uVar6,pvVar4);
    lVar11 = crt_isatty(extraout_ECX_08,extraout_EDX_02);
    uVar7 = 0;
    uVar6 = extraout_ECX_09;
    if ((int)lVar11 != 0) {
      uVar7 = 0x2000;
    }
  }
  else {
    uVar10 = crt_create_placeholder_standard_handle(extraout_ECX_02,extraout_EDX);
    crt_set_os_handle(extraout_ECX_03,(HANDLE)uVar10);
    (*DAT_0043e280)(0,iVar2,0xffffffff);
    uVar6 = extraout_ECX_04;
    uVar7 = extraout_EDX_00;
  }
  if (uVar8 == 2) {
    uVar7 = uVar7 | 3;
  }
  else if ((uVar9 & 0x700000000) == 0) {
    uVar7 = uVar7 | 1;
  }
  else if (uVar8 == 1) {
    uVar7 = uVar7 | 2;
  }
  if ((param_2 & 0x10) != 0) {
    uVar7 = uVar7 | 0x80;
  }
  if ((param_2 & 0x300) == 0) {
    if (DAT_00437314 != 0x200) goto LAB_0042ae27;
  }
  else if ((param_2 & 0x200) == 0) goto LAB_0042ae27;
  uVar7 = uVar7 | 0x40;
LAB_0042ae27:
  crt_set_descriptor_flags(uVar6,uVar7);
  return iVar2;
}

/* 0042b250 | FUN_0042b250 | verified
 * Convert UTC FILETIME to local DOS date/time.
 */
// [UHARC function map]
// Original: FUN_0042b250 @ 0042b250
// Responsibility: Convert UTC FILETIME to local DOS date/time.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34040: Direct FileTimeToLocalFileTime
// then FileTimeToDosDateTime.
// [/UHARC function map]

void __fastcall crt_filetime_to_dos_datetime(undefined4 param_1,LPWORD param_2)

{
  FILETIME *in_EAX;
  LPWORD unaff_EBX;
  _FILETIME local_10;
  
  FileTimeToLocalFileTime(in_EAX,&local_10);
  FileTimeToDosDateTime(&local_10,param_2,unaff_EBX);
  return;
}

/* 0042b278 | FUN_0042b278 | verified
 * Convert local DOS date/time to UTC FILETIME.
 */
// [UHARC function map]
// Original: FUN_0042b278 @ 0042b278
// Responsibility: Convert local DOS date/time to UTC FILETIME.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34054: Direct DosDateTimeToFileTime
// then LocalFileTimeToFileTime.
// [/UHARC function map]

void __fastcall crt_dos_datetime_to_filetime(undefined4 param_1,WORD param_2)

{
  WORD in_AX;
  LPFILETIME unaff_EBX;
  _FILETIME local_c;
  undefined4 uStack_4;
  
  uStack_4 = param_1;
  DosDateTimeToFileTime(in_AX,param_2,&local_c);
  LocalFileTimeToFileTime(&local_c,unaff_EBX);
  return;
}

/* 0042b2a8 | FUN_0042b2a8 | verified
 * Convert a Win32 find record to runtime directory-entry layout.
 */
// [UHARC function map]
// Original: FUN_0042b2a8 @ 0042b2a8
// Responsibility: Convert a Win32 find record to runtime directory-entry layout.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34070: Calls timestamp converter
// 0x42b250, copies attributes and file-size low field, copies filename from WIN32_FIND_DATA+0x2c
// and terminates output at +0x11d.
// [/UHARC function map]

void __fastcall crt_convert_find_record(undefined4 param_1,undefined1 *param_2)

{
  int in_EAX;
  int extraout_ECX;
  int extraout_ECX_00;
  
  crt_filetime_to_dos_datetime(in_EAX,(LPWORD)(in_EAX + 0x18));
  *(undefined1 *)(extraout_ECX + 0x15) = *param_2;
  *(undefined4 *)(extraout_ECX + 0x1a) = *(undefined4 *)(param_2 + 0x20);
  crt_copy_string_padded(extraout_ECX,param_2 + 0x2c);
  *(undefined1 *)(extraout_ECX_00 + 0x11d) = 0;
  return;
}

/* 0042b2e4 | FUN_0042b2e4 | verified
 * Advance directory enumeration until requested attributes match.
 */
// [UHARC function map]
// Original: FUN_0042b2e4 @ 0042b2e4
// Responsibility: Advance directory enumeration until requested attributes match.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34087: Normalizes zero attributes to
// 0x80, filters hidden/system/directory flags 2/4/0x10, repeatedly calls FindNextFileA.
// [/UHARC function map]

undefined4 __fastcall crt_find_next_matching_attributes(undefined4 param_1,uint param_2)

{
  HANDLE in_EAX;
  BOOL BVar1;
  LPWIN32_FIND_DATAA unaff_EBX;
  
  while( true ) {
    if (unaff_EBX->dwFileAttributes == 0) {
      unaff_EBX->dwFileAttributes = 0x80;
    }
    if (((((param_2 & 2) != 0) || ((unaff_EBX->dwFileAttributes & 2) == 0)) &&
        (((param_2 & 4) != 0 || ((unaff_EBX->dwFileAttributes & 4) == 0)))) &&
       (((param_2 & 0x10) != 0 || ((unaff_EBX->dwFileAttributes & 0x10) == 0)))) break;
    BVar1 = FindNextFileA(in_EAX,unaff_EBX);
    if (BVar1 == 0) {
      return 0;
    }
  }
  return 1;
}

/* 0042b380 | FUN_0042b380 | verified
 * Read the current directory into caller or allocated storage.
 */
// [UHARC function map]
// Original: FUN_0042b380 @ 0042b380
// Responsibility: Read the current directory into caller or allocated storage.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34136: Calls GetCurrentDirectoryA with
// 260-byte buffer, allocates if destination is null, verifies size and copies terminating NUL.
// [/UHARC function map]

undefined4 * __fastcall crt_get_current_directory(undefined4 param_1,uint param_2)

{
  undefined4 *in_EAX;
  DWORD DVar1;
  DWORD extraout_ECX;
  uint uVar2;
  undefined4 extraout_EDX;
  CHAR *pCVar3;
  undefined4 *puVar4;
  undefined8 uVar5;
  CHAR aCStack_114 [260];
  
  DVar1 = GetCurrentDirectoryA(0x104,aCStack_114);
  if (DVar1 == 0) {
    crt_fail_with_last_error(0,extraout_EDX);
    in_EAX = (undefined4 *)0x0;
  }
  else {
    if (in_EAX == (undefined4 *)0x0) {
      uVar5 = crt_malloc(DVar1,extraout_EDX);
      in_EAX = (undefined4 *)uVar5;
      DVar1 = extraout_ECX;
      if (in_EAX == (undefined4 *)0x0) {
        crt_set_errno(extraout_ECX,(int)((ulonglong)uVar5 >> 0x20));
        return (undefined4 *)0x0;
      }
    }
    else if (param_2 < DVar1) {
      crt_set_errno(DVar1,extraout_EDX);
      return (undefined4 *)0x0;
    }
    pCVar3 = aCStack_114;
    puVar4 = in_EAX;
    for (uVar2 = DVar1 + 1 >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar4 = *(undefined4 *)pCVar3;
      pCVar3 = (CHAR *)((int)pCVar3 + 4);
      puVar4 = puVar4 + 1;
    }
    for (uVar2 = DVar1 + 1 & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(CHAR *)puVar4 = *pCVar3;
      pCVar3 = (CHAR *)((int)pCVar3 + 1);
      puVar4 = (undefined4 *)((int)puVar4 + 1);
    }
  }
  return in_EAX;
}

/* 0042b4b0 | FUN_0042b4b0 | verified
 * Read bytes from a runtime descriptor or device hook.
 */
// [UHARC function map]
// Original: FUN_0042b4b0 @ 0042b4b0
// Responsibility: Read bytes from a runtime descriptor or device hook.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34231: Checks descriptor bounds,
// optionally dispatches device read hook, calls ReadFile and returns bytes read; handles
// broken-pipe code 0x6d.
// [/UHARC function map]

DWORD __fastcall crt_read_descriptor(undefined4 param_1,LPVOID param_2)

{
  uint in_EAX;
  DWORD DVar1;
  BOOL BVar2;
  uint extraout_ECX;
  int extraout_ECX_00;
  undefined4 extraout_EDX;
  DWORD unaff_EBX;
  undefined8 uVar3;
  DWORD local_c;
  
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(in_EAX,param_2);
    local_c = 0xffffffff;
  }
  else {
    if (DAT_0043e2a0 != (code *)0x0) {
      uVar3 = (*DAT_0043e278)();
      param_2 = (LPVOID)((ulonglong)uVar3 >> 0x20);
      in_EAX = extraout_ECX;
      if ((int)uVar3 != 0) {
        DVar1 = (*DAT_0043e2a0)();
        return DVar1;
      }
    }
    BVar2 = ReadFile(*(HANDLE *)(DAT_0044715c + in_EAX * 4),param_2,unaff_EBX,&local_c,
                     (LPOVERLAPPED)0x0);
    if (BVar2 == 0) {
      DVar1 = GetLastError();
      crt_map_win32_error(DVar1,extraout_EDX);
      if ((extraout_ECX_00 != 0x6d) || (local_c != 0)) {
        return 0xffffffff;
      }
    }
  }
  return local_c;
}

/* 0042b5f0 | FUN_0042b5f0 | verified
 * Check path existence and requested write access.
 */
// [UHARC function map]
// Original: FUN_0042b5f0 @ 0042b5f0
// Responsibility: Check path existence and requested write access.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34364: Calls GetFileAttributesA;
// rejects write request when READONLY bit 1 is set; failures map Win32 error.
// [/UHARC function map]

longlong __fastcall crt_check_file_access(undefined4 param_1,uint param_2)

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

/* 0042b630 | FUN_0042b630 | verified
 * Write bytes to a runtime descriptor with append and device support.
 */
// [UHARC function map]
// Original: FUN_0042b630 @ 0042b630
// Responsibility: Write bytes to a runtime descriptor with append and device support.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34387: Checks flags, seeks to end for
// append under lock, invokes device hook or WriteFile, records short writes and maps errors.
// [/UHARC function map]

DWORD __fastcall crt_write_descriptor(undefined4 param_1,LPCVOID param_2)

{
  bool bVar1;
  uint in_EAX;
  DWORD DVar2;
  int iVar3;
  BOOL BVar4;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar5;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 uVar6;
  DWORD unaff_EBX;
  ulonglong uVar7;
  undefined8 uVar8;
  DWORD DStack_18;
  HANDLE local_14;
  
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(param_1,param_2);
    DStack_18 = 0xffffffff;
  }
  else {
    local_14 = *(HANDLE *)(DAT_0044715c + in_EAX * 4);
    bVar1 = false;
    uVar7 = crt_get_descriptor_flags(param_1,(uint)param_2);
    if ((uVar7 & 0x80) != 0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
      bVar1 = true;
      DVar2 = SetFilePointer(local_14,0,(PLONG)0x0,2);
      if (DVar2 == 0xffffffff) {
        GetLastError();
        (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
        uVar8 = crt_map_win32_error(extraout_ECX,extraout_EDX);
        return (DWORD)uVar8;
      }
    }
    if ((DAT_0043e2a4 != (code *)0x0) && (iVar3 = (*DAT_0043e278)(), iVar3 != 0)) {
      DVar2 = (*DAT_0043e2a4)();
      return DVar2;
    }
    BVar4 = WriteFile(local_14,param_2,unaff_EBX,&DStack_18,(LPOVERLAPPED)0x0);
    if (BVar4 == 0) {
      GetLastError();
      uVar5 = extraout_ECX_01;
      uVar6 = extraout_EDX_01;
      if (bVar1) {
        (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
        uVar5 = extraout_ECX_02;
        uVar6 = extraout_EDX_02;
      }
      uVar8 = crt_map_win32_error(uVar5,uVar6);
      return (DWORD)uVar8;
    }
    if (unaff_EBX != DStack_18) {
      crt_set_errno(extraout_ECX_00,extraout_EDX_00);
    }
    if (bVar1) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    }
  }
  return DStack_18;
}

/* 0042b870 | FUN_0042b870 | verified
 * Return the current file offset for a runtime descriptor.
 */
// [UHARC function map]
// Original: FUN_0042b870 @ 0042b870
// Responsibility: Return the current file offset for a runtime descriptor.
// Module: runtime_files
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34525: Bounds check then
// SetFilePointer(handle,0,NULL,FILE_CURRENT=1); errors mapped through 0x42b238.
// [/UHARC function map]

undefined8 __fastcall crt_tell_descriptor(undefined4 param_1,undefined4 param_2)

{
  uint in_EAX;
  DWORD DVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined8 uVar2;
  
  if (((int)in_EAX < 0) || (DAT_0044716c < in_EAX)) {
    crt_set_errno(param_1,param_2);
    return CONCAT44(param_2,0xffffffff);
  }
  DVar1 = SetFilePointer(*(HANDLE *)(DAT_0044715c + in_EAX * 4),0,(PLONG)0x0,1);
  if (DVar1 == 0xffffffff) {
    uVar2 = crt_fail_with_last_error(extraout_ECX,extraout_EDX);
    DVar1 = (DWORD)uVar2;
  }
  return CONCAT44(param_2,DVar1);
}
