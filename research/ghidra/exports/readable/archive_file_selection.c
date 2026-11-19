/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00401d90 | FUN_00401d90 | verified
 * Check file attributes against required and excluded masks.
 */
// [UHARC function map]
// Original: FUN_00401d90 @ 00401d90
// Responsibility: Check file attributes against required and excluded masks.
// Module: archive_file_selection
// Confidence: verified
// Evidence: Tests (in_AL & DAT_00437008)==0 and (~in_AL & DAT_00437009)==0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:2278; function index body size 39 bytes.
// [/UHARC function map]

undefined8 __fastcall archive_match_attribute_masks(undefined4 param_1,undefined4 param_2)

{
  byte in_AL;
  
  return CONCAT44(param_2,(uint)((in_AL & DAT_00437008) == 0 && (~in_AL & DAT_00437009) == 0));
}

/* 00401dc0 | FUN_00401dc0 | probable
 * Check a filesystem candidate against the configured exclusion-pattern list.
 */
// [UHARC function map]
// Original: FUN_00401dc0 @ 00401dc0
// Responsibility: Check a filesystem candidate against the configured exclusion-pattern list.
// Module: archive_file_selection
// Confidence: probable
// Evidence: Walks DAT_00448144 linked nodes, splits and assembles paths, and calls 00401ce0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:2288; function index body size 209 bytes.
// [/UHARC function map]

undefined1 __fastcall
archive_match_filesystem_exclusion_patterns(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  bool bVar2;
  byte *in_EAX;
  uint uVar3;
  char *pcVar4;
  char *unaff_EBX;
  int iVar5;
  char local_318 [256];
  char local_218 [256];
  byte local_118 [256];
  undefined4 local_18;
  char local_14 [4];
  
  iVar5 = DAT_00448144;
  if (DAT_00448144 == 0) {
    return 0;
  }
  local_18 = param_2;
  crt_splitpath(local_218,local_14);
  crt_makepath(local_218,in_EAX,local_118);
  do {
    crt_splitpath(local_218,local_14);
    uVar3 = 0xffffffff;
    pcVar4 = local_318;
    do {
      if (uVar3 == 0) break;
      uVar3 = uVar3 - 1;
      cVar1 = *pcVar4;
      pcVar4 = pcVar4 + 1;
    } while (cVar1 != '\0');
    if (~uVar3 - 1 == 0) {
      pcVar4 = unaff_EBX;
    }
    else {
      pcVar4 = &DAT_00448350;
    }
    bVar2 = wildcard_match_case_insensitive(~uVar3 - 1,pcVar4);
    if (bVar2) {
      return 1;
    }
    iVar5 = *(int *)(iVar5 + 4);
    if (iVar5 == 0) {
      return 0;
    }
  } while( true );
}

/* 00401ea0 | FUN_00401ea0 | verified
 * Match an archive entry against a linked pattern list.
 */
// [UHARC function map]
// Original: FUN_00401ea0 @ 00401ea0
// Responsibility: Match an archive entry against a linked pattern list.
// Module: archive_file_selection
// Confidence: verified
// Evidence: Builds directory plus filename from 0x13-byte records in DAT_00437018 and applies
// 00401ce0 per linked node.; research/ghidra/exports/uharc-unpacked-decomp.c:2340; function index
// body size 264 bytes.
// [/UHARC function map]

undefined1 __fastcall archive_match_entry_pattern_list(undefined4 param_1,int param_2)

{
  char cVar1;
  int iVar2;
  bool bVar3;
  int in_EAX;
  int iVar4;
  uint uVar5;
  int iVar6;
  char *pcVar7;
  char *pcVar8;
  char *pcVar9;
  undefined1 auStack_318 [512];
  char local_118 [256];
  char local_18 [4];
  
  iVar6 = *(int *)(in_EAX + 4);
  if (iVar6 == 0) {
    return 0;
  }
  iVar2 = param_2 * 0x13;
  pcVar8 = &DAT_00448350;
  pcVar7 = *(char **)(DAT_00437014 + (uint)*(ushort *)(iVar2 + DAT_00437018) * 4);
  do {
    cVar1 = *pcVar7;
    *pcVar8 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar7[1];
    pcVar7 = pcVar7 + 2;
    pcVar8[1] = cVar1;
    pcVar8 = pcVar8 + 2;
  } while (cVar1 != '\0');
  pcVar7 = *(char **)(iVar2 + 0xf + DAT_00437018);
  iVar4 = -1;
  pcVar8 = &DAT_00448350;
  do {
    pcVar9 = pcVar8;
    if (iVar4 == 0) break;
    iVar4 = iVar4 + -1;
    pcVar9 = pcVar8 + 1;
    cVar1 = *pcVar8;
    pcVar8 = pcVar9;
  } while (cVar1 != '\0');
  pcVar9 = pcVar9 + -1;
  do {
    cVar1 = *pcVar7;
    *pcVar9 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar7[1];
    pcVar7 = pcVar7 + 2;
    pcVar9[1] = cVar1;
    pcVar9 = pcVar9 + 2;
  } while (cVar1 != '\0');
  do {
    crt_splitpath(auStack_318,local_18);
    uVar5 = 0xffffffff;
    pcVar7 = local_118;
    do {
      if (uVar5 == 0) break;
      uVar5 = uVar5 - 1;
      cVar1 = *pcVar7;
      pcVar7 = pcVar7 + 1;
    } while (cVar1 != '\0');
    if (~uVar5 - 1 == 0) {
      pcVar7 = *(char **)(iVar2 + 0xf + DAT_00437018);
    }
    else {
      pcVar7 = &DAT_00448350;
    }
    bVar3 = wildcard_match_case_insensitive(~uVar5 - 1,pcVar7);
    if (bVar3) {
      return 1;
    }
    iVar6 = *(int *)(iVar6 + 4);
    if (iVar6 == 0) {
      return 0;
    }
  } while( true );
}

/* 00401fb0 | FUN_00401fb0 | verified
 * Mark filtered archive entries and compute selected counts and byte totals.
 */
// [UHARC function map]
// Original: FUN_00401fb0 @ 00401fb0
// Responsibility: Mark filtered archive entries and compute selected counts and byte totals.
// Module: archive_file_selection
// Confidence: verified
// Evidence: Calls 00401ea0 twice per entry, marks rejected attribute byte 0xff, accumulates
// DAT_00437044 and DAT_00437048.; research/ghidra/exports/uharc-unpacked-decomp.c:2423; function
// index body size 400 bytes.
// [/UHARC function map]

void archive_select_entries(void)

