/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0042cc74 | FUN_0042cc74 | verified
 * Allocate and initialize a runtime critical section.
 */
// [UHARC function map]
// Original: FUN_0042cc74 @ 0042cc74
// Responsibility: Allocate and initialize a runtime critical section.
// Module: runtime_threading
// Confidence: verified
// Evidence: Uses static pool of 0x40 entries then heap allocation, tracks dynamic entries, calls
// InitializeCriticalSection.; research/ghidra/exports/uharc-unpacked-decomp.c:35391; function index
// body size 163 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_allocate_critical_section(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 uVar1;
  undefined4 extraout_ECX_01;
  LPCRITICAL_SECTION lpCriticalSection;
  
  if (DAT_00489af0 < 0x40) {
    lpCriticalSection = (LPCRITICAL_SECTION)(&DAT_004894c0 + DAT_00489af0 * 0x18);
    DAT_00489af0 = DAT_00489af0 + 1;
  }
  else {
    lpCriticalSection = (LPCRITICAL_SECTION)crt_calloc(param_1,0x18);
    uVar1 = extraout_ECX;
    if (lpCriticalSection == (LPCRITICAL_SECTION)0x0) {
      crt_fatal_error(extraout_ECX,1);
      uVar1 = extraout_ECX_00;
    }
    DAT_00489af8 = crt_realloc(uVar1,(DAT_00489af4 + 1) * 4);
    if (DAT_00489af8 == (int *)0x0) {
      crt_fatal_error(extraout_ECX_01,1);
    }
    DAT_00489af8[DAT_00489af4] = (int)lpCriticalSection;
    DAT_00489af4 = DAT_00489af4 + 1;
  }
  InitializeCriticalSection(lpCriticalSection);
  return CONCAT44(param_2,lpCriticalSection);
}

/* 0042ce1c | FUN_0042ce1c | verified
 * Acquire a lazily initialized recursive runtime lock.
 */
// [UHARC function map]
// Original: FUN_0042ce1c @ 0042ce1c
// Responsibility: Acquire a lazily initialized recursive runtime lock.
// Module: runtime_threading
// Confidence: verified
// Evidence: GetCurrentThreadId, critical-section creation, EnterCriticalSection and
// owner/recursion-count fields.; research/ghidra/exports/uharc-unpacked-decomp.c:35424; function
// index body size 91 bytes.
// [/UHARC function map]

void crt_lock_recursive(void)

{
  undefined4 *in_EAX;
  DWORD DVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined8 uVar2;
  
  DVar1 = GetCurrentThreadId();
  if (DVar1 != in_EAX[2]) {
    if (in_EAX[1] == 0) {
      crt_lock_recursive();
      if (in_EAX[1] == 0) {
        uVar2 = crt_allocate_critical_section(extraout_ECX,extraout_EDX);
        in_EAX[1] = 1;
        *in_EAX = (int)uVar2;
      }
      crt_unlock_recursive();
    }
    EnterCriticalSection((LPCRITICAL_SECTION)*in_EAX);
    in_EAX[2] = DVar1;
  }
  in_EAX[3] = in_EAX[3] + 1;
  return;
}

/* 0042ce80 | FUN_0042ce80 | verified
 * Release a recursive runtime lock and validate thread ownership.
 */
// [UHARC function map]
// Original: FUN_0042ce80 @ 0042ce80
// Responsibility: Release a recursive runtime lock and validate thread ownership.
// Module: runtime_threading
// Confidence: verified
// Evidence: Checks owner against GetCurrentThreadId, decrements recursion count, calls
// LeaveCriticalSection when zero.; research/ghidra/exports/uharc-unpacked-decomp.c:35453; function
// index body size 68 bytes.
// [/UHARC function map]

void crt_unlock_recursive(void)

{
  int iVar1;
  undefined4 *in_EAX;
  DWORD DVar2;
  undefined4 extraout_ECX;
  
  DVar2 = GetCurrentThreadId();
  if (in_EAX[3] != 0) {
    if (DVar2 != in_EAX[2]) {
      crt_fatal_error(extraout_ECX,1);
    }
    iVar1 = in_EAX[3];
    in_EAX[3] = iVar1 + -1;
    if (iVar1 + -1 == 0) {
      in_EAX[2] = 0;
      LeaveCriticalSection((LPCRITICAL_SECTION)*in_EAX);
    }
  }
  return;
}

/* 0042cf08 | FUN_0042cf08 | verified
 * Allocate and initialize per-thread runtime state if none is supplied.
 */
