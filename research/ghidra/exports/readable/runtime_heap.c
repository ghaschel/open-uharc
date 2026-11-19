/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040ca70 | FUN_0040ca70 | verified
 * Free an allocated heap block under runtime heap locks.
 */
// [UHARC function map]
// Original: FUN_0040ca70 @ 0040ca70
// Responsibility: Free an allocated heap block under runtime heap locks.
// Module: runtime_heap
// Confidence: verified
// Evidence: Null check, heap-region membership search, free-list coalescer 004261f0 and cached
// free-space updates.; research/ghidra/exports/uharc-unpacked-decomp.c:10853; function index body
// size 262 bytes.
// [/UHARC function map]

void crt_free(void)

{
  int *piVar1;
  int *piVar2;
  int *in_EAX;
  int *extraout_ECX;
  
  if (in_EAX != (int *)0x0) {
    (*(code *)PTR_crt_noop_thread_hook_0043e2d8)();
    if (((DAT_00449060 == (int *)0x0) ||
        ((((in_EAX < DAT_00449060 || ((int *)(*DAT_00449060 + (int)DAT_00449060) <= in_EAX)) &&
          ((piVar1 = (int *)DAT_00449060[1], piVar1 == (int *)0x0 ||
           ((in_EAX < piVar1 || ((int *)(*piVar1 + (int)piVar1) <= in_EAX)))))) &&
         ((piVar1 = (int *)DAT_00449060[2], piVar1 == (int *)0x0 ||
          ((in_EAX < piVar1 || ((int *)(*piVar1 + (int)piVar1) <= in_EAX)))))))) &&
       ((piVar1 = DAT_00437380, DAT_00437384 == (int *)0x0 ||
        ((((in_EAX < DAT_00437384 || ((int *)(*DAT_00437384 + (int)DAT_00437384) <= in_EAX)) &&
          ((piVar2 = (int *)DAT_00437384[1], piVar2 == (int *)0x0 ||
           ((in_EAX < piVar2 || ((int *)(*piVar2 + (int)piVar2) <= in_EAX)))))) &&
         ((piVar2 = (int *)DAT_00437384[2], piVar2 == (int *)0x0 ||
          ((in_EAX < piVar2 || ((int *)(*piVar2 + (int)piVar2) <= in_EAX)))))))))) {
      for (; piVar1 != (int *)0x0; piVar1 = (int *)piVar1[2]) {
        if ((piVar1 <= in_EAX) && (in_EAX < (int *)(*piVar1 + (int)piVar1))) goto LAB_0040cb2b;
      }
    }
    else {
LAB_0040cb2b:
      crt_heap_free_block();
      if ((extraout_ECX < DAT_00437384) && (DAT_00437388 < (uint)extraout_ECX[5])) {
        DAT_00437388 = extraout_ECX[5];
      }
      DAT_00483fb0 = 0;
      DAT_00449060 = extraout_ECX;
    }
    (*(code *)PTR_crt_noop_thread_hook_0043e2e0)();
  }
  return;
}

/* 0040def0 | FUN_0040def0 | verified
 * Allocate an aligned block from runtime heap regions.
 */
// [UHARC function map]
// Original: FUN_0040def0 @ 0040def0
// Responsibility: Allocate an aligned block from runtime heap regions.
// Module: runtime_heap
// Confidence: verified
// Evidence: Rounds to eight bytes with minimum 0x10, searches heap lists, grows via 0042b174 and
// retries allocation failure handler.; research/ghidra/exports/uharc-unpacked-decomp.c:12502;
// function index body size 237 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_malloc(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  bool bVar2;
  uint in_EAX;
  undefined4 uVar3;
  int iVar4;
  int extraout_ECX;
  uint *puVar5;
  uint *extraout_EDX;
  undefined4 extraout_EDX_00;
  uint uVar6;
  undefined8 uVar7;
  
  if ((in_EAX != 0) && (in_EAX < 0xffffffd5)) {
    uVar6 = in_EAX + 0xb & 0xfffffff8;
    if (uVar6 < 0x10) {
      uVar6 = 0x10;
    }
    (*(code *)PTR_crt_noop_thread_hook_0043e2d8)();
    puVar5 = (uint *)0x0;
    bVar2 = false;
LAB_0040df2d:
    do {
      if ((uVar6 <= DAT_00437388) || (iVar4 = DAT_00437384, DAT_00437384 == 0)) {
        DAT_00437388 = 0;
        iVar4 = DAT_00437380;
      }
      for (; iVar4 != 0; iVar4 = *(int *)(iVar4 + 8)) {
        uVar1 = *(uint *)(iVar4 + 0x14);
        DAT_00437384 = iVar4;
        if ((in_EAX <= uVar1) &&
           (puVar5 = crt_heap_allocate_block(), iVar4 = extraout_ECX, puVar5 != (uint *)0x0))
        goto LAB_0040dfbe;
        if (DAT_00437388 < uVar1) {
          DAT_00437388 = uVar1;
        }
      }
      if (!bVar2) {
        uVar7 = crt_prepare_and_grow_heap(0,puVar5);
        puVar5 = (uint *)((ulonglong)uVar7 >> 0x20);
        if ((int)uVar7 != 0) {
          bVar2 = true;
          goto LAB_0040df2d;
        }
      }
      iVar4 = crt_decline_heap_allocation_retry();
      if (iVar4 == 0) goto LAB_0040dfbe;
      bVar2 = false;
      puVar5 = extraout_EDX;
    } while( true );
  }
  uVar3 = 0;