{
  int *piVar1;
  char cVar2;
  int iVar3;
  uint uVar4;
  uint extraout_ECX;
  uint extraout_ECX_00;
  uint uVar5;
  
  if (DAT_00436fd9 == '\0') {
    DAT_00437044 = DAT_00437040;
    DAT_00437048 = DAT_0044901d;
    return;
  }
  uVar5 = 0;
  uVar4 = 0;
  DAT_00437044 = 0;
  DAT_00437048 = 0;
  if (DAT_00437040 != 0) {
    do {
      DAT_00437068 = uVar4;
      cVar2 = archive_match_entry_pattern_list(uVar4,uVar4);
      if (cVar2 == '\0') {
LAB_00402003:
        *(undefined1 *)(DAT_00437018 + 2 + DAT_00437068 * 0x13) = 0xff;
      }
      else {
        cVar2 = archive_match_entry_pattern_list(DAT_00437068,DAT_00437068);
        if (cVar2 != '\0') goto LAB_00402003;
        DAT_00437044 = DAT_00437044 + 1;
        DAT_00437048 = DAT_00437048 + *(int *)(DAT_00437068 * 0x13 + 3 + DAT_00437018);
        uVar5 = DAT_00437068 + 1;
      }
      uVar4 = DAT_00437068 + 1;
    } while (uVar4 < DAT_00437040);
  }
  DAT_00437068 = uVar4;
  if (DAT_00437044 == 0) {
    if (DAT_00436ff1 != '\0') {
      crt_printf();
      uVar4 = extraout_ECX;
      if (DAT_00436fe1 != '\0') {
        crt_fprintf();
        uVar4 = extraout_ECX_00;
      }
    }
    cli_report_error_and_exit(uVar4);
  }
  if ((uVar5 != 0) && (uVar5 < DAT_00437040)) {
    DAT_0043704c = 0;
    iVar3 = uVar5 * 0x13;
    do {
      piVar1 = (int *)(DAT_00437018 + -0x10 + iVar3);
      iVar3 = iVar3 + -0x13;
      DAT_0043704c = DAT_0043704c + *piVar1;
    } while (iVar3 != 0);
  }
  return;
}

/* 004039e0 | FUN_004039e0 | probable
 * Recursively count eligible filesystem files and name storage requirements.
 */
// [UHARC function map]
// Original: FUN_004039e0 @ 004039e0
// Responsibility: Recursively count eligible filesystem files and name storage requirements.
// Module: archive_file_selection
// Confidence: probable
// Evidence: Find-first/next/close wrappers, recursive self-call for directories, pattern and
// attribute checks; feeds allocation phase in 00404c40.;
// research/ghidra/exports/uharc-unpacked-decomp.c:3858; function index body size 1238 bytes.
// [/UHARC function map]

undefined8 __fastcall archive_count_source_files(undefined4 param_1,undefined4 param_2)

