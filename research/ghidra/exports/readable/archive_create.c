/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 004051d0 | FUN_004051d0 | probable
 * Check an existing output archive and prompt before replacing it.
 */
// [UHARC function map]
// Original: FUN_004051d0 @ 004051d0
// Responsibility: Check an existing output archive and prompt before replacing it.
// Module: archive_create
// Confidence: probable
// Evidence: Calls access thunk 0040e40e, abbreviation/confirmation helpers and DeleteFileA thunk
// 0040cc80.; research/ghidra/exports/uharc-unpacked-decomp.c:5238; function index body size 223
// bytes.
// [/UHARC function map]

undefined8 __fastcall archive_confirm_output_replacement(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  undefined4 uVar2;
  undefined4 extraout_ECX;
  int iVar3;
  uint uVar4;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 uVar5;
  undefined4 extraout_EDX;
  char *pcVar6;
  bool bVar7;
  longlong lVar8;
  ulonglong uVar9;
  
  lVar8 = crt_access_thunk(param_1,0);
  uVar4 = (uint)((ulonglong)lVar8 >> 0x20);
  iVar3 = (int)lVar8;
  if (iVar3 == 0) {
    bVar7 = DAT_00436ff0 == '\0';
    uVar2 = extraout_ECX;
    if (DAT_00436ff0 == '\x01') {
      iVar3 = -1;
      pcVar6 = &DAT_00448760;
      do {
        if (iVar3 == 0) break;
        iVar3 = iVar3 + -1;
        cVar1 = *pcVar6;
        pcVar6 = pcVar6 + 1;
      } while (cVar1 != '\0');
      uVar4 = 0xffffffff;
      pcVar6 = &DAT_00448760;
      do {
        if (uVar4 == 0) break;
        uVar4 = uVar4 - 1;
        cVar1 = *pcVar6;
        pcVar6 = pcVar6 + 1;
      } while (cVar1 != '\0');
      cli_abbreviate_long_path(~uVar4 - 1,(ushort)(~uVar4 - 1));
      crt_printf();
      uVar9 = crt_fflush(extraout_ECX_00,3);
      uVar5 = (undefined4)(uVar9 >> 0x20);
      uVar2 = extraout_ECX_01;
      do {
        uVar9 = cli_read_confirmation_choice(uVar2,uVar5);
        uVar5 = (undefined4)(uVar9 >> 0x20);
        uVar2 = extraout_ECX_02;
      } while ((char)uVar9 == '\0');
      bVar7 = (char)uVar9 == '\x02';
      crt_printf();
      uVar9 = crt_fflush(extraout_ECX_03,extraout_EDX);
      uVar4 = (uint)(uVar9 >> 0x20);
      uVar2 = extraout_ECX_04;
    }
    if (bVar7) {
      uVar2 = cli_report_error_and_exit(uVar2);
      return CONCAT44(param_2,uVar2);
    }
    lVar8 = crt_remove_file_thunk(uVar2,uVar4);
    iVar3 = (int)lVar8;
  }
  return CONCAT44(param_2,iVar3);
}

/* 004052b0 | FUN_004052b0 | verified
 * Create a temporary/output archive, optionally copy an SFX stub, and write its initial header.
 */
// [UHARC function map]
// Original: FUN_004052b0 @ 004052b0
// Responsibility: Create a temporary/output archive, optionally copy an SFX stub, and write its
// initial header.
// Module: archive_create
// Confidence: verified
// Evidence: Temporary-name format UHA_%04X; opens output, copies stub, writes magic 0x06414855 and
// 0x27-byte header.; research/ghidra/exports/uharc-unpacked-decomp.c:5309; function index body size
// 968 bytes.
// [/UHARC function map]

