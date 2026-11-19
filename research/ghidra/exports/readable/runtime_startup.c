/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040c9f0 | FUN_0040c9f0 | verified
 * Default no-op callback used by runtime process-exit hooks.
 */
// [UHARC function map]
// Original: FUN_0040c9f0 @ 0040c9f0
// Responsibility: Default no-op callback used by runtime process-exit hooks.
// Module: runtime_startup
// Confidence: verified
// Evidence: Canonical PE data pointers 00437104 and 00437108 both initially contain 0040c9f0;
// 0040c9f4/0040ca4c invoke them during exit. Instruction at this entry is RET.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10798; function index body size 1 bytes.
// [/UHARC function map]

void crt_noop_exit_hook(void)

{
  return;
}

/* 0040c9f4 | FUN_0040c9f4 | verified
 * Run exit callbacks and finalizers before terminating.
 */
// [UHARC function map]
// Original: FUN_0040c9f4 @ 0040c9f4
// Responsibility: Run exit callbacks and finalizers before terminating.
// Module: runtime_startup
// Confidence: verified
// Evidence: Invokes PTR_FUN_00437104, finalization walker 004260ec and 0040ca4c; application exits
// through it.; research/ghidra/exports/uharc-unpacked-decomp.c:10806; function index body size 86
// bytes.
// [/UHARC function map]

void __fastcall crt_exit(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 uVar1;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 uVar2;
  
  if (DAT_0043e2b8 != (code *)0x0) {
    (*DAT_0043e2b8)(param_2);
  }
  (*(code *)PTR_crt_noop_exit_hook_00437104)();
  if ((char)DAT_00483970 == '\0') {
    crt_run_finalizers(extraout_ECX,0xff);
    uVar1 = extraout_ECX_01;
    uVar2 = extraout_EDX_01;
  }
  else {
    uVar1 = extraout_ECX;
    uVar2 = extraout_EDX;
    if (DAT_0043e304 != (code *)0x0) {
      (*DAT_0043e304)();
      uVar1 = extraout_ECX_00;
      uVar2 = extraout_EDX_00;
    }
  }
  crt_immediate_exit(uVar1,uVar2);
  return;
}

/* 0040ca4c | FUN_0040ca4c | probable
 * Invoke final process-exit hooks and terminate.
 */
// [UHARC function map]
// Original: FUN_0040ca4c @ 0040ca4c
// Responsibility: Invoke final process-exit hooks and terminate.
// Module: runtime_startup
// Confidence: probable
// Evidence: Calls PTR_FUN_00437104/PTR_FUN_00437108 then 00424a04 termination backend.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10842; function index body size 22 bytes.
// [/UHARC function map]

void __fastcall crt_immediate_exit(undefined4 param_1,undefined4 param_2)

{
  (*(code *)PTR_crt_noop_exit_hook_00437104)(param_2);
  (*(code *)PTR_crt_noop_exit_hook_00437108)();
  crt_exit_process();
  return;
}

/* 004246ae | entry | verified
 * Executable entry thunk into runtime startup.
 */
// WARNING: Unable to track spacebase fully for stack
// [UHARC function map]
// Original: entry @ 004246ae
// Responsibility: Executable entry thunk into runtime startup.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27795: TSV marks entry as a five-byte
// thunk; exported body resolves to startup at 0x42c9e0, running init callbacks, thread-state setup
// and main-entry dispatch. Preserve existing entry symbol.
// [/UHARC function map]

void entry(void)

{
  int iVar1;
  int extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 uStack_1c;
  undefined1 auStack_18 [8];
  
  uStack_1c = 0x42c9f3;
  crt_run_initializers();
  iVar1 = -(DAT_004473c0 + 3U & 0xfffffffc);
  *(undefined4 *)(auStack_18 + iVar1 + -4) = 0x42ca10;
  crt_memset(auStack_18 + iVar1,0);
  *(int *)(extraout_ECX + 0x104) = DAT_004473c0;
  *(undefined4 *)(auStack_18 + iVar1 + -4) = 0x42ca25;
  crt_initialize_executable(extraout_ECX,extraout_ECX);
  *(undefined4 *)(auStack_18 + iVar1 + -4) = 0x42ca2a;
  crt_invoke_main_and_exit(extraout_ECX_00);
  return;
}

/* 00424720 | FUN_00424720 | verified
 * Return the per-thread temporary-name buffer.
 */
// [UHARC function map]
// Original: FUN_00424720 @ 00424720
// Responsibility: Return the per-thread temporary-name buffer.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27819: Assembly calls thread-state
// getter pointer 0x43e2c4, adds 0xee to EAX and returns. Temporary-name generator 0x426718 uses the
// resulting buffer; name describes this observed caller and storage offset.
// [/UHARC function map]

int crt_get_temp_name_buffer(void)

{
  int iVar1;
  
  iVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  return iVar1 + 0xee;
}

/* 0042472c | FUN_0042472c | probable
 * Return the runtime state handle established during initialization.
 */