{
  byte bVar1;
  char cVar2;
  char *in_EAX;
  DWORD DVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar8;
  undefined4 extraout_ECX_03;
  char *extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  uint extraout_ECX_07;
  uint extraout_ECX_08;
  uint extraout_ECX_09;
  undefined4 extraout_ECX_10;
  char *extraout_ECX_11;
  undefined4 extraout_EDX;
  uint extraout_EDX_00;
  uint extraout_EDX_01;
  undefined4 extraout_EDX_02;
  uint extraout_EDX_03;
  uint extraout_EDX_04;
  char *pcVar9;
  byte *pbVar10;
  char *pcVar11;
  byte *pbVar12;
  byte *pbVar13;
  undefined8 uVar14;
  longlong lVar15;
  byte local_537;
  int local_532;
  byte local_52e [258];
  byte local_42c [260];
  byte local_328 [256];
  byte local_228 [256];
  byte local_128 [256];
  int local_28;
  int local_24;
  int local_20;
  byte local_1c [4];
  
  if (DAT_00436ff2 == '\x03') {
    crt_fullpath(local_228,in_EAX);
    pcVar11 = extraout_ECX_11;
  }
  else {
    pcVar11 = (char *)local_228;
  }
  crt_splitpath(pcVar11,(char *)local_1c);
  iVar5 = -1;
  pcVar11 = (char *)local_228;
  do {
    if (iVar5 == 0) break;
    iVar5 = iVar5 + -1;
    cVar2 = *pcVar11;
    pcVar11 = pcVar11 + 1;
  } while (cVar2 != '\0');
  if (iVar5 == -2) {
    iVar5 = -1;
    pbVar12 = local_328;
    do {
      if (iVar5 == 0) break;
      iVar5 = iVar5 + -1;
      bVar1 = *pbVar12;
      pbVar12 = pbVar12 + 1;
    } while (bVar1 != 0);
    if (iVar5 == -2) {
      pcVar9 = &DAT_00435868;
      pcVar11 = (char *)local_228;
      do {
        cVar2 = *pcVar9;
        *pcVar11 = cVar2;
        if (cVar2 == '\0') break;
        cVar2 = pcVar9[1];
        pcVar9 = pcVar9 + 2;
        pcVar11[1] = cVar2;
        pcVar11 = pcVar11 + 2;
      } while (cVar2 != '\0');
      pbVar10 = &DAT_0043586c;
      pbVar12 = local_328;
      do {
        bVar1 = *pbVar10;
        *pbVar12 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar10[1];
        pbVar10 = pbVar10 + 2;
        pbVar12[1] = bVar1;
        pbVar12 = pbVar12 + 2;
      } while (bVar1 != 0);
    }
  }
  pbVar12 = local_1c;
  pbVar10 = local_42c;
  do {
    bVar1 = *pbVar12;
    *pbVar10 = bVar1;
    if (bVar1 == 0) break;
    bVar1 = pbVar12[1];
    pbVar12 = pbVar12 + 2;
    pbVar10[1] = bVar1;
    pbVar10 = pbVar10 + 2;
  } while (bVar1 != 0);
  pbVar12 = local_128;
  iVar5 = -1;
  pbVar10 = local_42c;
  do {
    pbVar13 = pbVar10;
    if (iVar5 == 0) break;
    iVar5 = iVar5 + -1;
    pbVar13 = pbVar10 + 1;
    bVar1 = *pbVar10;
    pbVar10 = pbVar13;
  } while (bVar1 != 0);
  pbVar13 = pbVar13 + -1;
  do {
    bVar1 = *pbVar12;
    *pbVar13 = bVar1;
    if (bVar1 == 0) break;
    bVar1 = pbVar12[1];
    pbVar12 = pbVar12 + 2;
    pbVar13[1] = bVar1;
    pbVar13 = pbVar13 + 2;
  } while (bVar1 != 0);
  if (DAT_0043703c == 0xffff) {
    cli_report_error_and_exit(iVar5);
  }
  iVar5 = DAT_0043703c;
  local_20 = DAT_00437040;
  local_24 = DAT_00437054;
  DAT_00437038 = DAT_00437038 + 1;
  local_28 = DAT_00437058;
  DAT_0043703c = DAT_0043703c + 1;
  uVar6 = 0xffffffff;
  pbVar12 = local_42c;
  do {
    if (uVar6 == 0) break;
    uVar6 = uVar6 - 1;
    bVar1 = *pbVar12;
    pbVar12 = pbVar12 + 1;
  } while (bVar1 != 0);
  uVar6 = ~uVar6;
  DAT_00437054 = DAT_00437054 + uVar6;
  DAT_00437058 = DAT_00437058 + uVar6;
  DAT_0043705c = DAT_0043705c + uVar6;
  pbVar10 = &DAT_004341a8;
  iVar7 = -1;
  pbVar12 = local_42c;
  do {
    pbVar13 = pbVar12;
    if (iVar7 == 0) break;
    iVar7 = iVar7 + -1;
    pbVar13 = pbVar12 + 1;
    bVar1 = *pbVar12;
    pbVar12 = pbVar13;
  } while (bVar1 != 0);
  pbVar13 = pbVar13 + -1;
  do {
    bVar1 = *pbVar10;
    *pbVar13 = bVar1;
    if (bVar1 == 0) break;
    bVar1 = pbVar10[1];
    pbVar10 = pbVar10 + 2;
    pbVar13[1] = bVar1;
    pbVar13 = pbVar13 + 2;
  } while (bVar1 != 0);
  DVar3 = crt_dos_findfirst(iVar7,0x16);
  uVar14 = CONCAT44(extraout_EDX,DVar3);
  uVar8 = extraout_ECX;
  while (uVar6 = (uint)((ulonglong)uVar14 >> 0x20), (int)uVar14 == 0) {
    if ((((DAT_00436fcd != '\0') && ((local_537 & 0x10) != 0)) &&
        (uVar4 = crt_strcmp(uVar8,(uint *)&DAT_00435870), uVar8 = extraout_ECX_00,
        uVar6 = extraout_EDX_00, uVar4 != 0)) &&
       (uVar4 = crt_strcmp(extraout_ECX_00,(uint *)&DAT_00435874), uVar8 = extraout_ECX_01,
       uVar6 = extraout_EDX_01, uVar4 != 0)) {
      pbVar12 = local_1c;
      pbVar10 = local_42c;
      do {
        bVar1 = *pbVar12;
        *pbVar10 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar10[1] = bVar1;
        pbVar10 = pbVar10 + 2;
      } while (bVar1 != 0);
      pbVar12 = local_128;
      iVar7 = -1;
      pbVar10 = local_42c;
      do {
        pbVar13 = pbVar10;
        if (iVar7 == 0) break;
        iVar7 = iVar7 + -1;
        pbVar13 = pbVar10 + 1;
        bVar1 = *pbVar10;
        pbVar10 = pbVar13;
      } while (bVar1 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar1 = *pbVar12;
        *pbVar13 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar1;
        pbVar13 = pbVar13 + 2;
      } while (bVar1 != 0);
      pbVar12 = local_52e;
      iVar7 = -1;
      pbVar10 = local_42c;
      do {
        pbVar13 = pbVar10;
        if (iVar7 == 0) break;
        iVar7 = iVar7 + -1;
        pbVar13 = pbVar10 + 1;
        bVar1 = *pbVar10;
        pbVar10 = pbVar13;
      } while (bVar1 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar1 = *pbVar12;
        *pbVar13 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar1;
        pbVar13 = pbVar13 + 2;
      } while (bVar1 != 0);
      pbVar10 = &DAT_00435878;
      iVar7 = -1;
      pbVar12 = local_42c;
      do {
        pbVar13 = pbVar12;
        if (iVar7 == 0) break;
        iVar7 = iVar7 + -1;
        pbVar13 = pbVar12 + 1;
        bVar1 = *pbVar12;
        pbVar12 = pbVar13;
      } while (bVar1 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar1 = *pbVar10;
        *pbVar13 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar10[1];
        pbVar10 = pbVar10 + 2;
        pbVar13[1] = bVar1;
        pbVar13 = pbVar13 + 2;
      } while (bVar1 != 0);
      pbVar12 = local_228;
      iVar7 = -1;
      pbVar10 = local_42c;
      do {
        pbVar13 = pbVar10;
        if (iVar7 == 0) break;
        iVar7 = iVar7 + -1;
        pbVar13 = pbVar10 + 1;
        bVar1 = *pbVar10;
        pbVar10 = pbVar13;
      } while (bVar1 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar1 = *pbVar12;
        *pbVar13 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar1;
        pbVar13 = pbVar13 + 2;
      } while (bVar1 != 0);
      pbVar12 = local_328;
      iVar7 = -1;
      pbVar10 = local_42c;
      do {
        pbVar13 = pbVar10;
        if (iVar7 == 0) break;
        iVar7 = iVar7 + -1;
        pbVar13 = pbVar10 + 1;
        bVar1 = *pbVar10;
        pbVar10 = pbVar13;
      } while (bVar1 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar1 = *pbVar12;
        *pbVar13 = bVar1;
        if (bVar1 == 0) break;
        bVar1 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar1;
        pbVar13 = pbVar13 + 2;
      } while (bVar1 != 0);
      uVar14 = archive_count_source_files(iVar7,extraout_EDX_01);
      uVar6 = (uint)((ulonglong)uVar14 >> 0x20);
      uVar8 = extraout_ECX_02;
    }
    uVar14 = crt_dos_findnext(uVar8,uVar6);
    uVar8 = extraout_ECX_03;
  }
  crt_dos_findclose(local_228,uVar6);
  crt_makepath(extraout_ECX_04,local_1c,local_328);
  DVar3 = crt_dos_findfirst(extraout_ECX_05,6);
  uVar14 = CONCAT44(extraout_EDX_02,DVar3);
  uVar8 = extraout_ECX_06;
  do {
    if ((int)uVar14 != 0) {
      lVar15 = crt_dos_findclose(uVar8,(uint)((ulonglong)uVar14 >> 0x20));
      if ((DAT_0043700a < 2) && (local_20 == DAT_00437040)) {
        DAT_00437054 = local_24;
        DAT_0043703c = iVar5;
        DAT_00437058 = local_28;
        return CONCAT44(param_2,local_28);
      }
      return CONCAT44(param_2,(int)lVar15);
    }
    cVar2 = archive_match_filesystem_exclusion_patterns(uVar8,local_128);
    uVar6 = extraout_ECX_07;
    uVar4 = extraout_EDX_03;
    if (cVar2 == '\0') {
      uVar14 = archive_match_attribute_masks(extraout_ECX_07,extraout_EDX_03);
      uVar4 = (uint)((ulonglong)uVar14 >> 0x20);
      uVar6 = extraout_ECX_08;
      if ((char)uVar14 != '\0') {
        uVar6 = 0xffffffff;
        pcVar11 = (char *)local_52e;
        do {
          if (uVar6 == 0) break;
          uVar6 = uVar6 - 1;
          cVar2 = *pcVar11;
          pcVar11 = pcVar11 + 1;
        } while (cVar2 != '\0');
        uVar6 = ~uVar6;
        DAT_00437040 = DAT_00437040 + 1;
        DAT_00437058 = DAT_00437058 + uVar6;
        DAT_0043705c = DAT_0043705c + uVar6;
        uVar4 = DAT_0044901d + local_532;
        DAT_0044901d = uVar4;
        if (0x80000000 < uVar4) {
          cli_report_error_and_exit(uVar6);
          uVar6 = extraout_ECX_09;
          uVar4 = extraout_EDX_04;
        }
      }
    }
    uVar14 = crt_dos_findnext(uVar6,uVar4);
    uVar8 = extraout_ECX_10;
  } while( true );
}

/* 00403ec0 | FUN_00403ec0 | verified
 * Recursively fill archive directory and file-entry tables.
 */
// [UHARC function map]
// Original: FUN_00403ec0 @ 00403ec0
// Responsibility: Recursively fill archive directory and file-entry tables.
// Module: archive_file_selection
// Confidence: verified
// Evidence: Stores directory index, size, attributes, DOS time/date and filename into 0x13-byte
// entries; uses 00404510 to derive sorting class.;
// research/ghidra/exports/uharc-unpacked-decomp.c:4216; function index body size 1613 bytes.
// [/UHARC function map]

