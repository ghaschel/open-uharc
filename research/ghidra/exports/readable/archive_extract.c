/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004076d0 | FUN_004076d0 | verified
 * Build an extraction target path and cache the current entry size/selection state.
 */
// [UHARC function map]
// Original: FUN_004076d0 @ 004076d0
// Responsibility: Build an extraction target path and cache the current entry size/selection state.
// Module: archive_extract
// Confidence: verified
// Evidence: Combines destination DAT_00448a6c, preserved directory and filename; sets DAT_00448fd8
// and rejected-entry flag from 0xff attribute.;
// research/ghidra/exports/uharc-unpacked-decomp.c:7099; function index body size 652 bytes.
// [/UHARC function map]

void archive_prepare_extract_entry_path(void)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  undefined4 extraout_ECX;
  char *pcVar4;
  char *pcVar5;
  char *pcVar6;
  undefined1 local_218 [256];
  char local_118 [256];
  char local_18 [4];
  
  if (DAT_00436ff2 == '\0') {
    if (DAT_00436fd8 == '\0') {
      pcVar4 = &DAT_0043576c;
      pcVar5 = &DAT_00448350;
      do {
        cVar1 = *pcVar4;
        *pcVar5 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar4[1];
        pcVar4 = pcVar4 + 2;
        pcVar5[1] = cVar1;
        pcVar5 = pcVar5 + 2;
      } while (cVar1 != '\0');
      goto LAB_004077c2;
    }
    pcVar4 = &DAT_00448a6c;
    pcVar5 = &DAT_00448350;
    do {
      cVar1 = *pcVar4;
      *pcVar5 = cVar1;
      if (cVar1 == '\0') break;
      cVar1 = pcVar4[1];
      pcVar4 = pcVar4 + 2;
      pcVar5[1] = cVar1;
      pcVar5 = pcVar5 + 2;
    } while (cVar1 != '\0');
    pcVar4 = &DAT_00435878;
  }
  else {
    if (DAT_00436fd8 == '\0') {
      pcVar5 = &DAT_00448350;
      pcVar4 = *(char **)(DAT_00437014 + (uint)*(ushort *)(DAT_00437018 + DAT_0043706c * 0x13) * 4);
      do {
        cVar1 = *pcVar4;
        *pcVar5 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar4[1];
        pcVar4 = pcVar4 + 2;
        pcVar5[1] = cVar1;
        pcVar5 = pcVar5 + 2;
      } while (cVar1 != '\0');
      goto LAB_004077c2;
    }
    pcVar4 = &DAT_00448a6c;
    pcVar5 = &DAT_00448350;
    crt_splitpath(local_218,local_18);
    do {
      cVar1 = *pcVar4;
      *pcVar5 = cVar1;
      if (cVar1 == '\0') break;
      cVar1 = pcVar4[1];
      pcVar4 = pcVar4 + 2;
      pcVar5[1] = cVar1;
      pcVar5 = pcVar5 + 2;
    } while (cVar1 != '\0');
    if (local_118[0] != '\\') {
      pcVar5 = &DAT_00435878;
      iVar2 = -1;
      pcVar4 = &DAT_00448350;
      do {
        pcVar6 = pcVar4;
        if (iVar2 == 0) break;
        iVar2 = iVar2 + -1;
        pcVar6 = pcVar4 + 1;
        cVar1 = *pcVar4;
        pcVar4 = pcVar6;
      } while (cVar1 != '\0');
      pcVar6 = pcVar6 + -1;
      do {
        cVar1 = *pcVar5;
        *pcVar6 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar5[1];
        pcVar5 = pcVar5 + 2;
        pcVar6[1] = cVar1;
        pcVar6 = pcVar6 + 2;
      } while (cVar1 != '\0');
    }
    pcVar4 = local_118;
  }
  iVar2 = -1;
  pcVar5 = &DAT_00448350;
  do {
    pcVar6 = pcVar5;
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    pcVar6 = pcVar5 + 1;
    cVar1 = *pcVar5;
    pcVar5 = pcVar6;
  } while (cVar1 != '\0');
  pcVar6 = pcVar6 + -1;
  do {
    cVar1 = *pcVar4;
    *pcVar6 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar4[1];
    pcVar4 = pcVar4 + 2;
    pcVar6[1] = cVar1;
    pcVar6 = pcVar6 + 2;
  } while (cVar1 != '\0');
LAB_004077c2:
  pcVar4 = *(char **)(DAT_00437018 + 0xf + DAT_0043706c * 0x13);
  iVar2 = -1;
  pcVar5 = &DAT_00448350;
  do {
    pcVar6 = pcVar5;
    if (iVar2 == 0) break;
    iVar2 = iVar2 + -1;
    pcVar6 = pcVar5 + 1;
    cVar1 = *pcVar5;
    pcVar5 = pcVar6;
  } while (cVar1 != '\0');
  pcVar6 = pcVar6 + -1;
  do {
    cVar1 = *pcVar4;
    *pcVar6 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar4[1];
    pcVar4 = pcVar4 + 2;
    pcVar6[1] = cVar1;
    pcVar6 = pcVar6 + 2;
  } while (cVar1 != '\0');
  uVar3 = 0xffffffff;
  pcVar4 = &DAT_00448350;
  do {
    if (uVar3 == 0) break;
    uVar3 = uVar3 - 1;
    cVar1 = *pcVar4;
    pcVar4 = pcVar4 + 1;
  } while (cVar1 != '\0');
  pcVar5 = &DAT_00448864;
  pcVar4 = cli_abbreviate_long_path(~uVar3 - 1 & 0xffff,(ushort)(~uVar3 - 1));
  do {
    cVar1 = *pcVar4;
    *pcVar5 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar4[1];
    pcVar4 = pcVar4 + 2;
    pcVar5[1] = cVar1;
    pcVar5 = pcVar5 + 2;
  } while (cVar1 != '\0');
  pcVar5 = &DAT_00448968;
  pcVar4 = cli_abbreviate_long_path(extraout_ECX,(ushort)extraout_ECX);
  do {
    cVar1 = *pcVar4;
    *pcVar5 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar4[1];
    pcVar4 = pcVar4 + 2;
    pcVar5[1] = cVar1;
    pcVar5 = pcVar5 + 2;
  } while (cVar1 != '\0');
  iVar2 = DAT_00437018 + DAT_0043706c * 0x13;
  DAT_00448fd8 = *(undefined4 *)(iVar2 + 3);
  DAT_00436fe8 = *(char *)(iVar2 + 2) == -1;
  return;
}

