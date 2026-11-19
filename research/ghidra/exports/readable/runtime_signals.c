/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040c540 | FUN_0040c540 | probable
 * Replace a runtime signal handler and return the old handler.
 */
// [UHARC function map]
// Original: FUN_0040c540 @ 0040c540
// Responsibility: Replace a runtime signal handler and return the old handler.
// Module: runtime_signals
// Confidence: probable
// Evidence: Signals 4/7 use global eight-byte table slots; other slots use thread data offset
// 0x58.; research/ghidra/exports/uharc-unpacked-decomp.c:10481; function index body size 70 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_set_signal_handler_slot(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int in_EAX;
  int iVar2;
  int extraout_ECX;
  int extraout_ECX_00;
  undefined8 uVar3;
  
  if ((in_EAX == 7) || (in_EAX == 4)) {
    uVar1 = *(undefined4 *)(&DAT_00437098 + in_EAX * 8);
    *(undefined4 *)(&DAT_00437098 + in_EAX * 8) = param_2;
    return uVar1;
  }
  iVar2 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)(param_1);
  uVar1 = *(undefined4 *)(extraout_ECX + 0x58 + iVar2);
  uVar3 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  *(int *)(extraout_ECX_00 + 0x58 + (int)uVar3) = (int)((ulonglong)uVar3 >> 0x20);
  return uVar1;
}

/* 0040c588 | FUN_0040c588 | probable
 * Read a runtime signal handler.
 */
// [UHARC function map]
// Original: FUN_0040c588 @ 0040c588
// Responsibility: Read a runtime signal handler.
// Module: runtime_signals
// Confidence: probable
// Evidence: Same signal-index selection as 0040c540; returns global or per-thread handler at offset
// 0x58.; research/ghidra/exports/uharc-unpacked-decomp.c:10505; function index body size 34 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_get_signal_handler_slot(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  undefined8 uVar1;
  
  if ((in_EAX == 7) || (in_EAX == 4)) {
    return CONCAT44(param_2,*(undefined4 *)(&DAT_00437098 + in_EAX * 8));
  }
  uVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  return CONCAT44(param_2,*(undefined4 *)((int)uVar1 + 0x58 + (int)((ulonglong)uVar1 >> 0x20) * 8));
}

/* 0040c5ac | FUN_0040c5ac | probable
 * Read a runtime signal's paired auxiliary value.
 */
// [UHARC function map]
// Original: FUN_0040c5ac @ 0040c5ac
// Responsibility: Read a runtime signal's paired auxiliary value.
// Module: runtime_signals
// Confidence: probable
// Evidence: Parallel to 0040c588 but global base +4 and thread offset 0x5c; used by signal
// registration for signal 2.; research/ghidra/exports/uharc-unpacked-decomp.c:10520; function index
// body size 34 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_get_signal_auxiliary_slot(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  undefined8 uVar1;
  
  if ((in_EAX == 7) || (in_EAX == 4)) {
    return CONCAT44(param_2,*(undefined4 *)(&DAT_0043709c + in_EAX * 8));
  }
  uVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  return CONCAT44(param_2,*(undefined4 *)((int)uVar1 + 0x5c + (int)((ulonglong)uVar1 >> 0x20) * 8));
}

/* 0040c5fe | FUN_0040c5fe | verified
 * Check and dispatch the runtime Ctrl-C signal handler.
 */
// [UHARC function map]
// Original: FUN_0040c5fe @ 0040c5fe
// Responsibility: Check and dispatch the runtime Ctrl-C signal handler.
// Module: runtime_signals
// Confidence: verified
// Evidence: Canonical PE console callback 0040c5ec routes event zero here; EAX=4 selects handler
// slot, zero handler returns immediately, otherwise flows into 0040c611 shared tail.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10535; function index body size 19 bytes.
// [/UHARC function map]