LAB_0040dfce:
  return CONCAT44(param_2,uVar3);
LAB_0040dfbe:
  DAT_00483fb0 = 0;
  (*(code *)PTR_crt_noop_thread_hook_0043e2e0)();
  uVar3 = extraout_EDX_00;
  goto LAB_0040dfce;
}

/* 00426140 | FUN_00426140 | verified
 * Allocate an aligned block from a heap arena's free list.
 */
// [UHARC function map]
// Original: FUN_00426140 @ 00426140
// Responsibility: Allocate an aligned block from a heap arena's free list.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29495: Rounds request to 8-byte
// alignment and minimum 16 bytes, searches free nodes, splits sufficiently large remainder or
// unlinks block, marks low allocation bit and returns header+4.
// [/UHARC function map]

uint * crt_heap_allocate_block(void)

{
  uint *puVar1;
  uint uVar2;
  uint in_EAX;
  uint *puVar3;
  uint uVar4;
  int unaff_EBX;
  uint uVar5;
  
  if ((in_EAX != 0) && (in_EAX <= in_EAX + 0xb)) {
    uVar4 = in_EAX + 0xb & 0xfffffff8;
    if (uVar4 < 0x10) {
      uVar4 = 0x10;
    }
    if (uVar4 <= *(uint *)(unaff_EBX + 0x14)) {
      uVar5 = *(uint *)(unaff_EBX + 0x10);
      puVar3 = *(uint **)(unaff_EBX + 0xc);
      if (uVar4 <= uVar5) {
        puVar3 = *(uint **)(unaff_EBX + 0x28);
        uVar5 = 0;
      }
      do {
        uVar2 = *puVar3;
        if (uVar4 <= uVar2) {
          *(uint *)(unaff_EBX + 0x10) = uVar5;
          *(int *)(unaff_EBX + 0x18) = *(int *)(unaff_EBX + 0x18) + 1;
          if (uVar2 - uVar4 < 0x10) {
            *(int *)(unaff_EBX + 0x1c) = *(int *)(unaff_EBX + 0x1c) + -1;
            uVar4 = puVar3[1];
            *(uint *)(unaff_EBX + 0xc) = uVar4;
            uVar5 = puVar3[2];
            *(uint *)(uVar4 + 8) = uVar5;
            *(uint *)(uVar5 + 4) = uVar4;
          }
          else {
            puVar1 = (uint *)((int)puVar3 + uVar4);
            *(uint **)(unaff_EBX + 0xc) = puVar1;
            *puVar1 = uVar2 - uVar4;
            *puVar3 = uVar4;
            uVar4 = puVar3[1];
            puVar1[1] = uVar4;
            uVar5 = puVar3[2];
            puVar1[2] = uVar5;
            *(uint **)(uVar4 + 8) = puVar1;
            *(uint **)(uVar5 + 4) = puVar1;
          }
          *(byte *)puVar3 = (byte)*puVar3 | 1;
          return puVar3 + 1;
        }
        if (uVar5 < uVar2) {
          uVar5 = uVar2;
        }
        puVar3 = (uint *)puVar3[2];
      } while (puVar3 != (uint *)(unaff_EBX + 0x20));
      *(uint *)(unaff_EBX + 0x14) = uVar5;
    }
  }
  return (uint *)0x0;
}

/* 004261f0 | FUN_004261f0 | verified
 * Free a heap block and coalesce neighboring free blocks.
 */
// [UHARC function map]
// Original: FUN_004261f0 @ 004261f0
// Responsibility: Free a heap block and coalesce neighboring free blocks.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:29559: Checks allocation bit, merges
// forward neighbor, inserts in address order, coalesces previous block and updates arena
// free-size/count statistics.
// [/UHARC function map]

void crt_heap_free_block(void)