undefined8 __fastcall archive_collect_source_entries(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  char cVar2;
  char *in_EAX;
  DWORD DVar3;
  uint uVar4;
  byte bVar5;
  int iVar6;
  uint uVar7;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar8;
  undefined4 extraout_ECX_03;
  char *extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  uint extraout_ECX_07;
  uint extraout_ECX_08;
  int iVar9;
  undefined4 extraout_ECX_09;
  uint extraout_ECX_10;
  undefined4 extraout_ECX_11;
  byte *extraout_ECX_12;
  byte extraout_DL;
  byte extraout_DL_00;
  undefined4 extraout_EDX;
  uint extraout_EDX_00;
  uint extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined2 *extraout_EDX_03;
  undefined2 *puVar10;
  undefined4 extraout_EDX_04;
  byte *pbVar11;
  byte *pbVar12;
  byte *pbVar13;
  undefined8 uVar14;
  ulonglong uVar15;
  longlong lVar16;
  byte local_533;
  undefined2 local_532;
  undefined2 uStack_530;
  undefined2 local_52e;
  undefined2 uStack_52c;
  byte local_52a [258];
  byte local_428 [260];
  byte local_324 [256];
  byte local_224 [256];
  byte local_124 [256];
  int local_24;
  int local_20;
  byte local_1c [4];
  
  iVar1 = DAT_00437060;
  local_24 = DAT_00437064;
  DAT_00437064 = DAT_00437064 + 1;
  local_20 = DAT_00437068;
  if (DAT_00436ff2 == '\x03') {
    crt_fullpath(local_224,in_EAX);
    pbVar12 = extraout_ECX_12;
  }
  else {
    pbVar12 = local_224;
  }
  crt_splitpath(pbVar12,(char *)local_1c);
  iVar6 = -1;
  pbVar12 = local_224;
  do {
    if (iVar6 == 0) break;
    iVar6 = iVar6 + -1;
    bVar5 = *pbVar12;
    pbVar12 = pbVar12 + 1;
  } while (bVar5 != 0);
  if (iVar6 == -2) {
    iVar6 = -1;
    pbVar12 = local_124;
    do {
      if (iVar6 == 0) break;
      iVar6 = iVar6 + -1;
      bVar5 = *pbVar12;
      pbVar12 = pbVar12 + 1;
    } while (bVar5 != 0);
    if (iVar6 == -2) {
      pbVar11 = &DAT_00435868;
      pbVar12 = local_224;
      do {
        bVar5 = *pbVar11;
        *pbVar12 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar11[1];
        pbVar11 = pbVar11 + 2;
        pbVar12[1] = bVar5;
        pbVar12 = pbVar12 + 2;
      } while (bVar5 != 0);
      pbVar11 = &DAT_0043586c;
      pbVar12 = local_124;
      do {
        bVar5 = *pbVar11;
        *pbVar12 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar11[1];
        pbVar11 = pbVar11 + 2;
        pbVar12[1] = bVar5;
        pbVar12 = pbVar12 + 2;
      } while (bVar5 != 0);
    }
  }
  pbVar12 = local_1c;
  pbVar11 = local_428;
  do {
    bVar5 = *pbVar12;
    *pbVar11 = bVar5;
    if (bVar5 == 0) break;
    bVar5 = pbVar12[1];
    pbVar12 = pbVar12 + 2;
    pbVar11[1] = bVar5;
    pbVar11 = pbVar11 + 2;
  } while (bVar5 != 0);
  pbVar12 = local_324;
  iVar6 = -1;
  pbVar11 = local_428;
  do {
    pbVar13 = pbVar11;
    if (iVar6 == 0) break;
    iVar6 = iVar6 + -1;
    pbVar13 = pbVar11 + 1;
    bVar5 = *pbVar11;
    pbVar11 = pbVar13;
  } while (bVar5 != 0);
  pbVar13 = pbVar13 + -1;
  do {
    bVar5 = *pbVar12;
    *pbVar13 = bVar5;
    if (bVar5 == 0) break;
    bVar5 = pbVar12[1];
    pbVar12 = pbVar12 + 2;
    pbVar13[1] = bVar5;
    pbVar13 = pbVar13 + 2;
  } while (bVar5 != 0);
  pbVar11 = (byte *)(DAT_00437060 + DAT_00437010);
  pbVar12 = local_428;
  *(byte **)(DAT_00437014 + local_24 * 4) = pbVar11;
  do {
    bVar5 = *pbVar12;
    *pbVar11 = bVar5;
    if (bVar5 == 0) break;
    bVar5 = pbVar12[1];
    pbVar12 = pbVar12 + 2;
    pbVar11[1] = bVar5;
    pbVar11 = pbVar11 + 2;
  } while (bVar5 != 0);
  uVar7 = 0xffffffff;
  pbVar12 = local_428;
  do {
    if (uVar7 == 0) break;
    uVar7 = uVar7 - 1;
    bVar5 = *pbVar12;
    pbVar12 = pbVar12 + 1;
  } while (bVar5 != 0);
  pbVar11 = &DAT_004341a8;
  DAT_00437060 = DAT_00437060 + ~uVar7;
  iVar6 = -1;
  pbVar12 = local_428;
  do {
    pbVar13 = pbVar12;
    if (iVar6 == 0) break;
    iVar6 = iVar6 + -1;
    pbVar13 = pbVar12 + 1;
    bVar5 = *pbVar12;
    pbVar12 = pbVar13;
  } while (bVar5 != 0);
  pbVar13 = pbVar13 + -1;
  do {
    bVar5 = *pbVar11;
    *pbVar13 = bVar5;
    if (bVar5 == 0) break;
    bVar5 = pbVar11[1];
    pbVar11 = pbVar11 + 2;
    pbVar13[1] = bVar5;
    pbVar13 = pbVar13 + 2;
  } while (bVar5 != 0);
  DVar3 = crt_dos_findfirst(iVar6,0x16);
  uVar14 = CONCAT44(extraout_EDX,DVar3);
  uVar8 = extraout_ECX;
  while (uVar7 = (uint)((ulonglong)uVar14 >> 0x20), (int)uVar14 == 0) {
    if ((((DAT_00436fcd != '\0') && ((local_533 & 0x10) != 0)) &&
        (uVar4 = crt_strcmp(uVar8,(uint *)&DAT_00435870), uVar8 = extraout_ECX_00,
        uVar7 = extraout_EDX_00, uVar4 != 0)) &&
       (uVar4 = crt_strcmp(extraout_ECX_00,(uint *)&DAT_00435874), uVar8 = extraout_ECX_01,
       uVar7 = extraout_EDX_01, uVar4 != 0)) {
      pbVar12 = local_1c;
      pbVar11 = local_428;
      do {
        bVar5 = *pbVar12;
        *pbVar11 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar11[1] = bVar5;
        pbVar11 = pbVar11 + 2;
      } while (bVar5 != 0);
      pbVar12 = local_324;
      iVar6 = -1;
      pbVar11 = local_428;
      do {
        pbVar13 = pbVar11;
        if (iVar6 == 0) break;
        iVar6 = iVar6 + -1;
        pbVar13 = pbVar11 + 1;
        bVar5 = *pbVar11;
        pbVar11 = pbVar13;
      } while (bVar5 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar5 = *pbVar12;
        *pbVar13 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar5;
        pbVar13 = pbVar13 + 2;
      } while (bVar5 != 0);
      pbVar12 = local_52a;
      iVar6 = -1;
      pbVar11 = local_428;
      do {
        pbVar13 = pbVar11;
        if (iVar6 == 0) break;
        iVar6 = iVar6 + -1;
        pbVar13 = pbVar11 + 1;
        bVar5 = *pbVar11;
        pbVar11 = pbVar13;
      } while (bVar5 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar5 = *pbVar12;
        *pbVar13 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar5;
        pbVar13 = pbVar13 + 2;
      } while (bVar5 != 0);
      pbVar11 = &DAT_00435878;
      iVar6 = -1;
      pbVar12 = local_428;
      do {
        pbVar13 = pbVar12;
        if (iVar6 == 0) break;
        iVar6 = iVar6 + -1;
        pbVar13 = pbVar12 + 1;
        bVar5 = *pbVar12;
        pbVar12 = pbVar13;
      } while (bVar5 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar5 = *pbVar11;
        *pbVar13 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar11[1];
        pbVar11 = pbVar11 + 2;
        pbVar13[1] = bVar5;
        pbVar13 = pbVar13 + 2;
      } while (bVar5 != 0);
      pbVar12 = local_224;
      iVar6 = -1;
      pbVar11 = local_428;
      do {
        pbVar13 = pbVar11;
        if (iVar6 == 0) break;
        iVar6 = iVar6 + -1;
        pbVar13 = pbVar11 + 1;
        bVar5 = *pbVar11;
        pbVar11 = pbVar13;
      } while (bVar5 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar5 = *pbVar12;
        *pbVar13 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar5;
        pbVar13 = pbVar13 + 2;
      } while (bVar5 != 0);
      pbVar12 = local_124;
      iVar6 = -1;
      pbVar11 = local_428;
      do {
        pbVar13 = pbVar11;
        if (iVar6 == 0) break;
        iVar6 = iVar6 + -1;
        pbVar13 = pbVar11 + 1;
        bVar5 = *pbVar11;
        pbVar11 = pbVar13;
      } while (bVar5 != 0);
      pbVar13 = pbVar13 + -1;
      do {
        bVar5 = *pbVar12;
        *pbVar13 = bVar5;
        if (bVar5 == 0) break;
        bVar5 = pbVar12[1];
        pbVar12 = pbVar12 + 2;
        pbVar13[1] = bVar5;
        pbVar13 = pbVar13 + 2;
      } while (bVar5 != 0);
      uVar14 = archive_collect_source_entries(iVar6,extraout_EDX_01);
      uVar7 = (uint)((ulonglong)uVar14 >> 0x20);
      uVar8 = extraout_ECX_02;
    }
    uVar14 = crt_dos_findnext(uVar8,uVar7);
    uVar8 = extraout_ECX_03;
  }
  crt_dos_findclose(local_224,uVar7);
  crt_makepath(extraout_ECX_04,local_1c,local_124);
  DVar3 = crt_dos_findfirst(extraout_ECX_05,6);
  uVar14 = CONCAT44(extraout_EDX_02,DVar3);
  uVar8 = extraout_ECX_06;
  do {
    if ((int)uVar14 != 0) {
      lVar16 = crt_dos_findclose(uVar8,(uint)((ulonglong)uVar14 >> 0x20));
      if ((DAT_0043700a < 2) && (local_20 == DAT_00437068)) {
        DAT_00437060 = iVar1;
        DAT_00437064 = local_24;
        return CONCAT44(param_2,local_24);
      }
      return CONCAT44(param_2,(int)lVar16);
    }
    cVar2 = archive_match_filesystem_exclusion_patterns(uVar8,local_324);
    uVar7 = extraout_ECX_07;
    puVar10 = extraout_EDX_03;
    iVar6 = DAT_00437068;
    if (cVar2 == '\0') {
      uVar14 = archive_match_attribute_masks(extraout_ECX_07,extraout_EDX_03);
      puVar10 = (undefined2 *)((ulonglong)uVar14 >> 0x20);
      uVar7 = extraout_ECX_08;
      iVar6 = DAT_00437068;
      if ((char)uVar14 != '\0') {
        crt_splitpath(local_224,&DAT_00448350);
        if (CONCAT22(uStack_52c,local_52e) == 0) {
          uVar7 = 0;
        }
        else {
          uVar7 = 0;
          iVar6 = -1;
          pbVar12 = local_124;
          do {
            if (iVar6 == 0) break;
            iVar6 = iVar6 + -1;
            bVar5 = *pbVar12;
            pbVar12 = pbVar12 + 1;
          } while (bVar5 != 0);
          bVar5 = ~(byte)iVar6 - 1;
          if (bVar5 != 0) {
            if (1 < bVar5) {
              uVar7 = crt_toupper_ascii();
              uVar7 = (uVar7 & 0xff) * 0x10000 + 0xe000000;
              bVar5 = extraout_DL;
            }
            if (2 < bVar5) {
              uVar4 = crt_toupper_ascii();
              uVar7 = uVar7 + (uVar4 & 0xff) * 0x100;
              bVar5 = extraout_DL_00;
            }
            if (3 < bVar5) {
              uVar4 = crt_toupper_ascii();
              uVar7 = uVar7 + (uVar4 & 0xff);
            }
            uVar4 = 0;
            iVar6 = 0;
            do {
              if ((uVar7 & 0xffffff) == (*(uint *)((int)&DAT_00436a60 + iVar6) & 0xffffff)) break;
              uVar4 = uVar4 + 1;
              iVar6 = iVar6 + 4;
            } while (uVar4 < 0xaa);
          }
          uVar7 = archive_classify_source_content(local_52a,local_1c,CONCAT22(uStack_52c,local_52e))
          ;
        }
        iVar6 = DAT_00437068;
        iVar9 = DAT_00437068 * 0x13;
        *(uint *)(DAT_00437020 + DAT_00437068 * 4) = uVar7;
        puVar10 = (undefined2 *)(DAT_00437018 + iVar9);
        *(undefined2 **)(DAT_0043701c + iVar6 * 4) = puVar10;
        *puVar10 = (short)local_24;
        *(uint *)((int)puVar10 + 3) = CONCAT22(uStack_52c,local_52e);
        *(undefined2 *)((int)puVar10 + 0xb) = local_532;
        iVar6 = DAT_00437010;
        *(undefined2 *)((int)puVar10 + 0xd) = uStack_530;
        pbVar11 = (byte *)(iVar6 + DAT_00437060);
        *(byte *)(puVar10 + 1) = local_533;
        pbVar12 = local_52a;
        *(byte **)((int)puVar10 + 0xf) = pbVar11;
        do {
          bVar5 = *pbVar12;
          *pbVar11 = bVar5;
          if (bVar5 == 0) break;
          bVar5 = pbVar12[1];
          pbVar12 = pbVar12 + 2;
          pbVar11[1] = bVar5;
          pbVar11 = pbVar11 + 2;
        } while (bVar5 != 0);
        uVar7 = 0xffffffff;
        pbVar12 = local_52a;
        do {
          if (uVar7 == 0) break;
          uVar7 = uVar7 - 1;
          bVar5 = *pbVar12;
          pbVar12 = pbVar12 + 1;
        } while (bVar5 != 0);
        iVar6 = DAT_00437068 + 1;
        DAT_00437060 = DAT_00437060 + ~uVar7;
        uVar7 = CONCAT31((int3)(~uVar7 >> 8),DAT_00436ff1);
        if (DAT_00436ff1 != '\0') {
          uVar7 = (uint)(DAT_00437068 * 100) / DAT_00437040;
          puVar10 = (undefined2 *)((uint)(iVar6 * 100) % DAT_00437040);
          if (uVar7 != (uint)(iVar6 * 100) / DAT_00437040) {
            DAT_00437068 = iVar6;
            crt_printf();
            uVar15 = crt_fflush(extraout_ECX_09,extraout_EDX_04);
            puVar10 = (undefined2 *)(uVar15 >> 0x20);
            uVar7 = extraout_ECX_10;
            iVar6 = DAT_00437068;
          }
        }
      }
    }
    DAT_00437068 = iVar6;
    uVar14 = crt_dos_findnext(uVar7,puVar10);
    uVar8 = extraout_ECX_11;
  } while( true );
}

