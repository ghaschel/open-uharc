/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004015b0 | FUN_004015b0 | probable
 * Format four archive file-attribute characters.
 */
// [UHARC function map]
// Original: FUN_004015b0 @ 004015b0
// Responsibility: Format four archive file-attribute characters.
// Module: cli_formatting
// Confidence: probable
// Evidence: Uses format "%c%c%c%c" into DAT_00449002; called while printing archive entries with
// date and time.; research/ghidra/exports/uharc-unpacked-decomp.c:1797; function index body size 94
// bytes.
// [/UHARC function map]

undefined8 __fastcall cli_format_file_attributes(void *param_1,undefined4 param_2)

{
  crt_sprintf(param_1,&DAT_00449002,(byte *)s__c_c_c_c_004357d4);
  return CONCAT44(param_2,&DAT_00449002);
}

/* 00401610 | FUN_00401610 | verified
 * Format a two-field time string.
 */
// [UHARC function map]
// Original: FUN_00401610 @ 00401610
// Responsibility: Format a two-field time string.
// Module: cli_formatting
// Confidence: verified
// Evidence: Calls 0040c960 with "%02u:%02u" and returns DAT_00448ffc.;
// research/ghidra/exports/uharc-unpacked-decomp.c:1806; function index body size 72 bytes.
// [/UHARC function map]

undefined8 __fastcall cli_format_hours_minutes(void *param_1,undefined4 param_2)

{
  crt_sprintf(param_1,&DAT_00448ffc,(byte *)s__02u__02u_004357e0);
  return CONCAT44(param_2,&DAT_00448ffc);
}

/* 00401660 | FUN_00401660 | verified
 * Format a three-field time string.
 */
// [UHARC function map]
// Original: FUN_00401660 @ 00401660
// Responsibility: Format a three-field time string.
// Module: cli_formatting
// Confidence: verified
// Evidence: Calls 0040c960 with "%02u:%02u:%02u" and returns DAT_00449007.;
// research/ghidra/exports/uharc-unpacked-decomp.c:1815; function index body size 84 bytes.
// [/UHARC function map]

undefined8 __fastcall cli_format_hours_minutes_seconds(void *param_1,undefined4 param_2)

{
  crt_sprintf(param_1,&DAT_00449007,(byte *)s__02u__02u__02u_004357ec);
  return CONCAT44(param_2,&DAT_00449007);
}

/* 004016c0 | FUN_004016c0 | verified
 * Format a packed DOS date using localized month names.
 */
// [UHARC function map]
// Original: FUN_004016c0 @ 004016c0
// Responsibility: Format a packed DOS date using localized month names.
// Module: cli_formatting
// Confidence: verified
// Evidence: Month extracted with (in_EAX & 0x1e0)>>5; format "%02u-%s-%lu".;
// research/ghidra/exports/uharc-unpacked-decomp.c:1824; function index body size 92 bytes.
// [/UHARC function map]

undefined8 __fastcall cli_format_dos_date(undefined4 param_1,undefined4 param_2)

{
  uint in_EAX;
  
  crt_sprintf(*(void **)(PTR_PTR_00437004 + ((int)(in_EAX & 0x1e0) >> 5) * 4),&DAT_00448d78,
              (byte *)s__02u__s__lu_004357fc);
  return CONCAT44(param_2,&DAT_00448d78);
}

/* 00401720 | FUN_00401720 | probable
 * Return a leading-ellipsis rendering when a path exceeds the display width.
 */
// [UHARC function map]
// Original: FUN_00401720 @ 00401720
// Responsibility: Return a leading-ellipsis rendering when a path exceeds the display width.
// Module: cli_formatting
// Confidence: probable
// Evidence: Compares ushort length/width and formats "...%s" into DAT_0044865c; register argument
// convention is incomplete.; research/ghidra/exports/uharc-unpacked-decomp.c:1836; function index
// body size 51 bytes.
// [/UHARC function map]

undefined * __fastcall cli_abbreviate_long_path(undefined4 param_1,ushort param_2)

{
  undefined *in_EAX;
  ushort unaff_BX;
  
  if (unaff_BX < param_2) {
    crt_sprintf((void *)(((uint)param_2 - (uint)unaff_BX) + 3),&DAT_0044865c,
                (byte *)s_____s_00435808);
    return &DAT_0044865c;
  }
  return in_EAX;
}

/* 00401760 | FUN_00401760 | verified
 * Format a size in KB or MB using alternating temporary buffers.
 */
// [UHARC function map]
// Original: FUN_00401760 @ 00401760
// Responsibility: Format a size in KB or MB using alternating temporary buffers.
// Module: cli_formatting
// Confidence: verified
// Evidence: Threshold 0xf9e00; "%lu KB" and "%3.1f MB"; toggles DAT_00436fe4 to select one of two
// buffers.; research/ghidra/exports/uharc-unpacked-decomp.c:1852; function index body size 139
// bytes.
// [/UHARC function map]

undefined8 __fastcall cli_format_memory_size(void *param_1,undefined4 param_2)

{
  uint in_EAX;
  uint extraout_ECX;
  void *this;
  bool bVar1;
  undefined8 uVar2;
  
  bVar1 = DAT_00436fe4 == '\0';
  DAT_00436fe4 = bVar1;
  if (in_EAX < 0xf9e00) {
    crt_sprintf(param_1,&DAT_00448020 + (uint)bVar1 * 0x10,(byte *)s__lu_KB_0043581c);
  }
  else {
    uVar2 = crt_uint32_to_double();
    crt_double_multiply(extraout_ECX,(uint)((ulonglong)uVar2 >> 0x20));
    crt_sprintf(this,&DAT_00448020 + (uint)bVar1 * 0x10,(byte *)s__3_1f_MB_00435810);
  }
  return CONCAT44(param_2,&DAT_00448020 + (uint)DAT_00436fe4 * 0x10);
}

/* 004017f0 | FUN_004017f0 | verified
 * Calculate display widths from localized status-label lengths.
 */
// [UHARC function map]
// Original: FUN_004017f0 @ 004017f0
// Responsibility: Calculate display widths from localized status-label lengths.
// Module: cli_formatting
// Confidence: verified
// Evidence: Repeated strlen loops over PTR_PTR_00437004 entries subtract from column limits
// 0x53,0x46,0x4a,0x45,0x54,0x51.; research/ghidra/exports/uharc-unpacked-decomp.c:1876; function
// index body size 305 bytes.
// [/UHARC function map]

void cli_measure_localized_label_widths(void)

{
  char cVar1;
  int iVar2;
  char *pcVar3;
  
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + 0x38);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_00448010 = 0x53 - (~(ushort)iVar2 - 1);
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + 0x3c);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_00448012 = 0x53 - (~(ushort)iVar2 - 1);
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + 400);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_00448014 = 0x53 - (~(ushort)iVar2 - 1);
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + 0x194);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_00448016 = 0x46 - (~(ushort)iVar2 - 1);
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + 0x1e4);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_00448018 = 0x4a - (~(ushort)iVar2 - 1);
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + 500);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_0044801a = 0x45 - (~(ushort)iVar2 - 1);
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + (uint)DAT_00436fe0 * 4 + 0x218);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_0044801c = 0x54 - (~(ushort)iVar2 - 1);
  iVar2 = -1;
  pcVar3 = *(char **)(PTR_PTR_00437004 + (uint)DAT_00436fe0 * 4 + 0x224);
  do {
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar3 + 1;
  } while (cVar1 != '\0');
  DAT_0044801e = 0x51 - (~(ushort)iVar2 - 1);
  return;
}
