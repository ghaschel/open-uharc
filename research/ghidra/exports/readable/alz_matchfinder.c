/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00413530 | FUN_00413530 | verified
 * Apply the length/distance and recency acceptance gate to current versus lookahead matches.
 */
// [UHARC function map]
// Original: FUN_00413530 @ 00413530
// Responsibility: Apply the length/distance and recency acceptance gate to current versus lookahead
// matches.
// Module: alz_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16795: Compares lengths
// 0x45ecbe/0x45ecb6 and distances 0x45cb8c/0x45cb6c with tables 0x439834/0x439884/0x439a10;
// corresponds to alz_lm413530_gate in src/alz.c.
// [/UHARC function map]

undefined8 __fastcall alz_accept_lazy_match(undefined4 param_1,undefined4 param_2)

{
  uint in_EAX;
  uint uVar1;
  
  if (1 < DAT_0045ecbe) {
    if (DAT_0045ecb6 <= DAT_0045ecbe) {
      if (((DAT_0045ecb9 == '\x01') && (DAT_0045ecb2 == '\x01')) &&
         (in_EAX = (uint)DAT_0045ecbe - (uint)DAT_0045ecb6, in_EAX < 4)) {
        uVar1 = DAT_0045cb8c >> ((&DAT_00439a10)[in_EAX] & 0x1f);
        uVar1 = CONCAT31((int3)(uVar1 >> 8),uVar1 <= DAT_0045cb6c);
      }
      else if ((DAT_0045ecb9 == '\x01') && (DAT_0045ecb2 != '\x01')) {
        uVar1 = (uint)DAT_0045ecbe - (uint)DAT_0045ecb6;
        DAT_0045ecb9 = '\x01';
        if (4 < uVar1) {
          uVar1 = 4;
        }
        uVar1 = CONCAT31((int3)(DAT_0045cb8c >> 8),
                         DAT_0045cb8c <
                         *(uint *)(&DAT_00439834 +
                                  uVar1 * 0x10 +
                                  (uint)(byte)(&DAT_00439794)[(uint)DAT_0045ecb3 * 4] * 4));
      }
      else {
        uVar1 = CONCAT31((int3)(in_EAX >> 8),1);
      }
      goto LAB_004135c5;
    }
    in_EAX = (uint)CONCAT21((short)(in_EAX >> 0x10),DAT_0045ecb2) << 8;
    if (DAT_0045ecb2 == '\x01') {
      in_EAX = (uint)DAT_0045ecb6 - (uint)DAT_0045ecbe;
      if (DAT_0045ecb9 != '\x01') {
        if (7 < in_EAX) {
          in_EAX = 7;
        }
        uVar1 = CONCAT31((int3)(DAT_0045cb6c >> 8),
                         *(uint *)(&DAT_00439884 +
                                  in_EAX * 0x10 +
                                  (uint)(byte)(&DAT_00439794)[(uint)DAT_0045ecbb * 4] * 4) <=
                         DAT_0045cb6c);
        goto LAB_004135c5;
      }
      if (in_EAX < 6) {
        uVar1 = DAT_0045cb6c >> ((&DAT_00439a14)[in_EAX] & 0x1f);
        uVar1 = CONCAT31((int3)(uVar1 >> 8),DAT_0045cb8c < uVar1);
        goto LAB_004135c5;
      }
    }
    else if ((DAT_0045ecb9 == '\x02') && (DAT_0045ecb2 != '\x02')) {
      uVar1 = (uint)((int)((uint)DAT_0045ecb6 - (uint)DAT_0045ecbe) < 3);
      goto LAB_004135c5;
    }
  }
  uVar1 = in_EAX & 0xffffff00;
LAB_004135c5:
  return CONCAT44(param_2,uVar1);
}

/* 004136a0 | FUN_004136a0 | verified
 * Advance the current match state and search the next position.
 */