{
  byte *pbVar1;
  uint *puVar2;
  undefined4 *in_EAX;
  uint uVar3;
  uint *puVar4;
  int iVar5;
  uint uVar6;
  int unaff_EBX;
  uint *puVar7;
  
  if (in_EAX == (undefined4 *)0x0) {
    return;
  }
  puVar7 = in_EAX + -1;
  if ((*puVar7 & 1) == 0) {
    return;
  }
  uVar6 = *puVar7 & 0xfffffffe;
  pbVar1 = (byte *)((int)puVar7 + uVar6);
  if ((*pbVar1 & 1) == 0) {
    *puVar7 = uVar6 + *(int *)pbVar1;
    if (pbVar1 == *(byte **)(unaff_EBX + 0xc)) {
      *(uint **)(unaff_EBX + 0xc) = puVar7;
    }
    uVar6 = *(uint *)(pbVar1 + 4);
    puVar4 = *(uint **)(pbVar1 + 8);
    *(uint **)(uVar6 + 8) = puVar4;
    puVar4[1] = uVar6;
    *(int *)(unaff_EBX + 0x1c) = *(int *)(unaff_EBX + 0x1c) + -1;
  }
  else {
    *puVar7 = uVar6;
    puVar4 = *(uint **)(unaff_EBX + 0xc);
    if (puVar7 < puVar4) {
      if (((uint *)puVar4[1] < puVar7) || (puVar4 = *(uint **)(unaff_EBX + 0x28), puVar7 < puVar4))
      goto LAB_004262cf;
    }
    else {
      puVar4 = (uint *)puVar4[2];
      if ((puVar7 < puVar4) ||
         (puVar4 = (uint *)(unaff_EBX + 0x20), *(uint **)(unaff_EBX + 0x24) < puVar7))
      goto LAB_004262cf;
    }
    uVar6 = *(uint *)(unaff_EBX + 0x1c);
    uVar3 = *(uint *)(unaff_EBX + 0x18) / (uVar6 + 1);
    if (uVar3 < uVar6) {
      iVar5 = uVar3 * 2;
      if (*(int *)(unaff_EBX + 0x18) - uVar6 <= uVar6) {
        iVar5 = -1;
      }
      puVar4 = (uint *)(*puVar7 + (int)puVar7);
      do {
        uVar6 = *puVar4;
        if ((uVar6 & 1) == 0) goto LAB_004262cf;
        if (uVar6 == 0xffffffff) break;
        puVar4 = (uint *)((int)puVar4 + (uVar6 & 0xfffffffe));
        iVar5 = iVar5 + -1;
      } while (iVar5 != 0);
    }
    puVar4 = *(uint **)(unaff_EBX + 0xc);
    if (puVar7 < puVar4) {
      puVar4 = *(uint **)(unaff_EBX + 0x28);
    }
    while (((puVar4 <= puVar7 && (puVar4 = (uint *)puVar4[2], puVar4 <= puVar7)) &&
           (puVar4 = (uint *)puVar4[2], puVar4 <= puVar7))) {
      puVar4 = (uint *)puVar4[2];
    }
  }
LAB_004262cf:
  puVar2 = (uint *)puVar4[1];
  uVar6 = *puVar7;
  if ((uint *)(*puVar2 + (int)puVar2) == puVar7) {
    uVar6 = uVar6 + *puVar2;
    *puVar2 = uVar6;
    if (puVar7 == *(uint **)(unaff_EBX + 0xc)) {
      *(uint **)(unaff_EBX + 0xc) = puVar2;
    }
    puVar7 = puVar2;
  }
  else {
    *(int *)(unaff_EBX + 0x1c) = *(int *)(unaff_EBX + 0x1c) + 1;
    in_EAX[1] = puVar4;
    *in_EAX = puVar2;
    puVar2[2] = (uint)puVar7;
    puVar4[1] = (uint)puVar7;
  }
  *(int *)(unaff_EBX + 0x18) = *(int *)(unaff_EBX + 0x18) + -1;
  if ((puVar7 < *(uint **)(unaff_EBX + 0xc)) && (*(uint *)(unaff_EBX + 0x10) < uVar6)) {
    *(uint *)(unaff_EBX + 0x10) = uVar6;
  }
  if (*(uint *)(unaff_EBX + 0x14) < uVar6) {
    *(uint *)(unaff_EBX + 0x14) = uVar6;
  }
  return;
}

/* 0042a8a0 | FUN_0042a8a0 | verified
 * Refresh runtime memory-availability totals from Win32.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0042a8a0 @ 0042a8a0
// Responsibility: Refresh runtime memory-availability totals from Win32.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33288: Calls GlobalMemoryStatus, copies
// available/total physical, virtual and page-file fields to 0x489200 bank, combines allocator
// statistics from 0x42d900.
// [/UHARC function map]

undefined8 __fastcall crt_query_memory_status(undefined4 param_1,uint param_2)

{
  undefined4 extraout_EDX;
  undefined8 uVar1;
  _MEMORYSTATUS local_2c;
  uint uStack_c;
  undefined4 uStack_8;
  
  uStack_c = param_2;
  uStack_8 = param_1;
  crt_heapmin(param_1,param_2);
  local_2c.dwLength = 0x20;
  GlobalMemoryStatus(&local_2c);
  DAT_00489200 = local_2c.dwAvailPhys + local_2c.dwAvailPageFile;
  _DAT_0048920c = local_2c.dwTotalVirtual;
  _DAT_00489214 = local_2c.dwAvailPhys;
  DAT_00489218 = local_2c.dwTotalPhys;
  _DAT_0048921c = local_2c.dwAvailVirtual;
  _DAT_00489220 = local_2c.dwTotalPageFile;
  _DAT_00489204 = DAT_00489200;
  _DAT_00489208 = DAT_00489200;
  _DAT_00489210 = DAT_00489200;
  uVar1 = crt_heap_free_bytes(local_2c.dwAvailPageFile,extraout_EDX);
  _DAT_00489238 = (int)uVar1;
  _DAT_00489230 = 0;
  _DAT_00489234 = DAT_00489200;
  return CONCAT44(uStack_c,(int)uVar1 + DAT_00489200);
}

/* 0042a980 | FUN_0042a980 | verified
 * Fill bytes with a repeated 32-bit pattern using aligned stores.
 */
// [UHARC function map]
// Original: FUN_0042a980 @ 0042a980
// Responsibility: Fill bytes with a repeated 32-bit pattern using aligned stores.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33320: Rotates pattern while aligning
// destination, writes repeated dwords in unrolled blocks, writes final bytes; word-fill helper
// 0x42aa50 passes duplicated halfword.
// [/UHARC function map]

void __fastcall crt_fill_repeated_dword_pattern(uint param_1,uint param_2)

