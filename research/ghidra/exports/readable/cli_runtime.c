/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00401040 | FUN_00401040 | probable
 * Read a localized yes/no/all/cancel choice.
 */
ulonglong __fastcall cli_read_confirmation_choice(undefined4 param_1,undefined4 param_2)

{
  byte in_AL;
  char cVar1;
  undefined3 uVar2;
  undefined4 uVar3;
  undefined4 extraout_ECX;
  undefined4 uVar4;
  ulonglong uVar5;
  
  uVar4 = CONCAT31((int3)((uint)param_2 >> 8),in_AL);
  if ((in_AL & 0x80) == 0) {
    uVar3 = 0;
    do {
      uVar5 = crt_kbhit(uVar3,uVar4);
      uVar4 = (undefined4)(uVar5 >> 0x20);
      param_1 = extraout_ECX;
      if ((int)uVar5 != 0) goto LAB_00401074;
      uVar3 = extraout_ECX;
    } while ((char)extraout_ECX == DAT_00436fef);
    if ((uVar5 & 0x800000000) != 0) {
      return CONCAT44(param_2,CONCAT31((int3)(uVar5 >> 8),8));
    }
    uVar4 = 0;
    uVar3 = 0;
    if ((uVar5 & 0x200000000) == 0) goto LAB_0040106f;
  }
  else {
LAB_00401074:
    crt_getch(param_1,uVar4);
    uVar5 = crt_toupper_ascii();
    uVar4 = (undefined4)uVar5;
    cVar1 = (char)uVar5;
    uVar2 = (undefined3)(uVar5 >> 8);
    uVar3 = uVar4;
    if (cVar1 == '\x1b') {
      if ((uVar5 & 0x800000000) != 0) goto LAB_004010d8;
      if ((uVar5 & 0x200000000) != 0) goto LAB_00401065;
    }
    if (((uVar5 & 0x100000000) != 0) && (cVar1 == *(char *)(*(int *)(PTR_PTR_00437004 + 0x34) + 1)))
    {
      return CONCAT44(param_2,CONCAT31(uVar2,1));
    }
    if (((uVar5 & 0x200000000) == 0) || (cVar1 != *(char *)(*(int *)(PTR_PTR_00437004 + 0x34) + 2)))
    {
      if (((uVar5 & 0x400000000) != 0) &&
         (cVar1 == *(char *)(*(int *)(PTR_PTR_00437004 + 0x34) + 4))) {
        return CONCAT44(param_2,CONCAT31(uVar2,4));
      }
      if (((uVar5 & 0x800000000) != 0) &&
         (cVar1 == *(char *)(*(int *)(PTR_PTR_00437004 + 0x34) + 8))) {
LAB_004010d8:
        return CONCAT44(param_2,CONCAT31(uVar2,8));
      }
LAB_0040106f:
      return CONCAT44(param_2,uVar4) & 0xffffffffffffff00;
    }
  }
LAB_00401065:
  return CONCAT44(param_2,CONCAT31((int3)((uint)uVar3 >> 8),2));
}

/* 004011a0 | FUN_004011a0 | probable
 * Report the current operation error and terminate through cleanup.
 */
// [UHARC function map]
// Original: FUN_004011a0 @ 004011a0
// Responsibility: Report the current operation error and terminate through cleanup.
// Module: cli_runtime
// Confidence: probable
// Evidence: Prints language-table messages, calls 00401360 cleanup, then 0040c9f4 exit; many
// archive error branches target it.; research/ghidra/exports/uharc-unpacked-decomp.c:1581; function
// index body size 436 bytes.
// [/UHARC function map]

void __fastcall cli_report_error_and_exit(undefined4 param_1)