// [UHARC function map]
// Original: FUN_004136a0 @ 004136a0
// Responsibility: Advance the current match state and search the next position.
// Module: alz_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16857: Copies lookahead to current
// state, caps lookahead at 255, calculates three-byte hash, calls recent search 0x413920,
// binary-tree search 0x413a60, refinement 0x4137a0 and lazy acceptance 0x413530. Native
// alz_find_match_legacy mirrors pipeline.
// [/UHARC function map]

void alz_find_next_match(void)

{
  uint uVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined8 uVar2;
  
  DAT_0045cb8c = DAT_0045cb6c;
  DAT_0045ecbe = DAT_0045ecb6;
  DAT_0045ecbb = DAT_0045ecb3;
  DAT_0045cb6c = 0xffffffff;
  DAT_0045ecb9 = DAT_0045ecb2;
  DAT_0045ecb6 = 0;
  DAT_0045ecb3 = 0xff;
  uVar1 = (DAT_00483fc4 - DAT_0045dc9c) - 1;
  DAT_0045ecb2 = 1;
  if (0xff < uVar1) {
    uVar1 = 0xff;
  }
  DAT_0045ecb4 = (undefined1)uVar1;
  DAT_0045cb78 = DAT_0045dcac + 1U & DAT_0045dcc4;
  DAT_0045cb70 = (byte *)(DAT_004373bc + DAT_0045cb78);
  DAT_0045cb74 = (uint)DAT_0045cb70[2] << 10 ^ (uint)*DAT_0045cb70 ^ (uint)DAT_0045cb70[1] << 5;
  alz_find_recent_distance_match();
  DAT_0045ecb8 = 2;
  crt_memset(extraout_ECX,0);
  alz_find_and_insert_tree_match();
  if (DAT_0045ecb8 < 3) {
    uVar2 = alz_accept_lazy_match(extraout_ECX_00,extraout_EDX);
    DAT_0045ecb5 = (char)uVar2;
    return;
  }
  alz_refine_match_by_distance();
  uVar2 = alz_accept_lazy_match(extraout_ECX_01,extraout_EDX_00);
  DAT_0045ecb5 = (char)uVar2;
  return;
}

/* 004137a0 | FUN_004137a0 | verified
 * Refine explicit-distance matches using length-dependent distance bounds.
 */
// [UHARC function map]
// Original: FUN_004137a0 @ 004137a0
// Responsibility: Refine explicit-distance matches using length-dependent distance bounds.
// Module: alz_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16901: Rejects short matches beyond
// 256/4096/65536/1048576, descends lengths using 0x439a1c shifts and adopts distance according to
// recency bounds 0x4397d4. src/alz.c contains corresponding refinement.
// [/UHARC function map]

void alz_refine_match_by_distance(void)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  
  uVar5 = (uint)DAT_0045ecb8;
  if (0xff < DAT_004490bc) {
    DAT_004490bc = 0;
  }
  if (0xfff < DAT_004490c0) {
    DAT_004490c0 = 0;
  }
  if (0xffff < DAT_004490c4) {
    DAT_004490c4 = 0;
  }
  if (0xfffff < DAT_004490c8) {
    DAT_004490c8 = 0;
  }
  if (*(int *)(&DAT_004490b0 + (uint)DAT_0045ecb8 * 4) == 0) {
    DAT_0045ecb8 = 0;
  }
  uVar2 = *(uint *)(&DAT_004490b0 + uVar5 * 4);
  iVar3 = uVar5 * 4;
  while( true ) {
    uVar5 = uVar5 - 1;
    iVar4 = iVar3 + -4;
    if ((uVar5 < 3) ||
       (uVar2 = uVar2 >> ((&DAT_00439a1c)[iVar4 + (uint)(0x1fffff < uVar2) * 0x400] & 0x1f),
       uVar2 == 0)) break;
    uVar1 = *(uint *)(&DAT_004490ac + iVar3);
    iVar3 = iVar4;
    if ((uVar1 != 0) && (uVar1 < uVar2)) {
      DAT_0045ecb8 = (byte)uVar5;
      uVar2 = uVar1;
    }
  }
  if (DAT_0045ecb2 == '\x01') {
LAB_004138e7:
    DAT_0045ecb3 = 0xff;
    DAT_0045cb6c = *(undefined4 *)(&DAT_004490b0 + (uint)DAT_0045ecb8 * 4);
    DAT_0045ecb2 = 1;
    DAT_0045ecb6 = DAT_0045ecb8;
    return;
  }
  if (DAT_0045ecb6 < DAT_0045ecb8) {
    uVar5 = (uint)DAT_0045ecb8 - (uint)DAT_0045ecb6;
    if ((5 < uVar5) ||
       (*(uint *)(&DAT_004490b0 + (uint)DAT_0045ecb8 * 4) <
        *(uint *)(&DAT_004397d4 +
                 *(int *)(&DAT_00439794 + (uint)DAT_0045ecb3 * 4) * 4 + uVar5 * 0x10)))
    goto LAB_004138e7;
  }
  return;
}