ulonglong __fastcall crt_handle_ctrl_c_signal(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  uint uVar1;
  undefined8 uVar2;
  longlong lVar3;
  
  uVar2 = crt_get_signal_handler_slot(param_1,param_2);
  if ((uint)uVar2 == 0) {
    return 0;
  }
  lVar3 = crt_raise(extraout_ECX,(uint)uVar2);
  uVar1 = (uint)((ulonglong)lVar3 >> 0x20);
  if ((uVar1 == 2) || (uVar1 == 3)) {
    return (ulonglong)uVar1 << 0x20;
  }
  return CONCAT44(uVar1,1);
}

/* 0040c611 | FUN_0040c611 | verified
 * Dispatch runtime signal 4 for a Windows Ctrl-C event and return its handled status.
 */
// [UHARC function map]
// Original: FUN_0040c611 @ 0040c611
// Responsibility: Dispatch runtime signal 4 for a Windows Ctrl-C event and return its handled
// status.
// Module: runtime_signals
// Confidence: verified
// Evidence: Canonical PE 0040c5ec dispatches Windows console event 0 to 0040c5fe, which reads
// signal 4; this shared tail sets EAX=4 and calls 0040c7f8. RET 4 and shared 0040c63a epilogue show
// this is an internal callback tail.; research/ghidra/exports/uharc-unpacked-decomp.c:10557;
// function index body size 12 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_dispatch_ctrl_c_signal_tail(undefined4 param_1,uint param_2)

{
  int iVar1;
  longlong lVar2;
  
  lVar2 = crt_raise(param_1,param_2);
  iVar1 = (int)((ulonglong)lVar2 >> 0x20);
  if ((iVar1 == 2) || (iVar1 == 3)) {
    return 0;
  }
  return 1;
}

/* 0040c630 | FUN_0040c630 | verified
 * Dispatch runtime signal 7 for a Windows Ctrl-Break event and return its handled status.
 */
// [UHARC function map]
// Original: FUN_0040c630 @ 0040c630
// Responsibility: Dispatch runtime signal 7 for a Windows Ctrl-Break event and return its handled
// status.
// Module: runtime_signals
// Confidence: verified
// Evidence: Canonical PE 0040c5ec dispatches console event 1 to 0040c61d; this tail sets EAX=7 and
// calls 0040c7f8, sharing handled-status tests at 0040c63a and RET 4.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10573; function index body size 33 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_dispatch_ctrl_break_signal_tail(undefined4 param_1,uint param_2)

{
  int iVar1;
  longlong lVar2;
  
  lVar2 = crt_raise(param_1,param_2);
  iVar1 = (int)((ulonglong)lVar2 >> 0x20);
  if ((iVar1 == 2) || (iVar1 == 3)) {
    return 0;
  }
  return 1;
}

/* 0040c654 | FUN_0040c654 | probable
 * Determine whether console signal handlers require an installed control callback.
 */
// [UHARC function map]
// Original: FUN_0040c654 @ 0040c654
// Responsibility: Determine whether console signal handlers require an installed control callback.
// Module: runtime_signals
// Confidence: probable
// Evidence: Reads two handler slots and returns false only when both are sentinel 2 or 3; caller
// installs/removes SetConsoleCtrlHandler.; research/ghidra/exports/uharc-unpacked-decomp.c:10589;
// function index body size 54 bytes.
// [/UHARC function map]

longlong __fastcall crt_has_console_signal_handlers(undefined4 param_1,uint param_2)

{
  undefined4 extraout_ECX;
  int iVar1;
  undefined8 uVar2;
  
  uVar2 = crt_get_signal_handler_slot(param_1,param_2);
  uVar2 = crt_get_signal_handler_slot(extraout_ECX,(int)uVar2);
  iVar1 = (int)((ulonglong)uVar2 >> 0x20);
  if (((iVar1 == 2) || (iVar1 == 3)) && (((int)uVar2 == 2 || ((int)uVar2 == 3)))) {
    return (ulonglong)param_2 << 0x20;
  }
  return CONCAT44(param_2,1);
}