{
  char cVar1;
  char *in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  int iVar2;
  void *extraout_ECX_02;
  void *extraout_ECX_03;
  void *this;
  void *this_00;
  undefined4 extraout_ECX_04;
  char *extraout_EDX;
  char *extraout_EDX_00;
  char *extraout_EDX_01;
  undefined8 uVar3;
  
  if (DAT_00436ff1 != '\0') {
    if (DAT_00436fef == 0) {
      iVar2 = -1;
      do {
        if (iVar2 == 0) break;
        iVar2 = iVar2 + -1;
        cVar1 = *in_EAX;
        in_EAX = in_EAX + 1;
      } while (cVar1 != '\0');
      this = (void *)0x0;
      if (iVar2 != -2) {
        crt_sprintf(*(void **)(PTR_PTR_00437004 + 0xac),&DAT_00448d84,
                    *(void **)(PTR_PTR_00437004 + 0xac));
        crt_printf();
        this = extraout_ECX_02;
        if (DAT_00436fe1 != '\0') {
          crt_fprintf();
          this = extraout_ECX_03;
        }
      }
      if (DAT_00436feb != '\0') {
        crt_sprintf(this,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0x118));
        crt_sprintf(this_00,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 0xac));
        crt_printf();
        if (DAT_00436fe1 != '\0') {
          crt_fprintf();
        }
      }
      crt_printf();
      param_1 = extraout_ECX_04;
      in_EAX = extraout_EDX_01;
    }
    else {
      crt_sprintf((void *)((uint)DAT_00436fef * 4),&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 0x94)
                 );
      crt_printf();
      param_1 = extraout_ECX;
      in_EAX = extraout_EDX;
    }
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      param_1 = extraout_ECX_00;
      in_EAX = extraout_EDX_00;
    }
  }
  uVar3 = cli_release_resources_and_pause(param_1,in_EAX);
  crt_exit(extraout_ECX_01,(int)((ulonglong)uVar3 >> 0x20));
  return;
}

/* 00401360 | FUN_00401360 | probable
 * Release application allocations and file resources, optionally wait for a key.
 */
// [UHARC function map]
// Original: FUN_00401360 @ 00401360
// Responsibility: Release application allocations and file resources, optionally wait for a key.
// Module: cli_runtime
// Confidence: probable
// Evidence: Ten calls to 0040ca70 free, closes streams with 0040cb80, deletes temporary file
// through 0040cc80, polls console when DAT_00436fe3 is set.;
// research/ghidra/exports/uharc-unpacked-decomp.c:1652; function index body size 263 bytes.
// [/UHARC function map]

undefined8 __fastcall cli_release_resources_and_pause(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 uVar2;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined8 uVar3;
  longlong lVar4;
  ulonglong uVar5;
  
  crt_free();
  crt_free();
  crt_free();
  crt_free();
  crt_free();
  crt_free();
  crt_free();
  crt_free();
  crt_free();
  uVar3 = crt_free();
  uVar2 = extraout_ECX;
  if (DAT_00436fe1 != '\0') {
    crt_fprintf();
    uVar3 = crt_fclose(extraout_ECX_01,extraout_EDX);
    uVar2 = extraout_ECX_02;
  }
  if (DAT_00436fe5 != '\0') {
    uVar3 = crt_fclose(uVar2,(int)((ulonglong)uVar3 >> 0x20));
    uVar2 = extraout_ECX_00;
  }
  uVar1 = (undefined4)uVar3;
  if (DAT_00436fe6 != '\0') {
    lVar4 = crt_remove_file_thunk(uVar2,(uint)((ulonglong)uVar3 >> 0x20));
    uVar1 = (undefined4)lVar4;
  }
  if (DAT_00436fe3 == '\0') {
    return CONCAT44(param_2,uVar1);
  }
  crt_printf();
  uVar5 = crt_fflush(extraout_ECX_03,extraout_EDX_00);
  uVar1 = (undefined4)(uVar5 >> 0x20);
  uVar2 = extraout_ECX_04;
  do {
    uVar3 = crt_kbhit(uVar2,uVar1);
    uVar1 = (undefined4)((ulonglong)uVar3 >> 0x20);
    uVar2 = extraout_ECX_05;
  } while ((int)uVar3 == 0);
  crt_printf();
  uVar5 = crt_fflush(extraout_ECX_06,extraout_EDX_01);
  return CONCAT44(param_2,(int)uVar5);
}

/* 00401470 | FUN_00401470 | verified
 * Return console screen-buffer height or a default of 25 rows.
 */
// [UHARC function map]
// Original: FUN_00401470 @ 00401470
// Responsibility: Return console screen-buffer height or a default of 25 rows.
// Module: cli_runtime
// Confidence: verified
// Evidence: GetConsoleScreenBufferInfo followed by dwSize high word; failure returns 0x19.;
// research/ghidra/exports/uharc-unpacked-decomp.c:1716; function index body size 54 bytes.
// [/UHARC function map]

undefined8 __fastcall cli_get_console_height(undefined4 param_1,undefined4 param_2)

