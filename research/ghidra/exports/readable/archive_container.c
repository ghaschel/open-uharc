/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00405680 | FUN_00405680 | probable
 * Inspect a PE executable to locate its appended archive payload.
 */
// [UHARC function map]
// Original: FUN_00405680 @ 00405680
// Responsibility: Inspect a PE executable to locate its appended archive payload.
// Module: archive_container
// Confidence: probable
// Evidence: Checks DOS MZ 0x5a4d, seeks to PE header and section-table offsets and reads 0x28-byte
// section headers.; research/ghidra/exports/uharc-unpacked-decomp.c:5495; function index body size
// 247 bytes.
// [/UHARC function map]

longlong __fastcall archive_find_sfx_payload_offset(undefined4 param_1,uint param_2)

{
  int *piVar1;
  uint uVar2;
  uint uVar3;
  int *extraout_ECX;
  undefined4 extraout_ECX_00;
  uint extraout_ECX_01;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 uVar4;
  uint uVar5;
  int iVar6;
  short local_98;
  int local_5c;
  int local_48;
  int local_44;
  ushort local_2e;
  
  piVar1 = (int *)crt_fopen(param_1,&DAT_00435888);
  uVar5 = 0;
  if (piVar1 != (int *)0x0) {
    uVar2 = crt_fread(piVar1,0x40);
    if (uVar2 != 0) {
      if (local_98 != 0x5a4d) {
        return (ulonglong)param_2 << 0x20;
      }
      crt_fseek(piVar1,local_5c + 4);
      uVar2 = crt_fread(extraout_ECX,0x14);
      if (uVar2 != 0) {
        uVar3 = (uint)local_2e;
        crt_fseek(extraout_ECX_00,local_5c + 0xf8);
        iVar6 = 1;
        uVar2 = extraout_ECX_01;
        uVar4 = extraout_EDX;
        if (uVar3 != 0) {
          do {
            uVar2 = crt_fread(piVar1,0x28);
            if (uVar2 == 0) goto LAB_004056a0;
            if (uVar5 < (uint)(local_44 + local_48)) {
              uVar5 = local_44 + local_48;
            }
            iVar6 = iVar6 + 1;
            uVar2 = uVar3;
            uVar4 = extraout_EDX_00;
          } while (iVar6 <= (int)uVar3);
        }
        crt_fclose(uVar2,uVar4);
        return CONCAT44(param_2,uVar5);
      }
    }
  }
LAB_004056a0:
  return (ulonglong)param_2 << 0x20;
}