/* 0040c68c | FUN_0040c68c | verified
 * Install the runtime console control handler once.
 */
// [UHARC function map]
// Original: FUN_0040c68c @ 0040c68c
// Responsibility: Install the runtime console control handler once.
// Module: runtime_signals
// Confidence: verified
// Evidence: SetConsoleCtrlHandler(LAB_0040c5ec,1), guarded by DAT_00437100.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10607; function index body size 46 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_install_console_control_handler(undefined4 param_1,undefined4 param_2)

{
  BOOL BVar1;
  
  if (DAT_00437100 == 0) {
    BVar1 = SetConsoleCtrlHandler((PHANDLER_ROUTINE)&LAB_0040c5ec,1);
    if (BVar1 != 0) {
      DAT_00437100 = 1;
    }
  }
  return CONCAT44(param_2,(uint)DAT_00437100);
}

/* 0040c6bc | FUN_0040c6bc | verified
 * Remove the installed runtime console control handler.
 */
// [UHARC function map]
// Original: FUN_0040c6bc @ 0040c6bc
// Responsibility: Remove the installed runtime console control handler.
// Module: runtime_signals
// Confidence: verified
// Evidence: SetConsoleCtrlHandler(LAB_0040c5ec,0), clears DAT_00437100 on success.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10623; function index body size 57 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_remove_console_control_handler(undefined4 param_1,undefined4 param_2)

{
  BOOL BVar1;
  
  if (DAT_00437100 != '\0') {
    BVar1 = SetConsoleCtrlHandler((PHANDLER_ROUTINE)&LAB_0040c5ec,0);
    if (BVar1 != 0) {
      DAT_00437100 = '\0';
    }
  }
  return CONCAT44(param_2,(uint)(DAT_00437100 == '\0'));
}

/* 0040c704 | FUN_0040c704 | verified
 * Dispatch runtime signal 2 with a floating-point exception subtype.
 */
// [UHARC function map]
// Original: FUN_0040c704 @ 0040c704
// Responsibility: Dispatch runtime signal 2 with a floating-point exception subtype.
// Module: runtime_signals
// Confidence: verified
// Evidence: Canonical PE 0040c709 loads signal 2, reads handler, replaces it with sentinel 2, then
// invokes it with EAX=2 and EDX=original exception subtype. Registration for signal 2 calls
// x87-control-word helper 00424b80.; research/ghidra/exports/uharc-unpacked-decomp.c:10639;
// function index body size 68 bytes.
// [/UHARC function map]

longlong __fastcall crt_dispatch_floating_point_signal(undefined4 param_1,uint param_2)

{
  int iVar1;
  code *extraout_ECX;
  undefined8 uVar2;
  
  uVar2 = crt_get_signal_handler_slot(param_1,param_2);
  iVar1 = (int)uVar2;
  if (((iVar1 == 1) || (iVar1 == 2)) || (iVar1 == 3)) {
    return CONCAT44(param_2,0xffffffff);
  }
  crt_set_signal_handler_slot(iVar1,2);
  (*extraout_ECX)(param_2,param_1);
  return (ulonglong)param_2 << 0x20;
}

/* 0040c748 | FUN_0040c748 | probable
 * Register a signal handler and adjust console-control-handler installation.
 */
// [UHARC function map]
// Original: FUN_0040c748 @ 0040c748
// Responsibility: Register a signal handler and adjust console-control-handler installation.
// Module: runtime_signals
// Confidence: probable
// Evidence: Validates signal numbers 1..12, gets/sets handler slots, special handling for signal 2
// and SetConsoleCtrlHandler wrappers.; research/ghidra/exports/uharc-unpacked-decomp.c:10658;
// function index body size 127 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_signal(undefined4 param_1,int param_2)