/* 00413920 | FUN_00413920 | verified
 * Search twelve recent distances for the longest allowed match.
 */
// [UHARC function map]
// Original: FUN_00413920 @ 00413920
// Responsibility: Search twelve recent distances for the longest allowed match.
// Module: alz_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:16962: Iterates slots 0..11 from
// 0x439904, compares ring bytes up to capped length, replaces only on strictly longer matches and
// assigns token type 2 or 3. Matches native recent-distance search.
// [/UHARC function map]

void alz_find_recent_distance_match(void)

{
  byte bVar1;
  byte bVar2;
  char cVar3;
  uint uVar4;
  byte bVar5;
  char *pcVar6;
  uint uVar7;
  char *pcVar8;
  int iVar9;
  int iVar10;
  
  uVar4 = (uint)DAT_0045ecb6 << 8;
  if (DAT_0045ecb4 < 2) {
LAB_00413983:
    DAT_0045ecb6 = (char)(uVar4 >> 8);
    return;
  }
  uVar4 = (uint)DAT_0045ecb6 << 8;
LAB_00413937:
  iVar10 = (uVar4 & 0xff) * 4;
  iVar9 = *(int *)(DAT_00439904 + iVar10);
  if (iVar9 != -1) {
    bVar2 = (byte)(uVar4 >> 8);
    uVar7 = DAT_0045dcc4 & DAT_0045cb78 - iVar9;
    if (DAT_0045cb70[bVar2] != *(char *)(DAT_004373bc + bVar2 + uVar7)) goto LAB_0041397c;
    pcVar8 = (char *)(uVar7 + DAT_004373bc);
    pcVar6 = DAT_0045cb70;
    bVar1 = DAT_0045ecb4;
    do {
      if (bVar1 < 8) {
        iVar9 = (int)pcVar8 - (int)pcVar6;
        cVar3 = *pcVar6;
        goto LAB_004139ff;
      }
      bVar5 = bVar1;
      if (((((*pcVar6 != *pcVar8) || (bVar5 = bVar1 - 1, pcVar6[1] != pcVar8[1])) ||
           (bVar5 = bVar1 - 2, pcVar6[2] != pcVar8[2])) ||
          ((bVar5 = bVar1 - 3, pcVar6[3] != pcVar8[3] || (bVar5 = bVar1 - 4, pcVar6[4] != pcVar8[4])
           ))) || ((bVar5 = bVar1 - 5, pcVar6[5] != pcVar8[5] ||
                   ((bVar5 = bVar1 - 6, pcVar6[6] != pcVar8[6] ||
                    (bVar5 = bVar1 - 7, pcVar6[7] != pcVar8[7])))))) break;
      pcVar6 = pcVar6 + 8;
      pcVar8 = pcVar8 + 8;
      bVar1 = bVar1 - 8;
      bVar5 = bVar1;
    } while (bVar1 != 0);
    goto LAB_00413a0c;
  }
  goto LAB_0041397c;
  while( true ) {
    cVar3 = pcVar6[1];
    pcVar6 = pcVar6 + 1;
    bVar1 = bVar1 - 1;
    bVar5 = bVar1;
    if (bVar1 == 0) break;
LAB_004139ff:
    bVar5 = bVar1;
    if (cVar3 != pcVar6[iVar9]) break;
  }
LAB_00413a0c:
  cVar3 = (char)uVar4;
  bVar5 = DAT_0045ecb4 - bVar5;
  if (bVar2 < bVar5) {
    uVar4 = (uint)CONCAT11(bVar5,cVar3);
    DAT_0045cb6c = *(undefined4 *)(iVar10 + DAT_00439904);
    DAT_0045ecb2 = (cVar3 != '\0') + '\x02';
    DAT_0045ecb3 = cVar3;
    if (DAT_0045ecb4 <= bVar5) goto LAB_00413983;
  }
LAB_0041397c:
  bVar2 = (char)uVar4 + 1;
  uVar4 = CONCAT31((int3)(uVar4 >> 8),bVar2);
  if (0xb < bVar2) goto LAB_00413983;
  goto LAB_00413937;
}