// [UHARC function map]
// Original: FUN_0042472c @ 0042472c
// Responsibility: Return the runtime state handle established during initialization.
// Module: runtime_startup
// Confidence: probable
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27830: Returns DAT_0043e2c0, assigned
// from 0x42cf08 by startup 0x424738; exact handle type remains hidden in register-based
// initialization.
// [/UHARC function map]

undefined4 crt_get_runtime_state_handle(void)

{
  return DAT_0043e2c0;
}

/* 00424734 | FUN_00424734 | verified
 * Provide the default no-op callback for runtime synchronization and thread hooks.
 */
// [UHARC function map]
// Original: FUN_00424734 @ 00424734
// Responsibility: Provide the default no-op callback for runtime synchronization and thread hooks.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27838: Canonical PE
// historical_bin/UHARC.EXE contains only RET. Data slots 0x43e2c8..0x43e300 initially point here;
// console/heap operations call paired slots, and 0x42d0ac replaces them with synchronization
// implementations. Exact individual slot contracts differ; this shared default has no side effect.
// [/UHARC function map]

void crt_noop_thread_hook(void)

{
  return;
}

/* 00424738 | FUN_00424738 | verified
 * Initialize runtime process state, environment and command lines.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00424738 @ 00424738
// Responsibility: Initialize runtime process state, environment and command lines.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27848: Captures
// GetEnvironmentStrings/GetVersion, executable/module paths, duplicates ANSI and wide command
// lines, skips executable name and leading whitespace, stores runtime state.
// [/UHARC function map]

undefined4 __fastcall crt_initialize_process_environment(undefined4 param_1,undefined4 param_2)

{
  byte bVar1;
  short sVar2;
  int in_EAX;
  DWORD DVar3;
  byte *pbVar4;
  LPWSTR pWVar5;
  undefined4 uVar6;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  HMODULE unaff_EBX;
  undefined8 uVar7;
  
  DAT_00483970 = in_EAX;
  uVar7 = crt_allocate_thread_data(param_1,param_2);
  DAT_0043e2c0 = (int)uVar7;
  if (DAT_0043e2c0 == 0) {
    uVar6 = 0;
    if (in_EAX == 0) {
                    // WARNING: Subroutine does not return
      ExitProcess(1);
    }
  }
  else {
    crt_initialize_standard_handles(extraout_ECX,(int)((ulonglong)uVar7 >> 0x20));
    DAT_0043e355 = GetEnvironmentStrings();
    DAT_00489244 = 0;
    DVar3 = GetVersion();
    DAT_0043e35b = (undefined1)DVar3;
    DAT_0043e35d = (ushort)(DVar3 >> 0x10);
    _DAT_0043e35f = (uint)DAT_0043e35d;
    DAT_0043e367 = (int)(DVar3 & 0xffff) >> 8;
    DAT_0043e363 = DVar3 & 0xff;
    DAT_0043e35c = (undefined1)((DVar3 & 0xffff) >> 8);
    _DAT_0043e36b = DAT_0043e363 << 8 | DAT_0043e367;
    GetModuleFileNameA((HMODULE)0x0,&DAT_0048397c,0x104);
    _DAT_0043e31c = &DAT_0048397c;
    crt_get_module_filename_wide_compat(&DAT_00483a80,(LPWSTR)&DAT_00483a80);
    _DAT_0043e328 = extraout_ECX_00;
    GetCommandLineA();
    uVar7 = crt_duplicate_string(extraout_ECX_01,extraout_EDX);
    DAT_00483974 = (byte *)uVar7;
    _DAT_0043e318 = DAT_00483974;
    if (*DAT_00483974 == 0x22) {
      bVar1 = DAT_00483974[1];
      pbVar4 = DAT_00483974;
      while ((_DAT_0043e318 = pbVar4 + 1, bVar1 != 0x22 && (*_DAT_0043e318 != 0))) {
        bVar1 = pbVar4[2];
        pbVar4 = _DAT_0043e318;
      }
      if (*_DAT_0043e318 != 0) {
        _DAT_0043e318 = pbVar4 + 2;
      }
    }
    else {
      for (; (((&DAT_0043e3ad)[*_DAT_0043e318] & 2) == 0 && (*_DAT_0043e318 != 0));
          _DAT_0043e318 = _DAT_0043e318 + 1) {
      }
    }
    while (((&DAT_0043e3ad)[*_DAT_0043e318] & 2) != 0) {
      _DAT_0043e318 = _DAT_0043e318 + 1;
    }
    pWVar5 = GetCommandLineW();
    if (pWVar5 == (LPWSTR)0x0) {
      _DAT_0043e324 = &DAT_004359e4;
    }
    else {
      uVar7 = crt_wcsdup(extraout_ECX_02,extraout_EDX_00);
      DAT_00483978 = (byte *)uVar7;
      _DAT_0043e324 = DAT_00483978;
      if (*(short *)DAT_00483978 == 0x22) {
        sVar2 = *(short *)(DAT_00483978 + 2);
        pbVar4 = DAT_00483978;
        while ((_DAT_0043e324 = pbVar4 + 2, sVar2 != 0x22 && (*(short *)_DAT_0043e324 != 0))) {
          sVar2 = *(short *)(pbVar4 + 4);
          pbVar4 = _DAT_0043e324;
        }
        if (*(short *)_DAT_0043e324 != 0) {
          _DAT_0043e324 = pbVar4 + 4;
        }
      }
      else {
        for (; (((&DAT_0043e3ad)[*_DAT_0043e324] & 2) == 0 && (*(short *)_DAT_0043e324 != 0));
            _DAT_0043e324 = _DAT_0043e324 + 2) {
        }
      }
      while (((&DAT_0043e3ad)[*_DAT_0043e324] & 2) != 0) {
        _DAT_0043e324 = _DAT_0043e324 + 2;
      }
    }
    if (in_EAX != 0) {
      GetModuleFileNameA(unaff_EBX,&DAT_00483c88,0x104);
      _DAT_0043e320 = &DAT_00483c88;
      crt_get_module_filename_wide_compat(extraout_ECX_03,(LPWSTR)&DAT_00483d8c);
      _DAT_0043e32c = &DAT_00483d8c;
    }
    uVar6 = 1;
  }
  return uVar6;
}

/* 00424954 | FUN_00424954 | verified
 * Free runtime command-line copies and environment strings.
 */
