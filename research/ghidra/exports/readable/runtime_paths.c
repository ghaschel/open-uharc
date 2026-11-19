/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040d0f0 | FUN_0040d0f0 | probable
 * Copy a bounded path component and append its terminator.
 */
// [UHARC function map]
// Original: FUN_0040d0f0 @ 0040d0f0
// Responsibility: Copy a bounded path component and append its terminator.
// Module: runtime_paths
// Confidence: probable
// Evidence: Called by 0040d128 with length cap 0xff; uses multibyte-copy helpers and terminates at
// returned length.; research/ghidra/exports/uharc-unpacked-decomp.c:11492; function index body size
// 54 bytes.
// [/UHARC function map]

void __fastcall crt_copy_path_component(uint param_1,char *param_2)

{
  int in_EAX;
  int iVar1;
  undefined4 extraout_ECX;
  uint unaff_EBX;
  
  if (in_EAX != 0) {
    if ((int)param_1 < (int)unaff_EBX) {
      unaff_EBX = param_1;
    }
    iVar1 = crt_count_multibyte_characters(param_1,unaff_EBX);
    crt_copy_multibyte_characters(iVar1,param_2);
    iVar1 = crt_measure_multibyte_prefix(extraout_ECX,extraout_ECX);
    *(undefined1 *)(in_EAX + iVar1) = 0;
  }
  return;
}

/* 0040d128 | FUN_0040d128 | verified
 * Split a DOS/Windows path into drive, directory, filename, and extension.
 */
// [UHARC function map]
// Original: FUN_0040d128 @ 0040d128
// Responsibility: Split a DOS/Windows path into drive, directory, filename, and extension.
// Module: runtime_paths
// Confidence: verified
// Evidence: Recognizes drive colon, slash/backslash separators and last dot; copies three bounded
// components.; research/ghidra/exports/uharc-unpacked-decomp.c:11514; function index body size 191
// bytes.
// [/UHARC function map]

void __fastcall crt_splitpath(undefined4 param_1,char *param_2)

{
  char cVar1;
  char *in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  int iVar2;
  char *pcVar3;
  char *pcVar4;
  char *pcVar5;
  undefined8 uVar6;
  
  if ((*in_EAX == '\0') || (in_EAX[1] != ':')) {
    if (param_2 != (char *)0x0) {
      *param_2 = '\0';
    }
  }
  else {
    if (param_2 != (char *)0x0) {
      cVar1 = *in_EAX;
      param_2[1] = ':';
      param_2[2] = '\0';
      *param_2 = cVar1;
    }
    in_EAX = in_EAX + 2;
  }
  pcVar5 = (char *)0x0;
  cVar1 = *in_EAX;
  pcVar3 = in_EAX;
  pcVar4 = in_EAX;
  while (cVar1 != '\0') {
    uVar6 = crt_read_multibyte_character(param_1,param_2);
    if ((int)uVar6 == 0x2e) {
      uVar6 = CONCAT44(0x2e,pcVar4 + 1);
      param_1 = extraout_ECX;
      pcVar5 = pcVar4;
    }
    else {
      uVar6 = crt_next_multibyte_character(extraout_ECX,(int)uVar6);
      iVar2 = (int)((ulonglong)uVar6 >> 0x20);
      param_1 = extraout_ECX_00;
      if ((iVar2 == 0x5c) || (iVar2 == 0x2f)) {
        pcVar5 = (char *)0x0;
        pcVar3 = (char *)uVar6;
      }
    }
    param_2 = (char *)((ulonglong)uVar6 >> 0x20);
    pcVar4 = (char *)uVar6;
    cVar1 = *pcVar4;
  }
  crt_copy_path_component(0xff,in_EAX);
  if (pcVar5 == (char *)0x0) {
    pcVar5 = pcVar4;
  }
  crt_copy_path_component(0xff,pcVar3);
  crt_copy_path_component(0xff,pcVar5);
  return;
}