// [UHARC function map]
// Original: FUN_0042cf08 @ 0042cf08
// Responsibility: Allocate and initialize per-thread runtime state if none is supplied.
// Module: runtime_threading
// Confidence: verified
// Evidence: Allocates DAT_004473c0 bytes with zeroing allocator, sets ownership flag +0x52 and size
// +0x104, calls 0042ef80.; research/ghidra/exports/uharc-unpacked-decomp.c:35478; function index
// body size 58 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_allocate_thread_data(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int in_EAX;
  int iVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  
  if (in_EAX == 0) {
    iVar2 = crt_calloc(param_1,DAT_004473c0);
    uVar1 = DAT_004473c0;
    param_1 = extraout_ECX;
    if (iVar2 != 0) {
      *(undefined1 *)(iVar2 + 0x52) = 1;
      *(undefined4 *)(iVar2 + 0x104) = uVar1;
    }
  }
  crt_initialize_thread_data_fields(param_1);
  return CONCAT44(param_2,extraout_EDX);
}

/* 0042cf70 | FUN_0042cf70 | verified
 * Allocate the runtime TLS slot with a legacy Windows compatibility check.
 */
// [UHARC function map]
// Original: FUN_0042cf70 @ 0042cf70
// Responsibility: Allocate the runtime TLS slot with a legacy Windows compatibility check.
// Module: runtime_threading
// Confidence: verified
// Evidence: TlsAlloc guarded by DAT_0043e2bc==-1; skips indices below 3 for selected old OS
// versions.; research/ghidra/exports/uharc-unpacked-decomp.c:35502; function index body size 94
// bytes.
// [/UHARC function map]

undefined8 __fastcall crt_allocate_tls_index(undefined4 param_1,undefined4 param_2)

{
  if (DAT_0043e2bc == 0xffffffff) {
    DAT_0043e2bc = TlsAlloc();
    if ((0x7fff < DAT_0043e35d) && (DAT_0043e35b < 4)) {
      while ((DAT_0043e2bc != 0xffffffff && (DAT_0043e2bc < 3))) {
        DAT_0043e2bc = TlsAlloc();
      }
    }
  }
  return CONCAT44(param_2,(uint)(DAT_0043e2bc != 0xffffffff));
}

/* 0042cfd0 | FUN_0042cfd0 | verified
 * Register and attach a runtime thread-data block to TLS.
 */
// [UHARC function map]
// Original: FUN_0042cfd0 @ 0042cfd0
// Responsibility: Register and attach a runtime thread-data block to TLS.
// Module: runtime_threading
// Confidence: verified
// Evidence: Calls 0042cf08 and 0042ee74 then TlsSetValue; frees failed allocation and returns
// success flag.; research/ghidra/exports/uharc-unpacked-decomp.c:35518; function index body size 83
// bytes.
// [/UHARC function map]

longlong __fastcall crt_attach_thread_data(undefined4 param_1,uint param_2)

{
  LPVOID lpTlsValue;
  int iVar1;
  undefined4 uVar2;
  undefined4 extraout_ECX;
  undefined8 uVar3;
  
  if (DAT_0043e2bc == 0xffffffff) {
    return (ulonglong)param_2 << 0x20;
  }
  uVar3 = crt_allocate_thread_data(param_1,param_2);
  lpTlsValue = (LPVOID)uVar3;
  uVar2 = 0;
  if (lpTlsValue != (LPVOID)0x0) {
    iVar1 = crt_register_thread_data(extraout_ECX,(int)lpTlsValue);
    if (iVar1 == 0) {
      crt_free();
      return (ulonglong)param_2 << 0x20;
    }
    TlsSetValue(DAT_0043e2bc,lpTlsValue);
    uVar2 = 1;
  }
  return CONCAT44(param_2,uVar2);
}

/* 0042d024 | FUN_0042d024 | verified
 * Remove current thread runtime data from TLS and optionally close its handle.
 */
// [UHARC function map]
// Original: FUN_0042d024 @ 0042d024
// Responsibility: Remove current thread runtime data from TLS and optionally close its handle.
// Module: runtime_threading
// Confidence: verified
// Evidence: TlsGetValue, unregister 0042eed8, TlsSetValue(NULL), CloseHandle of thread-data field
// +0xf2 when requested.; research/ghidra/exports/uharc-unpacked-decomp.c:35547; function index body
// size 85 bytes.
// [/UHARC function map]

void crt_detach_thread_data(void)