// [UHARC function map]
// Original: FUN_00424954 @ 00424954
// Responsibility: Free runtime command-line copies and environment strings.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27958: Frees ANSI/wide allocations
// 0x483974/0x483978 and calls FreeEnvironmentStringsA on 0x43e355.
// [/UHARC function map]

void crt_release_process_environment(void)

{
  if (DAT_00483974 != 0) {
    crt_free();
    DAT_00483974 = 0;
  }
  if (DAT_00483978 != 0) {
    crt_free();
    DAT_00483978 = 0;
  }
  if (DAT_0043e355 != (LPCH)0x0) {
    FreeEnvironmentStringsA(DAT_0043e355);
    DAT_0043e355 = (LPCH)0x0;
  }
  return;
}

/* 004249ac | FUN_004249ac | verified
 * Initialize process runtime and thread exception handling before startup callbacks.
 */
// [UHARC function map]
// Original: FUN_004249ac @ 004249ac
// Responsibility: Initialize process runtime and thread exception handling before startup
// callbacks.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27978: Gets main module handle, calls
// environment init 0x424738, thread-state setup, exception registration 0x425048 and ordered init
// dispatcher 0x42609c.
// [/UHARC function map]

void __fastcall crt_initialize_executable(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  int *extraout_EDX;
  
  GetModuleHandleA((LPCSTR)0x0);
  crt_initialize_process_environment(extraout_ECX,param_2);
  (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  crt_get_thread_stack_bounds(extraout_ECX_00,extraout_EDX);
  crt_install_exception_handler(extraout_ECX_01);
  crt_run_initializers();
  (*(code *)PTR_crt_noop_thread_hook_0043e2fc)();
  crt_run_initializers();
  return;
}

/* 00424a04 | FUN_00424a04 | verified
 * Perform runtime termination cleanup and exit the process.
 */
// [UHARC function map]
// Original: FUN_00424a04 @ 00424a04
// Responsibility: Perform runtime termination cleanup and exit the process.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27999: Releases environment, removes
// exception registration, runs termination dispatch/hooks and calls ExitProcess with incoming exit
// code.
// [/UHARC function map]

void crt_exit_process(void)

{
  UINT in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_EDX;
  
  crt_release_process_environment();
  if (DAT_00483970 == 0) {
    crt_remove_exception_handler(extraout_ECX,extraout_EDX);
    crt_run_finalizers(extraout_ECX_00,0xf);
    (*(code *)PTR_crt_noop_thread_hook_0043e2f8)();
  }
  else if (DAT_0043e304 != (code *)0x0) {
    (*DAT_0043e304)();
  }
                    // WARNING: Subroutine does not return
  ExitProcess(in_EAX);
}

/* 00424a50 | FUN_00424a50 | verified
 * Accept console key-down records except standalone Shift, Control and Alt keys.
 */
// [UHARC function map]
// Original: FUN_00424a50 @ 00424a50
// Responsibility: Accept console key-down records except standalone Shift, Control and Alt keys.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28022: Assembly tests
// INPUT_RECORD.EventType==1, KeyEvent.bKeyDown at +4 nonzero, and wVirtualKeyCode at +0xa outside
// 0x10..0x12. Callers 0x40c320 and 0x40c3b0 pass records obtained from
// PeekConsoleInputA/ReadConsoleInputA; this verifies the record type and predicate.
// [/UHARC function map]

undefined4 crt_is_console_keydown_without_modifier(void)

{
  short *in_EAX;
  
  if (((*in_EAX == 1) && (*(int *)(in_EAX + 2) != 0)) &&
     (((ushort)in_EAX[5] < 0x10 || (0x12 < (ushort)in_EAX[5])))) {
    return 1;
  }
  return 0;
}

/* 00424a78 | FUN_00424a78 | verified
 * Lazily open console input and output handles under runtime locking.
 */
// [UHARC function map]
// Original: FUN_00424a78 @ 00424a78
// Responsibility: Lazily open console input and output handles under runtime locking.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28036: Opens conin$ with read access
// and conout$ with write access if stored handles equal -1, surrounded by paired runtime hooks.
// [/UHARC function map]

void __fastcall crt_open_console_handles(undefined4 param_1,undefined4 param_2)

{
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)(param_2,param_1);
  if (DAT_0043e308 == (HANDLE)0xffffffff) {
    DAT_0043e308 = CreateFileA(s_conin__004359e8,0x80000000,1,(LPSECURITY_ATTRIBUTES)0x0,3,0x80,
                               (HANDLE)0x0);
  }
  if (DAT_0043e30c == (HANDLE)0xffffffff) {
    DAT_0043e30c = CreateFileA(s_conout__004359f0,0x40000000,2,(LPSECURITY_ATTRIBUTES)0x0,3,0x80,
                               (HANDLE)0x0);
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  return;
}

/* 00424ae8 | FUN_00424ae8 | verified
 * Return lazily initialized console input handle.
 */
// [UHARC function map]
// Original: FUN_00424ae8 @ 00424ae8
// Responsibility: Return lazily initialized console input handle.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28054: Calls 0x424a78 then returns
// DAT_0043e308, populated by CreateFileA(conin$).
// [/UHARC function map]

undefined4 __fastcall crt_get_console_input_handle(undefined4 param_1,undefined4 param_2)

{
  crt_open_console_handles(param_1,param_2);
  return DAT_0043e308;
}

/* 00424af4 | FUN_00424af4 | verified
 * Return lazily initialized console output handle.
 */
// [UHARC function map]
// Original: FUN_00424af4 @ 00424af4
// Responsibility: Return lazily initialized console output handle.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28063: Calls 0x424a78 then returns
// DAT_0043e30c, populated by CreateFileA(conout$).
// [/UHARC function map]

undefined4 __fastcall crt_get_console_output_handle(undefined4 param_1,undefined4 param_2)

{
  crt_open_console_handles(param_1,param_2);
  return DAT_0043e30c;
}

/* 00424b00 | FUN_00424b00 | verified
 * Store the runtime error number in per-thread state.
 */
// [UHARC function map]
// Original: FUN_00424b00 @ 00424b00
// Responsibility: Store the runtime error number in per-thread state.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28080: Calls thread-state getter
// 0x43e2c4 and writes value at +4; called by descriptor-validation and allocation error paths.
// 0x42b20c pairs it with OS-error slot +8.
// [/UHARC function map]

void __fastcall crt_set_errno(undefined4 param_1,undefined4 param_2)

{
  undefined8 uVar1;
  
  uVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)(param_2);
  *(int *)((int)uVar1 + 4) = (int)((ulonglong)uVar1 >> 0x20);
  return;
}