/* 0040ad10 | FUN_0040ad10 | verified
 * Reverse preprocessing, update CRC, and write decoded entry bytes.
 */
// [UHARC function map]
// Original: FUN_0040ad10 @ 0040ad10
// Responsibility: Reverse preprocessing, update CRC, and write decoded entry bytes.
// Module: archive_extract
// Confidence: verified
// Evidence: Dispatches 0040a650/0040a450, calls 004050c0 and 0040e420, respects test-only flag
// DAT_00436fe7.; research/ghidra/exports/uharc-unpacked-decomp.c:9140; function index body size 738
// bytes.
// [/UHARC function map]

uint __fastcall archive_write_unfiltered_entry_data(undefined4 param_1,uint param_2)

{
  undefined4 *in_EAX;
  int iVar1;
  uint uVar2;
  undefined4 extraout_ECX;
  uint uVar3;
  undefined4 uVar4;
  undefined4 extraout_ECX_00;
  int iVar5;
  undefined4 *puVar6;
  uint *puVar7;
  undefined4 *puVar8;
  uint auStack_34 [3];
  undefined4 *local_28;
  uint local_24;
  uint local_20;
  undefined4 *local_1c;
  uint local_18;
  
  auStack_34[2] = param_2;
  local_18 = param_2;
  local_24 = 0;
  local_1c = in_EAX;
  if ((DAT_00448fe8 != 0) && (4 < DAT_00448fe8 + param_2)) {
    local_28 = (undefined4 *)((int)auStack_34 + DAT_00448fe8);
    if (4 < param_2) {
      local_18 = 4;
    }
    if (local_18 < DAT_00448fe8) {
      uVar3 = local_18;
    }
    else {
      uVar3 = DAT_00448fe8;
    }
    puVar6 = &DAT_00448fac;
    puVar7 = auStack_34;
    for (uVar2 = DAT_00448fe8 >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar7 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar7 = puVar7 + 1;
    }
    for (uVar2 = DAT_00448fe8 & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar7 = (undefined4 *)((int)puVar7 + 1);
    }
    local_20 = uVar3;
    puVar6 = local_1c;
    puVar8 = local_28;
    for (uVar2 = local_18 >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar8 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar8 = puVar8 + 1;
    }
    for (uVar2 = local_18 & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined1 *)puVar8 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar8 = (undefined4 *)((int)puVar8 + 1);
    }
    DAT_00448f90 = 0;
    DAT_00448f94 = 0;
    DAT_00448fc8 = 0;
    uVar4 = 0;
    if (DAT_00448fb0 != 0) {
      filter_executable_decode(0,uVar3);
      uVar4 = extraout_ECX;
    }
    if (DAT_00448fbc != 0) {
      filter_media_delta_decode(uVar4,local_20);
    }
    if (DAT_00448fc8 != 0) {
      return 0;
    }
    if (((DAT_00448f90 < local_20) &&
        (crc32_update_archive_state(DAT_00448f90,local_20 - DAT_00448f90), DAT_00436fe7 == '\0')) &&
       (iVar5 = local_20 - DAT_00448f90, iVar1 = crt_fwrite(DAT_00448ff0,1), iVar1 != iVar5)) {
      return 0;
    }
    uVar3 = DAT_00448fe8 - local_20;
    DAT_00448fe8 = uVar3;
    if (uVar3 != 0) {
      puVar6 = (undefined4 *)((int)auStack_34 + local_20);
      puVar8 = &DAT_00448fac;
      for (uVar2 = uVar3 >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
        *puVar8 = *puVar6;
        puVar6 = puVar6 + 1;
        puVar8 = puVar8 + 1;
      }
      for (uVar3 = uVar3 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
        *(undefined1 *)puVar8 = *(undefined1 *)puVar6;
        puVar6 = (undefined4 *)((int)puVar6 + 1);
        puVar8 = (undefined4 *)((int)puVar8 + 1);
      }
    }
    puVar6 = local_28;
    puVar8 = local_1c;
    for (uVar3 = local_18 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
      *puVar8 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar8 = puVar8 + 1;
    }
    for (uVar3 = local_18 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
      *(undefined1 *)puVar8 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar8 = (undefined4 *)((int)puVar8 + 1);
    }
  }
  if ((DAT_00448fb0 != 0) && (param_2 < DAT_00448fec - 5U)) {
    if (4 - DAT_00448fe8 < local_18) {
      local_18 = 4 - DAT_00448fe8;
    }
    param_2 = param_2 - local_18;
    puVar6 = (undefined4 *)((int)local_1c + param_2);
    puVar8 = (undefined4 *)((int)&DAT_00448fac + DAT_00448fe8);
    for (uVar3 = local_18 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
      *puVar8 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar8 = puVar8 + 1;
    }
    for (uVar3 = local_18 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
      *(undefined1 *)puVar8 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar8 = (undefined4 *)((int)puVar8 + 1);
    }
    DAT_00448fe8 = DAT_00448fe8 + local_18;
  }
  if (param_2 != 0) {
    if (DAT_00449038 == '\0') {
      uVar4 = 0;
      DAT_00448f90 = 0;
      DAT_00448f94 = 0;
      DAT_00448fc8 = 0;
      if (DAT_00448fb0 != 0) {
        filter_executable_decode(0,param_2);
        uVar4 = extraout_ECX_00;
      }
      if (DAT_00448fbc != 0) {
        filter_media_delta_decode(uVar4,param_2);
      }
      if (DAT_00448fc8 != 0) {
        return 0;
      }
      local_1c = (undefined4 *)((int)local_1c + DAT_00448f94);
      param_2 = param_2 - DAT_00448f90;
      if (param_2 != 0) {
        crc32_update_archive_state(local_1c,param_2);
        if (DAT_00436fe7 == '\0') {
          local_24 = crt_fwrite(DAT_00448ff0,1);
        }
        else {
          local_24 = param_2;
        }
      }
    }
    else {
      puVar6 = (undefined4 *)(DAT_00448fc0 + DAT_00448fa4);
      for (uVar3 = param_2 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
        *puVar6 = *local_1c;
        local_1c = local_1c + 1;
        puVar6 = puVar6 + 1;
      }
      for (uVar3 = param_2 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
        *(undefined1 *)puVar6 = *(undefined1 *)local_1c;
        local_1c = (undefined4 *)((int)local_1c + 1);
        puVar6 = (undefined4 *)((int)puVar6 + 1);
      }
      DAT_00448fa4 = DAT_00448fa4 + param_2;
      local_24 = param_2;
    }
  }
  if (param_2 == local_24) {
    return auStack_34[2];
  }
  return 0;
}

