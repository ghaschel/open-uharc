/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040cb80 | FUN_0040cb80 | verified
 * Close a registered FILE stream.
 */
// [UHARC function map]
// Original: FUN_0040cb80 @ 0040cb80
// Responsibility: Close a registered FILE stream.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Searches linked stream list DAT_00449070 then calls 0040cbc4 with close-handle flag 1.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10895; function index body size 67 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_fclose(undefined4 param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  int in_EAX;
  undefined4 uVar2;
  undefined4 extraout_ECX;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d0)();
  puVar1 = DAT_00449070;
  while( true ) {
    if (puVar1 == (undefined4 *)0x0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
      return CONCAT44(param_2,0xffffffff);
    }
    if (in_EAX == puVar1[1]) break;
    puVar1 = (undefined4 *)*puVar1;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
  uVar2 = crt_close_stream_and_release_slot(extraout_ECX,1);
  return CONCAT44(param_2,uVar2);
}

/* 0040cbc4 | FUN_0040cbc4 | verified
 * Close stream internals and release the runtime stream record.
 */
// [UHARC function map]
// Original: FUN_0040cbc4 @ 0040cbc4
// Responsibility: Close stream internals and release the runtime stream record.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Calls 0040cbdc then 004263e4 stream-record release.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10920; function index body size 21 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_close_stream_and_release_slot(undefined4 param_1,int param_2)

{
  uint uVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  
  uVar1 = crt_close_stream_internal(param_1,param_2);
  crt_recycle_stream(extraout_ECX,uVar1);
  return extraout_EDX;
}

/* 0040cbdc | FUN_0040cbdc | verified
 * Flush/close a stream handle and release its owned buffer and temporary state.
 */
// [UHARC function map]
// Original: FUN_0040cbdc @ 0040cbdc
// Responsibility: Flush/close a stream handle and release its owned buffer and temporary state.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Checks FILE flags, calls flush/seek/close helpers, frees owned buffers and removes
// temporary-file state.; research/ghidra/exports/uharc-unpacked-decomp.c:10934; function index body
// size 150 bytes.
// [/UHARC function map]

uint __fastcall crt_close_stream_internal(undefined4 param_1,int param_2)