/* 00413a60 | FUN_00413a60 | verified
 * Search and insert into the binary match tree while recording candidate distances by length.
 */
// [UHARC function map]
// Original: FUN_00413a60 @ 00413a60
// Responsibility: Search and insert into the binary match tree while recording candidate distances
// by length.
// Module: alz_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:17043: Walks left/right children in
// 0x4373c4 from hash roots, compares bytes, populates previously empty 0x4490b0 length slots and
// enforces depth/window limits. Native alz.c describes the same Okumura-style tree walk.
// [/UHARC function map]

void alz_find_and_insert_tree_match(void)

{
  byte bVar1;
  char cVar2;
  byte bVar3;
  uint *puVar4;
  int iVar5;
  uint *puVar6;
  uint uVar7;
  uint uVar8;
  char *pcVar9;
  int iVar10;
  char *pcVar11;
  int iVar12;
  uint *puVar13;
  byte local_24;
  char local_20;
  byte local_1c;
  
  uVar8 = DAT_0045dc98 + 1;
  puVar4 = (uint *)(DAT_0045cb74 * 4 + DAT_004373c0);
  iVar12 = DAT_0045cb78 * 8;
  uVar7 = *puVar4;
  *puVar4 = uVar8;
  puVar13 = (uint *)(iVar12 + DAT_004373c4);
  local_20 = DAT_00439908;
  puVar4 = puVar13 + 1;
  *puVar13 = 0xffffffff;
  DAT_0045dc98 = uVar8;
  *puVar4 = 0xffffffff;
  iVar12 = DAT_0045cb70;
  if ((uVar7 == 0xffffffff) || (DAT_0045dcbc < uVar8 - uVar7)) {
    return;
  }
  local_24 = 0;
  local_1c = 0;
  bVar1 = 0;
LAB_00413ae6:
  uVar8 = DAT_0045dcc4 & uVar7;
  iVar10 = uVar8 + DAT_004373bc;
  pcVar11 = (char *)(iVar10 + (uint)bVar1);
  pcVar9 = (char *)(iVar12 + (uint)bVar1);
  bVar1 = -bVar1 - 1;
  do {
    if (bVar1 < 8) {
      iVar5 = (int)pcVar11 - (int)pcVar9;
      cVar2 = *pcVar9;
      goto LAB_00413b73;
    }
    bVar3 = bVar1;
    if ((((*pcVar9 != *pcVar11) || (bVar3 = bVar1 - 1, pcVar9[1] != pcVar11[1])) ||
        (bVar3 = bVar1 - 2, pcVar9[2] != pcVar11[2])) ||
       (((bVar3 = bVar1 - 3, pcVar9[3] != pcVar11[3] || (bVar3 = bVar1 - 4, pcVar9[4] != pcVar11[4])
         ) || ((bVar3 = bVar1 - 5, pcVar9[5] != pcVar11[5] ||
               ((bVar3 = bVar1 - 6, pcVar9[6] != pcVar11[6] ||
                (bVar3 = bVar1 - 7, pcVar9[7] != pcVar11[7])))))))) break;
    pcVar9 = pcVar9 + 8;
    pcVar11 = pcVar11 + 8;
    bVar1 = bVar1 - 8;
    bVar3 = bVar1;
  } while (bVar1 != 0);
  goto LAB_00413b80;
  while( true ) {
    cVar2 = pcVar9[1];
    pcVar9 = pcVar9 + 1;
    bVar1 = bVar1 - 1;
    bVar3 = bVar1;
    if (bVar1 == 0) break;
LAB_00413b73:
    bVar3 = bVar1;
    if (cVar2 != pcVar9[iVar5]) break;
  }
LAB_00413b80:
  bVar3 = -bVar3 - 1;
  bVar1 = bVar3;
  if (DAT_0045ecb4 < bVar3) {
    bVar1 = DAT_0045ecb4;
  }
  if ((*(int *)(&DAT_004490b0 + (uint)bVar1 * 4) == 0) &&
     (*(uint *)(&DAT_004490b0 + (uint)bVar1 * 4) = DAT_0045dc98 - uVar7, DAT_0045ecb8 < bVar1)) {
    DAT_0045ecb8 = bVar1;
  }
  iVar5 = uVar8 * 8;
  if (bVar3 == 0xff) {
    puVar6 = (uint *)(iVar5 + DAT_004373c4);
    *puVar13 = *puVar6;
    *puVar4 = puVar6[1];
    return;
  }
  if (*(byte *)(iVar12 + (uint)bVar3) < *(byte *)((uint)bVar3 + iVar10)) {
    *puVar4 = uVar7;
    puVar4 = (uint *)(DAT_004373c4 + iVar5);
    uVar7 = *puVar4;
    local_1c = bVar3;
  }
  else {
    *puVar13 = uVar7;
    puVar13 = (uint *)(DAT_004373c4 + iVar5 + 4);
    uVar7 = *puVar13;
    local_24 = bVar3;
  }
  bVar1 = local_1c;
  if (local_24 <= local_1c) {
    bVar1 = local_24;
  }
  local_20 = local_20 + -1;
  if (((local_20 == '\0') || (uVar7 == 0xffffffff)) || (DAT_0045dcbc < DAT_0045dc98 - uVar7)) {
    *puVar13 = 0xffffffff;
    *puVar4 = 0xffffffff;
    return;
  }
  goto LAB_00413ae6;
}