{
  uint *in_EAX;
  uint *puVar1;
  uint uVar2;
  int iVar3;
  
  do {
    if (((uint)in_EAX & 3) == 0) break;
    *(char *)in_EAX = (char)param_2;
    in_EAX = (uint *)((int)in_EAX + 1);
    param_2 = param_2 >> 8 | param_2 << 0x18;
    param_1 = param_1 - 1;
  } while (param_1 != 0);
  uVar2 = param_1 >> 2;
  puVar1 = in_EAX;
  if (uVar2 != 0) {
    do {
      if (((uint)in_EAX & 0x1f) == 0) break;
      *in_EAX = param_2;
      in_EAX = in_EAX + 1;
      uVar2 = uVar2 - 1;
    } while (uVar2 != 0);
    if (uVar2 >> 2 != 0) {
      iVar3 = (uVar2 >> 2) - 1;
      if (iVar3 != 0) {
        do {
          puVar1 = in_EAX;
          *puVar1 = param_2;
          puVar1[1] = param_2;
          puVar1[2] = param_2;
          puVar1[3] = param_2;
          if (iVar3 == 1) goto LAB_0042a9d2;
          puVar1[4] = param_2;
          puVar1[5] = param_2;
          iVar3 = iVar3 + -2;
          puVar1[6] = param_2;
          puVar1[7] = param_2;
          in_EAX = puVar1 + 8;
        } while (iVar3 != 0);
        puVar1 = puVar1 + 4;
LAB_0042a9d2:
        in_EAX = puVar1 + 4;
      }
      *in_EAX = param_2;
      in_EAX[1] = param_2;
      in_EAX[2] = param_2;
      in_EAX[3] = param_2;
      in_EAX = in_EAX + 4;
    }
    uVar2 = uVar2 & 3;
    puVar1 = in_EAX;
    if (uVar2 != 0) {
      *in_EAX = param_2;
      puVar1 = in_EAX + 1;
      if (uVar2 != 1) {
        *puVar1 = param_2;
        puVar1 = in_EAX + 2;
        if (uVar2 != 2) {
          *puVar1 = param_2;
          puVar1 = in_EAX + 3;
        }
      }
    }
  }
  uVar2 = param_1 & 3;
  if (((uVar2 != 0) && (*(char *)puVar1 = (char)param_2, uVar2 != 1)) &&
     (*(char *)((int)puVar1 + 1) = (char)(param_2 >> 8), uVar2 != 2)) {
    *(char *)((int)puVar1 + 2) = (char)(param_2 >> 0x10);
  }
  return;
}

/* 0042aa50 | FUN_0042aa50 | verified
 * Fill a count of 16-bit elements with one value.
 */
// [UHARC function map]
// Original: FUN_0042aa50 @ 0042aa50
// Responsibility: Fill a count of 16-bit elements with one value.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33396: For nonzero count passes count*2
// and CONCAT22(AX,AX) to pattern fill 0x42a980; returns destination.
// [/UHARC function map]

undefined4 __fastcall crt_fill_words(undefined4 param_1,undefined4 param_2)

{
  undefined2 in_AX;
  undefined4 uVar1;
  int unaff_EBX;
  
  if (unaff_EBX == 0) {
    return param_2;
  }
  uVar1 = crt_fill_repeated_dword_pattern(unaff_EBX * 2,CONCAT22(in_AX,in_AX));
  return uVar1;
}

/* 0042b040 | FUN_0042b040 | verified
 * Link a new arena into the heap list and initialize its sentinel/free block.
 */
// [UHARC function map]
// Original: FUN_0042b040 @ 0042b040
// Responsibility: Link a new arena into the heap list and initialize its sentinel/free block.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33869: Inserts arena in address order
// under 0x437380, initializes free-list links at +0x20..+0x28, first block at +0x2c and terminal
// 0xffffffff marker.
// [/UHARC function map]

undefined8 __fastcall crt_initialize_heap_arena(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int *in_EAX;
  int *piVar2;
  
  piVar1 = (int *)0x0;
  for (piVar2 = DAT_00437380; (piVar2 != (int *)0x0 && (piVar2 <= in_EAX));
      piVar2 = (int *)piVar2[2]) {
    piVar1 = piVar2;
  }
  in_EAX[1] = (int)piVar1;
  in_EAX[2] = (int)piVar2;
  if (piVar1 == (int *)0x0) {
    DAT_00437380 = in_EAX;
  }
  else {
    piVar1[2] = (int)in_EAX;
  }
  if (piVar2 != (int *)0x0) {
    piVar2[1] = (int)in_EAX;
  }
  piVar1 = in_EAX + 8;
  piVar2 = in_EAX + 0xb;
  in_EAX[8] = 0;
  in_EAX[4] = 0;
  in_EAX[6] = 0;
  in_EAX[7] = 0;
  in_EAX[9] = (int)piVar1;
  in_EAX[10] = (int)piVar1;
  in_EAX[3] = (int)piVar1;
  *piVar2 = *in_EAX + -0x2c;
  *(undefined4 *)((int)piVar2 + *in_EAX + -0x2c) = 0xffffffff;
  return CONCAT44(param_2,piVar2);
}

/* 0042b0b8 | FUN_0042b0b8 | verified
 * Allocate and initialize another virtual-memory heap arena.
 */
// [UHARC function map]
// Original: FUN_0042b0b8 @ 0042b0b8
// Responsibility: Allocate and initialize another virtual-memory heap arena.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33908: Checks growth enable, rounds
// size through 0x42b188, VirtualAlloc with MEM_COMMIT and executable-read-write flags, initializes
// arena through 0x42b040 and releases initial block into allocator.
// [/UHARC function map]