/* 00405780 | FUN_00405780 | verified
 * Open an archive or SFX payload, validate format version and header CRC, and allocate reader tables.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00405780 @ 00405780
// Responsibility: Open an archive or SFX payload, validate format version and header CRC, and
// allocate reader tables.
// Module: archive_container
// Confidence: verified
// Evidence: Reads 0x27 bytes, checks 0x06414855/UHA signature, emits use-UHARC-version message,
// CRCs 0x1f bytes, calls 00405680.; research/ghidra/exports/uharc-unpacked-decomp.c:5556; function
// index body size 977 bytes.
// [/UHARC function map]

void __fastcall archive_open_and_validate_header(undefined4 param_1)

{
  uint uVar1;
  DWORD DVar2;
  uint uVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  void *extraout_ECX_04;
  void *extraout_ECX_05;
  byte *pbVar4;
  void *extraout_ECX_06;
  void *extraout_ECX_07;
  undefined4 extraout_ECX_08;
  void *this;
  void *extraout_ECX_09;
  void *extraout_ECX_10;
  void *extraout_ECX_11;
  void *extraout_ECX_12;
  void *pvVar5;
  void *extraout_ECX_13;
  void *extraout_ECX_14;
  void *extraout_ECX_15;
  undefined4 extraout_ECX_16;
  byte *extraout_ECX_17;
  undefined4 extraout_ECX_18;
  void *extraout_ECX_19;
  undefined4 extraout_ECX_20;
  undefined4 extraout_ECX_21;
  undefined4 uVar6;
  char cVar7;
  uint extraout_EDX;
  undefined2 extraout_var;
  int iVar8;
  int extraout_EDX_00;
  undefined2 extraout_var_00;
  int extraout_EDX_01;
  int extraout_EDX_02;
  undefined4 extraout_EDX_03;
  uint extraout_EDX_04;
  char *pcVar9;
  longlong lVar10;
  undefined8 uVar11;
  byte *pbVar12;
  char local_43e [258];
  undefined1 local_33c [768];
  undefined1 local_3c [32];
  byte local_1c [4];
  
  DVar2 = crt_dos_findfirst(param_1,0);
  uVar6 = extraout_ECX;
  uVar3 = extraout_EDX;
  if (DVar2 == 0) {
    crt_splitpath(local_33c,(char *)local_1c);
    crt_makepath(local_43e,local_1c,(byte *)0x0);
    uVar6 = extraout_ECX_16;
    uVar3 = extraout_EDX_04;
  }
  crt_dos_findclose(uVar6,uVar3);
  lVar10 = archive_find_sfx_payload_offset(extraout_ECX_00,0x435888);
  DAT_0043708c = (undefined4)lVar10;
  DAT_00448ff8 = (int *)crt_fopen(extraout_ECX_01,(int)((ulonglong)lVar10 >> 0x20));
  DAT_00436fe5 = DAT_00448ff8 != (int *)0x0;
  uVar6 = extraout_ECX_02;
  if (!(bool)DAT_00436fe5) {
    cli_report_error_and_exit(extraout_ECX_02);
    uVar6 = extraout_ECX_03;
  }
  archive_seek_payload_checked(uVar6,0x40);
  uVar3 = crt_fread(DAT_00448ff8,1);
  pvVar5 = extraout_ECX_04;
  if (uVar3 != 0x27) {
    cli_report_error_and_exit(extraout_ECX_04);
    pvVar5 = extraout_ECX_05;
  }
  if (DAT_00449010 != 0x6414855) {
    if ((DAT_00449010 & 0xffffff) == 0x414855) {
      crt_sprintf(pvVar5,local_3c,(byte *)s___>_use_UHARC_version__X__X_004358a4);
      pbVar4 = extraout_ECX_17;
      pbVar12 = *(byte **)(PTR_PTR_00437004 + 0x144);
    }
    else {
      pbVar4 = *(byte **)(PTR_PTR_00437004 + 0x144);
      pbVar12 = pbVar4;
    }
    crt_sprintf(pbVar4,&DAT_00448350,pbVar12);
    cli_report_error_and_exit(extraout_ECX_18);
  }
  uVar3 = (uint)DAT_00449035 << 8;
  do {
    cVar7 = (char)uVar3;
    pbVar4 = (byte *)((int)&DAT_00449014 + (uVar3 & 0xff));
    uVar1 = uVar3 >> 8;
    uVar3 = CONCAT31((int3)(uVar3 >> 8),cVar7 + 1U);
    *pbVar4 = *pbVar4 ^ cVar7 * cVar7 + (char)uVar1;
  } while ((byte)(cVar7 + 1U) < 0x1f);
  DAT_00448fe0 = 0xffffffff;
  crc32_update_archive_state(pbVar4,0x1f);
  iVar8 = CONCAT22(extraout_var,_DAT_00449035);
  pvVar5 = extraout_ECX_06;
  if ((ushort)~(ushort)DAT_00448fe0 != _DAT_00449035) {
    cli_report_error_and_exit(extraout_ECX_06);
    pvVar5 = extraout_ECX_07;
    iVar8 = extraout_EDX_00;
  }
  if (DAT_00436ff1 != '\0') {
    uVar11 = cli_format_hours_minutes(pvVar5,iVar8);
    cli_format_dos_date(extraout_ECX_08,(int)((ulonglong)uVar11 >> 0x20));
    uVar3 = 0xffffffff;
    pcVar9 = &DAT_00448760;
    do {
      if (uVar3 == 0) break;
      uVar3 = uVar3 - 1;
      cVar7 = *pcVar9;
      pcVar9 = pcVar9 + 1;
    } while (cVar7 != '\0');
    cli_abbreviate_long_path(~uVar3 - 1,(ushort)(~uVar3 - 1));
    crt_sprintf(this,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 0x194));
    crt_printf();
    iVar8 = (uint)CONCAT21(extraout_var_00,DAT_00436fe1) << 8;
    pvVar5 = extraout_ECX_09;
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      pvVar5 = extraout_ECX_10;
      iVar8 = extraout_EDX_01;
    }
  }
  if ((((DAT_00449018 & 4) != 0) || (((DAT_00449018 & 2) != 0 && (DAT_00436fcc != '\x03')))) &&
     (DAT_00436fce == '\0')) {
    if ((DAT_00436ff1 != '\0') && (crt_printf(), pvVar5 = extraout_ECX_11, DAT_00436fe1 != '\0')) {
      crt_fprintf();
      pvVar5 = extraout_ECX_12;
    }
    cli_report_error_and_exit(pvVar5);
    pvVar5 = extraout_ECX_13;
    iVar8 = extraout_EDX_02;
  }
  uVar6 = CONCAT31((int3)((uint)iVar8 >> 8),DAT_00449019);
  uVar11 = CONCAT44(uVar6,DAT_00448fc4);
  DAT_00436fd4 = (DAT_00449019 & 1) != 0;
  DAT_00436fd7 = (DAT_00449019 & 2) != 0;
  DAT_00436fd6 = (DAT_00449019 & 0x80) != 0;
  DAT_00437319 = (DAT_00449019 & 0x40) != 0;
  if ((bool)DAT_00436fd4) {
    uVar11 = crt_malloc(pvVar5,uVar6);
    DAT_00448f98 = (int)uVar11;
    pvVar5 = extraout_ECX_14;
    if (DAT_00448f98 != 0) {
      uVar11 = crt_malloc(extraout_ECX_14,(int)((ulonglong)uVar11 >> 0x20));
      DAT_00448fc4 = (int)uVar11;
      pvVar5 = extraout_ECX_19;
      if (DAT_00448fc4 != 0) goto LAB_004059fa;
    }
    cli_report_error_and_exit(pvVar5);
    uVar11 = CONCAT44(extraout_EDX_03,DAT_00448fc4);
    pvVar5 = extraout_ECX_15;
  }
LAB_004059fa:
  DAT_00448fc4 = (int)uVar11;
  if (DAT_00436fd6 == '\0') {
    return;
  }
  uVar11 = crt_malloc(pvVar5,(int)((ulonglong)uVar11 >> 0x20));
  DAT_00448fc0 = (int)uVar11;
  uVar6 = extraout_ECX_20;
  if (DAT_00448fc0 != 0) {
    uVar11 = crt_malloc(extraout_ECX_20,(int)((ulonglong)uVar11 >> 0x20));
    DAT_00448fa0 = (int)uVar11;
    uVar6 = extraout_ECX_21;
    if (DAT_00448fa0 != 0) {
      return;
    }
  }
  cli_report_error_and_exit(uVar6);
  return;
}

/* 00405b60 | FUN_00405b60 | verified
 * Seek relative to the archive payload base and fail on seek errors.
 */