/* 00413c80 | FUN_00413c80 | verified
 * Advance and insert a window position into the match tree without selecting a match.
 */
// [UHARC function map]
// Original: FUN_00413c80 @ 00413c80
// Responsibility: Advance and insert a window position into the match tree without selecting a
// match.
// Module: alz_matchfinder
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:17160: Computes next-position hash,
// links left/right children using the same comparison/depth logic as 0x413a60 but does not produce
// its per-length candidates; called during skipped/deferred positions by 0x412f70.
// [/UHARC function map]

void alz_insert_tree_position(void)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  byte *pbVar4;
  int iVar5;
  uint *puVar6;
  uint uVar7;
  int iVar8;
  byte *pbVar9;
  uint *puVar10;
  byte *pbVar11;
  uint *puVar12;
  char local_24;
  byte local_20;
  byte local_1c;
  
  DAT_0045cb78 = DAT_0045dcac + 1U & DAT_0045dcc4;
  pbVar4 = (byte *)(DAT_004373bc + DAT_0045cb78);
  DAT_0045cb74 = (uint)pbVar4[2] << 10 ^ (uint)pbVar4[1] << 5 ^ (uint)*pbVar4;
  DAT_0045dc98 = DAT_0045dc98 + 1;
  puVar10 = (uint *)(DAT_0045cb74 * 4 + DAT_004373c0);
  iVar8 = DAT_0045cb78 * 8;
  uVar7 = *puVar10;
  *puVar10 = DAT_0045dc98;
  local_24 = DAT_00439908;
  puVar12 = (uint *)(DAT_004373c4 + iVar8);
  puVar10 = puVar12 + 1;
  *puVar12 = 0xffffffff;
  *puVar10 = 0xffffffff;
  if ((uVar7 == 0xffffffff) || (DAT_0045dcbc < DAT_0045dc98 - uVar7)) {
    return;
  }
  local_20 = 0;
  local_1c = 0;
  bVar2 = 0;