{
  HANDLE hObject;
  int in_EAX;
  LPVOID pvVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  
  if (DAT_0043e2bc != 0xffffffff) {
    pvVar1 = TlsGetValue(DAT_0043e2bc);
    if (pvVar1 != (LPVOID)0x0) {
      hObject = *(HANDLE *)((int)pvVar1 + 0xf2);
      crt_unregister_thread_data(extraout_ECX,extraout_EDX);
      TlsSetValue(DAT_0043e2bc,(LPVOID)0x0);
      if ((hObject != (HANDLE)0x0) && (in_EAX != 0)) {
        CloseHandle(hObject);
      }
    }
  }
  return;
}

/* 0042d0ac | FUN_0042d0ac | verified
 * Install thread-safe runtime lock callbacks and attach initial thread TLS.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0042d0ac @ 0042d0ac
// Responsibility: Install thread-safe runtime lock callbacks and attach initial thread TLS.
// Module: runtime_threading
// Confidence: verified
// Evidence: Assigns runtime mutex function-pointer table, allocates lock, registers DAT_0043e2c0,
// sets TLS and thread-data getter.; research/ghidra/exports/uharc-unpacked-decomp.c:35574; function
// index body size 272 bytes.
// [/UHARC function map]

void crt_enable_thread_safe_runtime(void)

{
  undefined8 uVar1;
  
  uVar1 = _DAT_00489ac0;
  if (PTR_crt_get_runtime_state_handle_0043e2c4 != &DAT_0042cec4) {
    PTR_crt_noop_thread_hook_0043e2c8 = &DAT_0042cdbc;
    PTR_crt_noop_thread_hook_0043e2cc = &DAT_0042cdcc;
    PTR_crt_noop_thread_hook_0043e2d0 = &DAT_0042cda4;
    PTR_crt_noop_thread_hook_0043e2d4 = &DAT_0042cdb0;
    PTR_crt_noop_thread_hook_0043e2e8 = &DAT_0042ce04;
    PTR_crt_noop_thread_hook_0043e2ec = &DAT_0042ce0c;
    PTR_LAB_004471c4 = crt_lock_recursive;
    PTR_LAB_004471c8 = crt_unlock_recursive;
    PTR_LAB_004471cc = &DAT_0042cda0;
    PTR_crt_noop_thread_hook_0043e2d8 = &DAT_0042cddc;
    PTR_crt_noop_thread_hook_0043e2dc = &DAT_0042cdf0;
    PTR_crt_noop_thread_hook_0043e2e0 = &DAT_0042cde4;
    PTR_crt_noop_thread_hook_0043e2e4 = &DAT_0042cdf8;
    _DAT_00489ac0 = crt_allocate_critical_section(&DAT_0042cda0,1);
    PTR_crt_noop_thread_hook_0043e2f0 = &DAT_0042ce14;
    PTR_crt_noop_thread_hook_0043e2f4 = &DAT_0042ce78;
    PTR_crt_noop_thread_hook_0043e2f8 = &LAB_0042d07c;
    crt_register_thread_data(&DAT_0042ce78,(int)DAT_0043e2c0);
    TlsSetValue(DAT_0043e2bc,DAT_0043e2c0);
    PTR_crt_get_runtime_state_handle_0043e2c4 = &DAT_0042cec4;
    uVar1 = _DAT_00489ac0;
  }
  _DAT_00489ac4 = (undefined4)((ulonglong)uVar1 >> 0x20);
  _DAT_00489ac0 = (undefined4)uVar1;
  return;
}

/* 0042d310 | FUN_0042d310 | verified
 * Compute stack limits for current thread using VirtualQuery.
 */
// [UHARC function map]
// Original: FUN_0042d310 @ 0042d310
// Responsibility: Compute stack limits for current thread using VirtualQuery.
// Module: runtime_threading
// Confidence: verified
// Evidence: Queries a local stack address and derives limits from AllocationBase, BaseAddress,
// RegionSize and OS version.; research/ghidra/exports/uharc-unpacked-decomp.c:35673; function index
// body size 103 bytes.
// [/UHARC function map]

void __fastcall crt_get_thread_stack_bounds(undefined4 param_1,int *param_2)

{
  int *in_EAX;
  int iVar1;
  _MEMORY_BASIC_INFORMATION local_2c;
  undefined1 local_10 [4];
  
  VirtualQuery(local_10,&local_2c,0x1c);
  if (DAT_0043e35d < 0x8000) {
    iVar1 = (int)local_2c.AllocationBase + 0x3000;
  }
  else if ((DAT_0043e35d < 0x8000) || (3 < DAT_0043e35b)) {
    iVar1 = (int)local_2c.AllocationBase + 0x13000;
  }
  else {
    iVar1 = (int)local_2c.AllocationBase + 0x12000;
  }
  if (in_EAX != (int *)0x0) {
    *in_EAX = iVar1;
  }
  if (param_2 != (int *)0x0) {
    *param_2 = (int)local_2c.BaseAddress + local_2c.RegionSize;
  }
  return;
}