longlong __fastcall crt_grow_heap(undefined4 param_1,uint param_2)

{
  SIZE_T in_EAX;
  undefined4 uVar1;
  uint *puVar2;
  uint uVar3;
  undefined4 extraout_ECX;
  int iVar4;
  longlong lVar5;
  undefined8 uVar6;
  
  if (DAT_00447254 == 0) {
    uVar1 = 0;
  }
  else {
    if (DAT_0043e314 == -2) {
      return (ulonglong)param_2 << 0x20;
    }
    lVar5 = crt_round_heap_growth_size(param_1,param_2);
    uVar1 = 0;
    if ((int)lVar5 != 0) {
      puVar2 = VirtualAlloc((LPVOID)0x0,in_EAX,0x1000,0x40);
      uVar1 = 0;
      if (puVar2 != (uint *)0x0) {
        uVar3 = in_EAX - 4;
        if (in_EAX < uVar3) {
          return (ulonglong)param_2 << 0x20;
        }
        if (uVar3 < 0x38) {
          return (ulonglong)param_2 << 0x20;
        }
        *puVar2 = uVar3;
        uVar6 = crt_initialize_heap_arena(extraout_ECX,puVar2);
        iVar4 = (int)((ulonglong)uVar6 >> 0x20);
        *(uint *)uVar6 = *(uint *)uVar6 | 1;
        *(undefined4 *)(iVar4 + 0x14) = 0;
        *(int *)(iVar4 + 0x18) = *(int *)(iVar4 + 0x18) + 1;
        crt_free();
        uVar1 = 1;
      }
    }
  }
  return CONCAT44(param_2,uVar1);
}

/* 0042b174 | FUN_0042b174 | probable
 * Run heap preparation then request virtual-memory growth.
 */
// [UHARC function map]
// Original: FUN_0042b174 @ 0042b174
// Responsibility: Run heap preparation then request virtual-memory growth.
// Module: runtime_heap
// Confidence: probable
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33956: Calls 0x42d830 before 0x42b0b8;
// exact synchronization/maintenance behavior of preparation is outside this body.
// [/UHARC function map]

undefined8 __fastcall crt_prepare_and_grow_heap(undefined4 param_1,undefined4 param_2)

{
  uint in_EAX;
  undefined4 extraout_ECX;
  longlong lVar1;
  
  lVar1 = crt_heapmin(param_1,in_EAX);
  lVar1 = crt_grow_heap(extraout_ECX,(uint)((ulonglong)lVar1 >> 0x20));
  return CONCAT44(param_2,(int)lVar1);
}

/* 0042b188 | FUN_0042b188 | verified
 * Compute an aligned heap-growth size with overflow checks.
 */
// [UHARC function map]
// Original: FUN_0042b188 @ 0042b188
// Responsibility: Compute an aligned heap-growth size with overflow checks.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33970: Rounds to 8 bytes, includes 0x3c
// metadata and configured minimum, then rounds to 0x1000 pages; returns success/nonzero.
// [/UHARC function map]

longlong __fastcall crt_round_heap_growth_size(undefined4 param_1,uint param_2)

{
  uint *in_EAX;
  uint uVar1;
  
  uVar1 = *in_EAX + 0xb & 0xfffffff8;
  if (uVar1 < *in_EAX) {
    return (ulonglong)param_2 << 0x20;
  }
  *in_EAX = uVar1;
  uVar1 = uVar1 + 0x3c;
  if (uVar1 < *in_EAX) {
    return (ulonglong)param_2 << 0x20;
  }
  if (uVar1 < DAT_00447258) {
    uVar1 = DAT_00447258 & 0xfffffffe;
  }
  *in_EAX = uVar1;
  if (uVar1 + 0xfff < *in_EAX) {
    return (ulonglong)param_2 << 0x20;
  }
  uVar1 = uVar1 + 0xfff >> 8 & 0xfffff0;
  *in_EAX = uVar1 << 8;
  return CONCAT44(param_2,(uint)(uVar1 != 0));
}

/* 0042b1f0 | FUN_0042b1f0 | verified
 * Return false to decline another allocation attempt after heap growth fails.
 */
// [UHARC function map]
// Original: FUN_0042b1f0 @ 0042b1f0
// Responsibility: Return false to decline another allocation attempt after heap growth fails.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:33999: Canonical PE bytes 31 c0 c3 are
// XOR EAX,EAX; RET. Allocator 0x40def0 calls this after block search and heap-growth 0x42b174 fail;
// zero branches to return failure, while nonzero would restart. Original public hook name is not
// inferred.
// [/UHARC function map]

undefined4 crt_decline_heap_allocation_retry(void)

{
  return 0;
}

/* 0042b540 | FUN_0042b540 | verified
 * Align a destination then fill with a repeated 32-bit pattern.
 */
// [UHARC function map]
// Original: FUN_0042b540 @ 0042b540
// Responsibility: Align a destination then fill with a repeated 32-bit pattern.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34273: Byte-aligns while rotating
// pattern, calls dword worker 0x42b577 and writes remaining up to three bytes.
// [/UHARC function map]

void __fastcall crt_fill_pattern_aligned(uint param_1,uint param_2)