{
  int in_EAX;
  uint uVar1;
  undefined4 extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int iVar2;
  undefined4 extraout_EDX;
  undefined4 uVar3;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined8 uVar4;
  
  if (*(int *)(in_EAX + 0xc) == 0) {
    uVar1 = 0xffffffff;
  }
  else {
    uVar1 = 0;
    if ((*(byte *)(in_EAX + 0xd) & 0x10) != 0) {
      uVar4 = crt_flush_stream(in_EAX,param_2);
      uVar1 = (uint)uVar4;
    }
    (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
    uVar4 = crt_ftell(extraout_ECX,extraout_EDX);
    uVar3 = (undefined4)((ulonglong)uVar4 >> 0x20);
    iVar2 = extraout_ECX_00;
    if ((uint)uVar4 != 0xffffffff) {
      crt_seek_descriptor(extraout_ECX_00,(uint)uVar4);
      iVar2 = extraout_ECX_01;
      uVar3 = extraout_EDX_00;
    }
    if (param_2 != 0) {
      uVar4 = crt_close_descriptor(iVar2,uVar3);
      uVar3 = (undefined4)((ulonglong)uVar4 >> 0x20);
      uVar1 = uVar1 | (uint)uVar4;
      iVar2 = extraout_ECX_02;
    }
    if ((*(byte *)(iVar2 + 0xc) & 8) != 0) {
      crt_free();
      *(undefined4 *)(*(int *)(extraout_ECX_03 + 8) + 8) = 0;
      iVar2 = extraout_ECX_03;
      uVar3 = extraout_EDX_01;
    }
    if ((*(byte *)(iVar2 + 0xd) & 8) != 0) {
      crt_delete_generated_temp_file(iVar2,uVar3);
    }
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  }
  return uVar1;
}

/* 0040cc90 | FUN_0040cc90 | verified
 * Flush a stream buffer or all streams.
 */
// [UHARC function map]
// Original: FUN_0040cc90 @ 0040cc90
// Responsibility: Flush a stream buffer or all streams.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Null stream calls 004268f0; write buffer uses 0042b630, read buffer adjusts seek,
// optional FlushFileBuffers via 0042d640.; research/ghidra/exports/uharc-unpacked-decomp.c:11010;
// function index body size 16 bytes.
// [/UHARC function map]

ulonglong __fastcall crt_fflush(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int in_EAX;
  DWORD DVar2;
  DWORD DVar3;
  undefined4 *extraout_ECX;
  undefined4 *extraout_ECX_00;
  undefined4 *extraout_ECX_01;
  undefined4 *puVar4;
  undefined4 *extraout_ECX_02;
  DWORD extraout_EDX;
  DWORD extraout_EDX_00;
  DWORD extraout_EDX_01;
  int iVar5;
  int iVar6;
  LPCVOID pvVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  
  if (in_EAX == 0) {
    uVar8 = crt_flush_all_streams(param_1,param_2);
    return uVar8 & 0xffffffff00000000;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  iVar5 = 0;
  puVar4 = extraout_ECX;
  DVar2 = extraout_EDX;
  if ((*(byte *)((int)extraout_ECX + 0xd) & 0x10) == 0) {
    if ((*(int *)(extraout_ECX[2] + 8) != 0) &&
       (*(byte *)(extraout_ECX + 3) = *(byte *)(extraout_ECX + 3) & 0xef,
       (*(byte *)((int)extraout_ECX + 0xd) & 0x20) == 0)) {
      DVar3 = 0;
      if (extraout_ECX[1] != 0) {
        DVar3 = crt_seek_descriptor(extraout_ECX,-extraout_ECX[1]);
        puVar4 = extraout_ECX_02;
        DVar2 = extraout_EDX_01;
      }
      if (DVar3 == 0xffffffff) {
        *(byte *)(puVar4 + 3) = *(byte *)(puVar4 + 3) | 0x20;
        iVar5 = -1;
      }
    }
  }
  else {
    *(byte *)((int)extraout_ECX + 0xd) = *(byte *)((int)extraout_ECX + 0xd) & 0xef;
    if (((*(byte *)(extraout_ECX + 3) & 2) != 0) &&
       (pvVar7 = *(LPCVOID *)(extraout_ECX[2] + 8), pvVar7 != (LPCVOID)0x0)) {
      iVar6 = extraout_ECX[1];
      while ((iVar6 != 0 && (iVar5 == 0))) {
        DVar2 = crt_write_descriptor(puVar4,pvVar7);
        puVar4 = extraout_ECX_00;
        if (DVar2 == 0xffffffff) {
          *(byte *)(extraout_ECX_00 + 3) = *(byte *)(extraout_ECX_00 + 3) | 0x20;
          iVar5 = -1;
        }
        else if (DVar2 == 0) {
          crt_set_errno(extraout_ECX_00,0);
          iVar5 = -1;
          *(byte *)(extraout_ECX_01 + 3) = *(byte *)(extraout_ECX_01 + 3) | 0x20;
          puVar4 = extraout_ECX_01;
          DVar2 = extraout_EDX_00;
        }
        pvVar7 = (LPCVOID)((int)pvVar7 + DVar2);
        iVar6 = iVar6 - DVar2;
      }
    }
  }
  uVar1 = *(undefined4 *)(puVar4[2] + 8);
  puVar4[1] = 0;
  *puVar4 = uVar1;
  if (((iVar5 == 0) && ((*(byte *)(puVar4[2] + 0x10) & 1) != 0)) &&
     (uVar9 = crt_commit(puVar4,DVar2), (int)uVar9 == -1)) {
    iVar5 = -1;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  return CONCAT44(param_2,iVar5);
}

/* 0040da70 | FUN_0040da70 | verified
 * Translate fopen mode text to internal stream flags.
 */
// [UHARC function map]
// Original: FUN_0040da70 @ 0040da70
// Responsibility: Translate fopen mode text to internal stream flags.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Recognizes r/w/a, +, b/t, c/n and default binary mode DAT_00437314.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12187; function index body size 314 bytes.
// [/UHARC function map]

uint __fastcall crt_parse_fopen_mode(undefined4 param_1,byte *param_2)

{
  byte bVar1;
  bool bVar2;
  bool bVar3;
  bool bVar4;
  bool bVar5;
  byte *in_EAX;
  uint uVar6;
  
  bVar2 = true;
  bVar4 = false;
  bVar5 = false;
  bVar3 = false;
  if (param_2 != (byte *)0x0) {
    if (DAT_0043efa0 == 1) {
      param_2[0] = 1;
      param_2[1] = 0;
      param_2[2] = 0;
      param_2[3] = 0;
    }
    else {
      param_2[0] = 0;
      param_2[1] = 0;
      param_2[2] = 0;
      param_2[3] = 0;
    }
  }
  bVar1 = *in_EAX;
  if (bVar1 < 0x72) {
    if (bVar1 != 0x61) {
LAB_0040dabf:
      crt_set_errno(in_EAX,1);
      return 0;
    }
    uVar6 = 0x82;
  }
  else if (bVar1 < 0x73) {
    uVar6 = 1;
  }
  else {
    if (bVar1 != 0x77) goto LAB_0040dabf;
    uVar6 = 2;
  }
  bVar1 = in_EAX[1];
  while ((bVar1 != 0 && (bVar2))) {
    bVar1 = in_EAX[1];
    if (bVar1 < 99) {
      if (0x2a < bVar1) {
        if (bVar1 < 0x2c) {
          if (bVar3) {
            bVar2 = false;
          }
          else {
            uVar6 = uVar6 | 3;
            bVar3 = true;
          }
        }
        else if (bVar1 == 0x62) {
          if (bVar4) {
            bVar2 = false;
          }
          else {
            bVar4 = true;
            uVar6 = uVar6 | 0x40;
          }
        }
      }
    }
    else if (bVar1 < 100) {
      if (bVar5) {
        bVar2 = false;
      }
      else {
        bVar5 = true;
        *param_2 = *param_2 | 1;
      }
    }
    else if (0x6d < bVar1) {
      if (bVar1 < 0x6f) {
        if (bVar5) {
          bVar2 = false;
        }
        else {
          bVar5 = true;
          *param_2 = *param_2 & 0xfe;
        }
      }
      else if (bVar1 == 0x74) {
        if (bVar4) {
          bVar2 = false;
        }
        else {
          bVar4 = true;
        }
      }
    }
    bVar1 = in_EAX[2];
    in_EAX = in_EAX + 1;
  }
  if ((!bVar4) && (DAT_00437314 == 0x200)) {
    uVar6 = uVar6 | 0x40;
  }
  return uVar6;
}

/* 0040dbac | FUN_0040dbac | verified
 * Open a file handle and initialize its FILE stream state.
 */
// [UHARC function map]
// Original: FUN_0040dbac @ 0040dbac
// Responsibility: Open a file handle and initialize its FILE stream state.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Translates mode flags, calls 0042ac04 open backend, stores descriptor at +0x10 and
// buffer metadata, seeks append streams.; research/ghidra/exports/uharc-unpacked-decomp.c:12296;
// function index body size 227 bytes.
// [/UHARC function map]

undefined4 __thiscall crt_open_stream_with_flags(void *this,undefined4 param_1,int param_2)

{
  char cVar1;
  byte bVar2;
  ushort uVar3;
  undefined4 in_EAX;
  uint uVar4;
  undefined4 uVar5;
  undefined4 extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  int iVar6;
  undefined4 extraout_ECX_02;
  undefined1 uVar7;
  uint unaff_EBX;
  undefined8 uVar8;
  
  *(byte *)(param_2 + 0xc) = *(byte *)(param_2 + 0xc) & 0xfc;
  *(uint *)(param_2 + 0xc) = *(uint *)(param_2 + 0xc) | unaff_EBX;
  cVar1 = crt_lowercase_ascii_character();
  if (cVar1 == 'r') {
    uVar4 = 0;
    if ((unaff_EBX & 2) != 0) {
      uVar4 = 2;
    }
    if ((unaff_EBX & 0x40) == 0) {
      uVar4 = uVar4 | 0x100;
    }
    else {
      uVar4 = uVar4 | 0x200;
    }
    uVar7 = 0;
  }
  else {
    bVar2 = ((unaff_EBX & 1) != 0) + 0x21;
    if ((unaff_EBX & 0x80) == 0) {
      bVar2 = bVar2 | 0x40;
    }
    else {
      bVar2 = bVar2 | 0x10;
    }
    if ((unaff_EBX & 0x40) == 0) {
      uVar3 = CONCAT11(1,bVar2);
    }
    else {
      uVar3 = CONCAT11(2,bVar2);
    }
    uVar4 = (uint)uVar3;
    uVar7 = 0x80;
  }
  uVar8 = crt_open_variadic(extraout_ECX,param_1,in_EAX,uVar4,param_1,uVar7);
  *(int *)(extraout_ECX_00 + 0x10) = (int)uVar8;
  if ((int)uVar8 == -1) {
    crt_recycle_stream(extraout_ECX_00,(int)((ulonglong)uVar8 >> 0x20));
    uVar5 = 0;
  }
  else {
    *(undefined4 *)(extraout_ECX_00 + 4) = 0;
    *(undefined4 *)(extraout_ECX_00 + 0x14) = 0;
    *(undefined4 *)(*(int *)(extraout_ECX_00 + 8) + 0xc) = 0;
    *(void **)(*(int *)(extraout_ECX_00 + 8) + 0x10) = this;
    *(undefined4 *)(*(int *)(extraout_ECX_00 + 8) + 0x18) = 0;
    *(undefined4 *)(*(int *)(extraout_ECX_00 + 8) + 8) = 0;
    iVar6 = extraout_ECX_00;
    if ((unaff_EBX & 0x80) != 0) {
      crt_fseek(extraout_ECX_00,0);
      iVar6 = extraout_ECX_01;
    }
    crt_detect_terminal_stream(iVar6);
    uVar5 = extraout_ECX_02;
  }
  return uVar5;
}

/* 0040dc90 | FUN_0040dc90 | probable
 * Parse stream mode, allocate a FILE record, and open with sharing settings.
 */
// [UHARC function map]
// Original: FUN_0040dc90 @ 0040dc90
// Responsibility: Parse stream mode, allocate a FILE record, and open with sharing settings.
// Module: runtime_stdio
// Confidence: probable
// Evidence: Calls 0040da70, 00426320, and 0040dbac; extra register argument supplies sharing mode.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12373; function index body size 68 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_fsopen(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  undefined4 uVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_EDX;
  undefined4 unaff_EBX;
  undefined8 uVar3;
  void *local_10;
  
  uVar1 = crt_parse_fopen_mode(param_2,(byte *)&local_10);
  uVar2 = 0;
  if (uVar1 != 0) {
    uVar3 = crt_allocate_stream(extraout_ECX,extraout_EDX);
    uVar2 = 0;
    if ((int)uVar3 != 0) {
      uVar2 = crt_open_stream_with_flags(local_10,unaff_EBX,(int)uVar3);
    }
  }
  return uVar2;
}

/* 0040dcd4 | FUN_0040dcd4 | probable
 * Open a file stream through the shared-mode helper.
 */
// [UHARC function map]
// Original: FUN_0040dcd4 @ 0040dcd4
// Responsibility: Open a file stream through the shared-mode helper.
// Module: runtime_stdio
// Confidence: probable
// Evidence: Ten-byte wrapper around 0040dc90; all app file opens pass filename and rb/wb-like mode
// strings.; research/ghidra/exports/uharc-unpacked-decomp.c:12398; function index body size 10
// bytes.
// [/UHARC function map]

void __fastcall crt_fopen(undefined4 param_1,undefined4 param_2)

{
  crt_fsopen(param_1,param_2);
  return;
}

/* 0040de70 | FUN_0040de70 | verified
 * Read a bounded line from a stream.
 */
// [UHARC function map]
// Original: FUN_0040de70 @ 0040de70
// Responsibility: Read a bounded line from a stream.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Character reads through 0042ae80 until newline, EOF or length-1; appends NUL and
// handles FILE error flags.; research/ghidra/exports/uharc-unpacked-decomp.c:12447; function index
// body size 118 bytes.
// [/UHARC function map]

undefined1 * crt_fgets(void)

{
  uint uVar1;
  undefined8 uVar2;
  undefined1 *in_EAX;
  int iVar3;
  int extraout_ECX;
  int iVar4;
  int extraout_ECX_00;
  char *extraout_EDX;
  char *pcVar5;
  char *pcVar6;
  undefined1 *puVar7;
  int unaff_EBX;
  bool bVar8;
  undefined8 uVar9;
  int iStack_14;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  uVar1 = *(uint *)(unaff_EBX + 0xc);
  *(byte *)(unaff_EBX + 0xc) = *(byte *)(unaff_EBX + 0xc) & 0xcf;
  iVar4 = extraout_ECX;
  pcVar6 = extraout_EDX;
  do {
    uVar2 = CONCAT44(pcVar6,iStack_14);
    if (iVar4 + -1 < 1) break;
    uVar9 = crt_get_character(iVar4 + -1,pcVar6);
    pcVar5 = (char *)((ulonglong)uVar9 >> 0x20);
    iVar3 = (int)uVar9;
    uVar2 = uVar9;
    if (iVar3 == -1) break;
    pcVar6 = pcVar5 + 1;
    uVar2 = CONCAT44(pcVar6,iVar3);
    iStack_14._0_1_ = (char)uVar9;
    *pcVar5 = (char)iStack_14;
    bVar8 = (char)iStack_14 != '\n';
    iVar4 = extraout_ECX_00;
    iStack_14 = iVar3;
  } while (bVar8);
  puVar7 = (undefined1 *)((ulonglong)uVar2 >> 0x20);
  iStack_14 = (int)uVar2;
  if ((iStack_14 == -1) && ((puVar7 == in_EAX || ((*(byte *)(unaff_EBX + 0xc) & 0x20) != 0)))) {
    in_EAX = (undefined1 *)0x0;
  }
  else {
    *puVar7 = 0;
  }
  *(uint *)(unaff_EBX + 0xc) = *(uint *)(unaff_EBX + 0xc) | uVar1 & 0x30;
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  return in_EAX;
}

/* 0040e1d0 | FUN_0040e1d0 | verified
 * Read elements from a FILE stream in text or binary mode.
 */
// [UHARC function map]
// Original: FUN_0040e1d0 @ 0040e1d0
// Responsibility: Read elements from a FILE stream in text or binary mode.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Size*count computation, stream-buffer/direct-read paths, CRLF/Ctrl-Z text translation
// and bytes-read divided by element size.; research/ghidra/exports/uharc-unpacked-decomp.c:12741;
// function index body size 529 bytes.
// [/UHARC function map]

uint __fastcall crt_fread(int *param_1,uint param_2)

{
  byte bVar1;
  byte *in_EAX;
  DWORD DVar2;
  int extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  int iVar3;
  uint uVar4;
  undefined4 uVar5;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  int extraout_EDX;
  uint uVar6;
  int unaff_EBX;
  byte *pbVar7;
  byte *pbVar8;
  undefined8 uVar9;
  byte *local_1c;
  uint uStack_14;
  uint uStack_10;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  if ((*(byte *)(extraout_ECX + 0xc) & 1) == 0) {
    crt_set_errno(extraout_ECX,extraout_EDX);
    *(byte *)(extraout_ECX_00 + 0xc) = *(byte *)(extraout_ECX_00 + 0xc) | 0x20;
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    uStack_14 = 0;
  }
  else {
    uStack_10 = unaff_EBX * extraout_EDX;
    if (uStack_10 == 0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
      return 0;
    }
    iVar3 = extraout_ECX;
    if (*(int *)(*(int *)(extraout_ECX + 8) + 8) == 0) {
      crt_allocate_stream_buffer(extraout_ECX);
      iVar3 = extraout_ECX_01;
    }
    uStack_14 = 0;
    if ((*(byte *)(param_1 + 3) & 0x40) == 0) {
      pbVar7 = in_EAX + uStack_10;
      uVar5 = CONCAT31((int3)((uint)iVar3 >> 8),0xff);
      do {
        if (param_1[1] == 0) {
          uVar9 = crt_refill_stream(uVar5,in_EAX);
          in_EAX = (byte *)((ulonglong)uVar9 >> 0x20);
          uVar5 = extraout_ECX_02;
          if ((int)uVar9 == 0) break;
        }
        pbVar8 = (byte *)*param_1;
        param_1[1] = param_1[1] + -1;
        *param_1 = (int)(pbVar8 + 1);
        bVar1 = *pbVar8 & (byte)uVar5;
        if (bVar1 == 0xd) {
          if (param_1[1] == 0) {
            uVar9 = crt_refill_stream(uVar5,in_EAX);
            in_EAX = (byte *)((ulonglong)uVar9 >> 0x20);
            uVar5 = extraout_ECX_03;
            if ((int)uVar9 == 0) break;
          }
          pbVar8 = (byte *)*param_1;
          param_1[1] = param_1[1] + -1;
          *param_1 = (int)(pbVar8 + 1);
          bVar1 = *pbVar8 & (byte)uVar5;
        }
        if (bVar1 == 0x1a) {
          *(byte *)(param_1 + 3) = *(byte *)(param_1 + 3) | 0x10;
          break;
        }
        *in_EAX = bVar1;
        uStack_14 = uStack_14 + 1;
        in_EAX = in_EAX + 1;
      } while (in_EAX != pbVar7);
    }
    else {
      local_1c = in_EAX;
      do {
        while( true ) {
          uVar6 = param_1[1];
          if (uVar6 != 0) {
            if (uStack_10 < uVar6) {
              uVar6 = uStack_10;
            }
            pbVar7 = (byte *)*param_1;
            pbVar8 = local_1c;
            for (uVar4 = uVar6 >> 2; uVar4 != 0; uVar4 = uVar4 - 1) {
              *(undefined4 *)pbVar8 = *(undefined4 *)pbVar7;
              pbVar7 = pbVar7 + 4;
              pbVar8 = pbVar8 + 4;
            }
            for (uVar4 = uVar6 & 3; uVar4 != 0; uVar4 = uVar4 - 1) {
              *pbVar8 = *pbVar7;
              pbVar7 = pbVar7 + 1;
              pbVar8 = pbVar8 + 1;
            }
            local_1c = local_1c + uVar6;
            uStack_14 = uStack_14 + uVar6;
            uStack_10 = uStack_10 - uVar6;
            *param_1 = *param_1 + uVar6;
            param_1[1] = param_1[1] - uVar6;
          }
          if (uStack_10 == 0) goto LAB_0040e3c5;
          if ((uStack_10 < (uint)param_1[5]) && ((*(byte *)((int)param_1 + 0xd) & 4) == 0)) break;
          iVar3 = *(int *)(param_1[2] + 8);
          param_1[1] = 0;
          *param_1 = iVar3;
          DVar2 = crt_read_descriptor(CONCAT31((int3)(uStack_10 >> 8),
                                               *(undefined1 *)((int)param_1 + 0xd)),local_1c);
          if (DVar2 == 0xffffffff) {
            *(byte *)(param_1 + 3) = *(byte *)(param_1 + 3) | 0x20;
            goto LAB_0040e3c5;
          }
          if (DVar2 == 0) {
            *(byte *)(param_1 + 3) = *(byte *)(param_1 + 3) | 0x10;
            goto LAB_0040e3c5;
          }
          local_1c = local_1c + DVar2;
          uStack_10 = uStack_10 - DVar2;
          uStack_14 = uStack_14 + DVar2;
        }
        uVar9 = crt_refill_stream(uStack_10,uVar6);
      } while ((int)uVar9 != 0);
    }
LAB_0040e3c5:
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    uStack_14 = uStack_14 / param_2;
  }
  return uStack_14;
}

/* 0040e420 | FUN_0040e420 | verified
 * Write elements to a FILE stream in text or binary mode.
 */
// [UHARC function map]
// Original: FUN_0040e420 @ 0040e420
// Responsibility: Write elements to a FILE stream in text or binary mode.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Size*count, buffered/direct write paths, text-character output and return
// bytes/element-size.; research/ghidra/exports/uharc-unpacked-decomp.c:12937; function index body
// size 525 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_fwrite(int *param_1,uint param_2)

{
  uint uVar1;
  undefined4 *in_EAX;
  undefined4 uVar2;
  uint uVar3;
  int extraout_ECX;
  int extraout_ECX_00;
  int iVar4;
  int extraout_ECX_01;
  int extraout_ECX_02;
  uint uVar5;
  int extraout_ECX_03;
  int extraout_ECX_04;
  int extraout_EDX;
  undefined2 extraout_var;
  undefined4 extraout_EDX_00;
  byte bVar6;
  int unaff_EBX;
  undefined4 *puVar7;
  undefined4 *puVar8;
  undefined8 uVar9;
  undefined4 *local_18;
  uint uStack_14;
  uint uStack_10;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  if ((*(byte *)(extraout_ECX + 0xc) & 2) == 0) {
    crt_set_errno(extraout_ECX,extraout_EDX);
    *(byte *)(extraout_ECX_00 + 0xc) = *(byte *)(extraout_ECX_00 + 0xc) | 0x20;
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    uVar2 = 0;
  }
  else {
    uStack_10 = unaff_EBX * extraout_EDX;
    if (uStack_10 == 0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
      return 0;
    }
    if (*(int *)(*(int *)(extraout_ECX + 8) + 8) == 0) {
      crt_allocate_stream_buffer(extraout_ECX);
    }
    uVar1 = param_1[3];
    bVar6 = *(byte *)(param_1 + 3);
    iVar4 = 0;
    uStack_14 = 0;
    *(byte *)(param_1 + 3) = bVar6 & 0xcf;
    if ((bVar6 & 0x40) == 0) {
      if ((*(byte *)((int)param_1 + 0xd) & 4) != 0) {
        bVar6 = *(byte *)((int)param_1 + 0xd) & 0xfa;
        *(byte *)((int)param_1 + 0xd) = bVar6;
        *(byte *)((int)param_1 + 0xd) = bVar6 | 1;
      }
      uVar2 = *(undefined4 *)(param_1[2] + 0xc);
      *(undefined4 *)(param_1[2] + 0xc) = 1;
      do {
        crt_put_character();
        bVar6 = *(byte *)(param_1 + 3);
        if ((bVar6 & 0x30) != 0) break;
        uStack_14 = uStack_14 + 1;
      } while (uStack_10 != uStack_14);
      *(undefined4 *)(param_1[2] + 0xc) = uVar2;
      if (extraout_ECX_04 != 0) {
        uVar3 = CONCAT22(extraout_var,CONCAT11(*(undefined1 *)((int)param_1 + 0xd),bVar6)) &
                0xfffffaff;
        bVar6 = (byte)(uVar3 >> 8);
        *(byte *)((int)param_1 + 0xd) = bVar6;
        *(byte *)((int)param_1 + 0xd) = bVar6 | 4;
        crt_flush_stream(extraout_ECX_04,uVar3);
      }
    }
    else {
      local_18 = in_EAX;
      do {
        if ((param_1[1] == 0) && ((uint)param_1[5] <= uStack_10)) {
          uVar3 = crt_write_descriptor(iVar4,local_18);
          iVar4 = extraout_ECX_01;
          if (uVar3 != 0xffffffff) {
            if (uVar3 != 0) goto LAB_0040e557;
            uVar9 = (*(code *)PTR_crt_get_runtime_state_handle_0043e2c4)();
            uVar3 = (uint)((ulonglong)uVar9 >> 0x20);
            *(undefined4 *)((int)uVar9 + 4) = 0xc;
            iVar4 = extraout_ECX_02;
          }
          *(byte *)(param_1 + 3) = *(byte *)(param_1 + 3) | 0x20;
        }
        else {
          uVar3 = param_1[5] - param_1[1];
          if (uStack_10 < (uint)(param_1[5] - param_1[1])) {
            uVar3 = uStack_10;
          }
          puVar7 = local_18;
          puVar8 = (undefined4 *)*param_1;
          for (uVar5 = uVar3 >> 2; uVar5 != 0; uVar5 = uVar5 - 1) {
            *puVar8 = *puVar7;
            puVar7 = puVar7 + 1;
            puVar8 = puVar8 + 1;
          }
          for (uVar5 = uVar3 & 3; uVar5 != 0; uVar5 = uVar5 - 1) {
            *(undefined1 *)puVar8 = *(undefined1 *)puVar7;
            puVar7 = (undefined4 *)((int)puVar7 + 1);
            puVar8 = (undefined4 *)((int)puVar8 + 1);
          }
          iVar4 = param_1[5];
          param_1[1] = param_1[1] + uVar3;
          bVar6 = *(byte *)((int)param_1 + 0xd);
          *param_1 = *param_1 + uVar3;
          *(byte *)((int)param_1 + 0xd) = bVar6 | 0x10;
          if ((param_1[1] == iVar4) || ((bVar6 & 4) != 0)) {
            uVar9 = crt_flush_stream(iVar4,uVar3);
            uVar3 = (uint)((ulonglong)uVar9 >> 0x20);
            iVar4 = extraout_ECX_03;
          }
        }
LAB_0040e557:
        local_18 = (undefined4 *)((int)local_18 + uVar3);
        uStack_14 = uStack_14 + uVar3;
        uStack_10 = uStack_10 - uVar3;
      } while ((uStack_10 != 0) && ((*(byte *)(param_1 + 3) & 0x20) == 0));
    }
    if ((*(byte *)(param_1 + 3) & 0x20) != 0) {
      uStack_14 = 0;
    }
    param_1[3] = param_1[3] | uVar1 & 0x30;
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    uVar2 = (undefined4)(CONCAT44(extraout_EDX_00,uStack_14) / (ulonglong)param_2);
  }
  return uVar2;
}

/* 0040e630 | FUN_0040e630 | verified
 * Apply a relative stream seek when the target remains in the current read buffer.
 */
// [UHARC function map]
// Original: FUN_0040e630 @ 0040e630
// Responsibility: Apply a relative stream seek when the target remains in the current read buffer.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Validates offset against unread count and buffer base, clears EOF and adjusts
// pointer/count.; research/ghidra/exports/uharc-unpacked-decomp.c:13070; function index body size
// 63 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_seek_within_read_buffer(undefined4 param_1,int *param_2)

{
  int in_EAX;
  
  if ((param_2[1] < in_EAX) || (in_EAX < *(int *)(param_2[2] + 8) - *param_2)) {
    return 1;
  }
  *(byte *)(param_2 + 3) = *(byte *)(param_2 + 3) & 0xef;
  *param_2 = *param_2 + in_EAX;
  param_2[1] = param_2[1] - in_EAX;
  return 0;
}

/* 0040e670 | FUN_0040e670 | verified
 * Reset a stream read buffer and clear EOF.
 */
// [UHARC function map]
// Original: FUN_0040e670 @ 0040e670
// Responsibility: Reset a stream read buffer and clear EOF.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Clears FILE flag 0x10, zeroes count, restores pointer to buffer base.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13086; function index body size 22 bytes.
// [/UHARC function map]

void crt_discard_read_buffer(void)

{
  undefined4 uVar1;
  undefined4 *in_EAX;
  
  *(byte *)(in_EAX + 3) = *(byte *)(in_EAX + 3) & 0xef;
  uVar1 = *(undefined4 *)(in_EAX[2] + 8);
  in_EAX[1] = 0;
  *in_EAX = uVar1;
  return;
}

/* 0040e688 | FUN_0040e688 | verified
 * Seek a FILE stream, accounting for buffering and read/write mode.
 */
// WARNING: Removing unreachable block (ram,0x0040e72f)
// [UHARC function map]
// Original: FUN_0040e688 @ 0040e688
// Responsibility: Seek a FILE stream, accounting for buffering and read/write mode.
// Module: runtime_stdio
// Confidence: verified
// Evidence: Handles origins 0/1/2, tries 0040e630 local seek, flushes writes and calls 00426580
// low-level seek.; research/ghidra/exports/uharc-unpacked-decomp.c:13103; function index body size
// 370 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_fseek(undefined4 param_1,uint param_2)

{
  DWORD DVar1;
  int iVar2;
  int iVar3;
  undefined4 *extraout_ECX;
  undefined4 *extraout_ECX_00;
  undefined4 *puVar4;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_EDX;
  undefined4 uVar5;
  uint unaff_EBX;
  undefined8 uVar6;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  if ((*(byte *)(extraout_ECX + 3) & 6) == 0) {
    if (unaff_EBX == 0) {
      crt_tell_descriptor(extraout_ECX,extraout_EDX);
      iVar3 = crt_seek_within_read_buffer(extraout_ECX_02,(int *)extraout_ECX_02);
      if (iVar3 == 0) goto LAB_0040e7eb;
      DVar1 = crt_seek_descriptor(extraout_ECX_03,param_2);
      if (DVar1 == 0xffffffff) {
        (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
        return 0xffffffff;
      }
    }
    else {
      if (1 < unaff_EBX) {
        puVar4 = extraout_ECX;
        uVar5 = extraout_EDX;
        if (unaff_EBX == 2) {
          *(byte *)(extraout_ECX + 3) = *(byte *)(extraout_ECX + 3) & 0xef;
          *extraout_ECX = *(undefined4 *)(extraout_ECX[2] + 8);
          extraout_ECX[1] = 0;
          DVar1 = crt_seek_descriptor(extraout_ECX,param_2);
          if (DVar1 == 0xffffffff) {
            (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
            return 0xffffffff;
          }
          goto LAB_0040e7eb;
        }
LAB_0040e6bd:
        crt_set_errno(puVar4,uVar5);
LAB_0040e6c7:
        (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
        return 0xffffffff;
      }
      iVar3 = extraout_ECX[1];
      iVar2 = crt_seek_within_read_buffer(extraout_ECX,extraout_ECX);
      if (iVar2 == 0) goto LAB_0040e7eb;
      DVar1 = crt_seek_descriptor(extraout_ECX_01,param_2 - iVar3);
      if (DVar1 == 0xffffffff) {
        (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
        return 0xffffffff;
      }
    }
    crt_discard_read_buffer();
  }
  else {
    if ((*(byte *)((int)extraout_ECX + 0xd) & 0x10) == 0) {
      if (unaff_EBX == 1) {
        param_2 = param_2 - extraout_ECX[1];
      }
      uVar5 = *(undefined4 *)(extraout_ECX[2] + 8);
      extraout_ECX[1] = 0;
      *extraout_ECX = uVar5;
      puVar4 = extraout_ECX;
    }
    else {
      uVar6 = crt_flush_stream(extraout_ECX,extraout_EDX);
      uVar5 = (undefined4)((ulonglong)uVar6 >> 0x20);
      puVar4 = extraout_ECX_00;
      if ((int)uVar6 != 0) {
        if ((unaff_EBX != 0) || (-1 < (int)param_2)) goto LAB_0040e6c7;
        goto LAB_0040e6bd;
      }
    }
    *(byte *)(puVar4 + 3) = *(byte *)(puVar4 + 3) & 0xeb;
    DVar1 = crt_seek_descriptor(puVar4,param_2);
    if (DVar1 == 0xffffffff) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
      return 0xffffffff;
    }
  }
LAB_0040e7eb:
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  return 0;
}

/* 0040f240 | FUN_0040f240 | probable
 * Return a buffered stream position after required append-mode flush.
 */
// [UHARC function map]
// Original: FUN_0040f240 @ 0040f240
// Responsibility: Return a buffered stream position after required append-mode flush.
// Module: runtime_stdio
// Confidence: probable
// Evidence: Checks stream flags, calls fflush 0040cc90 when required and position helper 0042b870.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13976; function index body size 89 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_ftell(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  int iVar1;
  undefined4 extraout_ECX;
  int extraout_ECX_00;
  ulonglong uVar2;
  undefined8 uVar3;
  
  if (((*(byte *)(in_EAX + 0xc) & 0x80) != 0) && ((*(byte *)(in_EAX + 0xd) & 0x10) != 0)) {
    uVar2 = crt_fflush(param_1,in_EAX);
    in_EAX = (int)(uVar2 >> 0x20);
    param_1 = extraout_ECX;
  }
  uVar3 = crt_tell_descriptor(param_1,in_EAX);
  iVar1 = (int)uVar3;
  if (iVar1 != -1) {
    (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    iVar1 = extraout_ECX_00;
  }
  return CONCAT44(param_2,iVar1);
}

/* 004250b0 | FUN_004250b0 | verified
 * Write one character to the console or registered console hook.
 */
// [UHARC function map]
// Original: FUN_004250b0 @ 004250b0
// Responsibility: Write one character to the console or registered console hook.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28355: Gets console output through
// 0x424af4 and calls WriteConsoleA for one byte, or invokes registered device hooks.
// [/UHARC function map]

void __fastcall crt_console_put_character(undefined4 param_1,undefined4 param_2)

{
  HANDLE hConsoleOutput;
  LPVOID lpReserved;
  code *local_14;
  undefined1 local_10 [4];
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  uStack_c = param_2;
  uStack_8 = param_1;
  if (DAT_0043e2b4 == (code *)0x0) {
    local_14 = DAT_0043e2b4;
    hConsoleOutput = (HANDLE)crt_get_console_output_handle(param_1,0);
    if (hConsoleOutput != (HANDLE)0xffffffff) {
      WriteConsoleA(hConsoleOutput,local_10,1,(LPDWORD)&local_14,lpReserved);
    }
  }
  else {
    (*DAT_0043e278)();
    (*DAT_0043e2b4)();
  }
  return;
}

/* 00426320 | FUN_00426320 | verified
 * Allocate or recycle a runtime FILE-style stream record.
 */
// [UHARC function map]
// Original: FUN_00426320 @ 00426320
// Responsibility: Allocate or recycle a runtime FILE-style stream record.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29660: Uses free list 0x449074 and
// active list 0x449070, scans 0x1a-byte static records, allocates auxiliary state with 0x40def0,
// initializes record and links it.
// [/UHARC function map]

undefined8 __fastcall crt_allocate_stream(undefined4 param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  undefined4 *extraout_ECX;
  undefined4 *extraout_ECX_00;
  int extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_EDX;
  uint uVar4;
  undefined8 uVar5;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d0)();
  if (DAT_00449074 == (undefined4 *)0x0) {
    puVar3 = (undefined4 *)&DAT_0043710c;
    do {
      if ((*(byte *)(puVar3 + 3) & 3) == 0) {
        uVar5 = crt_malloc(puVar3,extraout_EDX);
        uVar2 = (undefined4)((ulonglong)uVar5 >> 0x20);
        puVar1 = (undefined4 *)uVar5;
        puVar3 = extraout_ECX;
        if (puVar1 == (undefined4 *)0x0) goto LAB_004263c9;
        uVar4 = 3;
        goto LAB_0042639b;
      }
      puVar3 = (undefined4 *)((int)puVar3 + 0x1a);
    } while (puVar3 < &DAT_00437314);
    uVar4 = 0x4003;
    uVar5 = crt_malloc(puVar3,extraout_EDX);
    uVar2 = (undefined4)((ulonglong)uVar5 >> 0x20);
    puVar1 = (undefined4 *)uVar5;
    puVar3 = extraout_ECX_00;
    if (puVar1 == (undefined4 *)0x0) {
LAB_004263c9:
      crt_set_errno(puVar3,uVar2);
      (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
      uVar2 = 0;
      goto LAB_004263db;
    }
    puVar3 = puVar1 + 8;
  }
  else {
    puVar3 = (undefined4 *)DAT_00449074[1];
    uVar4 = (uint)((ushort)puVar3[3] & 0x4003 | 3);
    puVar1 = DAT_00449074;
    DAT_00449074 = (undefined4 *)*DAT_00449074;
  }
LAB_0042639b:
  crt_memset(puVar3,0);
  *(uint *)(extraout_ECX_01 + 0xc) = uVar4;
  puVar1[1] = extraout_ECX_01;
  *(undefined4 **)(extraout_ECX_01 + 8) = puVar1;
  *puVar1 = DAT_00449070;
  DAT_00449070 = puVar1;
  (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
  uVar2 = extraout_ECX_02;
LAB_004263db:
  return CONCAT44(param_2,uVar2);
}

/* 004263e4 | FUN_004263e4 | verified
 * Remove a stream from the active list and push its node onto the free list.
 */
// [UHARC function map]
// Original: FUN_004263e4 @ 004263e4
// Responsibility: Remove a stream from the active list and push its node onto the free list.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29724: Walks linked list 0x449070 by
// stream pointer, unlinks node and pushes it onto 0x449074 under paired locking hooks.
// [/UHARC function map]

void __fastcall crt_recycle_stream(undefined4 param_1,undefined4 param_2)

{
  undefined4 *puVar1;
  int in_EAX;
  undefined4 *puVar2;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d0)(param_2,param_1);
  puVar2 = &DAT_00449070;
  while( true ) {
    puVar1 = (undefined4 *)*puVar2;
    if (puVar1 == (undefined4 *)0x0) {
      return;
    }
    if (in_EAX == puVar1[1]) break;
    puVar2 = puVar1;
  }
  *(byte *)(in_EAX + 0xc) = *(byte *)(puVar1[1] + 0xc) | 3;
  *puVar2 = *puVar1;
  *puVar1 = DAT_00449074;
  DAT_00449074 = puVar1;
  (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
  return;
}

/* 00426460 | FUN_00426460 | verified
 * Flush buffered output or rewind unread buffered input.
 */
// [UHARC function map]
// Original: FUN_00426460 @ 00426460
// Responsibility: Flush buffered output or rewind unread buffered input.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29751: Output branch repeatedly writes
// pending bytes with 0x42b630; input branch seeks backward with 0x426580; resets buffer/count and
// handles commit flag.
// [/UHARC function map]

undefined8 __fastcall crt_flush_stream(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  DWORD DVar2;
  DWORD DVar3;
  undefined4 *extraout_ECX;
  undefined4 *extraout_ECX_00;
  undefined4 *extraout_ECX_01;
  undefined4 *puVar4;
  undefined4 *extraout_ECX_02;
  DWORD extraout_EDX;
  DWORD extraout_EDX_00;
  DWORD extraout_EDX_01;
  int iVar5;
  int iVar6;
  LPCVOID pvVar7;
  undefined8 uVar8;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  iVar5 = 0;
  puVar4 = extraout_ECX;
  DVar2 = extraout_EDX;
  if ((*(byte *)((int)extraout_ECX + 0xd) & 0x10) == 0) {
    if ((*(int *)(extraout_ECX[2] + 8) != 0) &&
       (*(byte *)(extraout_ECX + 3) = *(byte *)(extraout_ECX + 3) & 0xef,
       (*(byte *)((int)extraout_ECX + 0xd) & 0x20) == 0)) {
      DVar3 = 0;
      if (extraout_ECX[1] != 0) {
        DVar3 = crt_seek_descriptor(extraout_ECX,-extraout_ECX[1]);
        puVar4 = extraout_ECX_02;
        DVar2 = extraout_EDX_01;
      }
      if (DVar3 == 0xffffffff) {
        *(byte *)(puVar4 + 3) = *(byte *)(puVar4 + 3) | 0x20;
        iVar5 = -1;
      }
    }
  }
  else {
    *(byte *)((int)extraout_ECX + 0xd) = *(byte *)((int)extraout_ECX + 0xd) & 0xef;
    if (((*(byte *)(extraout_ECX + 3) & 2) != 0) &&
       (pvVar7 = *(LPCVOID *)(extraout_ECX[2] + 8), pvVar7 != (LPCVOID)0x0)) {
      iVar6 = extraout_ECX[1];
      while ((iVar6 != 0 && (iVar5 == 0))) {
        DVar2 = crt_write_descriptor(puVar4,pvVar7);
        puVar4 = extraout_ECX_00;
        if (DVar2 == 0xffffffff) {
          *(byte *)(extraout_ECX_00 + 3) = *(byte *)(extraout_ECX_00 + 3) | 0x20;
          iVar5 = -1;
        }
        else if (DVar2 == 0) {
          crt_set_errno(extraout_ECX_00,0);
          iVar5 = -1;
          *(byte *)(extraout_ECX_01 + 3) = *(byte *)(extraout_ECX_01 + 3) | 0x20;
          puVar4 = extraout_ECX_01;
          DVar2 = extraout_EDX_00;
        }
        pvVar7 = (LPCVOID)((int)pvVar7 + DVar2);
        iVar6 = iVar6 - DVar2;
      }
    }
  }
  uVar1 = *(undefined4 *)(puVar4[2] + 8);
  puVar4[1] = 0;
  *puVar4 = uVar1;
  if (((iVar5 == 0) && ((*(byte *)(puVar4[2] + 0x10) & 1) != 0)) &&
     (uVar8 = crt_commit(puVar4,DVar2), (int)uVar8 == -1)) {
    iVar5 = -1;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  return CONCAT44(param_2,iVar5);
}

/* 004268f0 | FUN_004268f0 | verified
 * Flush every active runtime stream.
 */
// [UHARC function map]
// Original: FUN_004268f0 @ 004268f0
// Responsibility: Flush every active runtime stream.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30048: Canonical PE entry loads
// EAX=0xffffffff and falls through to 0x4268f8, whose implementation walks the active stream list,
// accepts every mode under this all-bits mask and invokes 0x426460.
// [/UHARC function map]

undefined8 __fastcall crt_flush_all_streams(undefined4 param_1,undefined4 param_2)

{
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint uVar1;
  undefined4 *puVar2;
  int iVar3;
  undefined8 uVar4;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d0)(param_2,param_1);
  iVar3 = 0;
  uVar1 = extraout_ECX;
  for (puVar2 = DAT_00449070; puVar2 != (undefined4 *)0x0; puVar2 = (undefined4 *)*puVar2) {
    if (((*(uint *)(puVar2[1] + 0xc) & uVar1) != 0) &&
       (iVar3 = iVar3 + 1, (*(byte *)(puVar2[1] + 0xd) & 0x10) != 0)) {
      uVar4 = crt_flush_stream(uVar1,puVar2);
      puVar2 = (undefined4 *)((ulonglong)uVar4 >> 0x20);
      uVar1 = extraout_ECX_00;
    }
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
  return CONCAT44(param_2,iVar3);
}

/* 004268f8 | FUN_004268f8 | verified
 * Flush open streams matching a flag mask.
 */
// [UHARC function map]
// Original: FUN_004268f8 @ 004268f8
// Responsibility: Flush open streams matching a flag mask.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30075: Locks active stream list
// 0x449070, tests flags at stream+0xc, counts matches and flushes those with pending output via
// 0x426460.
// [/UHARC function map]

undefined8 __fastcall crt_flush_streams_by_mask(undefined4 param_1,undefined4 param_2)

{
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint uVar1;
  undefined4 *puVar2;
  int iVar3;
  undefined8 uVar4;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d0)(param_2,param_1);
  iVar3 = 0;
  uVar1 = extraout_ECX;
  for (puVar2 = DAT_00449070; puVar2 != (undefined4 *)0x0; puVar2 = (undefined4 *)*puVar2) {
    if (((*(uint *)(puVar2[1] + 0xc) & uVar1) != 0) &&
       (iVar3 = iVar3 + 1, (*(byte *)(puVar2[1] + 0xd) & 0x10) != 0)) {
      uVar4 = crt_flush_stream(uVar1,puVar2);
      puVar2 = (undefined4 *)((ulonglong)uVar4 >> 0x20);
      uVar1 = extraout_ECX_00;
    }
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2d4)();
  return CONCAT44(param_2,iVar3);
}

/* 0042ae40 | FUN_0042ae40 | verified
 * Mark a runtime stream as terminal-backed and choose terminal buffering flags.
 */
// [UHARC function map]
// Original: FUN_0042ae40 @ 0042ae40
// Responsibility: Mark a runtime stream as terminal-backed and choose terminal buffering flags.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33694: Calls 0x42db60 descriptor
// terminal check, sets flag 0x20 in high flags byte and enables line buffering when no explicit
// mode exists.
// [/UHARC function map]

void __fastcall crt_detect_terminal_stream(undefined4 param_1)

{
  byte bVar1;
  uint in_EAX;
  int iVar2;
  longlong lVar3;
  
  if ((*(byte *)(in_EAX + 0xd) & 0x20) == 0) {
    lVar3 = crt_isatty(param_1,in_EAX);
    iVar2 = (int)((ulonglong)lVar3 >> 0x20);
    if ((int)lVar3 != 0) {
      bVar1 = *(byte *)(iVar2 + 0xd);
      *(byte *)(iVar2 + 0xd) = bVar1 | 0x20;
      if ((bVar1 & 7) == 0) {
        *(byte *)(iVar2 + 0xd) = bVar1 | 0x22;
      }
    }
  }
  return;
}

/* 0042ae80 | FUN_0042ae80 | verified
 * Read one character from a buffered stream with text conversion.
 */
// [UHARC function map]
// Original: FUN_0042ae80 @ 0042ae80
// Responsibility: Read one character from a buffered stream with text conversion.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33718: Validates read permission,
// decrements count or refills through 0x42af48; text mode skips carriage return and treats 0x1a as
// EOF.
// [/UHARC function map]

undefined8 __fastcall crt_get_character(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 uVar2;
  undefined4 *extraout_EDX;
  int extraout_EDX_00;
  undefined4 *puVar3;
  int iVar4;
  undefined8 uVar5;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  iVar1 = *(int *)(extraout_EDX[2] + 0xc);
  if (iVar1 != 1) {
    if (iVar1 != 0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
      iVar1 = -1;
      goto LAB_0042af40;
    }
    *(undefined4 *)(extraout_EDX[2] + 0xc) = 1;
  }
  if ((*(byte *)(extraout_EDX + 3) & 1) == 0) {
    crt_set_errno(extraout_ECX,extraout_EDX);
    *(byte *)(extraout_EDX_00 + 0xc) = *(byte *)(extraout_EDX_00 + 0xc) | 0x20;
    uVar5 = CONCAT44(extraout_EDX_00,0xffffffff);
    uVar2 = extraout_ECX_00;
  }
  else {
    iVar1 = extraout_EDX[1];
    extraout_EDX[1] = iVar1 + -1;
    if (iVar1 + -1 < 0) {
      uVar5 = crt_refill_and_get_character(extraout_ECX,extraout_EDX);
      uVar2 = extraout_ECX_01;
    }
    else {
      uVar5 = CONCAT44(extraout_EDX,(uint)*(byte *)*extraout_EDX);
      *extraout_EDX = (byte *)*extraout_EDX + 1;
      uVar2 = extraout_ECX;
    }
  }
  puVar3 = (undefined4 *)((ulonglong)uVar5 >> 0x20);
  iVar1 = (int)uVar5;
  if ((*(byte *)(puVar3 + 3) & 0x40) == 0) {
    if (iVar1 == 0xd) {
      iVar1 = puVar3[1];
      puVar3[1] = iVar1 + -1;
      if (iVar1 + -1 < 0) {
        uVar5 = crt_refill_and_get_character(uVar2,puVar3);
      }
      else {
        uVar5 = CONCAT44(puVar3,(uint)*(byte *)*puVar3);
        *puVar3 = (byte *)*puVar3 + 1;
      }
    }
    iVar4 = (int)((ulonglong)uVar5 >> 0x20);
    iVar1 = (int)uVar5;
    if (iVar1 == 0x1a) {
      iVar1 = -1;
      *(byte *)(iVar4 + 0xc) = *(byte *)(iVar4 + 0xc) | 0x10;
    }
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
LAB_0042af40:
  return CONCAT44(param_2,iVar1);
}

/* 0042af48 | FUN_0042af48 | verified
 * Refill the stream buffer and return its first byte.
 */
// [UHARC function map]
// Original: FUN_0042af48 @ 0042af48
// Responsibility: Refill the stream buffer and return its first byte.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33789: Calls 0x42af78; returns -1 when
// empty, otherwise decrements count and advances byte pointer.
// [/UHARC function map]

undefined8 __fastcall crt_refill_and_get_character(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  undefined4 in_EAX;
  undefined4 *puVar2;
  undefined8 uVar3;
  
  uVar3 = crt_refill_stream(param_1,in_EAX);
  puVar2 = (undefined4 *)((ulonglong)uVar3 >> 0x20);
  if ((int)uVar3 == 0) {
    return CONCAT44(param_2,0xffffffff);
  }
  pbVar1 = (byte *)*puVar2;
  puVar2[1] = puVar2[1] + -1;
  *puVar2 = pbVar1 + 1;
  return CONCAT44(param_2,(uint)*pbVar1);
}

/* 0042af78 | FUN_0042af78 | verified
 * Refill a FILE-style stream buffer and set EOF/error flags.
 */
// [UHARC function map]
// Original: FUN_0042af78 @ 0042af78
// Responsibility: Refill a FILE-style stream buffer and set EOF/error flags.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33810: Allocates missing buffer, may
// flush line-buffered output streams, reads through console or descriptor 0x42b4b0, stores count
// and flags 0x10/0x20.
// [/UHARC function map]

undefined8 __fastcall crt_refill_stream(undefined4 param_1,undefined4 param_2)

{
  undefined4 *in_EAX;
  DWORD DVar1;
  undefined4 *extraout_ECX;
  undefined4 *extraout_ECX_00;
  undefined4 *extraout_ECX_01;
  undefined4 *extraout_ECX_02;
  undefined4 *puVar2;
  undefined4 extraout_EDX;
  undefined4 uVar3;
  uint uVar4;
  undefined8 uVar5;
  
  uVar3 = param_2;
  if (*(int *)(in_EAX[2] + 8) == 0) {
    crt_allocate_stream_buffer(in_EAX);
    in_EAX = extraout_ECX;
    uVar3 = extraout_EDX;
  }
  if (((*(byte *)((int)in_EAX + 0xd) & 0x20) != 0) && ((*(byte *)((int)in_EAX + 0xd) & 6) != 0)) {
    uVar5 = crt_flush_streams_by_mask(in_EAX,uVar3);
    uVar3 = (undefined4)((ulonglong)uVar5 >> 0x20);
    in_EAX = extraout_ECX_00;
  }
  uVar4 = CONCAT22((short)((uint)uVar3 >> 0x10),CONCAT11(*(undefined1 *)(in_EAX + 3),(char)uVar3)) &
          0xfffffbff;
  *(char *)(in_EAX + 3) = (char)(uVar4 >> 8);
  *in_EAX = *(undefined4 *)(in_EAX[2] + 8);
  if (((in_EAX[3] & 0x2400) == 0x2400) && (in_EAX[4] == 0)) {
    in_EAX[1] = 0;
    uVar5 = crt_getche(in_EAX,uVar4);
    puVar2 = extraout_ECX_01;
    if ((int)uVar5 != -1) {
      *(char *)*extraout_ECX_01 = (char)uVar5;
      extraout_ECX_01[1] = 1;
      goto LAB_0042b02a;
    }
  }
  else {
    DVar1 = crt_read_descriptor(in_EAX,(LPVOID)*in_EAX);
    extraout_ECX_02[1] = DVar1;
    puVar2 = extraout_ECX_02;
  }
  if ((int)puVar2[1] < 1) {
    if (puVar2[1] == 0) {
      *(byte *)(puVar2 + 3) = *(byte *)(puVar2 + 3) | 0x10;
      return CONCAT44(param_2,puVar2[1]);
    }
    puVar2[1] = 0;
    *(byte *)(puVar2 + 3) = *(byte *)(puVar2 + 3) | 0x20;
  }
LAB_0042b02a:
  return CONCAT44(param_2,puVar2[1]);
}

/* 0042b420 | FUN_0042b420 | verified
 * Allocate an appropriately sized stream buffer with inline fallback.
 */
// [UHARC function map]
// Original: FUN_0042b420 @ 0042b420
// Responsibility: Allocate an appropriately sized stream buffer with inline fallback.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34186: Detects terminal status, chooses
// sizes 0x1000/0x86/1, calls allocator; on failure uses inline byte at stream+0x18 and unbuffered
// flag, then initializes cursor/count.
// [/UHARC function map]

void __fastcall crt_allocate_stream_buffer(undefined4 param_1)

{
  undefined4 uVar1;
  byte bVar2;
  undefined4 extraout_ECX;
  int extraout_EDX;
  undefined4 *puVar3;
  undefined8 uVar4;
  
  crt_detect_terminal_stream(param_1);
  if (*(int *)(extraout_EDX + 0x14) == 0) {
    if ((*(byte *)(extraout_EDX + 0xd) & 2) == 0) {
      if ((*(byte *)(extraout_EDX + 0xd) & 4) == 0) {
        *(undefined4 *)(extraout_EDX + 0x14) = 0x1000;
      }
      else {
        *(undefined4 *)(extraout_EDX + 0x14) = 1;
      }
    }
    else {
      *(undefined4 *)(extraout_EDX + 0x14) = 0x86;
    }
  }
  uVar4 = crt_malloc(extraout_ECX,extraout_EDX);
  puVar3 = (undefined4 *)((ulonglong)uVar4 >> 0x20);
  *(int *)(puVar3[2] + 8) = (int)uVar4;
  if (*(int *)(puVar3[2] + 8) == 0) {
    bVar2 = *(byte *)((int)puVar3 + 0xd) & 0xf8;
    *(byte *)((int)puVar3 + 0xd) = bVar2;
    *(byte *)((int)puVar3 + 0xd) = bVar2 | 4;
    *(undefined4 **)(puVar3[2] + 8) = puVar3 + 6;
    puVar3[5] = 1;
  }
  else {
    *(byte *)(puVar3 + 3) = *(byte *)(puVar3 + 3) | 8;
  }
  uVar1 = *(undefined4 *)(puVar3[2] + 8);
  puVar3[1] = 0;
  *puVar3 = uVar1;
  return;
}

/* 0042b750 | FUN_0042b750 | verified
 * Write a character to a buffered stream with CRLF text translation.
 */
// [UHARC function map]
// Original: FUN_0042b750 @ 0042b750
// Responsibility: Write a character to a buffered stream with CRLF text translation.
// Module: runtime_stdio
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34459: Validates output permission,
// allocates buffer, inserts CR before LF when text mode, appends byte, conditionally flushes and
// returns byte or EOF.
// [/UHARC function map]

uint crt_put_character(void)

{
  int iVar1;
  uint in_EAX;
  uint uVar2;
  uint extraout_ECX;
  int *extraout_EDX;
  int extraout_EDX_00;
  int *extraout_EDX_01;
  int *piVar3;
  undefined8 uVar4;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2c8)();
  iVar1 = *(int *)(extraout_EDX[2] + 0xc);
  if (iVar1 != 1) {
    if (iVar1 != 0) {
      (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
      return 0xffffffff;
    }
    *(undefined4 *)(extraout_EDX[2] + 0xc) = 1;
  }
  if ((*(byte *)(extraout_EDX + 3) & 2) == 0) {
    crt_set_errno(iVar1,extraout_EDX);
    *(byte *)(extraout_EDX_00 + 0xc) = *(byte *)(extraout_EDX_00 + 0xc) | 0x20;
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    return 0xffffffff;
  }
  piVar3 = extraout_EDX;
  if (*(int *)(extraout_EDX[2] + 8) == 0) {
    crt_allocate_stream_buffer(iVar1);
    piVar3 = extraout_EDX_01;
  }
  uVar2 = 0x400;
  if ((in_EAX == 10) && (uVar2 = 0x600, (*(byte *)(piVar3 + 3) & 0x40) == 0)) {
    *(byte *)((int)piVar3 + 0xd) = *(byte *)((int)piVar3 + 0xd) | 0x10;
    *(undefined1 *)*piVar3 = 0xd;
    iVar1 = piVar3[1];
    *piVar3 = *piVar3 + 1;
    piVar3[1] = iVar1 + 1;
    if (iVar1 + 1 == piVar3[5]) {
      uVar4 = crt_flush_stream(0x600,piVar3);
      piVar3 = (int *)((ulonglong)uVar4 >> 0x20);
      uVar2 = extraout_ECX;
      if ((int)uVar4 != 0) {
        (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
        return 0xffffffff;
      }
    }
  }
  *(byte *)((int)piVar3 + 0xd) = *(byte *)((int)piVar3 + 0xd) | 0x10;
  *(char *)*piVar3 = (char)in_EAX;
  iVar1 = piVar3[1];
  *piVar3 = *piVar3 + 1;
  piVar3[1] = iVar1 + 1;
  if ((((uVar2 & piVar3[3]) == 0) && (iVar1 + 1 != piVar3[5])) ||
     (uVar4 = crt_flush_stream(uVar2,piVar3), (int)uVar4 == 0)) {
    (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
    return in_EAX & 0xff;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2cc)();
  return 0xffffffff;
}