/* 0040b170 | FUN_0040b170 | probable
 * Distribute decoded data across selected entries and restore their filesystem metadata.
 */
// [UHARC function map]
// Original: FUN_0040b170 @ 0040b170
// Responsibility: Distribute decoded data across selected entries and restore their filesystem
// metadata.
// Module: archive_extract
// Confidence: probable
// Evidence: Calls 0040ad10, handles entry boundaries, overwrite confirmation, fopen/fclose, file
// date/time/attributes and progress.; research/ghidra/exports/uharc-unpacked-decomp.c:9366;
// function index body size 2282 bytes.
// [/UHARC function map]

int __fastcall archive_extract_data_callback(undefined4 param_1,uint param_2)

{
  char cVar1;
  uint uVar2;
  DWORD DVar3;
  int iVar4;
  uint extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  uint extraout_ECX_04;
  int extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  int extraout_ECX_10;
  int extraout_ECX_11;
  uint extraout_ECX_12;
  undefined4 extraout_ECX_13;
  undefined4 extraout_ECX_14;
  undefined4 extraout_ECX_15;
  undefined4 extraout_ECX_16;
  undefined4 uVar5;
  uint extraout_ECX_17;
  undefined4 extraout_ECX_18;
  undefined4 extraout_ECX_19;
  undefined4 extraout_ECX_20;
  undefined4 extraout_ECX_21;
  byte bVar6;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 uVar7;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  ushort *puVar8;
  char *pcVar9;
  char *pcVar10;
  char *pcVar11;
  longlong lVar12;
  ulonglong uVar13;
  undefined8 uVar14;
  undefined1 local_230 [256];
  char local_130 [264];
  int local_28;
  char local_24 [4];
  bool local_20;
  char local_1c;
  char local_18;
  
  local_28 = 0;
  local_18 = '\0';
  uVar2 = 0;
  if (DAT_00448fec != 0) {
    if (param_2 < DAT_00448fec) {
      uVar2 = archive_write_unfiltered_entry_data(DAT_00448fec,param_2);
      if (uVar2 != param_2) {
        return 0;
      }
    }
    else {
      uVar2 = archive_write_unfiltered_entry_data(DAT_00448fec,DAT_00448fec);
      if ((DAT_00449038 != '\0') &&
         (uVar13 = filter_restore_bitplane_image_and_write
                             (uVar2,CONCAT31((int3)((uint)extraout_EDX >> 8),DAT_00449038)),
         uVar2 = extraout_ECX, (char)uVar13 == '\0')) {
        return 0;
      }
      if (DAT_00436fe7 == '\0') {
        uVar14 = crt_fclose(uVar2,2);
        DVar3 = crt_open_existing_file(extraout_ECX_00,(int)((ulonglong)uVar14 >> 0x20));
        uVar5 = extraout_ECX_01;
        if (DVar3 == 0) {
          crt_set_file_dos_timestamp
                    (extraout_ECX_01,(uint)*(ushort *)(DAT_00437018 + DAT_00437068 * 0x13 + 0xd));
          crt_close_file_os_error(extraout_ECX_02,extraout_EDX_00);
          uVar5 = extraout_ECX_03;
        }
        bVar6 = *(byte *)(DAT_00437018 + 2 + DAT_00437068 * 0x13);
        if (DAT_00436fda != '\0') {
          bVar6 = bVar6 & 0xdf;
        }
        crt_set_file_attributes(uVar5,(uint)bVar6);
        uVar2 = extraout_ECX_04;
        if (extraout_ECX_04 != DAT_00448fec) {
          return 0;
        }
      }
      iVar4 = DAT_00437068 * 0x13;
      DAT_00437068 = DAT_00437068 + 1;
      if (~DAT_00448fe0 != *(uint *)(DAT_00437018 + iVar4 + 7)) {
        DAT_00436fea = 1;
        return 0;
      }
    }
    param_2 = param_2 - uVar2;
    DAT_00448fec = DAT_00448fec - uVar2;
    local_28 = local_28 + uVar2;
  }
  do {
    if ((param_2 == 0) || (DAT_00437040 <= DAT_00437068)) {
      if (local_18 != '\0') {
        cli_report_codec_progress(uVar2,DAT_00437078);
      }
      return local_28;
    }
    puVar8 = (ushort *)(DAT_00437068 * 0x13 + DAT_00437018);
    DAT_00436fe7 = '\0';
    local_1c = '\0';
    local_20 = (char)puVar8[1] == -1;
    DAT_00448fec = *(uint *)((int)puVar8 + 3);
    if (DAT_00436ff2 == '\0') {
      if (DAT_00436fd8 != '\0') {
        pcVar9 = &DAT_00448a6c;
        pcVar10 = &DAT_00448c74;
        do {
          cVar1 = *pcVar9;
          *pcVar10 = cVar1;
          if (cVar1 == '\0') break;
          cVar1 = pcVar9[1];
          pcVar9 = pcVar9 + 2;
          pcVar10[1] = cVar1;
          pcVar10 = pcVar10 + 2;
        } while (cVar1 != '\0');
        pcVar9 = &DAT_00435878;
        goto LAB_0040b293;
      }
      pcVar9 = &DAT_0043576c;
      pcVar10 = &DAT_00448c74;
      do {
        cVar1 = *pcVar9;
        *pcVar10 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar9[1];
        pcVar9 = pcVar9 + 2;
        pcVar10[1] = cVar1;
        pcVar10 = pcVar10 + 2;
      } while (cVar1 != '\0');
    }
    else if (DAT_00436fd8 == '\0') {
      pcVar10 = &DAT_00448c74;
      pcVar9 = *(char **)(DAT_00437014 + (uint)*puVar8 * 4);
      do {
        cVar1 = *pcVar9;
        *pcVar10 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar9[1];
        pcVar9 = pcVar9 + 2;
        pcVar10[1] = cVar1;
        pcVar10 = pcVar10 + 2;
      } while (cVar1 != '\0');
    }
    else {
      pcVar10 = &DAT_00448c74;
      pcVar9 = &DAT_00448a6c;
      crt_splitpath(local_230,local_24);
      do {
        cVar1 = *pcVar9;
        *pcVar10 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar9[1];
        pcVar9 = pcVar9 + 2;
        pcVar10[1] = cVar1;
        pcVar10 = pcVar10 + 2;
      } while (cVar1 != '\0');
      if (local_130[0] != '\\') {
        pcVar10 = &DAT_00435878;
        iVar4 = -1;
        pcVar9 = &DAT_00448c74;
        do {
          pcVar11 = pcVar9;
          if (iVar4 == 0) break;
          iVar4 = iVar4 + -1;
          pcVar11 = pcVar9 + 1;
          cVar1 = *pcVar9;
          pcVar9 = pcVar11;
        } while (cVar1 != '\0');
        pcVar11 = pcVar11 + -1;
        do {
          cVar1 = *pcVar10;
          *pcVar11 = cVar1;
          if (cVar1 == '\0') break;
          cVar1 = pcVar10[1];
          pcVar10 = pcVar10 + 2;
          pcVar11[1] = cVar1;
          pcVar11 = pcVar11 + 2;
        } while (cVar1 != '\0');
      }
      pcVar9 = local_130;
LAB_0040b293:
      iVar4 = -1;
      pcVar10 = &DAT_00448c74;
      do {
        pcVar11 = pcVar10;
        if (iVar4 == 0) break;
        iVar4 = iVar4 + -1;
        pcVar11 = pcVar10 + 1;
        cVar1 = *pcVar10;
        pcVar10 = pcVar11;
      } while (cVar1 != '\0');
      pcVar11 = pcVar11 + -1;
      do {
        cVar1 = *pcVar9;
        *pcVar11 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar9[1];
        pcVar9 = pcVar9 + 2;
        pcVar11[1] = cVar1;
        pcVar11 = pcVar11 + 2;
      } while (cVar1 != '\0');
    }
    pcVar9 = *(char **)(DAT_00437068 * 0x13 + 0xf + DAT_00437018);
    iVar4 = -1;
    pcVar10 = &DAT_00448c74;
    do {
      pcVar11 = pcVar10;
      if (iVar4 == 0) break;
      iVar4 = iVar4 + -1;
      pcVar11 = pcVar10 + 1;
      cVar1 = *pcVar10;
      pcVar10 = pcVar11;
    } while (cVar1 != '\0');
    pcVar11 = pcVar11 + -1;
    do {
      cVar1 = *pcVar9;
      *pcVar11 = cVar1;
      if (cVar1 == '\0') break;
      cVar1 = pcVar9[1];
      pcVar9 = pcVar9 + 2;
      pcVar11[1] = cVar1;
      pcVar11 = pcVar11 + 2;
    } while (cVar1 != '\0');
    if ((((DAT_00436fef == '\0') && (DAT_00436fee == '\0')) && (DAT_00436fe0 == '\0')) &&
       (local_20 == false)) {
      lVar12 = crt_access_thunk(iVar4,0);
      iVar4 = extraout_ECX_05;
      if ((int)lVar12 == 0) {
        if (DAT_00436ff0 == '\0') goto LAB_0040b2f9;
        if (DAT_00436ff0 != '\x02') {
          iVar4 = -1;
          pcVar9 = &DAT_00448c74;
          do {
            if (iVar4 == 0) break;
            iVar4 = iVar4 + -1;
            cVar1 = *pcVar9;
            pcVar9 = pcVar9 + 1;
          } while (cVar1 != '\0');
          uVar2 = 0xffffffff;
          pcVar9 = &DAT_00448c74;
          do {
            if (uVar2 == 0) break;
            uVar2 = uVar2 - 1;
            cVar1 = *pcVar9;
            pcVar9 = pcVar9 + 1;
          } while (cVar1 != '\0');
          cli_abbreviate_long_path(~uVar2 - 1,(ushort)(~uVar2 - 1));
          crt_printf();
          uVar13 = crt_fflush(extraout_ECX_06,0xf);
          uVar7 = (undefined4)(uVar13 >> 0x20);
          uVar5 = extraout_ECX_07;
          do {
            uVar13 = cli_read_confirmation_choice(uVar5,uVar7);
            uVar7 = (undefined4)(uVar13 >> 0x20);
            cVar1 = (char)uVar13;
            if (cVar1 != '\0') {
              if (cVar1 == '\x02') {
                local_1c = '\x01';
              }
              if (cVar1 == '\x04') {
                DAT_00436ff0 = '\x02';
              }
              if (cVar1 == '\b') {
                local_1c = '\x01';
                DAT_00436fee = '\x01';
              }
              goto LAB_0040b72b;
            }
            uVar5 = extraout_ECX_08;
          } while (DAT_00436fef == '\0');
          local_1c = '\x01';
LAB_0040b72b:
          crt_printf();
          uVar13 = crt_fflush(extraout_ECX_09,
                              CONCAT22((short)((uint)extraout_EDX_01 >> 0x10),
                                       CONCAT11(1,(char)extraout_EDX_01)));
          local_18 = (char)(uVar13 >> 0x28);
          iVar4 = extraout_ECX_10;
        }
      }
      if (local_1c != '\0') goto LAB_0040b2f9;
      DAT_00448ff0 = crt_fopen(iVar4,&DAT_004358a0);
      iVar4 = extraout_ECX_11;
      if (DAT_00448ff0 == 0) {
        if (local_18 != '\0') {
          cli_report_codec_progress(extraout_ECX_11,DAT_00437078);
        }
        DAT_00448fec = 0;
        return 0;
      }
    }
    else {
LAB_0040b2f9:
      DAT_00436fe7 = '\x01';
    }
    if (DAT_00448fec == 0) {
      if (DAT_00436fe7 == '\0') {
        uVar14 = crt_fclose(iVar4,2);
        DVar3 = crt_open_existing_file(extraout_ECX_18,(int)((ulonglong)uVar14 >> 0x20));
        uVar5 = extraout_ECX_19;
        if (DVar3 == 0) {
          crt_set_file_dos_timestamp
                    (extraout_ECX_19,(uint)*(ushort *)(DAT_00437068 * 0x13 + DAT_00437018 + 0xd));
          crt_close_file_os_error(extraout_ECX_20,extraout_EDX_04);
          uVar5 = extraout_ECX_21;
        }
        bVar6 = *(byte *)(DAT_00437068 * 0x13 + 2 + DAT_00437018);
        if (DAT_00436fda != '\0') {
          bVar6 = bVar6 & 0xdf;
        }
        crt_set_file_attributes(uVar5,(uint)bVar6);
      }
      uVar2 = DAT_00437068 * 0x13;
      DAT_00437068 = DAT_00437068 + 1;
      if (*(int *)(DAT_00437018 + uVar2 + 7) != 0) {
        DAT_00436fea = 1;
        return 0;
      }
    }
    else {
      DAT_00448fe0 = 0xffffffff;
      DAT_00448fe8 = 0;
      DAT_00448fd0 = 0;
      DAT_00448fd4 = 0;
      if (DAT_00448fec < 0x400) {
        DAT_00448fb0 = 0;
      }
      else {
        DAT_00448fb0 = DAT_00448fec;
      }
      DAT_00448fbc = DAT_00448fb0;
      if (DAT_00448fb0 != 0) {
        uVar2 = 0;
        iVar4 = 0;
        do {
          *(short *)((int)&DAT_00448040 + iVar4) = (short)uVar2;
          uVar2 = uVar2 + 1;
          iVar4 = iVar4 + 2;
        } while (uVar2 < 0x80);
      }
      DAT_0044903a = 1;
      DAT_00449039 = 1;
      DAT_0044903b = 1;
      DAT_0044903d = 1;
      DAT_0044903e = 1;
      if (DAT_00436fd4 == '\0') {
        DAT_00448fb0 = 0;
      }
      if (DAT_00436fd7 == '\0') {
        DAT_00448fbc = 0;
      }
      if ((DAT_00436fd6 == '\0') || (DAT_00448fec != 0x7d4c0)) {
        DAT_00449038 = '\0';
      }
      else {
        DAT_00449038 = '\x01';
      }
      if (DAT_00449038 != '\0') {
        DAT_00448fb0 = 0;
        DAT_00448fbc = 0;
        DAT_00448fa4 = 0;
      }
      if (param_2 < DAT_00448fec) {
        uVar2 = archive_write_unfiltered_entry_data(DAT_00448fec,param_2);
        if (uVar2 != param_2) {
          if (local_18 == '\0') {
            return 0;
          }
          cli_report_codec_progress(uVar2,DAT_00437078);
          return 0;
        }
      }
      else {
        uVar2 = archive_write_unfiltered_entry_data(DAT_00448fec,DAT_00448fec);
        if ((DAT_00449038 != '\0') &&
           (uVar13 = filter_restore_bitplane_image_and_write
                               (uVar2,CONCAT31((int3)((uint)extraout_EDX_02 >> 8),DAT_00449038)),
           uVar2 = extraout_ECX_12, (char)uVar13 == '\0')) {
          if (local_18 == '\0') {
            return 0;
          }
          cli_report_codec_progress(extraout_ECX_12,DAT_00437078);
          return 0;
        }
        if (DAT_00436fe7 == '\0') {
          uVar14 = crt_fclose(uVar2,2);
          DVar3 = crt_open_existing_file(extraout_ECX_13,(int)((ulonglong)uVar14 >> 0x20));
          uVar5 = extraout_ECX_14;
          if (DVar3 == 0) {
            crt_set_file_dos_timestamp
                      (extraout_ECX_14,(uint)*(ushort *)(DAT_00437018 + DAT_00437068 * 0x13 + 0xd));
            crt_close_file_os_error(extraout_ECX_15,extraout_EDX_03);
            uVar5 = extraout_ECX_16;
          }
          bVar6 = *(byte *)(DAT_00437018 + 2 + DAT_00437068 * 0x13);
          if (DAT_00436fda != '\0') {
            bVar6 = bVar6 & 0xdf;
          }
          crt_set_file_attributes(uVar5,(uint)bVar6);
          uVar2 = extraout_ECX_17;
          if (extraout_ECX_17 != DAT_00448fec) {
            if (local_18 == '\0') {
              return 0;
            }
            cli_report_codec_progress(extraout_ECX_17,DAT_00437078);
            return 0;
          }
        }
        iVar4 = DAT_00437068 * 0x13;
        DAT_00437068 = DAT_00437068 + 1;
        if (~DAT_00448fe0 != *(uint *)(DAT_00437018 + iVar4 + 7)) {
          DAT_00436fea = 1;
          return 0;
        }
      }
      param_2 = param_2 - uVar2;
      DAT_00448fec = DAT_00448fec - uVar2;
      local_28 = local_28 + uVar2;
    }
  } while( true );
}