void archive_create_output_and_header(void)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  void *extraout_ECX;
  undefined4 extraout_ECX_00;
  void *extraout_ECX_01;
  void *extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  void *extraout_ECX_07;
  void *pvVar4;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 extraout_ECX_10;
  void *this;
  undefined4 extraout_ECX_11;
  undefined4 uVar5;
  undefined4 extraout_ECX_12;
  undefined4 extraout_ECX_13;
  undefined4 extraout_ECX_14;
  void *extraout_ECX_15;
  void *extraout_ECX_16;
  undefined4 extraout_ECX_17;
  undefined4 extraout_ECX_18;
  undefined4 extraout_ECX_19;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  undefined4 extraout_EDX_05;
  undefined4 uVar6;
  undefined4 extraout_EDX_06;
  undefined4 extraout_EDX_07;
  short sVar7;
  uint uVar8;
  char *pcVar9;
  longlong lVar10;
  undefined8 uVar11;
  byte local_528 [768];
  undefined1 local_228 [256];
  char local_128 [256];
  byte local_28;
  byte local_27;
  int local_26;
  byte local_20;
  byte local_1f;
  byte local_1e;
  byte local_1c [4];
  
  uVar8 = 0;
  crt_splitpath(local_128,(char *)local_1c);
  pvVar4 = extraout_ECX;
  do {
    crt_sprintf(pvVar4,local_128,(byte *)s_UHA__04X_0043588c);
    crt_makepath(local_128,local_1c,&DAT_00435898);
    lVar10 = crt_access_thunk(extraout_ECX_00,0);
    uVar11 = CONCAT44((int)((ulonglong)lVar10 >> 0x20),DAT_00448ff8);
    if ((int)lVar10 != 0) {
      uVar11 = crt_fopen(extraout_ECX_01,&DAT_004358a0);
      pvVar4 = extraout_ECX_15;
      if ((int)uVar11 != 0) {
        uVar11 = CONCAT44(CONCAT31((int3)((ulonglong)uVar11 >> 0x28),1),(int)uVar11);
        DAT_00436fe5 = 1;
        DAT_00436fe6 = '\x01';
        goto LAB_00405356;
      }
      break;
    }
    uVar8 = uVar8 + 1;
    pvVar4 = extraout_ECX_01;
  } while (uVar8 < 0x10000);
  DAT_00448ff8 = (int *)uVar11;
  if (DAT_00436fe6 == '\0') {
    cli_report_error_and_exit(pvVar4);
    uVar11 = CONCAT44(extraout_EDX,DAT_00448ff8);
    pvVar4 = extraout_ECX_02;
  }
LAB_00405356:
  DAT_00448ff8 = (int *)uVar11;
  if (DAT_00437090 != '\0') {
    piVar2 = (int *)crt_fopen(pvVar4,&DAT_00435888);
    uVar5 = extraout_ECX_03;
    if (piVar2 == (int *)0x0) {
      crt_splitpath(local_128,(char *)local_1c);
      crt_splitpath(local_228,(char *)local_1c);
      crt_makepath(local_128,local_1c,local_528);
      piVar2 = (int *)crt_fopen(extraout_ECX_04,&DAT_00435888);
      uVar5 = extraout_ECX_05;
    }
    if (piVar2 == (int *)0x0) {
      cli_report_error_and_exit(uVar5);
      uVar11 = CONCAT44(extraout_EDX_07,DAT_00448ff8);
      pvVar4 = extraout_ECX_16;
    }
    else {
      do {
        uVar8 = crt_fread(piVar2,1);
        crt_fwrite(DAT_00448ff8,1);
        DAT_0043708c = DAT_0043708c + uVar8;
      } while (uVar8 != 0);
      uVar11 = crt_fclose(extraout_ECX_06,extraout_EDX_00);
      uVar11 = CONCAT44((int)((ulonglong)uVar11 >> 0x20),DAT_00448ff8);
      pvVar4 = extraout_ECX_07;
    }
  }
  DAT_00448ff8 = (int *)uVar11;
  crt_dos_gettime(pvVar4,(int)((ulonglong)uVar11 >> 0x20));
  crt_dos_getdate(0x6414855,extraout_EDX_01);
  sVar7 = (short)(local_26 + -0x7bc);
  local_26 = CONCAT22(local_26._2_2_,sVar7);
  DAT_00449014 = (short)((int)(uint)(local_1e & 0x3f) >> 1) +
                 (ushort)(local_1f & 0x3f) * 0x20 + (ushort)(local_20 & 0x1f) * 0x800;
  DAT_00449016 = (ushort)(local_27 & 0xf) * 0x20 + sVar7 * 0x200 + (ushort)(local_28 & 0x1f);
  DAT_00449010 = extraout_ECX_08;
  iVar3 = crt_fwrite(DAT_00448ff8,1);
  uVar5 = extraout_ECX_09;
  uVar6 = extraout_EDX_02;
  if (iVar3 != 0x27) {
    cli_report_error_and_exit(extraout_ECX_09);
    uVar5 = extraout_ECX_10;
    uVar6 = extraout_EDX_03;
  }
  if (DAT_00436ff1 != '\0') {
    uVar8 = 0xffffffff;
    pcVar9 = &DAT_00448760;
    do {
      if (uVar8 == 0) break;
      uVar8 = uVar8 - 1;
      cVar1 = *pcVar9;
      pcVar9 = pcVar9 + 1;
    } while (cVar1 != '\0');
    cli_abbreviate_long_path(~uVar8 - 1,(ushort)(~uVar8 - 1));
    crt_sprintf(this,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 400));
    crt_printf();
    uVar5 = CONCAT31((int3)((uint)extraout_ECX_11 >> 8),DAT_00436fe1);
    uVar6 = extraout_EDX_04;
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      uVar5 = extraout_ECX_12;
      uVar6 = extraout_EDX_05;
    }
  }
  uVar11 = CONCAT44(uVar6,DAT_00448fc4);
  if (DAT_00436fd4 != '\0') {
    uVar11 = crt_malloc(uVar5,uVar6);
    DAT_00448f98 = (int)uVar11;
    uVar5 = extraout_ECX_13;
    if (DAT_00448f98 != 0) {
      uVar11 = crt_malloc(extraout_ECX_13,(int)((ulonglong)uVar11 >> 0x20));
      DAT_00448fc4 = (int)uVar11;
      uVar5 = extraout_ECX_17;
      if (DAT_00448fc4 != 0) goto LAB_004055c2;
    }
    cli_report_error_and_exit(uVar5);
    uVar11 = CONCAT44(extraout_EDX_06,DAT_00448fc4);
    uVar5 = extraout_ECX_14;
  }