/* 00424b24 | FUN_00424b24 | verified
 * Set the per-thread runtime error number to 14.
 */
// [UHARC function map]
// Original: FUN_00424b24 @ 00424b24
// Responsibility: Set the per-thread runtime error number to 14.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28092: Canonical PE begins MOV
// EAX,0x0e, then preserves EDX, gets thread state through 0x43e2c4 and stores 14 at +4. Called by
// floating infinity error path 0x426953; the immediate is lost in decompilation. No
// platform-specific errno spelling is assumed.
// [/UHARC function map]

void __fastcall crt_set_errno_to_fourteen(undefined4 param_1,undefined4 param_2)

{
  undefined8 uVar1;
  
  uVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)(param_2);
  *(int *)((int)uVar1 + 4) = (int)((ulonglong)uVar1 >> 0x20);
  return;
}

/* 00424b48 | FUN_00424b48 | verified
 * Store the last OS error in per-thread state.
 */
// [UHARC function map]
// Original: FUN_00424b48 @ 00424b48
// Responsibility: Store the last OS error in per-thread state.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28104: Calls thread-state getter and
// writes +8; 0x42b20c supplies Win32 error and 0x42c7ac returns the same slot address.
// [/UHARC function map]

void __fastcall crt_set_os_error(undefined4 param_1,undefined4 param_2)

{
  undefined8 uVar1;
  
  uVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)(param_2);
  *(int *)((int)uVar1 + 8) = (int)((ulonglong)uVar1 >> 0x20);
  return;
}

/* 00424b68 | FUN_00424b68 | verified
 * Report abnormal termination and request process exit with status 255.
 */
// [UHARC function map]
// Original: FUN_00424b68 @ 00424b68
// Responsibility: Report abnormal termination and request process exit with status 255.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28116: Assembly loads EAX=0x4359f8,
// pointing to ABNORMAL TERMINATION followed by CRLF, and EDX=0xff before calling 0x42d3bc. That
// helper offers a debugger hook, then 0x42d380 writes the message to stderr and jumps to
// process-exit 0x424a04.
// [/UHARC function map]