/* 00404510 | FUN_00404510 | probable
 * Derive compression ordering/classification hints from file content.
 */
// [UHARC function map]
// Original: FUN_00404510 @ 00404510
// Responsibility: Derive compression ordering/classification hints from file content.
// Module: archive_file_selection
// Confidence: probable
// Evidence: Scans byte/vowel frequencies and known-size patterns (0xfb670,0x7d4c0), selects
// high-byte sorting categories; called during source enumeration.;
// research/ghidra/exports/uharc-unpacked-decomp.c:4653; function index body size 1828 bytes.
// [/UHARC function map]

uint __fastcall archive_classify_source_content(undefined4 param_1,byte *param_2,uint param_3)

{
  char cVar1;
  byte bVar2;
  uint in_EAX;
  uint uVar3;
  char *pcVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  undefined4 extraout_ECX;
  int *extraout_ECX_00;
  int *extraout_ECX_01;
  undefined4 extraout_ECX_02;
  int *extraout_ECX_03;
  int *extraout_ECX_04;
  int *piVar8;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  uint extraout_ECX_07;
  uint uVar9;
  undefined4 extraout_EDX;
  undefined4 uVar10;
  undefined4 extraout_EDX_00;
  uint extraout_EDX_01;
  uint uVar11;
  int iVar12;
  undefined8 uVar13;
  int aiStack_774 [10];
  int local_74c;
  uint local_740;
  uint local_6f4;
  int local_670 [32];
  int local_5f0 [223];
  byte local_274 [256];
  char local_174 [256];
  uint local_74 [11];
  int local_48;
  int local_44;
  uint local_40;
  uint local_3c;
  uint local_38;
  uint local_34;
  uint local_30;
  uint local_2c;
  int local_28;
  uint local_24;
  int *local_20;
  int local_1c;
  char local_18 [4];
  bool local_14;
  byte local_10;
  
  local_30 = in_EAX;
  crt_splitpath(local_174,local_18);
  crt_makepath(local_174,param_2,local_274);
  uVar10 = extraout_ECX;
  if ((DAT_00436fd2 != '\0') && (param_3 == 0xfb670)) {
    uVar13 = crt_fopen(extraout_ECX,&DAT_00435888);
    iVar12 = 0;
    uVar10 = 0;
    if ((int)uVar13 != 0) {
      uVar13 = crt_malloc((int)uVar13,(int)((ulonglong)uVar13 >> 0x20));
      iVar7 = (int)uVar13;
      piVar8 = extraout_ECX_00;
      if (iVar7 != 0) {
        local_28 = iVar7;
        uVar3 = crt_fread(extraout_ECX_00,1);
        if (uVar3 == 0xfb670) {
          pcVar4 = (char *)(iVar7 + 0xd);
          do {
            if (*pcVar4 == pcVar4[-0xd]) {
              iVar12 = iVar12 + 1;
            }
            pcVar4 = pcVar4 + 1;
          } while (pcVar4 != (char *)(iVar7 + 0xfb670));
        }
        crt_free();
        uVar13 = CONCAT44(extraout_EDX,local_28);
        piVar8 = extraout_ECX_01;
      }
      local_28 = (int)uVar13;
      crt_fclose(piVar8,(int)((ulonglong)uVar13 >> 0x20));
      uVar10 = extraout_ECX_02;
    }
    if (iVar12 == 0xda761) {
      DAT_00437319 = 1;
      return 0xfd000000;
    }
    DAT_00437319 = 0;
    DAT_00436fd2 = '\0';
  }
  if ((DAT_00436fd3 != '\0') && (param_3 == 0x7d4c0)) {
    uVar13 = crt_fopen(uVar10,&DAT_00435888);
    local_44 = (int)uVar13;
    uVar3 = 0;
    uVar10 = 0;
    if (local_44 != 0) {
      uVar13 = crt_malloc(local_44,(int)((ulonglong)uVar13 >> 0x20));
      uVar10 = (undefined4)((ulonglong)uVar13 >> 0x20);
      iVar12 = (int)uVar13;
      piVar8 = extraout_ECX_03;
      if (iVar12 != 0) {
        uVar5 = crt_fread(extraout_ECX_03,1);
        if (uVar5 == 0x7d4c0) {
          pcVar4 = (char *)(iVar12 + 0xd8);
          do {
            if (*pcVar4 == pcVar4[-0xd8]) {
              uVar3 = uVar3 + 1;
            }
            pcVar4 = pcVar4 + 1;
          } while (pcVar4 != (char *)(iVar12 + 0x7d4c0));
        }
        crt_free();
        piVar8 = extraout_ECX_04;
        uVar10 = extraout_EDX_00;
      }
      crt_fclose(piVar8,uVar10);
      uVar10 = extraout_ECX_05;
    }
    if (400000 < uVar3) {
      DAT_00436fd6 = 1;
      return local_30;
    }
    DAT_00436fd6 = 0;
    DAT_00436fd3 = '\0';
  }
  if ((DAT_00436fd5 != '\0') &&
     (local_20 = (int *)crt_fopen(uVar10,&DAT_00435888), local_20 != (int *)0x0)) {
    local_74[6] = 0;
    local_74[7] = 0;
    local_2c = local_30;
    local_74[0] = 0;
    local_74[1] = 0;
    local_40 = param_3;
    local_74[8] = 0;
    local_74[9] = 0;
    local_74[2] = 0;
    local_74[3] = 0;
    local_10 = 0;
    local_74[4] = 0;
    local_74[5] = 0;
    crt_memset(extraout_ECX_06,0);
    uVar3 = 0;
    iVar12 = 0;
    local_38 = 0;
    local_1c = 0;
    local_48 = 0;
    local_34 = 0;
    local_24 = 0;
    do {
      if (local_40 < 0x10001) {
        uVar5 = local_40;
      }
      else {
        uVar5 = 0x10000;
      }
      local_3c = uVar5;
      uVar6 = crt_fread(local_20,1);
      uVar9 = extraout_ECX_07;
      uVar11 = extraout_EDX_01;
      if (uVar6 != uVar5) goto LAB_004047c7;
      uVar11 = 0;
      if (uVar5 != 0) {
        uVar9 = local_38 << 5;
        do {
          bVar2 = *(byte *)(uVar11 + DAT_00437028);
          cVar1 = (&DAT_00436d74)[bVar2];
          aiStack_774[bVar2] = aiStack_774[bVar2] + 1;
          if (cVar1 == '\0') {
            if (bVar2 == 0x20) {
              if (local_10 == 0x20) {
                local_1c = local_1c + 1;
              }
            }
            else if (bVar2 == 0x61) {
              bVar2 = 0x61;
              local_74[(local_10 == 0x61) + 6] = local_74[(local_10 == 0x61) + 6] + 1;
            }
            else if (bVar2 == 0x69) {
              bVar2 = 0x69;
              local_74[(local_10 == 0x69) + 8] = local_74[(local_10 == 0x69) + 8] + 1;
            }
            else if (bVar2 == 0x6f) {
              bVar2 = 0x6f;
              local_74[(local_10 == 0x6f) + 2] = local_74[(local_10 == 0x6f) + 2] + 1;
            }
            else if (bVar2 == 0x75) {
              bVar2 = 0x75;
              local_74[(local_10 == 0x75) + 4] = local_74[(local_10 == 0x75) + 4] + 1;
            }
            else if (bVar2 == 0x65) {
              local_14 = local_10 == 0x65;
              local_74[10] = (uint)local_10;
              local_74[local_10 == 0x65] = local_74[local_10 == 0x65] + 1;
              bVar2 = 0x65;
              iVar12 = iVar12 + (uint)((&DAT_00436e74)[local_10] != '\0');
              uVar3 = uVar3 + 1;
            }
            else if (bVar2 == 0x45) {
              bVar2 = 0x45;
              iVar12 = iVar12 + (uint)(1 < (byte)(&DAT_00436e74)[local_10]);
              uVar3 = uVar3 + 1;
            }
          }
          else {
            uVar9 = uVar9 + 0x20;
            local_38 = local_38 + 1;
            if (param_3 < uVar9) break;
          }
          uVar11 = uVar11 + 1;
          local_10 = bVar2;
        } while (uVar11 < local_3c);
      }
      if (uVar11 != local_3c) goto LAB_004047c7;
      local_40 = local_40 - local_3c;
    } while (local_40 != 0);
    uVar11 = 0;
LAB_004047c7:
    if (local_40 == 0) {
      iVar7 = 0x104;
      do {
        piVar8 = (int *)((int)aiStack_774 + iVar7);
        iVar7 = iVar7 + 4;
        local_48 = local_48 + *piVar8;
      } while (iVar7 != 0x16c);
      iVar7 = 0x184;
      do {
        local_48 = local_48 + *(int *)((int)aiStack_774 + iVar7);
        iVar7 = iVar7 + 4;
      } while (iVar7 != 0x1ec);
      uVar5 = (((param_3 - local_6f4) - local_74c) - local_740) - local_48;
      if (uVar5 != 0) {
        local_34 = (uint)(local_48 * 0x40) / uVar5;
        local_740 = (uint)(local_48 * 0x40) % uVar5;
      }
      uVar9 = param_3 - local_6f4;
      if (uVar9 != 0) {
        local_24 = (uint)(local_1c << 6) / uVar9;
        local_740 = (uint)(local_1c << 6) % uVar9;
      }
      if ((300 < local_34) || (uVar11 = local_38, local_740 = local_38, local_38 < param_3 >> 6)) {
        uVar9 = local_34;
        if (local_34 < 400) {
          if (local_34 < 200) {
            if (local_34 < 0x28) {
              if ((0xf < local_24) &&
                 (local_740 = local_2c + 0xfd000000, uVar9 = local_6f4, local_2c = local_740,
                 local_6f4 == 0)) {
                local_2c = local_30;
              }
            }
            else {
              local_2c = local_2c + 0xfa000000;
            }
          }
          else {
            local_2c = local_2c + 0xf7000000;
          }
        }
        else {
          local_2c = local_2c + 0xf4000000;
        }
        if ((((local_74[6] < local_74[7]) || (local_74[0] < local_74[1])) ||
            (local_74[8] < local_74[9])) ||
           (((local_74[2] < local_74[3] || (local_74[4] < local_74[5])) ||
            (((uint)(iVar12 * 2) <= uVar3 ||
             (local_740 = (uint)(local_670[0x13] +
                                local_5f0[0] + local_5f0[4] + local_5f0[0x13] + local_670[0] +
                                local_670[4]) >> 2, uVar9 = local_5f0[0x19], uVar11 = local_740,
             local_740 <
             (uint)(local_5f0[9] + local_5f0[0x10] + local_5f0[0x19] + local_670[9] +
                    local_670[0x10] + local_670[0x19]))))))) {
          local_2c = local_30;
          uVar11 = local_740;
        }
      }
    }
    uVar3 = local_2c;
    crt_fclose(uVar9,uVar11);
    if (uVar3 != local_30) {
      DAT_00437088 = DAT_00437088 + param_3;
      local_30 = uVar3;
    }
  }
  return local_30;
}