/* 0040d1f0 | FUN_0040d1f0 | verified
 * Record the first slash/backslash separator if none is selected.
 */
// [UHARC function map]
// Original: FUN_0040d1f0 @ 0040d1f0
// Responsibility: Record the first slash/backslash separator if none is selected.
// Module: runtime_paths
// Confidence: verified
// Evidence: Tests character 0x5c/0x2f and initializes *param_2 only when zero.;
// research/ghidra/exports/uharc-unpacked-decomp.c:11576; function index body size 20 bytes.
// [/UHARC function map]

void __fastcall crt_detect_path_separator(undefined4 param_1,int *param_2)

{
  int in_EAX;
  
  if (((in_EAX == 0x5c) || (in_EAX == 0x2f)) && (*param_2 == 0)) {
    *param_2 = in_EAX;
  }
  return;
}

/* 0040d204 | FUN_0040d204 | verified
 * Join drive, directory, filename, and extension into a Windows path.
 */
// [UHARC function map]
// Original: FUN_0040d204 @ 0040d204
// Responsibility: Join drive, directory, filename, and extension into a Windows path.
// Module: runtime_paths
// Confidence: verified
// Evidence: Handles UNC, drive colon, slash selection, extension dot, multibyte traversal and final
// NUL.; research/ghidra/exports/uharc-unpacked-decomp.c:11589; function index body size 418 bytes.
// [/UHARC function map]

void __fastcall crt_makepath(char *param_1,byte *param_2,byte *param_3)

{
  byte bVar1;
  byte *in_EAX;
  int iVar2;
  uint uVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  uint extraout_ECX_03;
  undefined4 extraout_ECX_04;
  byte *extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  uint extraout_ECX_10;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  char *unaff_EBX;
  byte *pbVar4;
  byte *pbVar5;
  undefined8 uVar6;
  uint local_18 [2];
  
  uVar3 = 0;
  local_18[0] = 0;
  if ((param_2 != (byte *)0x0) && (*param_2 != 0)) {
    if ((*param_2 == 0x5c) && (param_2[1] == 0x5c)) {
      pbVar4 = param_2;
      pbVar5 = in_EAX;
      do {
        bVar1 = *pbVar4;
        *pbVar5 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar4[1];
        pbVar4 = pbVar4 + 2;
        pbVar5[1] = bVar1;
        pbVar5 = pbVar5 + 2;
      } while (bVar1 != 0);
      uVar3 = 0xffffffff;
      do {
        if (uVar3 == 0) break;
        uVar3 = uVar3 - 1;
        bVar1 = *param_2;
        param_2 = param_2 + 1;
      } while (bVar1 != 0);
      uVar3 = ~uVar3 - 1;
      in_EAX = in_EAX + uVar3;
    }
    else {
      *in_EAX = *param_2;
      in_EAX[1] = 0x3a;
      in_EAX = in_EAX + 2;
    }
  }
  *in_EAX = 0;
  if ((unaff_EBX != (char *)0x0) && (*unaff_EBX != '\0')) {
    uVar3 = uVar3 & 0xffffff00;
    do {
      uVar6 = crt_read_multibyte_character(uVar3,local_18);
      crt_detect_path_separator(extraout_ECX,(int *)((ulonglong)uVar6 >> 0x20));
      crt_write_multibyte_character(extraout_ECX_00,(char *)in_EAX);
      iVar2 = crt_multibyte_character_width();
      in_EAX[iVar2] = (byte)extraout_ECX_01;
      uVar6 = crt_next_multibyte_character(extraout_ECX_01,extraout_EDX);
      in_EAX = (byte *)uVar6;
      uVar6 = crt_next_multibyte_character(extraout_ECX_02,(int)((ulonglong)uVar6 >> 0x20));
      uVar3 = extraout_ECX_03;
    } while ((char)extraout_ECX_03 != *(char *)uVar6);
    if (local_18[0] == 0) {
      local_18[0] = 0x5c;
    }
    pbVar4 = crt_previous_multibyte_character(extraout_ECX_03,in_EAX);
    if (*pbVar4 == local_18[0]) {
      in_EAX = in_EAX + -1;
    }
    else {
      *in_EAX = (byte)local_18[0];
    }
  }
  if (local_18[0] == 0) {
    local_18[0] = 0x5c;
  }
  if (param_1 == (char *)0x0) {
    if (*in_EAX == local_18[0]) {
      in_EAX = in_EAX + 1;
    }
  }
  else {
    uVar6 = crt_read_multibyte_character(in_EAX + 1,local_18);
    uVar3 = crt_detect_path_separator(extraout_ECX_04,(int *)((ulonglong)uVar6 >> 0x20));
    if ((uVar3 != local_18[0]) && (*in_EAX == local_18[0])) {
      in_EAX = extraout_ECX_05;
    }
    uVar3 = (uint)extraout_ECX_05 & 0xffffff00;
    while ((char)uVar3 != *param_1) {
      uVar6 = crt_read_multibyte_character(uVar3,local_18);
      crt_detect_path_separator(extraout_ECX_06,(int *)((ulonglong)uVar6 >> 0x20));
      crt_write_multibyte_character(extraout_ECX_07,(char *)in_EAX);
      iVar2 = crt_multibyte_character_width();
      in_EAX[iVar2] = (byte)extraout_ECX_08;
      uVar6 = crt_next_multibyte_character(extraout_ECX_08,extraout_EDX_00);
      in_EAX = (byte *)uVar6;
      uVar6 = crt_next_multibyte_character(extraout_ECX_09,(int)((ulonglong)uVar6 >> 0x20));
      uVar3 = extraout_ECX_10;
      param_1 = (char *)uVar6;
    }
  }
  if ((param_3 != (byte *)0x0) && (*param_3 != 0)) {
    if (*param_3 != 0x2e) {
      *in_EAX = 0x2e;
      in_EAX = in_EAX + 1;
    }
    while( true ) {
      bVar1 = *param_3;
      if (bVar1 == 0) break;
      param_3 = param_3 + 1;
      *in_EAX = bVar1;
      in_EAX = in_EAX + 1;
    }
  }
  *in_EAX = 0;
  return;
}