void __fastcall crt_report_abnormal_termination(undefined4 param_1)

{
  crt_fatal_error(param_1,0xff);
  return;
}

/* 00424bd0 | FUN_00424bd0 | verified
 * Detect whether the process has an active GUI window.
 */
// [UHARC function map]
// Original: FUN_00424bd0 @ 00424bd0
// Responsibility: Detect whether the process has an active GUI window.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28141: LoadLibraryA(USER32.DLL),
// GetProcAddress(GetActiveWindow), invoke and return boolean.
// [/UHARC function map]

undefined8 __fastcall crt_has_active_window(undefined4 param_1,undefined4 param_2)

{
  HMODULE hModule;
  FARPROC pFVar1;
  int iVar2;
  
  hModule = LoadLibraryA(s_USER32_DLL_00435a10);
  iVar2 = 0;
  if (hModule != (HMODULE)0x0) {
    pFVar1 = GetProcAddress(hModule,s_GetActiveWindow_00435a1c);
    if (pFVar1 != (FARPROC)0x0) {
      iVar2 = (*pFVar1)(param_2,param_1);
    }
  }
  return CONCAT44(param_2,(uint)(iVar2 != 0));
}

/* 00424c0c | FUN_00424c0c | verified
 * Append exception-message text and substitute a hexadecimal address.
 */
// [UHARC function map]
// Original: FUN_00424c0c @ 00424c0c
// Responsibility: Append exception-message text and substitute a hexadecimal address.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28161: Finds destination NUL, copies
// template, detects 0x marker and fills hex digits backward from lowercase digits table.
// [/UHARC function map]

void __fastcall crt_append_exception_text(undefined4 param_1,char *param_2)

{
  char cVar1;
  char *in_EAX;
  uint unaff_EBX;
  char *pcVar2;
  char *pcVar3;
  
  pcVar2 = (char *)0x0;
  cVar1 = *in_EAX;
  while (cVar1 != '\0') {
    pcVar3 = in_EAX + 1;
    in_EAX = in_EAX + 1;
    cVar1 = *pcVar3;
  }
  pcVar3 = in_EAX + 9;
  while( true ) {
    cVar1 = *param_2;
    *in_EAX = cVar1;
    if (cVar1 == '\0') break;
    if ((cVar1 == '0') && (param_2[1] == 'x')) {
      pcVar2 = pcVar3;
    }
    pcVar3 = pcVar3 + 1;
    in_EAX = in_EAX + 1;
    param_2 = param_2 + 1;
  }
  if (pcVar2 != (char *)0x0) {
    for (; unaff_EBX != 0; unaff_EBX = unaff_EBX >> 4) {
      *pcVar2 = s_0123456789abcdef_0043e380[unaff_EBX & 0xf];
      pcVar2 = pcVar2 + -1;
    }
  }
  return;
}

/* 00424c64 | FUN_00424c64 | verified
 * Format and write a console diagnostic for an unhandled exception.
 */
// [UHARC function map]
// Original: FUN_00424c64 @ 00424c64
// Responsibility: Format and write a console diagnostic for an unhandled exception.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28200: Switches on exception codes
// including access violation, divide-by-zero, illegal instruction and stack overflow; formats text
// through 0x424c0c and writes standard-error HANDLE with WriteFile.
// [/UHARC function map]

undefined4 __fastcall
crt_report_unhandled_exception(undefined4 param_1,undefined4 param_2,undefined4 *param_3)