LAB_004055c2:
  DAT_00448fc4 = (int)uVar11;
  if (DAT_00436fd6 == '\0') {
    return;
  }
  uVar11 = crt_malloc(uVar5,(int)((ulonglong)uVar11 >> 0x20));
  DAT_00448fc0 = (int)uVar11;
  uVar5 = extraout_ECX_18;
  if (DAT_00448fc0 != 0) {
    uVar11 = crt_malloc(extraout_ECX_18,(int)((ulonglong)uVar11 >> 0x20));
    DAT_00448fa0 = (int)uVar11;
    uVar5 = extraout_ECX_19;
    if (DAT_00448fa0 != 0) {
      return;
    }
  }
  cli_report_error_and_exit(uVar5);
  return;
}

/* 00407960 | FUN_00407960 | verified
 * Build the current source filename and cache its size for compression.
 */
// [UHARC function map]
// Original: FUN_00407960 @ 00407960
// Responsibility: Build the current source filename and cache its size for compression.
// Module: archive_create
// Confidence: verified
// Evidence: Uses sorted entry pointer DAT_0043701c, directory table, filename at +0xf, and stores
// size at +3.; research/ghidra/exports/uharc-unpacked-decomp.c:7273; function index body size 270
// bytes.
// [/UHARC function map]

void archive_prepare_source_entry_path(void)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  undefined4 extraout_ECX;
  char *pcVar4;
  char *pcVar5;
  char *pcVar6;
  
  pcVar5 = &DAT_00448350;
  pcVar4 = *(char **)(DAT_00437014 + (uint)**(ushort **)(DAT_0043701c + DAT_0043706c * 4) * 4);
  do {
    cVar1 = *pcVar4;
    *pcVar5 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar4[1];
    pcVar4 = pcVar4 + 2;
    pcVar5[1] = cVar1;
    pcVar5 = pcVar5 + 2;
  } while (cVar1 != '\0');
  pcVar4 = *(char **)(*(int *)(DAT_0043701c + DAT_0043706c * 4) + 0xf);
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
  DAT_00448fd8 = *(undefined4 *)(*(int *)(DAT_0043701c + DAT_0043706c * 4) + 3);
  return;
}

/* 00409840 | FUN_00409840 | verified
 * Read source data, update CRC, and apply configured preprocessing filters.
 */
// [UHARC function map]
// Original: FUN_00409840 @ 00409840
// Responsibility: Read source data, update CRC, and apply configured preprocessing filters.
// Module: archive_create
// Confidence: verified
// Evidence: Reads via 0040e1d0, updates 004050c0, invokes executable/media encoders
// 00409220/00409000.; research/ghidra/exports/uharc-unpacked-decomp.c:8403; function index body
// size 441 bytes.
// [/UHARC function map]