/* 00404c40 | FUN_00404c40 | verified
 * Count sources, allocate entry/name tables, and populate the source-file list.
 */
// [UHARC function map]
// Original: FUN_00404c40 @ 00404c40
// Responsibility: Count sources, allocate entry/name tables, and populate the source-file list.
// Module: archive_file_selection
// Confidence: verified
// Evidence: Calls 004039e0 first, repeated 0040def0 allocations, then 00403ec0; maintains source
// counts and progress.; research/ghidra/exports/uharc-unpacked-decomp.c:4944; function index body
// size 561 bytes.
// [/UHARC function map]

ulonglong __fastcall archive_build_source_file_list(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  int extraout_ECX_04;
  int iVar3;
  int extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 extraout_ECX_10;
  undefined4 extraout_ECX_11;
  int extraout_ECX_12;
  int extraout_ECX_13;
  int extraout_ECX_14;
  int extraout_ECX_15;
  int extraout_ECX_16;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 uVar4;
  undefined4 extraout_EDX_02;
  undefined *puVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  
  if (DAT_00436ff1 != '\0') {
    crt_printf();
    crt_fflush(extraout_ECX_01,extraout_EDX_00);
    param_1 = extraout_ECX_02;
  }
  uVar1 = crt_memset(param_1,0);
  uVar6 = CONCAT44(extraout_EDX,uVar1);
  puVar5 = &DAT_00448148;
  uVar1 = extraout_ECX;
  while( true ) {
    uVar4 = (undefined4)((ulonglong)uVar6 >> 0x20);
    uVar2 = (undefined4)uVar6;
    puVar5 = *(undefined **)(puVar5 + 4);
    if (puVar5 == (undefined *)0x0) break;
    uVar6 = archive_count_source_files(uVar1,uVar4);
    uVar1 = extraout_ECX_00;
  }
  if (DAT_00437040 == 0) {
    if (DAT_00436ff1 != '\0') {
      crt_printf();
      uVar2 = crt_printf();
      if (DAT_00436fe1 != '\0') {
        uVar2 = crt_fprintf();
      }
    }
    return CONCAT44(param_2,uVar2) & 0xffffffffffffff00;
  }
  if (DAT_00436ff1 != '\0') {
    crt_printf();
    uVar7 = crt_fflush(extraout_ECX_03,extraout_EDX_01);
    uVar4 = (undefined4)(uVar7 >> 0x20);
  }
  uVar6 = crt_malloc(DAT_00437040,uVar4);
  DAT_00437010 = (int)uVar6;
  iVar3 = extraout_ECX_04 << 2;
  if (DAT_00437010 != 0) {
    uVar6 = crt_malloc(iVar3,(int)((ulonglong)uVar6 >> 0x20));
    DAT_00437014 = (int)uVar6;
    iVar3 = extraout_ECX_12;
    if (DAT_00437014 != 0) {
      uVar6 = crt_malloc(extraout_ECX_12,(int)((ulonglong)uVar6 >> 0x20));
      DAT_00437020 = (int)uVar6;
      iVar3 = extraout_ECX_13;
      if (DAT_00437020 != 0) {
        uVar6 = crt_malloc(extraout_ECX_13,(int)((ulonglong)uVar6 >> 0x20));
        DAT_0043701c = (int)uVar6;
        iVar3 = extraout_ECX_14;
        if (DAT_0043701c != 0) {
          uVar6 = crt_malloc(extraout_ECX_14,(int)((ulonglong)uVar6 >> 0x20));
          DAT_00437018 = (int)uVar6;
          iVar3 = extraout_ECX_15;
          if (DAT_00437018 != 0) {
            uVar6 = crt_malloc(extraout_ECX_15,(int)((ulonglong)uVar6 >> 0x20));
            DAT_00437028 = (int)uVar6;
            iVar3 = extraout_ECX_16;
            if (DAT_00437028 != 0) goto LAB_00404d1b;
          }
        }
      }
    }
  }
  cli_report_error_and_exit(iVar3);
  iVar3 = extraout_ECX_05;
LAB_00404d1b:
  crt_memset(iVar3,0);
  crt_memset(extraout_ECX_06,0);
  crt_memset(extraout_ECX_07,0);
  crt_memset(extraout_ECX_08,0);
  crt_memset(extraout_ECX_09,0);
  puVar5 = &DAT_00448148;
  uVar1 = extraout_ECX_10;
  uVar2 = extraout_EDX_02;
  while (puVar5 = *(undefined **)(puVar5 + 4), puVar5 != (undefined *)0x0) {
    uVar6 = archive_collect_source_entries(uVar1,uVar2);
    uVar2 = (undefined4)((ulonglong)uVar6 >> 0x20);
    uVar1 = extraout_ECX_11;
  }
  uVar1 = crt_free();
  if (DAT_00436ff1 != '\0') {
    uVar1 = crt_printf();
  }
  return CONCAT44(param_2,CONCAT31((int3)((uint)uVar1 >> 8),1));
}

