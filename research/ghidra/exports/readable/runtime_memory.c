/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040e3f0 | FUN_0040e3f0 | verified
 * Fill a byte range with a repeated byte.
 */
// [UHARC function map]
// Original: FUN_0040e3f0 @ 0040e3f0
// Responsibility: Fill a byte range with a repeated byte.
// Module: runtime_memory
// Confidence: verified
// Evidence: Replicates param_2 into all four bytes and calls fill backend 0042b540; preserves
// original destination.; research/ghidra/exports/uharc-unpacked-decomp.c:12877; function index body
// size 24 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_memset(undefined4 param_1,undefined1 param_2)

{
  undefined4 in_EAX;
  uint unaff_EBX;
  
  crt_fill_pattern_aligned(unaff_EBX,CONCAT31(CONCAT21(CONCAT11(param_2,param_2),param_2),param_2));
  return in_EAX;
}

/* 0042d7e0 | FUN_0042d7e0 | verified
 * Copy memory safely when source and destination overlap.
 */
// [UHARC function map]
// Original: FUN_0042d7e0 @ 0042d7e0
// Responsibility: Copy memory safely when source and destination overlap.
// Module: runtime_memory
// Confidence: verified
// Evidence: Detects destination inside source range, copies backward in that case, otherwise
// forward dwords and bytes.; research/ghidra/exports/uharc-unpacked-decomp.c:35973; function index
// body size 77 bytes.
// [/UHARC function map]

void __fastcall crt_memmove(undefined4 param_1,undefined4 *param_2)

{
  undefined4 *in_EAX;
  uint uVar1;
  uint unaff_EBX;
  undefined4 *puVar2;
  undefined2 *puVar3;
  
  if (param_2 != in_EAX) {
    if ((param_2 < in_EAX) && (in_EAX < (undefined4 *)((int)param_2 + unaff_EBX))) {
      uVar1 = unaff_EBX >> 1;
      puVar2 = (undefined4 *)((int)param_2 + unaff_EBX);
      puVar3 = (undefined2 *)((int)in_EAX + unaff_EBX);
      while( true ) {
        if (uVar1 == 0) break;
        uVar1 = uVar1 - 1;
        puVar3[-1] = *(undefined2 *)((int)puVar2 - 2U);
        puVar2 = (undefined4 *)((int)puVar2 - 2U);
        puVar3 = puVar3 + -1;
      }
      uVar1 = (uint)((unaff_EBX & 1) != 0);
      while( true ) {
        puVar3 = (undefined2 *)((int)puVar3 + -1);
        puVar2 = (undefined4 *)((int)puVar2 - 1);
        if (uVar1 == 0) break;
        uVar1 = uVar1 - 1;
        *(undefined1 *)puVar3 = *(undefined1 *)puVar2;
      }
      return;
    }
    for (uVar1 = unaff_EBX >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
      *in_EAX = *param_2;
      param_2 = param_2 + 1;
      in_EAX = in_EAX + 1;
    }
    for (uVar1 = unaff_EBX & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
      *(undefined1 *)in_EAX = *(undefined1 *)param_2;
      param_2 = (undefined4 *)((int)param_2 + 1);
      in_EAX = (undefined4 *)((int)in_EAX + 1);
    }
  }
  return;
}

/* 0042efe0 | FUN_0042efe0 | verified
 * Copy a nonoverlapping byte range.
 */
// [UHARC function map]
// Original: FUN_0042efe0 @ 0042efe0
// Responsibility: Copy a nonoverlapping byte range.
// Module: runtime_memory
// Confidence: verified
// Evidence: Forward dword copy plus byte remainder, returns original destination.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37285; function index body size 37 bytes.
// [/UHARC function map]

undefined4 * __fastcall crt_memcpy(undefined4 param_1,undefined4 *param_2)

{
  undefined4 *in_EAX;
  uint uVar1;
  uint unaff_EBX;
  undefined4 *puVar2;
  
  puVar2 = in_EAX;
  for (uVar1 = unaff_EBX >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
    *puVar2 = *param_2;
    param_2 = param_2 + 1;
    puVar2 = puVar2 + 1;
  }
  for (uVar1 = unaff_EBX & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
    *(undefined1 *)puVar2 = *(undefined1 *)param_2;
    param_2 = (undefined4 *)((int)param_2 + 1);
    puVar2 = (undefined4 *)((int)puVar2 + 1);
  }
  return in_EAX;
}