uint __fastcall archive_read_filtered_source_data(undefined4 param_1,uint param_2)

{
  undefined1 *puVar1;
  undefined4 *in_EAX;
  uint uVar2;
  uint uVar3;
  uint extraout_ECX;
  undefined4 extraout_ECX_00;
  uint extraout_ECX_01;
  uint uVar4;
  uint uVar5;
  undefined4 *puVar6;
  undefined4 *puVar7;
  uint local_24;
  uint local_18;
  
  local_24 = 0;
  if (param_2 < DAT_00448fe8) {
    uVar5 = param_2;
  }
  else {
    uVar5 = DAT_00448fe8;
  }
  uVar3 = DAT_00448fe8;
  local_18 = param_2;
  if (uVar5 != 0) {
    puVar6 = &DAT_00448fac;
    puVar7 = in_EAX;
    for (uVar3 = uVar5 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
      *puVar7 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar7 = puVar7 + 1;
    }
    for (uVar3 = uVar5 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
      *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar7 = (undefined4 *)((int)puVar7 + 1);
    }
    uVar3 = 0;
    uVar4 = uVar5;
    if (uVar5 != 0) {
      do {
        uVar2 = uVar3 + 1;
        puVar1 = (undefined1 *)((int)&DAT_00448fac + uVar4);
        uVar4 = uVar4 + 1;
        *(undefined1 *)((int)&DAT_00448fac + uVar3) = *puVar1;
        uVar3 = uVar2;
      } while (uVar2 < uVar5);
    }
    DAT_00448fe8 = DAT_00448fe8 - uVar5;
    local_18 = param_2 - uVar5;
    uVar3 = 0;
  }
  if (local_18 != 0) {
    if (DAT_00449038 == '\0') {
      local_24 = crt_fread(DAT_00448ff0,1);
      crc32_update_archive_state(extraout_ECX_00,local_24);
      uVar3 = extraout_ECX_01;
    }
    else {
      puVar6 = (undefined4 *)(DAT_00448fc0 + DAT_00448fa4);
      puVar7 = in_EAX;
      for (uVar3 = local_18 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
        *puVar7 = *puVar6;
        puVar6 = puVar6 + 1;
        puVar7 = puVar7 + 1;
      }
      for (uVar3 = local_18 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
        *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
        puVar6 = (undefined4 *)((int)puVar6 + 1);
        puVar7 = (undefined4 *)((int)puVar7 + 1);
      }
      uVar3 = DAT_00448fa4 + local_18;
      local_24 = local_18;
      DAT_00448fa4 = uVar3;
    }
  }
  uVar5 = uVar5 + local_24;
  if ((DAT_00448fb0 != 0) && (5 < DAT_00448fec)) {
    if (uVar5 < DAT_00448fec - 5) {
      uVar4 = 4 - DAT_00448fe8;
      puVar6 = (undefined4 *)((int)&DAT_00448fac + DAT_00448fe8);
      uVar3 = crt_fread(DAT_00448ff0,1);
      DAT_00448fe8 = DAT_00448fe8 + uVar3;
      crc32_update_archive_state(DAT_00448fe8,uVar4);
      puVar7 = (undefined4 *)((int)in_EAX + uVar5);
      for (uVar3 = uVar4 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
        *puVar7 = *puVar6;
        puVar6 = puVar6 + 1;
        puVar7 = puVar7 + 1;
      }
      for (uVar4 = uVar4 & 3; uVar4 != 0; uVar4 = uVar4 - 1) {
        *(undefined1 *)puVar7 = *(undefined1 *)puVar6;
        puVar6 = (undefined4 *)((int)puVar6 + 1);
        puVar7 = (undefined4 *)((int)puVar7 + 1);
      }
      uVar3 = 0;
    }
    filter_executable_encode(uVar3,uVar5);
    uVar3 = extraout_ECX;
  }
  if (DAT_00448fbc == 0) {
    return uVar5;
  }
  filter_media_delta_encode(uVar3,uVar5);
  return uVar5;
}

/* 00409ed0 | FUN_00409ed0 | verified
 * Configure and run compression of the archive file-data stream.
 */