/* 00404e80 | FUN_00404e80 | probable
 * Quicksort source-entry pointers by content class and filename.
 */
// [UHARC function map]
// Original: FUN_00404e80 @ 00404e80
// Responsibility: Quicksort source-entry pointers by content class and filename.
// Module: archive_file_selection
// Confidence: probable
// Evidence: Recursive partitioning over DAT_0043701c/DAT_00437020 with class comparisons and
// 0040e408 case-insensitive string comparison.;
// research/ghidra/exports/uharc-unpacked-decomp.c:5063; function index body size 353 bytes.
// [/UHARC function map]

void __fastcall archive_sort_sources_by_class_and_name(undefined4 param_1,int param_2)

{
  undefined4 *puVar1;
  uint uVar2;
  uint uVar3;
  byte *pbVar4;
  uint uVar5;
  undefined4 uVar6;
  int iVar7;
  int in_EAX;
  int iVar8;
  int iVar9;
  undefined4 *puVar10;
  int *piVar11;
  int iVar12;
  int extraout_ECX;
  int *piVar13;
  int local_1c;
  int local_18;
  
  local_1c = in_EAX;
  do {
    iVar8 = (param_2 + local_1c) / 2;
    uVar2 = *(uint *)(DAT_00437020 + iVar8 * 4);
    iVar8 = *(int *)(DAT_0043701c + iVar8 * 4);
    uVar3 = *(uint *)(iVar8 + 3);
    pbVar4 = *(byte **)(iVar8 + 0xf);
    iVar8 = local_1c;
    local_18 = param_2;
    do {
      while( true ) {
        uVar5 = *(uint *)(DAT_00437020 + iVar8 * 4);
        if (uVar2 <= uVar5) break;
LAB_00404ed4:
        iVar8 = iVar8 + 1;
      }
      if (uVar2 == uVar5) {
        iVar12 = *(int *)(iVar8 * 4 + DAT_0043701c);
        uVar5 = *(uint *)(iVar12 + 3);
        if ((uVar3 < uVar5) ||
           ((uVar3 == uVar5 && (iVar12 = crt_stricmp_thunk(iVar12,pbVar4), iVar12 < 0))))
        goto LAB_00404ed4;
      }
      iVar12 = local_18 << 2;
      while ((uVar2 < *(uint *)(DAT_00437020 + iVar12) ||
             ((uVar2 == *(uint *)(DAT_00437020 + iVar12) &&
              ((uVar5 = *(uint *)(*(int *)(iVar12 + DAT_0043701c) + 3), uVar5 < uVar3 ||
               ((uVar3 == uVar5 &&
                (iVar9 = crt_stricmp_thunk(iVar12,pbVar4), iVar12 = extraout_ECX, 0 < iVar9)))))))))
      {
        local_18 = local_18 + -1;
        iVar12 = iVar12 + -4;
      }
      iVar9 = DAT_0043701c;
      if (iVar8 <= local_18) {
        puVar1 = (undefined4 *)(DAT_00437020 + iVar8 * 4);
        uVar6 = *puVar1;
        piVar13 = (int *)(DAT_0043701c + iVar8 * 4);
        iVar7 = *piVar13;
        puVar10 = (undefined4 *)(DAT_00437020 + local_18 * 4);
        *puVar1 = *puVar10;
        *puVar10 = uVar6;
        piVar11 = (int *)(iVar9 + local_18 * 4);
        iVar12 = *piVar11;
        *piVar13 = iVar12;
        *piVar11 = iVar7;
        local_18 = local_18 + -1;
        iVar8 = iVar8 + 1;
      }
    } while (iVar8 <= local_18);
    if (local_1c < local_18) {
      archive_sort_sources_by_class_and_name(iVar12,local_18);
    }
    if (param_2 <= iVar8) {
      return;
    }
    local_1c = iVar8;
  } while( true );
}