{
  char cVar1;
  int iVar2;
  int iVar3;
  undefined4 extraout_ECX;
  uint *extraout_ECX_00;
  undefined4 extraout_ECX_01;
  uint *extraout_ECX_02;
  uint *extraout_ECX_03;
  uint *puVar4;
  uint uVar5;
  char *pcVar6;
  undefined8 uVar7;
  char local_10c [256];
  DWORD local_c;
  
  DAT_00483fa5 = 1;
  iVar2 = param_3[1];
  uVar7 = crt_has_active_window(*param_3,param_2);
  if (((int)uVar7 != 0) ||
     (iVar3 = crt_get_console_output_handle(extraout_ECX,(int)((ulonglong)uVar7 >> 0x20)),
     iVar3 == -1)) {
    return 0;
  }
  local_10c[0] = '\0';
  uVar5 = *extraout_ECX_00;
  puVar4 = extraout_ECX_00;
  if (uVar5 < 0xc0000090) {
    if (0xc000008c < uVar5) {
      if (uVar5 < 0xc000008e) {
        pcVar6 = s_The_instruction_at_0x00000000_ca_00435ad4;
      }
      else if (uVar5 < 0xc000008f) {
        pcVar6 = s_The_instruction_at_0x00000000_ca_00435b28;
      }
      else {
        pcVar6 = s_The_instruction_at_0x00000000_ca_00435b7c;
      }
      goto LAB_00424de8;
    }
    if (0xc0000004 < uVar5) {
      if (uVar5 < 0xc0000006) {
        crt_append_exception_text(extraout_ECX_00,s_The_instruction_at_0x00000000_re_00435cc4);
        crt_append_exception_text(extraout_ECX_01,s_at_0x00000000__The_memory_could_n_00435cf8);
        puVar4 = extraout_ECX_02;
        if (extraout_ECX_02[5] == 0) {
          pcVar6 = s_read__00435d20;
        }
        else {
          pcVar6 = s_written__00435d28;
        }
        goto LAB_00424de8;
      }
      if (uVar5 == 0xc000001d) {
        pcVar6 = s_An_illegal_instruction_was_execu_00435d74;
        goto LAB_00424de8;
      }
    }
  }
  else {
    if (uVar5 < 0xc0000091) {
      pcVar6 = s_The_instruction_at_0x00000000_ca_00435c6c;
      goto LAB_00424de8;
    }
    if (uVar5 < 0xc0000093) {
      if (uVar5 < 0xc0000092) {
        pcVar6 = s_The_instruction_at_0x00000000_ca_00435bd0;
      }
      else if ((*(byte *)(iVar2 + 0x21) & 2) == 0) {
        pcVar6 = s_The_instruction_at_0x00000000_ca_00435a80;
      }
      else {
        pcVar6 = s_The_instruction_at_0x00000000_ca_00435a2c;
      }
      goto LAB_00424de8;
    }
    if (uVar5 < 0xc0000094) {
      pcVar6 = s_The_instruction_at_0x00000000_ca_00435c1c;
      goto LAB_00424de8;
    }
    if (uVar5 < 0xc0000096) {
      if (uVar5 == 0xc0000094) {
        pcVar6 = s_An_integer_divide_by_zero_was_en_00435db0;
        goto LAB_00424de8;
      }
    }
    else {
      if (uVar5 < 0xc0000097) {
        pcVar6 = s_A_privileged_instruction_was_exe_00435d34;
        goto LAB_00424de8;
      }
      if (uVar5 == 0xc00000fd) {
        pcVar6 = s_A_stack_overflow_was_encountered_00435df4;
        goto LAB_00424de8;
      }
    }
  }
  crt_append_exception_text(extraout_ECX_00,s_The_program_encountered_exceptio_00435e30);
  pcVar6 = s_address_0x00000000_and_cannot_co_00435e64;
  puVar4 = extraout_ECX_03;
LAB_00424de8:
  crt_append_exception_text(puVar4,pcVar6);
  uVar5 = 0xffffffff;
  pcVar6 = local_10c;
  do {
    if (uVar5 == 0) break;
    uVar5 = uVar5 - 1;
    cVar1 = *pcVar6;
    pcVar6 = pcVar6 + 1;
  } while (cVar1 != '\0');
  WriteFile(*(HANDLE *)(DAT_0044715c + 8),local_10c,~uVar5 - 1,&local_c,(LPOVERLAPPED)0x0);
  return 1;
}

/* 00425048 | FUN_00425048 | verified
 * Install a thread SEH record and optional unhandled-exception filter.
 */
// [UHARC function map]
// Original: FUN_00425048 @ 00425048
// Responsibility: Install a thread SEH record and optional unhandled-exception filter.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28317: Stores old FS exception chain,
// registers handler 0x424e50, remembers record at thread offset +0x54; calls
// SetUnhandledExceptionFilter(0x424c64).
// [/UHARC function map]

void __fastcall crt_install_exception_handler(undefined4 param_1)

{
  undefined4 *in_EAX;
  int iVar1;
  int extraout_ECX;
  undefined4 *unaff_FS_OFFSET;
  
  iVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)(param_1);
  *(undefined4 **)(iVar1 + 0x54) = in_EAX;
  *in_EAX = *unaff_FS_OFFSET;
  in_EAX[1] = &LAB_00424e50;
  *unaff_FS_OFFSET = in_EAX;
  if (extraout_ECX != 0) {
    SetUnhandledExceptionFilter(crt_report_unhandled_exception);
  }
  return;
}

/* 00425080 | FUN_00425080 | verified
 * Restore the thread SEH chain and clear its runtime registration.
 */
// [UHARC function map]
// Original: FUN_00425080 @ 00425080
// Responsibility: Restore the thread SEH chain and clear its runtime registration.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28338: Uses saved thread-state +0x54 to
// restore FS:[0], then zeros saved pointer.
// [/UHARC function map]

void __fastcall crt_remove_exception_handler(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined4 *unaff_FS_OFFSET;
  
  iVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)(param_2);
  if (*(undefined4 **)(iVar1 + 0x54) != (undefined4 *)0x0) {
    *unaff_FS_OFFSET = **(undefined4 **)(iVar1 + 0x54);
  }
  iVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  *(undefined4 *)(iVar1 + 0x54) = 0;
  return;
}

/* 00426090 | FUN_00426090 | verified
 * Invoke a callback stored in a table entry when non-null.
 */
// [UHARC function map]
// Original: FUN_00426090 @ 00426090
// Responsibility: Invoke a callback stored in a table entry when non-null.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29409: Dereferences incoming entry;
// conditional indirect call. Callers are ordered init/fini walkers 0x42609c/0x4260ec.
// [/UHARC function map]

