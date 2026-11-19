/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040c320 | FUN_0040c320 | verified
 * Report whether a usable console key event is pending.
 */
// [UHARC function map]
// Original: FUN_0040c320 @ 0040c320
// Responsibility: Report whether a usable console key event is pending.
// Module: runtime_console
// Confidence: verified
// Evidence: PeekConsoleInputA loop discards non-key events using 00424a50; supports redirected
// runtime callback.; research/ghidra/exports/uharc-unpacked-decomp.c:10344; function index body
// size 134 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_kbhit(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  HANDLE hConsoleInput;
  int iVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  _INPUT_RECORD _Stack_24;
  DWORD DStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  uStack_c = param_2;
  uStack_8 = param_1;
  if (DAT_0043e2a8 == (code *)0x0) {
    (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
    hConsoleInput = (HANDLE)crt_get_console_input_handle(extraout_ECX,extraout_EDX);
    while( true ) {
      PeekConsoleInputA(hConsoleInput,&_Stack_24,1,&DStack_10);
      if (DStack_10 == 0) break;
      iVar2 = crt_is_console_keydown_without_modifier();
      if (iVar2 != 0) break;
      ReadConsoleInputA(hConsoleInput,&_Stack_24,1,&DStack_10);
    }
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    uVar1 = (uint)(DStack_10 != 0);
  }
  else {
    (*DAT_0043e278)();
    uVar1 = (*DAT_0043e2a8)();
  }
  return CONCAT44(uStack_c,uVar1);
}

/* 0040c3b0 | FUN_0040c3b0 | verified
 * Read and expand console key events including repeats and extended scan codes.
 */
// [UHARC function map]
// Original: FUN_0040c3b0 @ 0040c3b0
// Responsibility: Read and expand console key events including repeats and extended scan codes.
// Module: runtime_console
// Confidence: verified
// Evidence: ReadConsoleInputA, wRepeatCount, wVirtualScanCode and cached DAT_00437094 state.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10381; function index body size 260 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_read_console_key_event(undefined4 param_1,undefined4 param_2)

{
  HANDLE in_EAX;
  BOOL BVar1;
  int iVar2;
  uint uVar3;
  _INPUT_RECORD local_30;
  DWORD local_1c;
  
  if (DAT_00437094 != 0) {
    if (DAT_00437094 < 2) {
      DAT_00449058 = DAT_00449058 + -1;
      if (DAT_00449054 == 0) {
        DAT_00437094 = 2;
      }
      else if (DAT_00449058 == 0) {
        DAT_00437094 = 0;
      }
      uVar3 = DAT_00449054;
      goto LAB_0040c49e;
    }
    if (DAT_00437094 == 2) {
      DAT_00437094 = (uint)(DAT_00449058 != 0);
      uVar3 = DAT_00449050;
      goto LAB_0040c49e;
    }
  }
  do {
    BVar1 = ReadConsoleInputA(in_EAX,&local_30,1,&local_1c);
    if (BVar1 == 0) {
      uVar3 = 0xffffffff;
      goto LAB_0040c49e;
    }
    iVar2 = crt_is_console_keydown_without_modifier();
  } while (iVar2 == 0);
  DAT_00449058 = local_30.Event.KeyEvent.wRepeatCount - 1;
  DAT_00449054 = (uint)(byte)local_30.Event.MouseEvent.dwControlKeyState._2_1_;
  if (((local_30.Event.KeyEvent.dwControlKeyState._1_1_ & 1) == 0) && (DAT_00449054 != 0)) {
    if (DAT_00449058 != 0) {
      DAT_00437094 = 1;
    }
  }
  else {
    DAT_00449054 = 0;
    DAT_00449050 = (uint)local_30.Event.KeyEvent.wVirtualScanCode;
    DAT_00437094 = 2;
  }
  uVar3 = DAT_00449054;
LAB_0040c49e:
  return CONCAT44(param_2,uVar3);
}

/* 0040c4b4 | FUN_0040c4b4 | verified
 * Read one console character without echo.
 */
// [UHARC function map]
// Original: FUN_0040c4b4 @ 0040c4b4
// Responsibility: Read one console character without echo.
// Module: runtime_console
// Confidence: verified
// Evidence: Saves console mode, sets mode zero, calls 0040c3b0, restores console mode; consumes
// cached unget character.; research/ghidra/exports/uharc-unpacked-decomp.c:10436; function index
// body size 124 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_getch(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  HANDLE hConsoleHandle;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined8 uVar2;
  DWORD DStack_14;
  
  iVar1 = DAT_0043e344;
  if (DAT_0043e344 == 0) {
    if (DAT_0043e2ac == (code *)0x0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
      hConsoleHandle = (HANDLE)crt_get_console_input_handle(extraout_ECX,extraout_EDX);
      GetConsoleMode(hConsoleHandle,&DStack_14);
      SetConsoleMode(hConsoleHandle,0);
      uVar2 = crt_read_console_key_event(extraout_ECX_00,extraout_EDX_00);
      iVar1 = (int)uVar2;
      SetConsoleMode(hConsoleHandle,DStack_14);
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    }
    else {
      (*DAT_0043e278)();
      iVar1 = (*DAT_0043e2ac)();
    }
  }
  else {
    DAT_0043e344 = 0;
  }
  return CONCAT44(param_2,iVar1);
}

/* 0040c92c | FUN_0040c92c | probable
 * Format output through the console-character callback.
 */
// [UHARC function map]
// Original: FUN_0040c92c @ 0040c92c
// Responsibility: Format output through the console-character callback.
// Module: runtime_console
// Confidence: probable
// Evidence: Calls 00425120 formatter with LAB_0040c900 callback; cdecl format-string entry.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10762; function index body size 38 bytes.
// [/UHARC function map]

void __cdecl crt_cprintf(byte *param_1)

{
  crt_format_to_callback(&LAB_0040c900,param_1);
  return;
}

/* 0042dbb0 | FUN_0042dbb0 | verified
 * Read one console character and echo newly read input.
 */
// [UHARC function map]
// Original: FUN_0042dbb0 @ 0042dbb0
// Responsibility: Read one console character and echo newly read input.
// Module: runtime_console
// Confidence: verified
// Evidence: Calls 0040c4b4 getch then 004250b0 output unless EOF or consuming cached unget
// character.; research/ghidra/exports/uharc-unpacked-decomp.c:36175; function index body size 34
// bytes.
// [/UHARC function map]

undefined8 __fastcall crt_getche(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined4 extraout_ECX;
  int extraout_EDX;
  undefined8 uVar3;
  
  iVar1 = DAT_0043e344;
  uVar3 = crt_getch(param_1,param_2);
  iVar2 = (int)uVar3;
  if ((iVar2 != -1) && (iVar1 == 0)) {
    crt_console_put_character(extraout_ECX,iVar2);
    iVar2 = extraout_EDX;
  }
  return CONCAT44(param_2,iVar2);
}