{
  undefined1 *in_EAX;
  undefined1 *puVar1;
  uint uVar2;
  undefined1 uVar3;
  undefined6 uVar4;
  
  if (param_1 != 0) {
    do {
      if (((uint)in_EAX & 3) == 0) break;
      *in_EAX = (char)param_2;
      in_EAX = in_EAX + 1;
      param_2 = param_2 >> 8 | param_2 << 0x18;
      param_1 = param_1 - 1;
    } while (param_1 != 0);
    uVar4 = crt_fill_dwords_unrolled(param_1 >> 2,param_2);
    puVar1 = (undefined1 *)uVar4;
    uVar2 = param_1 & 3;
    if (uVar2 != 0) {
      uVar3 = (undefined1)((uint6)uVar4 >> 0x20);
      *puVar1 = uVar3;
      if ((uVar2 != 1) && (puVar1[1] = (char)((uint6)uVar4 >> 0x28), uVar2 != 2)) {
        puVar1[2] = uVar3;
      }
    }
  }
  return;
}

/* 0042b577 | FUN_0042b577 | verified
 * Fill a dword count with a repeated 32-bit value.
 */
// [UHARC function map]
// Original: FUN_0042b577 @ 0042b577
// Responsibility: Fill a dword count with a repeated 32-bit value.
// Module: runtime_heap
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34306: Aligns to 32-byte boundary,
// writes repeated groups of four/eight dwords, then tail dwords. Worker of 0x42b540.
// [/UHARC function map]

void __fastcall crt_fill_dwords_unrolled(uint param_1,undefined4 param_2)

{
  undefined4 *in_EAX;
  undefined4 *puVar1;
  int iVar2;
  uint uVar3;
  
  if (param_1 != 0) {
    do {
      if (((uint)in_EAX & 0x1f) == 0) break;
      *in_EAX = param_2;
      in_EAX = in_EAX + 1;
      param_1 = param_1 - 1;
    } while (param_1 != 0);
    if (param_1 >> 2 != 0) {
      iVar2 = (param_1 >> 2) - 1;
      if (iVar2 != 0) {
        do {
          puVar1 = in_EAX;
          *puVar1 = param_2;
          puVar1[1] = param_2;
          puVar1[2] = param_2;
          puVar1[3] = param_2;
          if (iVar2 == 1) goto LAB_0042b5b6;
          puVar1[4] = param_2;
          puVar1[5] = param_2;
          iVar2 = iVar2 + -2;
          puVar1[6] = param_2;
          puVar1[7] = param_2;
          in_EAX = puVar1 + 8;
        } while (iVar2 != 0);
        puVar1 = puVar1 + 4;
LAB_0042b5b6:
        in_EAX = puVar1 + 4;
      }
      *in_EAX = param_2;
      in_EAX[1] = param_2;
      in_EAX[2] = param_2;
      in_EAX[3] = param_2;
      in_EAX = in_EAX + 4;
    }
    uVar3 = param_1 & 3;
    if (uVar3 != 0) {
      *in_EAX = param_2;
      if (uVar3 != 1) {
        in_EAX[1] = param_2;
        if (uVar3 != 2) {
          in_EAX[2] = param_2;
        }
      }
    }
  }
  return;
}

/* 0042d830 | FUN_0042d830 | verified
 * Release completely unused heap regions.
 */
// [UHARC function map]
// Original: FUN_0042d830 @ 0042d830
// Responsibility: Release completely unused heap regions.
// Module: runtime_heap
// Confidence: verified
// Evidence: Walks heap list and recognizes a single free block spanning region size-0x2c, then
// calls 0042d8cc.; research/ghidra/exports/uharc-unpacked-decomp.c:36020; function index body size
// 60 bytes.
// [/UHARC function map]

longlong __fastcall crt_heapmin(undefined4 param_1,uint param_2)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  int *extraout_EDX;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d8)();
  piVar3 = DAT_00437380;
  while (piVar3 != (int *)0x0) {
    iVar2 = *piVar3;
    piVar1 = piVar3 + 9;
    piVar3 = (int *)piVar3[2];
    if (iVar2 + -0x2c == *(int *)*piVar1) {
      crt_unlink_heap_region((int *)*piVar1);
      piVar3 = extraout_EDX;
    }
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2e0)();
  return (ulonglong)param_2 << 0x20;
}

/* 0042d86c | FUN_0042d86c | verified
 * Release a VirtualAlloc heap region and update cached region pointers.
 */
// [UHARC function map]
// Original: FUN_0042d86c @ 0042d86c
// Responsibility: Release a VirtualAlloc heap region and update cached region pointers.
// Module: runtime_heap
// Confidence: verified
// Evidence: VirtualFree(base,0,MEM_RELEASE 0x8000), adjusts DAT_00437384/00449060 caches.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36045; function index body size 96 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_release_heap_region_memory(undefined4 param_1,undefined4 param_2)

{
  LPVOID pvVar1;
  LPVOID in_EAX;
  BOOL BVar2;
  undefined4 uVar3;
  
  pvVar1 = *(LPVOID *)((int)in_EAX + 8);
  BVar2 = VirtualFree(in_EAX,0,0x8000);
  if (BVar2 == 0) {
    uVar3 = 0xffffffff;
  }
  else {
    if (in_EAX == DAT_00437384) {
      if (pvVar1 == (LPVOID)0x0) {
        DAT_00437384 = DAT_00437380;
        DAT_00437388 = 0;
      }
      else {
        DAT_00437384 = pvVar1;
      }
    }
    if (in_EAX == DAT_00449060) {
      DAT_00449060 = (LPVOID)0x0;
    }
    uVar3 = 0;
  }
  return CONCAT44(param_2,uVar3);
}