/* 0040e110 | FUN_0040e110 | verified
 * Resolve an absolute Windows filename into a provided buffer.
 */
// [UHARC function map]
// Original: FUN_0040e110 @ 0040e110
// Responsibility: Resolve an absolute Windows filename into a provided buffer.
// Module: runtime_paths
// Confidence: verified
// Evidence: GetFullPathNameA with size validation and runtime error conversion; one special path
// string is copied directly.; research/ghidra/exports/uharc-unpacked-decomp.c:12665; function index
// body size 95 bytes.
// [/UHARC function map]

LPSTR __fastcall crt_fullpath_into_buffer(undefined4 param_1,undefined4 param_2)

{
  LPSTR in_EAX;
  int iVar1;
  DWORD DVar2;
  LPCSTR lpFileName;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  uint unaff_EBX;
  LPSTR pCStack_c;
  
  iVar1 = crt_compare_ascii_case_insensitive(param_2,(byte *)&DAT_0043599c);
  if (iVar1 == 0) {
    if (unaff_EBX < 4) {
      crt_set_errno(lpFileName,extraout_EDX);
      return (LPSTR)0x0;
    }
    *(undefined4 *)in_EAX = DAT_0043599c;
  }
  else {
    DVar2 = GetFullPathNameA(lpFileName,unaff_EBX,in_EAX,&pCStack_c);
    if ((DVar2 == 0) || (unaff_EBX < DVar2)) {
      crt_fail_with_last_error(extraout_ECX,extraout_EDX_00);
      return (LPSTR)0x0;
    }
  }
  return in_EAX;
}