/* 0042ee74 | FUN_0042ee74 | verified
 * Insert a thread-data ownership record into the runtime registry.
 */
// [UHARC function map]
// Original: FUN_0042ee74 @ 0042ee74
// Responsibility: Insert a thread-data ownership record into the runtime registry.
// Module: runtime_threading
// Confidence: verified
// Evidence: Allocates 0x10-byte record, stores thread identity/data pointer and ownership flag,
// links into DAT_00489c40 under lock.; research/ghidra/exports/uharc-unpacked-decomp.c:37182;
// function index body size 97 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_register_thread_data(undefined4 param_1,int param_2)

{
  undefined4 in_EAX;
  int iVar1;
  undefined4 extraout_ECX;
  undefined4 *puVar2;
  undefined8 uVar3;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2e8)();
  iVar1 = crt_calloc(1,0x10);
  if (iVar1 != 0) {
    uVar3 = crt_invoke_thread_registration_hook();
    puVar2 = (undefined4 *)((ulonglong)uVar3 >> 0x20);
    if ((int)uVar3 == 0) {
      puVar2[2] = param_2;
      puVar2[1] = in_EAX;
      puVar2[3] = (uint)*(byte *)(param_2 + 0x52);
      *puVar2 = DAT_00489c40;
      DAT_00489c40 = puVar2;
    }
    else {
      crt_free();
    }
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2ec)();
  return extraout_ECX;
}

/* 0042eed8 | FUN_0042eed8 | verified
 * Remove a thread's registry record and free owned thread state.
 */
// [UHARC function map]
// Original: FUN_0042eed8 @ 0042eed8
// Responsibility: Remove a thread's registry record and free owned thread state.
// Module: runtime_threading
// Confidence: verified
// Evidence: Searches DAT_00489c40 by key, conditionally frees data using ownership field, unlinks
// and frees node.; research/ghidra/exports/uharc-unpacked-decomp.c:37213; function index body size
// 76 bytes.
// [/UHARC function map]

void __fastcall crt_unregister_thread_data(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  undefined4 *extraout_ECX;
  undefined4 *puVar1;
  undefined4 *extraout_EDX;
  undefined4 *puVar2;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2e8)(param_2,param_1);
  puVar1 = &DAT_00489c40;
  puVar2 = DAT_00489c40;
  do {
    if (puVar2 == (undefined4 *)0x0) {
LAB_0042ef1a:
      (*(code *)PTR_crt_noop_thread_hook_0043e2ec)();
      return;
    }
    if (in_EAX == puVar2[1]) {
      if (puVar2[3] != 0) {
        crt_free();
        puVar1 = extraout_ECX;
        puVar2 = extraout_EDX;
      }
      *puVar1 = *puVar2;
      crt_free();
      goto LAB_0042ef1a;
    }
    puVar1 = puVar2;
    puVar2 = (undefined4 *)*puVar2;
  } while( true );
}

/* 0042ef80 | FUN_0042ef80 | verified
 * Initialize thread defaults, stack bound, and current thread ID.
 */
// [UHARC function map]
// Original: FUN_0042ef80 @ 0042ef80
// Responsibility: Initialize thread defaults, stack bound, and current thread ID.
// Module: runtime_threading
// Confidence: verified
// Evidence: Sets field +0xc=1, calls 0042d310, stores GetCurrentThreadId at +0xee.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37248; function index body size 40 bytes.
// [/UHARC function map]

void __fastcall crt_initialize_thread_data_fields(undefined4 param_1)

{
  int in_EAX;
  DWORD DVar1;
  
  if (in_EAX != 0) {
    *(undefined4 *)(in_EAX + 0xc) = 1;
    crt_get_thread_stack_bounds(param_1,(int *)0x0);
    DVar1 = GetCurrentThreadId();
    *(DWORD *)(in_EAX + 0xee) = DVar1;
  }
  return;
}

/* 00430630 | FUN_00430630 | probable
 * Default runtime thread hook returning zero.
 */
// [UHARC function map]
// Original: FUN_00430630 @ 00430630
// Responsibility: Default runtime thread hook returning zero.
// Module: runtime_threading
// Confidence: probable
// Evidence: Body returns zero; adjacent 0043063c/00430644 dispatch runtime thread hooks, but exact
// source-level symbol is not established.; research/ghidra/exports/uharc-unpacked-decomp.c:38788;
// function index body size 3 bytes.
// [/UHARC function map]