/* 0040ba60 | FUN_0040ba60 | verified
 * Prepare extraction directories and run archive data decompression/testing.
 */
// [UHARC function map]
// Original: FUN_0040ba60 @ 0040ba60
// Responsibility: Prepare extraction directories and run archive data decompression/testing.
// Module: archive_extract
// Confidence: verified
// Evidence: Seeks payload, creates paths, configures callbacks/encryption, invokes 0040d440,
// reports errors and restores console title.; research/ghidra/exports/uharc-unpacked-decomp.c:9799;
// function index body size 1714 bytes.
// [/UHARC function map]

void __fastcall archive_decode_file_data(undefined4 param_1)

{
  char cVar1;
  int iVar2;
  undefined4 extraout_ECX;
  int iVar3;
  undefined4 extraout_ECX_00;
  void *this;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  void *this_00;
  undefined4 extraout_ECX_03;
  uint uVar4;
  int extraout_ECX_04;
  undefined4 extraout_ECX_05;
  void *extraout_ECX_06;
  void *extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  void *extraout_ECX_10;
  undefined4 extraout_ECX_11;
  void *pvVar5;
  void *extraout_ECX_12;
  void *extraout_ECX_13;
  void *extraout_ECX_14;
  undefined4 extraout_ECX_15;
  void *extraout_ECX_16;
  undefined4 extraout_ECX_17;
  int iVar6;
  int extraout_EDX;
  uint extraout_EDX_00;
  uint extraout_EDX_01;
  uint extraout_EDX_02;
  uint uVar7;
  char *pcVar8;
  char *pcVar9;
  char *pcVar10;
  char *pcVar11;
  longlong lVar12;
  byte *pbVar13;
  char local_42c [260];
  char local_328 [512];
  undefined1 local_128 [256];
  int local_28;
  int local_24;
  uint local_20;
  char local_1c [4];
  
  archive_seek_payload_checked(param_1,0x40);
  if (DAT_00436fe0 == '\0') {
    if (DAT_00436ff2 == '\0') {
      if (DAT_00436fd8 != '\0') {
        lVar12 = crt_access_thunk(extraout_ECX,0);
        if (((int)lVar12 != 0) &&
           (lVar12 = crt_make_directory(extraout_ECX_02,(uint)((ulonglong)lVar12 >> 0x20)),
           (int)lVar12 != 0)) {
          crt_sprintf(this_00,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0x114));
          cli_report_error_and_exit(extraout_ECX_03);
        }
      }
    }
    else {
      local_20 = 0;
      if (DAT_0043703c != 0) {
        local_28 = 0;
        do {
          if (DAT_00436fd8 == '\0') {
            pcVar9 = &DAT_00448c74;
            pcVar8 = *(char **)(DAT_00437014 + local_28);
            do {
              cVar1 = *pcVar8;
              *pcVar9 = cVar1;
              if (cVar1 == '\0') break;
              cVar1 = pcVar8[1];
              pcVar8 = pcVar8 + 2;
              pcVar9[1] = cVar1;
              pcVar9 = pcVar9 + 2;
            } while (cVar1 != '\0');
          }
          else {
            pcVar8 = &DAT_00448a6c;
            pcVar9 = &DAT_00448c74;
            crt_splitpath(local_128,local_1c);
            do {
              cVar1 = *pcVar8;
              *pcVar9 = cVar1;
              if (cVar1 == '\0') break;
              cVar1 = pcVar8[1];
              pcVar8 = pcVar8 + 2;
              pcVar9[1] = cVar1;
              pcVar9 = pcVar9 + 2;
            } while (cVar1 != '\0');
            if (local_328[0] != '\\') {
              pcVar9 = &DAT_00435878;
              iVar2 = -1;
              pcVar8 = &DAT_00448c74;
              do {
                pcVar10 = pcVar8;
                if (iVar2 == 0) break;
                iVar2 = iVar2 + -1;
                pcVar10 = pcVar8 + 1;
                cVar1 = *pcVar8;
                pcVar8 = pcVar10;
              } while (cVar1 != '\0');
              pcVar10 = pcVar10 + -1;
              do {
                cVar1 = *pcVar9;
                *pcVar10 = cVar1;
                if (cVar1 == '\0') break;
                cVar1 = pcVar9[1];
                pcVar9 = pcVar9 + 2;
                pcVar10[1] = cVar1;
                pcVar10 = pcVar10 + 2;
              } while (cVar1 != '\0');
            }
            pcVar8 = local_328;
            iVar2 = -1;
            pcVar9 = &DAT_00448c74;
            do {
              pcVar10 = pcVar9;
              if (iVar2 == 0) break;
              iVar2 = iVar2 + -1;
              pcVar10 = pcVar9 + 1;
              cVar1 = *pcVar9;
              pcVar9 = pcVar10;
            } while (cVar1 != '\0');
            pcVar10 = pcVar10 + -1;
            do {
              cVar1 = *pcVar8;
              *pcVar10 = cVar1;
              if (cVar1 == '\0') break;
              cVar1 = pcVar8[1];
              pcVar8 = pcVar8 + 2;
              pcVar10[1] = cVar1;
              pcVar10 = pcVar10 + 2;
            } while (cVar1 != '\0');
          }
          uVar4 = 0xffffffff;
          pcVar8 = &DAT_00448c74;
          do {
            if (uVar4 == 0) break;
            uVar4 = uVar4 - 1;
            cVar1 = *pcVar8;
            pcVar8 = pcVar8 + 1;
          } while (cVar1 != '\0');
          local_24 = ~uVar4 - 1;
          if (local_24 != 0) {
            pcVar8 = &DAT_00448c74;
LAB_0040bbe5:
            do {
              pcVar9 = pcVar8;
              if (*pcVar8 == '\\') goto LAB_0040bc01;
              if (*pcVar8 == '\0') break;
              pcVar9 = pcVar8 + 1;
              if (*pcVar9 == '\\') goto LAB_0040bc01;
              pcVar8 = pcVar8 + 2;
            } while (*pcVar9 != '\0');
            pcVar9 = (char *)0x0;
LAB_0040bc01:
            if (pcVar9 != (char *)0x0) {
              uVar4 = 0xffffffff;
              pcVar8 = pcVar9;
              do {
                if (uVar4 == 0) break;
                uVar4 = uVar4 - 1;
                cVar1 = *pcVar8;
                pcVar8 = pcVar8 + 1;
              } while (cVar1 != '\0');
              iVar2 = local_24 - (~uVar4 - 1);
              crt_copy_string_padded(~uVar4 - 1,&DAT_00448c74);
              local_42c[iVar2] = '\0';
              crt_splitpath(local_128,local_1c);
              iVar2 = -1;
              pcVar8 = local_1c;
              do {
                if (iVar2 == 0) break;
                iVar2 = iVar2 + -1;
                cVar1 = *pcVar8;
                pcVar8 = pcVar8 + 1;
              } while (cVar1 != '\0');
              iVar6 = 0;
              if (iVar2 != -2) {
                uVar4 = 0xffffffff;
                pcVar8 = local_328;
                do {
                  if (uVar4 == 0) break;
                  uVar4 = uVar4 - 1;
                  cVar1 = *pcVar8;
                  pcVar8 = pcVar8 + 1;
                } while (cVar1 != '\0');
                iVar6 = ~uVar4 - 1;
                if (iVar6 == 0) {
                  pcVar10 = &DAT_00435878;
                  iVar6 = -1;
                  pcVar8 = local_42c;
                  do {
                    pcVar11 = pcVar8;
                    if (iVar6 == 0) break;
                    iVar6 = iVar6 + -1;
                    pcVar11 = pcVar8 + 1;
                    cVar1 = *pcVar8;
                    pcVar8 = pcVar11;
                  } while (cVar1 != '\0');
                  pcVar11 = pcVar11 + -1;
                  do {
                    cVar1 = *pcVar10;
                    *pcVar11 = cVar1;
                    if (cVar1 == '\0') break;
                    cVar1 = pcVar10[1];
                    pcVar10 = pcVar10 + 2;
                    pcVar11[1] = cVar1;
                    pcVar11 = pcVar11 + 2;
                  } while (cVar1 != '\0');
                }
              }
              lVar12 = crt_access_thunk(iVar6,0);
              if (((int)lVar12 == 0) ||
                 (lVar12 = crt_make_directory(extraout_ECX_00,(uint)((ulonglong)lVar12 >> 0x20)),
                 (int)lVar12 == 0)) {
                pcVar8 = pcVar9 + 1;
              }
              else {
                crt_sprintf(this,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0x114));
                cli_report_error_and_exit(extraout_ECX_01);
                pcVar8 = pcVar9 + 1;
              }
              goto LAB_0040bbe5;
            }
          }
          local_28 = local_28 + 4;
          local_20 = local_20 + 1;
        } while (local_20 < DAT_0043703c);
      }
    }
  }
  DAT_00437068 = 0;
  *DAT_00437020 = *(undefined4 *)(DAT_00437018 + 3);
  iVar6 = 0;
  iVar2 = 0;
  while( true ) {
    iVar6 = iVar6 + 0x13;
    DAT_00437068 = DAT_00437068 + 1;
    iVar3 = iVar2 + 4;
    if (DAT_00437040 <= DAT_00437068) break;
    *(int *)(iVar3 + (int)DAT_00437020) =
         *(int *)(iVar2 + (int)DAT_00437020) + *(int *)(DAT_00437018 + iVar6 + 3);
    iVar2 = iVar3;
  }
  DAT_00437068 = 0;
  DAT_00448fec = (void *)0x0;
  DAT_00448fdc = DAT_0044901d;
  if (DAT_0044901d == 0) {
    DAT_0044908c = DAT_0044901d;
    DAT_00449088 = DAT_0044901d;
    DAT_00436ff3 = 0;
    cli_report_codec_progress
              (CONCAT22((short)((uint)iVar3 >> 0x10),(ushort)(byte)iVar3),(void *)0x0);
    uVar4 = 0;
    if (DAT_00437040 != 0) {
      do {
        cli_report_codec_progress(uVar4,(void *)0x0);
        uVar4 = extraout_ECX_04 + 1;
      } while (uVar4 < DAT_00437040);
    }
    archive_extract_data_callback(uVar4,1);
    cli_report_codec_progress(extraout_ECX_05,(void *)0x0);
    if (DAT_00436fea == '\0') {
      return;
    }
    pvVar5 = extraout_ECX_06;
    if (DAT_00436ff1 != '\0') {
      crt_printf();
      pvVar5 = extraout_ECX_07;
    }
    pbVar13 = *(byte **)(PTR_PTR_00437004 + 0x118);
    goto LAB_0040be6d;
  }
  DAT_00448fe4 = DAT_00449021;
  uVar4 = (uint)DAT_0044901a;
  codec_set_io_buffer_limit();
  codec_configure_progress_callback
            (CONCAT31((int3)((uint)extraout_ECX_09 >> 8),DAT_00436fdb),
             extraout_EDX >> (DAT_00436fdb & 0x1f));
  crypto_reset_stream_state();
  DAT_00449037 = (&DAT_00436f74)[uVar4] == '\x04';
  uVar4 = codec_decode_dispatch(DAT_00448fdc,0x405d90);
  SetConsoleTitleA(s_UHARC_004357cc);
  if ((uVar4 == 6) && (DAT_00436fef == '\0')) {
    if ((DAT_00436ff1 == '\x02') && (DAT_0043706c < DAT_00437040)) {
      crt_printf();
      crt_printf();
      if (DAT_00436fe1 != '\0') {
        crt_fprintf();
      }
      crt_printf();
      pvVar5 = (void *)CONCAT31((int3)((uint)extraout_ECX_11 >> 8),DAT_00436fe1);
      if (DAT_00436fe1 != '\0') {
        crt_fprintf();
        pvVar5 = extraout_ECX_12;
      }
    }
    else {
      crt_printf();
      pvVar5 = extraout_ECX_13;
    }
    crt_sprintf(pvVar5,&DAT_00448b70,&DAT_00435978);
    return;
  }
  if (uVar4 == 0) {
    return;
  }
  pvVar5 = extraout_ECX_10;
  uVar7 = extraout_EDX_00;
  if (DAT_00436ff1 != '\0') {
    if (DAT_00436fef != '\x04') {
      crt_printf();
    }
    crt_printf();
    pvVar5 = extraout_ECX_14;
    uVar7 = extraout_EDX_01;
  }
  if (DAT_00436fea != '\0') {
    crt_sprintf(pvVar5,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0x118));
    cli_report_error_and_exit(extraout_ECX_15);
    pvVar5 = extraout_ECX_16;
    uVar7 = extraout_EDX_02;
  }
  if ((DAT_00437068 < DAT_00437040) && (DAT_00448fec != (void *)0x0)) {
    uVar7 = DAT_00437068 * 0x13;
    iVar2 = DAT_00437018 + uVar7;
    pvVar5 = DAT_00448fec;
    if ((DAT_00448fec == *(void **)(iVar2 + 3)) ||
       (uVar7 = ~DAT_00448fe0, uVar7 == *(uint *)(iVar2 + 7))) goto LAB_0040c0d8;
    DAT_00436feb = 1;
  }
  else {
LAB_0040c0d8:
    DAT_00436feb = 0;
  }
  if (2 < uVar4) {
    if (uVar4 < 4) {
      cli_report_error_and_exit(pvVar5);
      return;
    }
    if (uVar4 == 4) {
      pbVar13 = *(byte **)(PTR_PTR_00437004 + 0x110);
LAB_0040be6d:
      crt_sprintf(pvVar5,&DAT_00448350,pbVar13);
      cli_report_error_and_exit(extraout_ECX_08);
      return;
    }
  }
  codec_error_string(pvVar5,uVar7);
  cli_report_error_and_exit(extraout_ECX_17);
  return;
}