void crt_call_optional_hook(void)

{
  int *in_EAX;
  
  if (*in_EAX != 0) {
    (*(code *)*in_EAX)();
  }
  return;
}

/* 0042609c | FUN_0042609c | verified
 * Run pending runtime initializers in ascending priority.
 */
// [UHARC function map]
// Original: FUN_0042609c @ 0042609c
// Responsibility: Run pending runtime initializers in ascending priority.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29422: Scans six-byte records
// 0x447514..0x447550 for smallest eligible priority, invokes 0x426090 and marks state 2 until none
// remain.
// [/UHARC function map]

void crt_run_initializers(void)

{
  byte in_AL;
  char *pcVar1;
  byte bVar3;
  int iVar2;
  int extraout_EDX;
  char *pcVar4;
  
  iVar2 = (uint)in_AL << 8;
  while( true ) {
    pcVar1 = &DAT_00447514;
    pcVar4 = &DAT_00447550;
    bVar3 = (byte)((uint)iVar2 >> 8);
    do {
      if ((*pcVar1 != '\x02') && ((byte)pcVar1[1] <= bVar3)) {
        pcVar4 = pcVar1;
        bVar3 = pcVar1[1];
      }
      pcVar1 = pcVar1 + 6;
    } while (pcVar1 < &DAT_00447550);
    if (pcVar4 == &DAT_00447550) break;
    crt_call_optional_hook();
    *pcVar4 = '\x02';
    iVar2 = extraout_EDX;
  }
  return;
}

/* 004260ec | FUN_004260ec | verified
 * Run pending runtime finalizers in descending priority within bounds.
 */
// [UHARC function map]
// Original: FUN_004260ec @ 004260ec
// Responsibility: Run pending runtime finalizers in descending priority within bounds.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29454: Scans six-byte records
// 0x447550..0x447574 for largest eligible priority, invokes hook within supplied bound and marks
// entries done.
// [/UHARC function map]

void __fastcall crt_run_finalizers(undefined4 param_1,byte param_2)

{
  byte bVar1;
  byte in_AL;
  char *pcVar2;
  byte bVar3;
  uint uVar4;
  uint extraout_ECX;
  byte extraout_DH;
  char *pcVar5;
  
  uVar4 = (uint)in_AL;
  while( true ) {
    pcVar2 = &DAT_00447550;
    pcVar5 = &DAT_00447574;
    bVar3 = (byte)uVar4;
    do {
      if (*pcVar2 != '\x02') {
        bVar1 = pcVar2[1];
        uVar4 = (uint)CONCAT11(bVar1,(char)uVar4);
        if (bVar3 <= bVar1) {
          bVar3 = bVar1;
          pcVar5 = pcVar2;
        }
      }
      pcVar2 = pcVar2 + 6;
    } while (pcVar2 < &DAT_00447574);
    if (pcVar5 == &DAT_00447574) break;
    if ((byte)pcVar5[1] <= param_2) {
      crt_call_optional_hook();
      uVar4 = extraout_ECX;
      param_2 = extraout_DH;
    }
    *pcVar5 = '\x02';
  }
  return;
}

/* 0042b20c | FUN_0042b20c | verified
 * Store Win32 error and corresponding runtime error, returning failure.
 */
// [UHARC function map]
// Original: FUN_0042b20c @ 0042b20c
// Responsibility: Store Win32 error and corresponding runtime error, returning failure.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34007: Calls OS-error setter 0x424b48,
// caps table-selection range at 0x100 for errno setter 0x424b00 and returns -1. Register-only table
// lookup may be obscured by decompiler.
// [/UHARC function map]

undefined8 __fastcall crt_map_win32_error(undefined4 param_1,undefined4 param_2)

{
  undefined4 in_EAX;
  undefined4 extraout_ECX;
  uint extraout_EDX;
  uint uVar1;
  
  crt_set_os_error(param_1,in_EAX);
  uVar1 = extraout_EDX;
  if (0x100 < extraout_EDX) {
    uVar1 = 0x100;
  }
  crt_set_errno(extraout_ECX,uVar1);
  return CONCAT44(param_2,0xffffffff);
}

/* 0042b238 | FUN_0042b238 | verified
 * Read GetLastError and map it to a runtime failure.
 */
// [UHARC function map]
// Original: FUN_0042b238 @ 0042b238
// Responsibility: Read GetLastError and map it to a runtime failure.
// Module: runtime_startup
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34026: Calls GetLastError and 0x42b20c,
// returns the failure value.
// [/UHARC function map]

undefined8 __fastcall crt_fail_with_last_error(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined8 uVar1;
  
  GetLastError();
  uVar1 = crt_map_win32_error(extraout_ECX,extraout_EDX);
  return CONCAT44(param_2,(int)uVar1);
}

/* 0042c9e0 | FUN_0042c9e0 | probable
 * Allocate stack-local runtime thread data and enter application startup.
 */