// [UHARC function map]
// Original: FUN_00405b60 @ 00405b60
// Responsibility: Seek relative to the archive payload base and fail on seek errors.
// Module: archive_container
// Confidence: verified
// Evidence: Calls 0040e688 with DAT_0043708c + in_EAX; error branch calls 004011a0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:5739; function index body size 47 bytes.
// [/UHARC function map]

void __fastcall archive_seek_payload_checked(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  int iVar1;
  undefined4 extraout_ECX;
  
  iVar1 = crt_fseek(param_2,DAT_0043708c + in_EAX);
  if (iVar1 == 0) {
    return;
  }
  cli_report_error_and_exit(extraout_ECX);
  return;
}

/* 00405b90 | FUN_00405b90 | probable
 * Update the archive header when writing, close the stream, and install the temporary output.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00405b90 @ 00405b90
// Responsibility: Update the archive header when writing, close the stream, and install the
// temporary output.
// Module: archive_container
// Confidence: probable
// Evidence: CRCs 0x1f header bytes, writes 0x27-byte header, closes stream, and calls MoveFileA
// wrapper 0040e800.; research/ghidra/exports/uharc-unpacked-decomp.c:5758; function index body size
// 372 bytes.
// [/UHARC function map]

void __fastcall archive_finalize_and_close(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  int iVar2;
  byte *pbVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar4;
  undefined4 extraout_ECX_03;
  char cVar5;
  uint uVar6;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined8 uVar7;
  longlong lVar8;
  
  if (DAT_00436fcc == '\x01') {
    DAT_00436fcf = DAT_00436fcf & DAT_00436fce;
    if (DAT_00436fce != 0) {
      DAT_00449018 = DAT_00449018 | 2;
    }
    if (DAT_00436fcf != 0) {
      DAT_00449018 = DAT_00449018 | 4;
    }
    if (DAT_00436fd4 != '\0') {
      DAT_00449019 = DAT_00449019 | 1;
    }
    if (DAT_00436fd7 != '\0') {
      DAT_00449019 = DAT_00449019 | 2;
    }
    if (DAT_00436fd6 != '\0') {
      DAT_00449019 = DAT_00449019 | 0x80;
    }
    if (DAT_00437319 != '\0') {
      DAT_00449019 = DAT_00449019 | 0x40;
    }
    DAT_00448fe0 = 0xffffffff;
    crc32_update_archive_state(param_1,0x1f);
    _DAT_00449035 = ~(ushort)DAT_00448fe0;
    uVar6 = (uint)DAT_00449035 << 8;
    do {
      cVar5 = (char)uVar6;
      pbVar3 = (byte *)((int)&DAT_00449014 + (uVar6 & 0xff));
      uVar1 = uVar6 >> 8;
      uVar6 = CONCAT31((int3)(uVar6 >> 8),cVar5 + 1U);
      *pbVar3 = *pbVar3 ^ cVar5 * cVar5 + (char)uVar1;
    } while ((byte)(cVar5 + 1U) < 0x1f);
    archive_seek_payload_checked(pbVar3,0x41);
    iVar2 = crt_fwrite(DAT_00448ff8,1);
    param_1 = extraout_ECX;
    param_2 = extraout_EDX;
    if (iVar2 != 0x27) {
      cli_report_error_and_exit(extraout_ECX);
      param_1 = extraout_ECX_00;
      param_2 = extraout_EDX_00;
    }
  }
  uVar7 = crt_fclose(param_1,param_2);
  if ((int)uVar7 == 0) {
    DAT_00436fe5 = 0;
    uVar4 = extraout_ECX_01;
  }
  else {
    cli_report_error_and_exit(extraout_ECX_01);
    uVar4 = extraout_ECX_02;
  }
  if (DAT_00436fcc == '\x01') {
    lVar8 = crt_rename(uVar4,&DAT_00448760);
    if ((int)lVar8 != 0) {
      cli_report_error_and_exit(extraout_ECX_03);
      return;
    }
  }
  DAT_00436fe6 = 0;
  return;
}