undefined4 crt_default_thread_hook_result(void)

{
  return 0;
}

/* 0043063c | FUN_0043063c | probable
 * Invoke the configured thread-completion hook.
 */
// [UHARC function map]
// Original: FUN_0043063c @ 0043063c
// Responsibility: Invoke the configured thread-completion hook.
// Module: runtime_threading
// Confidence: probable
// Evidence: Indirect call PTR_FUN_0044747c; invoked after worker function in 004316a0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:38796; function index body size 7 bytes.
// [/UHARC function map]

void crt_invoke_thread_end_hook(void)

{
  (*(code *)PTR_crt_endthread_0044747c)();
  return;
}

/* 00430644 | FUN_00430644 | probable
 * Invoke the configured thread-registration hook.
 */
// [UHARC function map]
// Original: FUN_00430644 @ 00430644
// Responsibility: Invoke the configured thread-registration hook.
// Module: runtime_threading
// Confidence: probable
// Evidence: Indirect call PTR_FUN_00447480; 0042ee74 uses its result before linking a thread-data
// record.; research/ghidra/exports/uharc-unpacked-decomp.c:38805; function index body size 7 bytes.
// [/UHARC function map]

void crt_invoke_thread_registration_hook(void)

{
  (*(code *)PTR_crt_default_thread_hook_result_00447480)();
  return;
}

/* 004316a0 | FUN_004316a0 | verified
 * Bootstrap a C-runtime worker thread and invoke its user function.
 */
// WARNING: Unable to track spacebase fully for stack
// [UHARC function map]
// Original: FUN_004316a0 @ 004316a0
// Responsibility: Bootstrap a C-runtime worker thread and invoke its user function.
// Module: runtime_threading
// Confidence: verified
// Evidence: Creates/attaches thread data, signals startup event, waits/closes synchronization
// handle, invokes function pointer and thread-end hook.;
// research/ghidra/exports/uharc-unpacked-decomp.c:39656; function index body size 168 bytes.
// [/UHARC function map]

void __cdecl crt_thread_entry(undefined4 *param_1)

{
  HANDLE hHandle;
  int iVar1;
  int extraout_ECX;
  undefined4 extraout_ECX_00;
  uint extraout_EDX;
  longlong lVar2;
  undefined1 local_28 [4];
  code *apcStack_24 [2];
  
  apcStack_24[1] = (code *)*param_1;
  if (DAT_00483970 == 0) {
    iVar1 = -(DAT_004473c0 + 3U & 0xfffffffc);
    *(undefined4 *)(local_28 + iVar1 + -4) = 0x4316de;
    crt_memset(local_28 + iVar1,0);
    *(int *)(extraout_ECX + 0x104) = DAT_004473c0;
    *(undefined4 *)(local_28 + iVar1 + -4) = 0x4316f0;
    lVar2 = crt_attach_thread_data(extraout_ECX,extraout_EDX);
    if ((int)lVar2 == 0) {
      return;
    }
  }
  hHandle = (HANDLE)param_1[4];
  iVar1 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
  param_1[5] = iVar1 + 0xf2;
  SetEvent((HANDLE)param_1[3]);
  crt_install_exception_handler(extraout_ECX_00);
  (*(code *)PTR_crt_noop_thread_hook_0043e2fc)();
  WaitForSingleObject(hHandle,0xffffffff);
  CloseHandle(hHandle);
  (*apcStack_24[1])();
  crt_invoke_thread_end_hook();
  return;
}

/* 004318d8 | FUN_004318d8 | verified
 * Run thread cleanup hooks, detach runtime TLS state, and terminate the thread.
 */
// [UHARC function map]
// Original: FUN_004318d8 @ 004318d8
// Responsibility: Run thread cleanup hooks, detach runtime TLS state, and terminate the thread.
// Module: runtime_threading
// Confidence: verified
// Evidence: Invokes PTR_FUN_0043e300 and 00425080, optional 0042d024 cleanup, then ExitThread(0).;
// research/ghidra/exports/uharc-unpacked-decomp.c:39695; function index body size 44 bytes.
// [/UHARC function map]

void __fastcall crt_endthread(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e300)(param_2,param_1);
  crt_remove_exception_handler(extraout_ECX,extraout_EDX);
  if (DAT_00483970 == 0) {
    crt_detach_thread_data();
  }
                    // WARNING: Subroutine does not return
  ExitThread(0);
}