// WARNING: Unable to track spacebase fully for stack
// [UHARC function map]
// Original: FUN_0042c9e0 @ 0042c9e0
// Responsibility: Allocate stack-local runtime thread data and enter application startup.
// Module: runtime_startup
// Confidence: probable
// Evidence: Reserves DAT_004473c0-sized aligned state, zeros it, stores size at +0x104, calls
// 004249ac and 0042e960.; research/ghidra/exports/uharc-unpacked-decomp.c:35367; function index
// body size 81 bytes.
// [/UHARC function map]

void crt_initialize_main_thread_and_start(void)

{
  int iVar1;
  int extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 uStack_1c;
  undefined1 local_18 [8];
  
  uStack_1c = 0x42c9f3;
  crt_run_initializers();
  iVar1 = -(DAT_004473c0 + 3U & 0xfffffffc);
  *(undefined4 *)(local_18 + iVar1 + -4) = 0x42ca10;
  crt_memset(local_18 + iVar1,0);
  *(int *)(extraout_ECX + 0x104) = DAT_004473c0;
  *(undefined4 *)(local_18 + iVar1 + -4) = 0x42ca25;
  crt_initialize_executable(extraout_ECX,extraout_ECX);
  *(undefined4 *)(local_18 + iVar1 + -4) = 0x42ca2a;
  crt_invoke_main_and_exit(extraout_ECX_00);
  return;
}

/* 0042e960 | FUN_0042e960 | verified
 * Prepare startup stack area, invoke application main, and exit.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0042e960 @ 0042e960
// Responsibility: Prepare startup stack area, invoke application main, and exit.
// Module: runtime_startup
// Confidence: verified
// Evidence: Uses stack availability/probe helpers, calls 0040c250 then 0040c9f4.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36899; function index body size 93 bytes.
// [/UHARC function map]

void __fastcall crt_invoke_main_and_exit(undefined4 param_1)

{
  undefined4 extraout_ECX;
  uint uVar1;
  undefined4 extraout_EDX;
  undefined8 uVar2;
  undefined1 auStack_2 [2];
  
  uVar2 = crt_stack_available(param_1,DAT_0043e33c + 3U & 0xfffffffc);
  uVar1 = (uint)((ulonglong)uVar2 >> 0x20);
  if (uVar1 < (uint)uVar2) {
    crt_probe_stack_pages(uVar1);
    _DAT_0043e340 = auStack_2 + -6;
  }
  else {
    _DAT_0043e340 = (undefined1 *)0x0;
  }
  _DAT_0043e340 = _DAT_0043e340 + DAT_0043e33c;
  crt_noop_before_main_hook();
  uharc_cli_main();
  crt_exit(extraout_ECX,extraout_EDX);
  return;
}

/* 0042f820 | FUN_0042f820 | verified
 * Return remaining stack distance from the runtime stack limit.
 */
// [UHARC function map]
// Original: FUN_0042f820 @ 0042f820
// Responsibility: Return remaining stack distance from the runtime stack limit.
// Module: runtime_startup
// Confidence: verified
// Evidence: Subtracts thread-data first field (stack limit) from a current stack-local address.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37654; function index body size 15 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_stack_available(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  undefined4 uStack_4;
  
  uStack_4 = param_2;
  piVar1 = (int *)(*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  return CONCAT44(uStack_4,(int)&uStack_4 - *piVar1);
}

/* 0042f870 | FUN_0042f870 | verified
 * Touch each newly reserved stack page.
 */
// [UHARC function map]
// Original: FUN_0042f870 @ 0042f870
// Responsibility: Touch each newly reserved stack page.
// Module: runtime_startup
// Confidence: verified
// Evidence: Writes stack locations in decrements of 0x1000 until requested size is probed.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37667; function index body size 32 bytes.
// [/UHARC function map]

undefined4 crt_probe_stack_pages(int param_1)

{
  bool bVar1;
  undefined4 in_EAX;
  int iVar2;
  int iVar3;
  int aiStack_208 [128];
  
  iVar3 = -4;
  do {
    *(int *)((int)aiStack_208 + iVar3 + 0x200) = iVar3;
    iVar3 = iVar3 + -0x1000;
    iVar2 = param_1 + -0x1000;
    bVar1 = 0xfff < param_1;
    param_1 = iVar2;
  } while (iVar2 != 0 && bVar1);
  return in_EAX;
}

/* 0042f8b0 | FUN_0042f8b0 | verified
 * Execute the default empty hook immediately before the application main call.
 */
// [UHARC function map]
// Original: FUN_0042f8b0 @ 0042f8b0
// Responsibility: Execute the default empty hook immediately before the application main call.
// Module: runtime_startup
// Confidence: verified
// Evidence: Canonical PE contains RET at 0042f8b0; caller 0042e960 invokes it immediately before
// 0040c250. This descriptive hook name does not assert an original CRT source symbol.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37689; function index body size 1 bytes.
// [/UHARC function map]

void crt_noop_before_main_hook(void)

{
  return;
}