/* 0042d8cc | FUN_0042d8cc | verified
 * Release and unlink a heap region from the doubly linked region list.
 */
// [UHARC function map]
// Original: FUN_0042d8cc @ 0042d8cc
// Responsibility: Release and unlink a heap region from the doubly linked region list.
// Module: runtime_heap
// Confidence: verified
// Evidence: Calls 0042d86c, repairs previous/next links and list head DAT_00437380.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36078; function index body size 42 bytes.
// [/UHARC function map]

void __fastcall crt_unlink_heap_region(undefined4 param_1)

{
  int iVar1;
  int in_EAX;
  int iVar2;
  undefined8 uVar3;
  
  iVar1 = *(int *)(in_EAX + 4);
  uVar3 = crt_release_heap_region_memory(param_1,*(undefined4 *)(in_EAX + 8));
  iVar2 = (int)((ulonglong)uVar3 >> 0x20);
  if ((int)uVar3 == 0) {
    if (iVar1 == 0) {
      DAT_00437380 = iVar2;
    }
    else {
      *(int *)(iVar1 + 8) = iVar2;
    }
    if (iVar2 != 0) {
      *(int *)(iVar2 + 4) = iVar1;
    }
  }
  return;
}

/* 0042d900 | FUN_0042d900 | verified
 * Sum usable free bytes across all runtime heap regions.
 */
// [UHARC function map]
// Original: FUN_0042d900 @ 0042d900
// Responsibility: Sum usable free bytes across all runtime heap regions.
// Module: runtime_heap
// Confidence: verified
// Evidence: Canonical PE 0042d920 loads each free-block size, subtracts 4, masks alignment with AND
// BL,0xf8, and adds to EDX; 0042d93e returns EDX in EAX after unlocking.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36105; function index body size 69 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_heap_free_bytes(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined4 extraout_EDX;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d8)();
  for (iVar2 = DAT_00437380; iVar2 != 0; iVar2 = *(int *)(iVar2 + 8)) {
    for (iVar1 = *(int *)(iVar2 + 0x28); iVar1 != iVar2 + 0x20; iVar1 = *(int *)(iVar1 + 8)) {
    }
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2e0)();
  return CONCAT44(param_2,extraout_EDX);
}

/* 0042ddc0 | FUN_0042ddc0 | verified
 * Resize an allocation, extending in place when possible.
 */
// [UHARC function map]
// Original: FUN_0042ddc0 @ 0042ddc0
// Responsibility: Resize an allocation, extending in place when possible.
// Module: runtime_heap
// Confidence: verified
// Evidence: NULL -> malloc, size zero -> free, msize/expand helpers, allocate-copy-free fallback.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36275; function index body size 126 bytes.
// [/UHARC function map]

int * __fastcall crt_realloc(undefined4 param_1,int param_2)

{
  int *in_EAX;
  uint uVar1;
  int *piVar2;
  undefined4 extraout_ECX;
  uint uVar3;
  undefined4 extraout_EDX;
  int *piVar4;
  undefined8 uVar5;
  
  if (in_EAX == (int *)0x0) {
    uVar5 = crt_malloc(param_2,param_2);
    piVar2 = (int *)uVar5;
  }
  else {
    if (param_2 == 0) {
      crt_free();
      return (int *)0x0;
    }
    uVar1 = crt_msize();
    piVar2 = crt_expand();
    if (piVar2 == (int *)0x0) {
      uVar5 = crt_malloc(extraout_ECX,extraout_EDX);
      piVar2 = (int *)uVar5;
      if (piVar2 == (int *)0x0) {
        crt_expand();
      }
      else {
        piVar4 = piVar2;
        for (uVar3 = uVar1 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
          *piVar4 = *in_EAX;
          in_EAX = in_EAX + 1;
          piVar4 = piVar4 + 1;
        }
        for (uVar1 = uVar1 & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
          *(char *)piVar4 = (char)*in_EAX;
          in_EAX = (int *)((int)in_EAX + 1);
          piVar4 = (int *)((int)piVar4 + 1);
        }
        crt_free();
      }
    }
  }
  return piVar2;
}

/* 0042ed30 | FUN_0042ed30 | probable
 * Allocate zero-initialized memory.
 */
// [UHARC function map]
// Original: FUN_0042ed30 @ 0042ed30
// Responsibility: Allocate zero-initialized memory.
// Module: runtime_heap
// Confidence: probable
// Evidence: Calls 0040def0 and memset 0040e3f0 on success; register-only size multiplication is not
// visible in the export.; research/ghidra/exports/uharc-unpacked-decomp.c:37167; function index
// body size 24 bytes.
// [/UHARC function map]

void __fastcall crt_calloc(undefined4 param_1,undefined4 param_2)

{
  undefined4 extraout_ECX;
  undefined8 uVar1;
  
  uVar1 = crt_malloc(param_1,param_2);
  if ((int)uVar1 != 0) {
    crt_memset(extraout_ECX,0);
  }
  return;
}

/* 0042f550 | FUN_0042f550 | verified
 * Return the usable byte size of an allocated heap block.
 */
// [UHARC function map]
// Original: FUN_0042f550 @ 0042f550
// Responsibility: Return the usable byte size of an allocated heap block.
// Module: runtime_heap
// Confidence: verified
// Evidence: Reads block header at pointer-4, masks allocation flag bit and subtracts four bytes.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37462; function index body size 11 bytes.
// [/UHARC function map]

