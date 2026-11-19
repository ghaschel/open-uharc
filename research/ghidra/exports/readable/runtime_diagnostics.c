/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0042d380 | FUN_0042d380 | verified
 * Write a fatal message directly to stderr and terminate.
 */
// [UHARC function map]
// Original: FUN_0042d380 @ 0042d380
// Responsibility: Write a fatal message directly to stderr and terminate.
// Module: runtime_diagnostics
// Confidence: verified
// Evidence: Counts string length, WriteFile using handle-table index 2, then 00424a04 process
// termination.; research/ghidra/exports/uharc-unpacked-decomp.c:35702; function index body size 57
// bytes.
// [/UHARC function map]

void crt_write_fatal_message_and_exit(void)

{
  char cVar1;
  char *in_EAX;
  char *pcVar2;
  DWORD nNumberOfBytesToWrite;
  DWORD local_14;
  
  nNumberOfBytesToWrite = 0;
  pcVar2 = in_EAX;
  while (cVar1 = *pcVar2, pcVar2 = pcVar2 + 1, cVar1 != '\0') {
    nNumberOfBytesToWrite = nNumberOfBytesToWrite + 1;
  }
  WriteFile(*(HANDLE *)(DAT_0044715c + 8),in_EAX,nNumberOfBytesToWrite,&local_14,(LPOVERLAPPED)0x0);
  crt_exit_process();
  return;
}

/* 0042d3bc | FUN_0042d3bc | probable
 * Give the debugger a chance to handle a fatal error, otherwise print and terminate.
 */
// [UHARC function map]
// Original: FUN_0042d3bc @ 0042d3bc
// Responsibility: Give the debugger a chance to handle a fatal error, otherwise print and
// terminate.
// Module: runtime_diagnostics
// Confidence: probable
// Evidence: Calls 0042f010 debugger trap and falls back to 0042d380.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35723; function index body size 29 bytes.
// [/UHARC function map]

void __fastcall crt_fatal_error(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined2 in_DS;
  
  iVar1 = crt_debugger_break_on_error(param_2,in_DS);
  if (iVar1 == 0) {
    crt_write_fatal_message_and_exit();
  }
  return;
}

/* 0042d4a0 | FUN_0042d4a0 | probable
 * Report a fixed-status fatal runtime failure.
 */
// [UHARC function map]
// Original: FUN_0042d4a0 @ 0042d4a0
// Responsibility: Report a fixed-status fatal runtime failure.
// Module: runtime_diagnostics
// Confidence: probable
// Evidence: Passes status 1 into 0042d3bc; exact message is passed in an unrecovered register.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35812; function index body size 18 bytes.
// [/UHARC function map]

void __fastcall crt_report_fatal_runtime_failure(undefined4 param_1)

{
  crt_fatal_error(param_1,1);
  return;
}

/* 0042f010 | FUN_0042f010 | verified
 * Trigger INT3 when runtime debugger handling is enabled.
 */
// [UHARC function map]
// Original: FUN_0042f010 @ 0042f010
// Responsibility: Trigger INT3 when runtime debugger handling is enabled.
// Module: runtime_diagnostics
// Confidence: verified
// Evidence: Checks DAT_004473c4 and executes swi(3), otherwise returns zero.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37309; function index body size 21 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_debugger_break_on_error(undefined4 param_1,undefined2 param_2)

{
  code *pcVar1;
  undefined4 uVar2;
  
  if (DAT_004473c4 == '\0') {
    return 0;
  }
  pcVar1 = (code *)swi(3);
  uVar2 = (*pcVar1)(param_2);
  return uVar2;
}