{
  BOOL BVar1;
  _CONSOLE_SCREEN_BUFFER_INFO local_20;
  undefined4 uStack_8;
  undefined4 uStack_4;
  
  uStack_8 = param_2;
  if (DAT_00448e88 != (HANDLE)0xffffffff) {
    uStack_4 = param_1;
    BVar1 = GetConsoleScreenBufferInfo(DAT_00448e88,&local_20);
    if (BVar1 != 0) {
      return CONCAT44(uStack_8,(int)local_20.dwSize >> 0x10);
    }
  }
  return CONCAT44(uStack_8,0x19);
}

/* 004014b0 | FUN_004014b0 | verified
 * Register signal handlers and initialize console title and OEM file APIs.
 */
// [UHARC function map]
// Original: FUN_004014b0 @ 004014b0
// Responsibility: Register signal handlers and initialize console title and OEM file APIs.
// Module: cli_runtime
// Confidence: verified
// Evidence: Calls 0040c748 for three handlers, SetConsoleTitleA("UHARC"),
// AreFileApisANSI/SetFileApisToOEM and GetStdHandle.;
// research/ghidra/exports/uharc-unpacked-decomp.c:1737; function index body size 118 bytes.
// [/UHARC function map]

void __fastcall cli_initialize_console(undefined4 param_1)

{
  BOOL BVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  
  crt_signal(param_1,0x4010f0);
  crt_signal(extraout_ECX,0x401120);
  crt_signal(extraout_ECX_00,0x401150);
  SetConsoleTitleA(s_UHARC_004357cc);
  BVar1 = AreFileApisANSI();
  if (BVar1 != 0) {
    SetFileApisToOEM();
    DAT_00436fec = 1;
  }
  DAT_00448e88 = GetStdHandle(0xfffffff4);
  crt_printf();
  return;
}

/* 00401530 | FUN_00401530 | probable
 * Restore ANSI file APIs if changed, clean up, and terminate.
 */
// [UHARC function map]
// Original: FUN_00401530 @ 00401530
// Responsibility: Restore ANSI file APIs if changed, clean up, and terminate.
// Module: cli_runtime
// Confidence: probable
// Evidence: Checks DAT_00436fec, calls SetFileApisToANSI, 00401360 and 0040c9f4.;
// research/ghidra/exports/uharc-unpacked-decomp.c:1760; function index body size 48 bytes.
// [/UHARC function map]

void __fastcall cli_restore_console_and_exit(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_EDX;
  undefined8 uVar1;
  
  if (DAT_00436fec == '\0') {
    uVar1 = cli_release_resources_and_pause(param_1,param_2);
    crt_exit(extraout_ECX,(int)((ulonglong)uVar1 >> 0x20));
    return;
  }
  SetFileApisToANSI();
  uVar1 = cli_release_resources_and_pause(extraout_ECX_00,extraout_EDX);
  crt_exit(extraout_ECX_01,(int)((ulonglong)uVar1 >> 0x20));
  return;
}

/* 00401560 | FUN_00401560 | probable
 * Print the usage/help output when display is enabled.
 */
// [UHARC function map]
// Original: FUN_00401560 @ 00401560
// Responsibility: Print the usage/help output when display is enabled.
// Module: cli_runtime
// Confidence: probable
// Evidence: Command 0 in 0040c250 dispatches here; calls console and optional log formatting
// routines under DAT_00436ff1.; research/ghidra/exports/uharc-unpacked-decomp.c:1782; function
// index body size 79 bytes.
// [/UHARC function map]

void cli_print_usage(void)

{
  if (DAT_00436ff1 != '\0') {
    crt_printf();
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      return;
    }
  }
  return;
}

/* 00401a10 | FUN_00401a10 | verified
 * Read a password from console and optionally request a matching confirmation.
 */
// [UHARC function map]
// Original: FUN_00401a10 @ 00401a10
// Responsibility: Read a password from console and optionally request a matching confirmation.
// Module: cli_runtime
// Confidence: verified
// Evidence: Handles Enter, backspace, Escape/confirmation; writes DAT_00448150 and DAT_00448250
// then compares with 0040d040.; research/ghidra/exports/uharc-unpacked-decomp.c:2038; function
// index body size 716 bytes.
// [/UHARC function map]

longlong __fastcall cli_prompt_and_confirm_password(undefined4 param_1,uint param_2)