/* 0040e170 | FUN_0040e170 | verified
 * Resolve an absolute path, allocating the output buffer if needed.
 */
// [UHARC function map]
// Original: FUN_0040e170 @ 0040e170
// Responsibility: Resolve an absolute path, allocating the output buffer if needed.
// Module: runtime_paths
// Confidence: verified
// Evidence: Allocates 0x104 bytes for null destination, empty input uses current directory,
// otherwise calls 0040e110.; research/ghidra/exports/uharc-unpacked-decomp.c:12698; function index
// body size 96 bytes.
// [/UHARC function map]

LPSTR __fastcall crt_fullpath(undefined4 param_1,char *param_2)

{
  undefined1 *in_EAX;
  LPSTR pCVar1;
  undefined4 extraout_ECX;
  LPSTR extraout_ECX_00;
  char *extraout_EDX;
  uint unaff_EBX;
  undefined1 *puVar2;
  undefined8 uVar3;
  
  puVar2 = (undefined1 *)0x0;
  if (in_EAX == (undefined1 *)0x0) {
    unaff_EBX = 0x104;
    uVar3 = crt_malloc(0,param_2);
    param_2 = (char *)((ulonglong)uVar3 >> 0x20);
    in_EAX = (undefined1 *)uVar3;
    if (in_EAX == (undefined1 *)0x0) {
      crt_set_errno(extraout_ECX,param_2);
      param_2 = extraout_EDX;
    }
    puVar2 = in_EAX;
  }
  pCVar1 = (LPSTR)0x0;
  if (in_EAX != (undefined1 *)0x0) {
    *in_EAX = 0;
    if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
      pCVar1 = (LPSTR)crt_get_current_directory(in_EAX,unaff_EBX);
    }
    else {
      pCVar1 = crt_fullpath_into_buffer(in_EAX,param_2);
    }
    if ((pCVar1 == (LPSTR)0x0) && (puVar2 != (undefined1 *)0x0)) {
      crt_free();
      pCVar1 = extraout_ECX_00;
    }
  }
  return pCVar1;
}

/* 0042d240 | FUN_0042d240 | verified
 * Get an executable/module path as UTF-16 on both NT and legacy Windows.
 */
// [UHARC function map]
// Original: FUN_0042d240 @ 0042d240
// Responsibility: Get an executable/module path as UTF-16 on both NT and legacy Windows.
// Module: runtime_paths
// Confidence: verified
// Evidence: GetVersion chooses GetModuleFileNameW or ANSI name plus MultiByteToWideChar fallback.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35610; function index body size 149 bytes.
// [/UHARC function map]

DWORD __fastcall crt_get_module_filename_wide_compat(undefined4 param_1,LPWSTR param_2)

{
  HMODULE in_EAX;
  DWORD DVar1;
  LPSTR lpFilename;
  int iVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  DWORD unaff_EBX;
  undefined8 uVar3;
  
  DVar1 = GetVersion();
  if ((ushort)(DVar1 >> 0x10) < 0x8000) {
    DVar1 = GetModuleFileNameW(in_EAX,param_2,unaff_EBX);
    return DVar1;
  }
  uVar3 = crt_malloc(extraout_ECX,extraout_EDX);
  lpFilename = (LPSTR)uVar3;
  DVar1 = 0;
  if (lpFilename != (LPSTR)0x0) {
    DVar1 = GetModuleFileNameA(in_EAX,lpFilename,0x208);
    if (DVar1 == 0) {
      crt_free();
      return 0;
    }
    iVar2 = MultiByteToWideChar(1,1,lpFilename,-1,param_2,unaff_EBX);
    crt_free();
    if (iVar2 == 0) {
      return 0;
    }
    param_2[unaff_EBX - 1] = L'\0';
    uVar3 = crt_wcslen(extraout_ECX_00,extraout_EDX_00);
    DVar1 = (DWORD)uVar3;
  }
  return DVar1;
}