{
  int in_EAX;
  int extraout_ECX;
  int extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  int iVar1;
  int extraout_EDX;
  uint extraout_EDX_00;
  undefined4 uVar2;
  undefined8 uVar3;
  longlong lVar4;
  
  if ((in_EAX < 1) || (0xc < in_EAX)) {
    crt_set_errno(param_2,param_2);
    return 3;
  }
  PTR_crt_report_abnormal_termination_0043e374 = &LAB_0040c6f8;
  iVar1 = param_2;
  if ((param_2 != 2) && (param_2 != 3)) {
    uVar3 = crt_get_signal_auxiliary_slot(param_2,param_2);
    iVar1 = (int)((ulonglong)uVar3 >> 0x20);
    param_2 = extraout_ECX;
    if (((int)uVar3 != 0) && (in_EAX == 2)) {
      crt_mask_fpu_control_word(extraout_ECX,0x9f);
      param_2 = extraout_ECX_00;
      iVar1 = extraout_EDX;
    }
  }
  uVar3 = crt_get_signal_handler_slot(param_2,iVar1);
  crt_set_signal_handler_slot(extraout_ECX_01,extraout_ECX_01);
  lVar4 = crt_has_console_signal_handlers(extraout_ECX_02,extraout_EDX_00);
  uVar2 = (undefined4)((ulonglong)lVar4 >> 0x20);
  if ((int)lVar4 == 0) {
    crt_remove_console_control_handler(extraout_ECX_03,uVar2);
  }
  else {
    crt_install_console_control_handler(extraout_ECX_03,uVar2);
  }
  return (int)uVar3;
}

/* 0040c7f8 | FUN_0040c7f8 | probable
 * Dispatch a runtime signal to its registered handler.
 */
// [UHARC function map]
// Original: FUN_0040c7f8 @ 0040c7f8
// Responsibility: Dispatch a runtime signal to its registered handler.
// Module: runtime_signals
// Confidence: probable
// Evidence: Switches signal index minus one, rejects unknown signals, resets one-shot handlers and
// calls function pointers.; research/ghidra/exports/uharc-unpacked-decomp.c:10705; function index
// body size 112 bytes.
// [/UHARC function map]

longlong __fastcall crt_raise(undefined4 param_1,uint param_2)

{
  int in_EAX;
  int iVar1;
  int extraout_ECX;
  code *extraout_ECX_00;
  int extraout_ECX_01;
  undefined4 extraout_ECX_02;
  uint extraout_EDX;
  uint extraout_EDX_00;
  uint uVar2;
  undefined8 uVar3;
  longlong lVar4;
  
  uVar3 = crt_get_signal_handler_slot(param_1,param_2);
  iVar1 = (int)uVar3;
  uVar2 = in_EAX - 1;
  switch(uVar2) {
  case 0:
    if (iVar1 == 2) {
      crt_report_abnormal_termination(2);
      iVar1 = extraout_ECX;
      uVar2 = extraout_EDX;
    }
  case 2:
  case 3:
  case 4:
  case 5:
  case 6:
  case 7:
  case 8:
  case 9:
  case 10:
  case 0xb:
    if (((iVar1 != 1) && (iVar1 != 2)) && (iVar1 != 3)) {
      crt_set_signal_handler_slot(iVar1,2);
      (*extraout_ECX_00)(param_2,param_1);
      iVar1 = extraout_ECX_01;
      uVar2 = extraout_EDX_00;
    }
    lVar4 = crt_has_console_signal_handlers(iVar1,uVar2);
    if ((int)lVar4 == 0) {
      crt_remove_console_control_handler(extraout_ECX_02,(int)((ulonglong)lVar4 >> 0x20));
    }
    break;
  case 1:
    crt_dispatch_floating_point_signal(iVar1,uVar2);
    break;
  default:
    return CONCAT44(param_2,0xffffffff);
  }
  return (ulonglong)param_2 << 0x20;
}