{
  char cVar1;
  uint uVar2;
  undefined4 extraout_ECX;
  undefined4 uVar3;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 extraout_ECX_10;
  undefined4 extraout_ECX_11;
  undefined4 extraout_ECX_12;
  undefined4 extraout_ECX_13;
  undefined4 extraout_ECX_14;
  undefined4 extraout_ECX_15;
  undefined4 extraout_ECX_16;
  undefined4 extraout_ECX_17;
  undefined4 extraout_ECX_18;
  byte bVar4;
  char extraout_DL;
  uint extraout_EDX;
  undefined4 uVar5;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  int iVar6;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  undefined4 extraout_EDX_05;
  undefined4 extraout_EDX_06;
  ulonglong uVar7;
  undefined8 uVar8;
  
  crt_printf();
  while( true ) {
    while( true ) {
      crt_printf();
      uVar7 = crt_fflush(extraout_ECX,extraout_EDX & 0xffffff00);
      uVar5 = (undefined4)(uVar7 >> 0x20);
      uVar3 = 0;
      while( true ) {
        while( true ) {
          uVar8 = crt_kbhit(uVar3,uVar5);
          uVar5 = (undefined4)((ulonglong)uVar8 >> 0x20);
          if ((int)uVar8 != 0) break;
          uVar3 = extraout_ECX_00;
          if ((char)extraout_ECX_00 != DAT_00436fef) {
            return (ulonglong)param_2 << 0x20;
          }
        }
        uVar8 = crt_getch(extraout_ECX_00,uVar5);
        cVar1 = (char)uVar8;
        bVar4 = (byte)((ulonglong)uVar8 >> 0x20);
        uVar2 = CONCAT22((short)((ulonglong)uVar8 >> 0x30),CONCAT11(cVar1,bVar4));
        if (cVar1 == '\r') break;
        if (cVar1 == '\0') {
          uVar8 = crt_getch(extraout_ECX_01,uVar2);
          uVar5 = (undefined4)((ulonglong)uVar8 >> 0x20);
          uVar3 = extraout_ECX_06;
        }
        else {
          if ((bVar4 != 0) && (cVar1 == '\b')) {
            uVar2 = CONCAT31((int3)(uVar2 >> 8),bVar4 - 1);
            *(char *)((int)&DAT_00448150 + (uint)bVar4) = (char)extraout_ECX_01;
          }
          if ((char)uVar2 == -1) {
            crt_printf();
            uVar7 = crt_fflush(extraout_ECX_02,extraout_EDX_00);
            uVar5 = (undefined4)(uVar7 >> 0x20);
            uVar3 = extraout_ECX_03;
          }
          else {
            cVar1 = (char)(uVar2 >> 8);
            if (cVar1 != '\b') {
              *(char *)((int)&DAT_00448150 + (uVar2 & 0xff)) = cVar1;
            }
            crt_printf();
            uVar7 = crt_fflush(extraout_ECX_04,extraout_EDX_01);
            uVar5 = (undefined4)(uVar7 >> 0x20);
            uVar3 = extraout_ECX_05;
          }
        }
      }
      *(undefined1 *)((int)&DAT_00448150 + (CONCAT11(cVar1,bVar4) & 0xff)) = 0;
      crt_printf();
      if (extraout_DL != '\0') break;
      if (DAT_00436fe2 != '\0') goto LAB_00401cb7;
      crt_printf();
      uVar7 = crt_fflush(extraout_ECX_09,extraout_EDX_03);
      uVar5 = (undefined4)(uVar7 >> 0x20);
      uVar3 = extraout_ECX_10;
      do {
        uVar7 = cli_read_confirmation_choice(uVar3,uVar5);
        uVar5 = (undefined4)(uVar7 >> 0x20);
        uVar3 = extraout_ECX_11;
      } while ((char)uVar7 == '\0');
      if ((char)uVar7 == '\x01') goto LAB_00401cb7;
      crt_printf();
      if (DAT_00436fef != '\0') {
        return (ulonglong)param_2 << 0x20;
      }
    }
    crt_printf();
    uVar7 = crt_fflush(extraout_ECX_07,extraout_EDX_02);
    iVar6 = (uint)(uint3)(uVar7 >> 0x28) << 8;
    uVar3 = 0;
    while( true ) {
      while( true ) {
        uVar8 = crt_kbhit(uVar3,iVar6);
        iVar6 = (int)((ulonglong)uVar8 >> 0x20);
        if ((int)uVar8 != 0) break;
        uVar3 = extraout_ECX_08;
        if ((char)extraout_ECX_08 != DAT_00436fef) {
          return (ulonglong)param_2 << 0x20;
        }
      }
      uVar8 = crt_getch(extraout_ECX_08,iVar6);
      cVar1 = (char)uVar8;
      bVar4 = (byte)((ulonglong)uVar8 >> 0x20);
      uVar2 = CONCAT22((short)((ulonglong)uVar8 >> 0x30),CONCAT11(cVar1,bVar4));
      if (cVar1 == '\r') break;
      if (cVar1 == '\0') {
        uVar8 = crt_getch(extraout_ECX_12,uVar2);
        iVar6 = (int)((ulonglong)uVar8 >> 0x20);
        uVar3 = extraout_ECX_17;
      }
      else {
        if ((bVar4 != 0) && (cVar1 == '\b')) {
          uVar2 = CONCAT31((int3)(uVar2 >> 8),bVar4 - 1);
          *(char *)((int)&DAT_00448250 + (uint)bVar4) = (char)extraout_ECX_12;
        }
        if ((char)uVar2 == -1) {
          crt_printf();
          uVar7 = crt_fflush(extraout_ECX_13,extraout_EDX_04);
          iVar6 = (int)(uVar7 >> 0x20);
          uVar3 = extraout_ECX_14;
        }
        else {
          cVar1 = (char)(uVar2 >> 8);
          if (cVar1 != '\b') {
            *(char *)((int)&DAT_00448250 + (uVar2 & 0xff)) = cVar1;
          }
          crt_printf();
          uVar7 = crt_fflush(extraout_ECX_15,extraout_EDX_05);
          iVar6 = (int)(uVar7 >> 0x20);
          uVar3 = extraout_ECX_16;
        }
      }
    }
    *(undefined1 *)((int)&DAT_00448250 + (CONCAT11(cVar1,bVar4) & 0xff)) = 0;
    uVar2 = crt_strcmp(extraout_ECX_12,&DAT_00448250);
    if (uVar2 == 0) break;
    crt_printf();
    crt_printf();
  }
LAB_00401cb7:
  crt_printf();
  crt_fflush(extraout_ECX_18,extraout_EDX_06);
  return CONCAT44(param_2,&DAT_00448150);
}