/* 00404ff0 | FUN_00404ff0 | probable
 * Quicksort archive-entry indices for display by directory and filename.
 */
// [UHARC function map]
// Original: FUN_00404ff0 @ 00404ff0
// Responsibility: Quicksort archive-entry indices for display by directory and filename.
// Module: archive_file_selection
// Confidence: probable
// Evidence: Recursive partitioning and case-insensitive comparisons of directory and filename
// strings from 0x13-byte records.; research/ghidra/exports/uharc-unpacked-decomp.c:5146; function
// index body size 207 bytes.
// [/UHARC function map]

void __fastcall archive_sort_entries_by_name(undefined4 param_1,int param_2)

{
  int in_EAX;
  int iVar1;
  int iVar2;
  undefined4 extraout_ECX;
  undefined4 uVar3;
  undefined4 extraout_ECX_00;
  int iVar4;
  undefined4 *puVar5;
  int iVar6;
  undefined4 *puVar7;
  int local_18;
  
  local_18 = in_EAX;
  while( true ) {
    uVar3 = *(undefined4 *)
             (DAT_00437018 + 0xf + *(int *)(DAT_00437020 + ((local_18 + param_2) / 2) * 4) * 0x13);
    iVar4 = local_18;
    iVar6 = param_2;
    do {
      while( true ) {
        iVar1 = crt_stricmp_thunk(uVar3,(byte *)uVar3);
        if (-1 < iVar1) break;
        iVar4 = iVar4 + 1;
        uVar3 = extraout_ECX;
      }
      iVar1 = iVar6 * 4;
      uVar3 = extraout_ECX;
      while( true ) {
        iVar2 = crt_stricmp_thunk(uVar3,*(byte **)(*(int *)(iVar1 + DAT_00437020) * 0x13 + 0xf +
                                                  DAT_00437018));
        if (-1 < iVar2) break;
        iVar1 = iVar1 + -4;
        uVar3 = extraout_ECX_00;
        iVar6 = iVar6 + -1;
      }
      if (iVar4 <= iVar6) {
        puVar7 = (undefined4 *)(iVar4 * 4 + DAT_00437020);
        puVar5 = (undefined4 *)(iVar1 + DAT_00437020);
        iVar4 = iVar4 + 1;
        uVar3 = *puVar7;
        *puVar7 = *puVar5;
        *puVar5 = uVar3;
        iVar6 = iVar6 + -1;
      }
      uVar3 = extraout_ECX_00;
    } while (iVar4 <= iVar6);
    if (local_18 < iVar6) {
      archive_sort_entries_by_name(extraout_ECX_00,iVar6);
    }
    if (param_2 <= iVar4) break;
    local_18 = iVar4;
  }
  return;
}