// [UHARC function map]
// Original: FUN_00409ed0 @ 00409ed0
// Responsibility: Configure and run compression of the archive file-data stream.
// Module: archive_create
// Confidence: verified
// Evidence: Configures codec options, callback boundaries and encryption, calls 0040d560, reports
// codec errors and restores console title.; research/ghidra/exports/uharc-unpacked-decomp.c:8514;
// function index body size 1396 bytes.
// [/UHARC function map]

undefined8 __fastcall archive_encode_file_data(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  uint uVar5;
  int extraout_ECX;
  int iVar6;
  undefined4 extraout_ECX_00;
  void *extraout_ECX_01;
  void *extraout_ECX_02;
  void *extraout_ECX_03;
  void *this;
  void *extraout_ECX_04;
  undefined4 extraout_ECX_05;
  byte bVar7;
  int extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  char *pcVar8;
  char *pcVar9;
  char *pcVar10;
  longlong lVar11;
  DWORD local_28;
  int local_24;
  char local_20;
  byte local_1c;
  
  local_20 = '\x01';
  DAT_00437068 = 0;
  *DAT_00437020 = *(undefined4 *)(*DAT_0043701c + 3);
  iVar6 = 0;
  while( true ) {
    uVar5 = DAT_00437068 + 1;
    iVar3 = iVar6 + 4;
    if (DAT_00437040 <= uVar5) break;
    DAT_00437068 = uVar5;
    *(int *)((int)DAT_00437020 + iVar3) =
         *(int *)((int)DAT_00437020 + iVar6) + *(int *)(*(int *)((int)DAT_0043701c + iVar3) + 3);
    iVar6 = iVar3;
  }
  DAT_00437068 = 0;
  DAT_00448fec = 0;
  DAT_00448fdc = DAT_0044901d;
  if (DAT_0044901d == 0) {
    DAT_0044908c = 0;
    DAT_00436ff3 = 0;
    DAT_00449088 = 0;
    cli_report_codec_progress(uVar5,(void *)0x0);
    uVar5 = 0;
    if (DAT_00437040 != 0) {
      do {
        cli_report_codec_progress(uVar5,(void *)0x0);
        uVar5 = extraout_ECX + 1;
      } while (uVar5 < DAT_00437040);
    }
    cli_report_codec_progress(uVar5,(void *)0x0);
    uVar4 = 0;
    DAT_0044901a = 0;
    DAT_00449021 = 0;
    goto LAB_00409fa6;
  }
  bVar7 = 0;
  local_1c = 0xff;
  uVar2 = DAT_00436ff8;
  do {
    DAT_00436ff8 = uVar2;
    if (DAT_00436ff8 < 2) break;
    uVar5 = (DAT_00436ff8 >> 1) * 0x400;
    uVar2 = DAT_00436ff8 >> 1;
  } while (DAT_0044901d < uVar5);
  for (; uVar5 = CONCAT31((int3)(uVar5 >> 8),bVar7), (uint)(1 << (bVar7 & 0x1f)) < DAT_00436ff8;
      bVar7 = bVar7 + 1) {
  }
  switch(DAT_00436ff3) {
  case 0:
    DAT_00436fd4 = 0;
    local_24 = 0;
    DAT_00436fd7 = 0;
    break;
  case 1:
    local_1c = 0x28;
    local_24 = bVar7 + 0x28;
    alz_configure_before_init(uVar5,DAT_00436fd1);
    break;
  case 2:
    local_1c = 0x38;
    local_24 = bVar7 + 0x38;
    alz_configure_before_init(uVar5,DAT_00436fd1);
    break;
  case 3:
    local_1c = 0x48;
    local_24 = (CONCAT11(0x48,bVar7) & 0xff) + 0x48;
    alz_configure_before_init(uVar5,DAT_00436fd1);
    break;
  case 4:
    local_1c = 0x18;
    local_24 = bVar7 + 0x18;
    ppm_configure_before_init(uVar5,DAT_00436fd1);
    break;
  case 5:
    DAT_00436fd7 = DAT_00436fd1;
    local_1c = 8;
    local_24 = bVar7 + 8;
    break;
  case 6:
    DAT_00436fd7 = DAT_00436fd1;
    local_24 = bVar7 + 2;
    local_1c = 2;
    break;
  case 7:
    DAT_00436fd4 = 0;
    DAT_00436fd7 = 0;
    local_24 = 1;
  }
  codec_set_io_buffer_limit();
  codec_configure_progress_callback
            (CONCAT31((int3)((uint)extraout_ECX_00 >> 8),DAT_00436fdb),
             extraout_EDX >> (DAT_00436fdb & 0x1f));
  crypto_reset_stream_state();
  DAT_00449037 = (&DAT_00436f74)[local_24] == '\x04';
  do {
    DAT_0043731c = DAT_00437088;
    uVar5 = codec_encode_dispatch(DAT_00448fdc,0x409a00);
    if ((uVar5 != 2) || (local_24 <= (int)(uint)local_1c)) break;
    local_24 = local_24 + -1;
    DAT_00436ff8 = DAT_00436ff8 >> 1;
  } while (local_20 != '\0');
  SetConsoleTitleA(s_UHARC_004357cc);
  if (uVar5 != 0) {
    this = extraout_ECX_01;
    uVar4 = extraout_EDX_00;
    if (DAT_00436ff1 != '\0') {
      if (DAT_00436fef != '\x04') {
        crt_printf();
      }
      crt_printf();
      this = extraout_ECX_02;
      uVar4 = extraout_EDX_01;
    }
    if (uVar5 < 3) {
LAB_0040a1cb:
      codec_error_string(this,uVar4);
      this = extraout_ECX_03;
    }
    else if (uVar5 < 4) {
      crt_sprintf(this,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0x10c));
      this = extraout_ECX_04;
    }
    else if (uVar5 != 4) goto LAB_0040a1cb;
    cli_report_error_and_exit(this);
  }
  DAT_00449021 = DAT_00449084;
  uVar4 = CONCAT31((int3)((uint)DAT_00449084 >> 8),(undefined1)local_24);
  DAT_0044901a = (undefined1)local_24;