/* 00401ce0 | FUN_00401ce0 | verified
 * Match DOS-style wildcard patterns against filenames.
 */
// [UHARC function map]
// Original: FUN_00401ce0 @ 00401ce0
// Responsibility: Match DOS-style wildcard patterns against filenames.
// Module: cli_runtime
// Confidence: verified
// Evidence: Recursive star matching, question-mark matching, trailing .* handling and character
// folding through 0040c530.; research/ghidra/exports/uharc-unpacked-decomp.c:2209; function index
// body size 172 bytes.
// [/UHARC function map]

bool __fastcall wildcard_match_case_insensitive(undefined4 param_1,char *param_2)

{
  char cVar1;
  bool bVar2;
  char *in_EAX;
  int iVar3;
  char *extraout_ECX;
  char *extraout_ECX_00;
  char *pcVar4;
  undefined8 uVar5;
  
LAB_00401ce7:
  cVar1 = *in_EAX;
  do {
    if (cVar1 == '\0') {
      return *param_2 == '\0';
    }
    if (*in_EAX == '*') {
      do {
        pcVar4 = in_EAX;
        cVar1 = pcVar4[1];
        in_EAX = pcVar4 + 1;
      } while (cVar1 == '*');
      if ((cVar1 == '\0') || (((cVar1 == '.' && (pcVar4[2] == '*')) && (pcVar4[3] == '\0')))) {
        return true;
      }
      do {
        if (*param_2 == '\0') {
          return false;
        }
        bVar2 = wildcard_match_case_insensitive(in_EAX,param_2);
        param_2 = param_2 + 1;
        in_EAX = extraout_ECX;
      } while (!bVar2);
      return true;
    }
    pcVar4 = param_2 + 1;
    if (*in_EAX == '?') {
      if (*param_2 == '\0') {
        return false;
      }
    }
    else {
      iVar3 = crt_toupper_ascii();
      uVar5 = crt_toupper_ascii();
      pcVar4 = (char *)((ulonglong)uVar5 >> 0x20);
      in_EAX = extraout_ECX_00;
      if (iVar3 != (int)uVar5) break;
    }
    cVar1 = in_EAX[1];
    in_EAX = in_EAX + 1;
    param_2 = pcVar4;
  } while( true );
  if (*extraout_ECX_00 != '.') {
    return false;
  }
  if (extraout_ECX_00[1] != '*') {
    return false;
  }
  if (*param_2 != '\0') {
    return false;
  }
  in_EAX = extraout_ECX_00 + 1;
  goto LAB_00401ce7;
}