LAB_00413d40:
  iVar8 = (DAT_0045dcc4 & uVar7) + DAT_004373bc;
  pbVar11 = (byte *)(iVar8 + (uint)bVar2);
  pbVar9 = pbVar4 + bVar2;
  bVar2 = -bVar2 - 1;
  do {
    if (bVar2 < 8) {
      iVar5 = (int)pbVar11 - (int)pbVar9;
      bVar1 = *pbVar9;
      goto LAB_00413dcf;
    }
    bVar3 = bVar2;
    if ((((*pbVar9 != *pbVar11) || (bVar3 = bVar2 - 1, pbVar9[1] != pbVar11[1])) ||
        (bVar3 = bVar2 - 2, pbVar9[2] != pbVar11[2])) ||
       (((bVar3 = bVar2 - 3, pbVar9[3] != pbVar11[3] || (bVar3 = bVar2 - 4, pbVar9[4] != pbVar11[4])
         ) || ((bVar3 = bVar2 - 5, pbVar9[5] != pbVar11[5] ||
               ((bVar3 = bVar2 - 6, pbVar9[6] != pbVar11[6] ||
                (bVar3 = bVar2 - 7, pbVar9[7] != pbVar11[7])))))))) break;
    pbVar9 = pbVar9 + 8;
    pbVar11 = pbVar11 + 8;
    bVar2 = bVar2 - 8;
    bVar3 = bVar2;
  } while (bVar2 != 0);
  goto LAB_00413ddc;
  while( true ) {
    bVar1 = pbVar9[1];
    pbVar9 = pbVar9 + 1;
    bVar2 = bVar2 - 1;
    bVar3 = bVar2;
    if (bVar2 == 0) break;
LAB_00413dcf:
    bVar3 = bVar2;
    if (bVar1 != pbVar9[iVar5]) break;
  }
LAB_00413ddc:
  bVar2 = -bVar3 - 1;
  iVar5 = (DAT_0045dcc4 & uVar7) * 8;
  if (bVar2 == 0xff) {
    puVar6 = (uint *)(iVar5 + DAT_004373c4);
    *puVar12 = *puVar6;
    *puVar10 = puVar6[1];
    return;
  }
  if (pbVar4[bVar2] < *(byte *)(iVar8 + (uint)bVar2)) {
    *puVar10 = uVar7;
    puVar10 = (uint *)(DAT_004373c4 + iVar5);
    uVar7 = *puVar10;
    local_1c = bVar2;
  }
  else {
    *puVar12 = uVar7;
    puVar12 = (uint *)(DAT_004373c4 + iVar5 + 4);
    uVar7 = *puVar12;
    local_20 = bVar2;
  }
  bVar2 = local_1c;
  if (local_20 <= local_1c) {
    bVar2 = local_20;
  }
  local_24 = local_24 + -1;
  if (((local_24 == '\0') || (uVar7 == 0xffffffff)) || (DAT_0045dcbc < DAT_0045dc98 - uVar7)) {
    *puVar12 = 0xffffffff;
    *puVar10 = 0xffffffff;
    return;
  }
  goto LAB_00413d40;
}