LAB_00409fa6:
  if (DAT_00436fdf == '\0') {
    if (DAT_00436fda != '\0') {
      local_28 = 0;
      DAT_00437068 = 0;
      if (DAT_00437040 != 0) {
        do {
          pcVar8 = *(char **)(DAT_00437014 + (uint)*(ushort *)DAT_0043701c[DAT_00437068] * 4);
          pcVar9 = &DAT_00448c74;
          do {
            cVar1 = *pcVar8;
            *pcVar9 = cVar1;
            if (cVar1 == '\0') break;
            cVar1 = pcVar8[1];
            pcVar8 = pcVar8 + 2;
            pcVar9[1] = cVar1;
            pcVar9 = pcVar9 + 2;
          } while (cVar1 != '\0');
          pcVar8 = *(char **)(DAT_0043701c[DAT_00437068] + 0xf);
          iVar6 = -1;
          pcVar9 = &DAT_00448c74;
          do {
            pcVar10 = pcVar9;
            if (iVar6 == 0) break;
            iVar6 = iVar6 + -1;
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
          crt_get_file_attributes(iVar6,&local_28);
          crt_set_file_attributes(extraout_ECX_05,local_28 & 0xffffffdf);
          DAT_00437068 = DAT_00437068 + 1;
          if (DAT_00437040 <= DAT_00437068) {
            return CONCAT44(param_2,DAT_00437068);
          }
        } while( true );
      }
    }
  }
  else {
    DAT_00437068 = 0;
    if (DAT_00437040 != 0) {
      do {
        pcVar8 = *(char **)((uint)*(ushort *)DAT_0043701c[DAT_00437068] * 4 + DAT_00437014);
        pcVar9 = &DAT_00448c74;
        do {
          cVar1 = *pcVar8;
          *pcVar9 = cVar1;
          if (cVar1 == '\0') break;
          cVar1 = pcVar8[1];
          pcVar8 = pcVar8 + 2;
          pcVar9[1] = cVar1;
          pcVar9 = pcVar9 + 2;
        } while (cVar1 != '\0');
        uVar5 = DAT_00437068;
        pcVar8 = *(char **)(DAT_0043701c[DAT_00437068] + 0xf);
        iVar6 = -1;
        pcVar9 = &DAT_00448c74;
        do {
          pcVar10 = pcVar9;
          if (iVar6 == 0) break;
          iVar6 = iVar6 + -1;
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
        lVar11 = crt_remove_file_thunk(iVar6,uVar5);
        uVar4 = (undefined4)lVar11;
        DAT_00437068 = DAT_00437068 + 1;
      } while (DAT_00437068 < DAT_00437040);
    }
  }
  return CONCAT44(param_2,uVar4);
}