/* 0040c250 | FUN_0040c250 | verified
 * Dispatch create, extract/test, list, and help commands.
 */
// [UHARC function map]
// Original: FUN_0040c250 @ 0040c250
// Responsibility: Dispatch create, extract/test, list, and help commands.
// Module: cli_runtime
// Confidence: verified
// Evidence: Calls console/argument initialization; command cases orchestrate 004052b0/00409ed0,
// 00405780/0040ba60, and 00406ed0.; research/ghidra/exports/uharc-unpacked-decomp.c:10246; function
// index body size 204 bytes.
// [/UHARC function map]

void uharc_cli_main(void)

{
  undefined4 in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 uVar1;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined2 *extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 extraout_ECX_10;
  undefined4 extraout_ECX_11;
  undefined4 extraout_ECX_12;
  undefined4 extraout_ECX_13;
  undefined4 extraout_ECX_14;
  undefined4 extraout_ECX_15;
  undefined4 extraout_ECX_16;
  undefined4 extraout_ECX_17;
  undefined4 extraout_ECX_18;
  undefined4 extraout_ECX_19;
  undefined4 extraout_ECX_20;
  undefined4 *extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 uVar2;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  undefined4 extraout_EDX_05;
  undefined4 extraout_EDX_06;
  undefined4 extraout_EDX_07;
  undefined4 extraout_EDX_08;
  undefined4 extraout_EDX_09;
  undefined4 extraout_EDX_10;
  undefined4 extraout_EDX_11;
  undefined4 extraout_EDX_12;
  undefined4 extraout_EDX_13;
  undefined8 uVar3;
  ulonglong uVar4;
  
  cli_initialize_console(in_EAX);
  cli_parse_arguments_and_environment(extraout_ECX,extraout_EDX);
  switch(DAT_00436fcc) {
  case 0:
    cli_print_usage();
    uVar1 = extraout_ECX_01;
    uVar2 = extraout_EDX_01;
    break;
  case 1:
    cli_start_operation_timer(extraout_ECX_00,extraout_EDX_00);
    uVar3 = archive_confirm_output_replacement(extraout_ECX_02,extraout_EDX_02);
    uVar4 = archive_build_source_file_list(extraout_ECX_03,(int)((ulonglong)uVar3 >> 0x20));
    uVar2 = (undefined4)(uVar4 >> 0x20);
    uVar1 = extraout_ECX_04;
    if ((char)uVar4 != '\0') {
      archive_sort_sources_by_class_and_name(extraout_ECX_04,DAT_00437040 + -1);
      archive_create_output_and_header();
      archive_encode_file_data(extraout_ECX_05,extraout_EDX_03);
      archive_encode_metadata_tables(extraout_ECX_06);
      archive_finalize_and_close(extraout_ECX_07,extraout_EDX_04);
      cli_print_elapsed_time(extraout_ECX_08,extraout_EDX_05);
      cli_restore_console_and_exit(extraout_ECX_09,extraout_EDX_06);
      return;
    }
    break;
  case 2:
    cli_start_operation_timer(extraout_ECX_00,extraout_EDX_00);
    archive_open_and_validate_header(extraout_ECX_10);
    archive_decode_metadata_tables(extraout_ECX_11);
    archive_decode_file_data(extraout_ECX_12);
    archive_finalize_and_close(extraout_ECX_13,extraout_EDX_07);
    cli_print_elapsed_time(extraout_ECX_14,extraout_EDX_08);
    cli_restore_console_and_exit(extraout_ECX_15,extraout_EDX_09);
    return;
  case 3:
    archive_open_and_validate_header(extraout_ECX_00);
    archive_decode_metadata_tables(extraout_ECX_16);
    cli_list_archive_entries(extraout_ECX_17,extraout_EDX_10);
    archive_finalize_and_close(extraout_ECX_18,extraout_EDX_11);
    cli_restore_console_and_exit(extraout_ECX_19,extraout_EDX_12);
    return;
  default:
    cli_report_error_and_exit(extraout_ECX_00);
    cli_restore_console_and_exit(extraout_ECX_20,extraout_EDX_13);
    return;
  }
  cli_restore_console_and_exit(uVar1,uVar2);
  return;
}