int crt_msize(void)

{
  int in_EAX;
  
  return (*(uint *)(in_EAX + -4) & 0xfffffffe) - 4;
}

/* 0042f560 | FUN_0042f560 | verified
 * Resize an allocation in place under heap locks.
 */
// [UHARC function map]
// Original: FUN_0042f560 @ 0042f560
// Responsibility: Resize an allocation in place under heap locks.
// Module: runtime_heap
// Confidence: verified
// Evidence: Calls 0042f59c and returns original pointer on status zero, otherwise null.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37472; function index body size 75 bytes.
// [/UHARC function map]

int * crt_expand(void)

{
  int *in_EAX;
  int iVar1;
  uint uStack_10;
  
  (*(code *)PTR_crt_noop_thread_hook_0043e2d8)();
  iVar1 = crt_resize_heap_block_in_place(&uStack_10,in_EAX);
  if (iVar1 == 0) {
    (*(code *)PTR_crt_noop_thread_hook_0043e2e0)();
    return in_EAX;
  }
  (*(code *)PTR_crt_noop_thread_hook_0043e2e0)();
  return (int *)0x0;
}

/* 0042f59c | FUN_0042f59c | verified
 * Shrink a heap block or extend it into adjacent free blocks.
 */
// [UHARC function map]
// Original: FUN_0042f59c @ 0042f59c
// Responsibility: Shrink a heap block or extend it into adjacent free blocks.
// Module: runtime_heap
// Confidence: verified
// Evidence: Aligned size rounding, block splitting, adjacent free-list unlinking, end-of-region
// status 2 and used-neighbor status 1.; research/ghidra/exports/uharc-unpacked-decomp.c:37491;
// function index body size 428 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_resize_heap_block_in_place(uint *param_1,int *param_2)

{
  uint *puVar1;
  uint uVar2;
  int iVar3;
  short in_AX;
  uint uVar4;
  uint uVar5;
  uint *puVar6;
  uint uVar7;
  uint unaff_EBX;
  undefined4 uVar8;
  int *unaff_ESI;
  short in_DS;
  
  uVar4 = unaff_EBX + 0xb & 0xfffffff8;
  if (uVar4 < unaff_EBX) {
    uVar4 = 0xffffffff;
  }
  else if (uVar4 < 0x10) {
    uVar4 = 0x10;
  }
  puVar1 = (uint *)(param_2 + -1);
  uVar7 = *puVar1 & 0xfffffffe;
  if (uVar7 < uVar4) {
    uVar4 = uVar4 - uVar7;
    puVar6 = (uint *)((int)puVar1 + uVar7);
    while( true ) {
      *param_1 = uVar4;
      uVar7 = *puVar6;
      if (uVar7 == 0xffffffff) break;
      if ((uVar7 & 1) != 0) {
        return 1;
      }
      uVar4 = puVar6[2];
      uVar2 = puVar6[1];
      if (in_DS == in_AX) {
        iVar3 = DAT_00437380[2];
        unaff_ESI = DAT_00437380;
        while ((iVar3 != 0 &&
               ((param_2 < unaff_ESI || ((int *)(*unaff_ESI + (int)unaff_ESI) <= param_2))))) {
          unaff_ESI = (int *)unaff_ESI[2];
          iVar3 = unaff_ESI[2];
        }
      }
      if (puVar6 == (uint *)unaff_ESI[3]) {
        unaff_ESI[3] = ((uint *)unaff_ESI[3])[1];
      }
      if (*param_1 <= uVar7) {
        uVar5 = uVar7 - *param_1;
        if (0xf < uVar5) {
          puVar6 = (uint *)((int)puVar6 + *param_1);
          *puVar6 = uVar5;
          puVar6[1] = uVar2;
          puVar6[2] = uVar4;
          *(uint **)(uVar2 + 8) = puVar6;
          *(uint **)(uVar4 + 4) = puVar6;
          *puVar1 = *puVar1 + *param_1;
          DAT_00483fb1 = 0;
          return 0;
        }
      }
      *(uint *)(uVar2 + 8) = uVar4;
      *(uint *)(uVar4 + 4) = uVar2;
      *puVar1 = *puVar1 + uVar7;
      unaff_ESI[7] = unaff_ESI[7] + -1;
      DAT_00483fb1 = 0;
      if (*param_1 <= uVar7) goto LAB_0042f73d;
      uVar4 = *param_1 - uVar7;
      puVar6 = (uint *)((int)puVar6 + uVar7);
    }
    uVar8 = 2;
  }
  else {
    if (0xf < uVar7 - uVar4) {
      *puVar1 = uVar4 | 1;
      *(uint *)((int)puVar1 + uVar4) = uVar7 - uVar4 | 1;
      if (in_DS == in_AX) {
        iVar3 = DAT_00437380[2];
        unaff_ESI = DAT_00437380;
        while ((iVar3 != 0 &&
               ((param_2 < unaff_ESI || ((int *)(*unaff_ESI + (int)unaff_ESI) <= param_2))))) {
          unaff_ESI = (int *)unaff_ESI[2];
          iVar3 = unaff_ESI[2];
        }
      }
      unaff_ESI[6] = unaff_ESI[6] + 1;
      crt_free();
    }
LAB_0042f73d:
    uVar8 = 0;
  }
  return uVar8;
}
