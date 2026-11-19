/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00405e80 | FUN_00405e80 | verified
 * Report an error from compressed metadata encoding.
 */
// [UHARC function map]
// Original: FUN_00405e80 @ 00405e80
// Responsibility: Report an error from compressed metadata encoding.
// Module: archive_metadata
// Confidence: verified
// Evidence: Uses 0040e840 codec error text and format "%s (CmpEncode Table)" before 004011a0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:5869; function index body size 134 bytes.
// [/UHARC function map]

void __fastcall archive_report_metadata_encode_error(undefined4 param_1)

{
  int in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  void *this;
  undefined4 extraout_ECX_01;
  int extraout_EDX;
  int extraout_EDX_00;
  
  if (DAT_00436ff1 != '\0') {
    crt_printf();
    param_1 = extraout_ECX;
    in_EAX = extraout_EDX;
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      param_1 = extraout_ECX_00;
      in_EAX = extraout_EDX_00;
    }
  }
  if (in_EAX == 4) {
    cli_report_error_and_exit(param_1);
    return;
  }
  codec_error_string(param_1,in_EAX);
  crt_sprintf(this,&DAT_00448350,(byte *)s__s__CmpEncode_Table__004358c8);
  cli_report_error_and_exit(extraout_ECX_01);
  return;
}

/* 00405f10 | FUN_00405f10 | verified
 * Build and encode directory, filename, and file-property metadata tables.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00405f10 @ 00405f10
// Responsibility: Build and encode directory, filename, and file-property metadata tables.
// Module: archive_metadata
// Confidence: verified
// Evidence: Password seeding/reset, packs table fields, calls 0040d560 with table callbacks, and
// reports CmpEncode Table failures.; research/ghidra/exports/uharc-unpacked-decomp.c:5904; function
// index body size 1986 bytes.
// [/UHARC function map]

void __fastcall archive_encode_metadata_tables(undefined2 *param_1)

{
  char cVar1;
  undefined2 uVar2;
  uint uVar3;
  int iVar4;
  undefined2 *extraout_ECX;
  undefined2 *extraout_ECX_00;
  undefined2 *extraout_ECX_01;
  undefined4 extraout_ECX_02;
  uint extraout_ECX_03;
  undefined4 extraout_ECX_04;
  uint uVar5;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 *puVar6;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 uVar7;
  int iVar8;
  int extraout_EDX;
  int *piVar9;
  int iVar10;
  undefined2 *puVar11;
  undefined *puVar12;
  int iVar13;
  char *pcVar14;
  char *pcVar15;
  byte *pbVar16;
  undefined4 *puVar17;
  undefined2 *puVar18;
  undefined8 uVar19;
  byte local_740 [260];
  char local_63c [256];
  char local_53c;
  undefined1 local_33c [256];
  undefined1 local_23c [512];
  undefined2 *local_3c;
  int local_38;
  uint local_34;
  undefined2 *local_30;
  undefined2 *local_2c;
  undefined4 local_28;
  int local_24;
  char local_20 [8];
  
  if (DAT_00436fcf == '\0') {
    PTR_s_UHARC_Default_Password_00437000 = s_UHARC_Default_Password_00436414;
    crypto_derive_password_state();
    param_1 = extraout_ECX_00;
  }
  if (DAT_00436ff2 == '\0') {
    pcVar14 = &DAT_0043576c;
    pcVar15 = (char *)*DAT_00437014;
    do {
      cVar1 = *pcVar14;
      *pcVar15 = cVar1;
      if (cVar1 == '\0') break;
      cVar1 = pcVar14[1];
      pcVar14 = pcVar14 + 2;
      pcVar15[1] = cVar1;
      pcVar15 = pcVar15 + 2;
    } while (cVar1 != '\0');
    param_1 = (undefined2 *)((int)DAT_00437058 - (DAT_00437054 + -1));
    DAT_0043703c = (undefined2 *)0x1;
    uVar3 = 0;
    DAT_00437058 = param_1;
    if (DAT_00437040 != 0) {
      iVar8 = 0;
      do {
        uVar5 = DAT_00437040;
        param_1 = *(undefined2 **)(DAT_0043701c + iVar8);
        iVar8 = iVar8 + 4;
        uVar3 = uVar3 + 1;
        *param_1 = 0;
      } while (uVar3 < uVar5);
    }
  }
  if ((DAT_00436ff2 == '\x01') && (puVar11 = (undefined2 *)0x0, DAT_0043703c != (undefined2 *)0x0))
  {
    iVar8 = 0;
    do {
      crt_splitpath(local_33c,local_20 + 4);
      iVar4 = -1;
      pcVar15 = local_20 + 4;
      do {
        if (iVar4 == 0) break;
        iVar4 = iVar4 + -1;
        cVar1 = *pcVar15;
        pcVar15 = pcVar15 + 1;
      } while (cVar1 != '\0');
      param_1 = (undefined2 *)0x0;
      if (iVar4 != -2) {
        DAT_00437058 = DAT_00437058 + -1;
        param_1 = (undefined2 *)(*(int *)(iVar8 + (int)DAT_00437014) + 2);
        *(undefined2 **)(iVar8 + (int)DAT_00437014) = param_1;
      }
      if (local_53c == '\\') {
        *(int *)(iVar8 + (int)DAT_00437014) = *(int *)(iVar8 + (int)DAT_00437014) + 1;
        DAT_00437058 = (undefined2 *)((int)DAT_00437058 + -1);
      }
      puVar11 = (undefined2 *)((int)puVar11 + 1);
      iVar8 = iVar8 + 4;
    } while (puVar11 < DAT_0043703c);
  }
  if ((DAT_00436ff2 == '\x02') &&
     (local_2c = (undefined2 *)0x0, param_1 = DAT_0043703c, DAT_0043703c != (undefined2 *)0x0)) {
    local_38 = 0;
    do {
      puVar12 = &DAT_00448148;
      local_3c = (undefined2 *)0x0;
      local_24 = local_38;
      while (puVar12 = *(undefined **)(puVar12 + 4), puVar12 != (undefined *)0x0) {
        pcVar15 = local_20;
        crt_splitpath(local_23c,local_20);
        pbVar16 = local_740;
        do {
          cVar1 = *pcVar15;
          *pbVar16 = cVar1;
          if (cVar1 == '\0') break;
          cVar1 = pcVar15[1];
          pcVar15 = pcVar15 + 2;
          pbVar16[1] = cVar1;
          pbVar16 = pbVar16 + 2;
        } while (cVar1 != '\0');
        pcVar15 = local_63c;
        iVar8 = -1;
        pbVar16 = local_740;
        do {
          pcVar14 = (char *)pbVar16;
          if (iVar8 == 0) break;
          iVar8 = iVar8 + -1;
          pcVar14 = (char *)(pbVar16 + 1);
          cVar1 = *pbVar16;
          pbVar16 = (byte *)pcVar14;
        } while (cVar1 != '\0');
        pcVar14 = pcVar14 + -1;
        do {
          cVar1 = *pcVar15;
          *pcVar14 = cVar1;
          if (cVar1 == '\0') break;
          cVar1 = pcVar15[1];
          pcVar15 = pcVar15 + 2;
          pcVar14[1] = cVar1;
          pcVar14 = pcVar14 + 2;
        } while (cVar1 != '\0');
        uVar3 = 0xffffffff;
        pbVar16 = local_740;
        do {
          if (uVar3 == 0) break;
          uVar3 = uVar3 - 1;
          cVar1 = *pbVar16;
          pbVar16 = pbVar16 + 1;
        } while (cVar1 != '\0');
        param_1 = (undefined2 *)(~uVar3 - 1);
        if ((local_3c < param_1) &&
           (piVar9 = (int *)((int)DAT_00437014 + local_24), uVar19 = crt_strstr(param_1,local_740),
           param_1 = extraout_ECX, (int)uVar19 == *piVar9)) {
          local_3c = extraout_ECX;
        }
      }
      local_38 = local_38 + 4;
      DAT_00437058 = (undefined2 *)((int)DAT_00437058 - (int)local_3c);
      *(int *)((int)DAT_00437014 + local_24) =
           *(int *)((int)DAT_00437014 + local_24) + (int)local_3c;
      local_2c = (undefined2 *)((int)local_2c + 1);
    } while (local_2c < DAT_0043703c);
  }
  if ((0xffffff < DAT_00437040) || ((undefined2 *)0xffffff < DAT_00437058)) {
    cli_report_error_and_exit(param_1);
    param_1 = extraout_ECX_01;
  }
  DAT_0044901b = DAT_0043703c._0_2_;
  DAT_00449025._0_2_ = (undefined2)DAT_00437040;
  DAT_00449025._2_1_ = (undefined1)(DAT_00437040 >> 0x10);
  ram0x00449028 = DAT_00437058._0_2_;
  DAT_0044902a = (undefined1)((uint)DAT_00437058 >> 0x10);
  DAT_00437050 = (undefined2 *)(DAT_00437040 * 0xb);
  if ((undefined2 *)(DAT_00437040 * 0xb) < DAT_00437058) {
    DAT_00437050 = DAT_00437058;
  }
  uVar19 = crt_malloc(param_1,DAT_00437040);
  DAT_00437024 = (undefined4 *)uVar19;
  if (DAT_00437024 == (undefined4 *)0x0) {
    cli_report_error_and_exit(extraout_ECX_02);
  }
  codec_set_io_buffer_limit();
  codec_configure_progress_callback(0,0);
  DAT_00448fe0 = 0xffffffff;
  if (DAT_00437040 != 0) {
    iVar8 = 0;
    uVar3 = extraout_ECX_03;
    puVar17 = DAT_00437024;
    do {
      uVar3 = uVar3 + 1;
      *puVar17 = *(undefined4 *)(*(int *)(DAT_0043701c + iVar8) + 7);
      iVar8 = iVar8 + 4;
      puVar17 = puVar17 + 1;
    } while (uVar3 < DAT_00437040);
  }
  crypto_reset_stream_state();
  DAT_00448fdc = DAT_00437040 << 2;
  iVar8 = codec_encode_dispatch(DAT_00448fdc,0x405e20);
  if (iVar8 != 0) {
    archive_report_metadata_encode_error(extraout_ECX_04);
  }
  iVar8 = 0;
  local_30 = (undefined2 *)0x0;
  if (DAT_0043703c != (undefined2 *)0x0) {
    iVar10 = 0;
    iVar4 = iVar8;
    do {
      puVar17 = DAT_00437024;
      uVar3 = 0xffffffff;
      pcVar15 = *(char **)(iVar10 + (int)DAT_00437014);
      do {
        if (uVar3 == 0) break;
        uVar3 = uVar3 - 1;
        cVar1 = *pcVar15;
        pcVar15 = pcVar15 + 1;
      } while (cVar1 != '\0');
      uVar3 = ~uVar3 - 1;
      iVar8 = iVar4 + 1;
      *(char *)((int)DAT_00437024 + iVar4) = (char)uVar3;
      if ((char)uVar3 != '\0') {
        puVar17 = (undefined4 *)((int)puVar17 + iVar8);
        iVar8 = iVar8 + (uVar3 & 0xff);
        puVar6 = *(undefined4 **)(iVar10 + (int)DAT_00437014);
        for (uVar5 = (uVar3 & 0xff) >> 2; uVar5 != 0; uVar5 = uVar5 - 1) {
          *puVar17 = *puVar6;
          puVar6 = puVar6 + 1;
          puVar17 = puVar17 + 1;
        }
        for (uVar3 = uVar3 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
          *(undefined1 *)puVar17 = *(undefined1 *)puVar6;
          puVar6 = (undefined4 *)((int)puVar6 + 1);
          puVar17 = (undefined4 *)((int)puVar17 + 1);
        }
      }
      local_30 = (undefined2 *)((int)local_30 + 1);
      iVar10 = iVar10 + 4;
      iVar4 = iVar8;
    } while (local_30 < DAT_0043703c);
  }
  iVar4 = 0;
  local_34 = 0;
  if (DAT_00437040 != 0) {
    do {
      puVar17 = DAT_00437024;
      uVar3 = 0xffffffff;
      pcVar15 = *(char **)(*(int *)(DAT_0043701c + iVar4) + 0xf);
      do {
        if (uVar3 == 0) break;
        uVar3 = uVar3 - 1;
        cVar1 = *pcVar15;
        pcVar15 = pcVar15 + 1;
      } while (cVar1 != '\0');
      uVar3 = ~uVar3 - 1;
      iVar10 = iVar8 + 1;
      *(char *)((int)DAT_00437024 + iVar8) = (char)uVar3;
      if ((char)uVar3 != '\0') {
        puVar17 = (undefined4 *)((int)puVar17 + iVar10);
        iVar10 = iVar10 + (uVar3 & 0xff);
        puVar6 = *(undefined4 **)(*(int *)(iVar4 + DAT_0043701c) + 0xf);
        for (uVar5 = (uVar3 & 0xff) >> 2; uVar5 != 0; uVar5 = uVar5 - 1) {
          *puVar17 = *puVar6;
          puVar6 = puVar6 + 1;
          puVar17 = puVar17 + 1;
        }
        for (uVar3 = uVar3 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
          *(undefined1 *)puVar17 = *(undefined1 *)puVar6;
          puVar6 = (undefined4 *)((int)puVar6 + 1);
          puVar17 = (undefined4 *)((int)puVar17 + 1);
        }
      }
      local_34 = local_34 + 1;
      iVar4 = iVar4 + 4;
      iVar8 = iVar10;
    } while (local_34 < DAT_00437040);
  }
  crypto_reset_stream_state();
  DAT_00448fdc = extraout_EDX;
  iVar8 = codec_encode_dispatch(extraout_EDX,0x405e20);
  uVar7 = extraout_ECX_05;
  if (iVar8 != 0) {
    archive_report_metadata_encode_error(extraout_ECX_05);
    uVar7 = extraout_ECX_06;
  }
  if (0xffffff < DAT_00449084) {
    cli_report_error_and_exit(uVar7);
  }
  DAT_0044902b._0_2_ = (undefined2)DAT_00449084;
  DAT_0044902b._2_1_ = (undefined1)(DAT_00449084 >> 0x10);
  DAT_00449031 = ~(ushort)DAT_00448fe0;
  uVar3 = 0;
  DAT_00448fe0 = 0xffffffff;
  puVar17 = DAT_00437024;
  if (DAT_00437040 != 0) {
    iVar8 = 0;
    puVar6 = DAT_00437024;
    do {
      uVar5 = DAT_00437040;
      piVar9 = (int *)(DAT_0043701c + iVar8);
      puVar17 = (undefined4 *)((int)puVar6 + 2);
      iVar8 = iVar8 + 4;
      uVar3 = uVar3 + 1;
      *(undefined2 *)puVar6 = *(undefined2 *)(*piVar9 + 0xd);
      puVar6 = puVar17;
    } while (uVar3 < uVar5);
  }
  uVar3 = 0;
  if (DAT_00437040 != 0) {
    iVar8 = 0;
    do {
      uVar5 = DAT_00437040;
      piVar9 = (int *)(DAT_0043701c + iVar8);
      iVar8 = iVar8 + 4;
      uVar3 = uVar3 + 1;
      *(undefined2 *)puVar17 = *(undefined2 *)(*piVar9 + 0xb);
      puVar17 = (undefined4 *)((int)puVar17 + 2);
    } while (uVar3 < uVar5);
  }
  puVar17 = DAT_00437024 + DAT_00437040;
  uVar3 = 0;
  if (DAT_00437040 != 0) {
    iVar8 = 0;
    puVar6 = puVar17;
    do {
      uVar2 = **(undefined2 **)(iVar8 + DAT_0043701c);
      local_28 = CONCAT22(local_28._2_2_,uVar2);
      iVar4 = local_28;
      local_28._0_1_ = (undefined1)uVar2;
      iVar10 = DAT_00437040 + uVar3;
      *(undefined1 *)puVar6 = (undefined1)local_28;
      local_28._1_1_ = (undefined1)((ushort)uVar2 >> 8);
      uVar3 = uVar3 + 1;
      *(undefined1 *)(iVar10 + (int)puVar17) = local_28._1_1_;
      iVar8 = iVar8 + 4;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      local_28 = iVar4;
    } while (uVar3 < DAT_00437040);
  }
  puVar11 = (undefined2 *)((int)DAT_00437024 + DAT_00437040 * 6);
  uVar3 = 0;
  if (DAT_00437040 != 0) {
    iVar4 = 0;
    iVar8 = 0;
    puVar18 = puVar11;
    do {
      iVar10 = *(int *)(*(int *)(DAT_0043701c + iVar4) + 3);
      iVar13 = iVar8 - iVar10;
      local_28._0_1_ = (undefined1)iVar13;
      *(undefined1 *)puVar18 = (undefined1)local_28;
      local_28._1_1_ = (undefined1)((uint)iVar13 >> 8);
      *(undefined1 *)((int)puVar11 + DAT_00437040 + uVar3) = local_28._1_1_;
      local_28._2_1_ = (undefined1)((uint)iVar13 >> 0x10);
      *(undefined1 *)((int)puVar11 + DAT_00437040 * 2 + uVar3) = local_28._2_1_;
      puVar18 = (undefined2 *)((int)puVar18 + 1);
      iVar4 = iVar4 + 4;
      iVar8 = DAT_00437040 * 3 + uVar3;
      local_28._3_1_ = (undefined1)((uint)iVar13 >> 0x18);
      uVar3 = uVar3 + 1;
      *(undefined1 *)((int)puVar11 + iVar8) = local_28._3_1_;
      iVar8 = iVar10;
      local_28 = iVar13;
    } while (uVar3 < DAT_00437040);
  }
  uVar3 = 0;
  if (DAT_00437040 != 0) {
    iVar8 = 0;
    puVar11 = (undefined2 *)((int)DAT_00437024 + DAT_00437040 * 10);
    do {
      uVar5 = DAT_00437040;
      piVar9 = (int *)(iVar8 + DAT_0043701c);
      iVar8 = iVar8 + 4;
      uVar3 = uVar3 + 1;
      *(undefined1 *)puVar11 = *(undefined1 *)(*piVar9 + 2);
      puVar11 = (undefined2 *)((int)puVar11 + 1);
    } while (uVar3 < uVar5);
  }
  crypto_reset_stream_state();
  DAT_00448fdc = DAT_00437040 * 0xb;
  iVar8 = codec_encode_dispatch(DAT_00448fdc,0x405e20);
  uVar7 = extraout_ECX_07;
  if (iVar8 != 0) {
    archive_report_metadata_encode_error(extraout_ECX_07);
    uVar7 = extraout_ECX_08;
  }
  if (0xffffff < DAT_00449084) {
    cli_report_error_and_exit(uVar7);
  }
  ram0x0044902e = (undefined2)DAT_00449084;
  DAT_00449030 = (undefined1)(DAT_00449084 >> 0x10);
  DAT_00449033 = ~(ushort)DAT_00448fe0;
  crt_free();
  DAT_00437024 = (undefined4 *)0x0;
  return;
}

/* 00406730 | FUN_00406730 | probable
 * Print a metadata-validation failure and terminate.
 */
// [UHARC function map]
// Original: FUN_00406730 @ 00406730
// Responsibility: Print a metadata-validation failure and terminate.
// Module: archive_metadata
// Confidence: probable
// Evidence: Only diagnostic/log output and 004011a0; callers in 00406830 reject malformed decoded
// tables.; research/ghidra/exports/uharc-unpacked-decomp.c:6306; function index body size 98 bytes.
// [/UHARC function map]

void __fastcall archive_report_invalid_metadata(undefined4 param_1)

{
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  
  if (DAT_00436ff1 != '\0') {
    crt_printf();
    param_1 = extraout_ECX;
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      param_1 = extraout_ECX_00;
    }
  }
  cli_report_error_and_exit(param_1);
  return;
}

/* 004067a0 | FUN_004067a0 | verified
 * Report an error from compressed metadata decoding.
 */
// [UHARC function map]
// Original: FUN_004067a0 @ 004067a0
// Responsibility: Report an error from compressed metadata decoding.
// Module: archive_metadata
// Confidence: verified
// Evidence: Uses 0040e840 codec error text and format "%s (CmpDecode Table)" before 004011a0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:6326; function index body size 134 bytes.
// [/UHARC function map]

void __fastcall archive_report_metadata_decode_error(undefined4 param_1)

{
  int in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  void *this;
  undefined4 extraout_ECX_01;
  int extraout_EDX;
  int extraout_EDX_00;
  
  if (DAT_00436ff1 != '\0') {
    crt_printf();
    param_1 = extraout_ECX;
    in_EAX = extraout_EDX;
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      param_1 = extraout_ECX_00;
      in_EAX = extraout_EDX_00;
    }
  }
  if (in_EAX == 3) {
    cli_report_error_and_exit(param_1);
    return;
  }
  codec_error_string(param_1,in_EAX);
  crt_sprintf(this,&DAT_00448350,(byte *)s__s__CmpDecode_Table__004358e0);
  cli_report_error_and_exit(extraout_ECX_01);
  return;
}

/* 00406830 | FUN_00406830 | verified
 * Decode directory, filename, and file-property tables and apply entry selection.
 */
// [UHARC function map]
// Original: FUN_00406830 @ 00406830
// Responsibility: Decode directory, filename, and file-property tables and apply entry selection.
// Module: archive_metadata
// Confidence: verified
// Evidence: Seeks table offsets, initializes password, allocates buffers, calls 0040d440 three
// times, reconstructs 0x13-byte entries, calls 00401fb0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:6359; function index body size 1544 bytes.
// [/UHARC function map]

void __fastcall archive_decode_metadata_tables(undefined4 param_1)

{
  byte bVar1;
  undefined2 uVar2;
  uint uVar3;
  int iVar4;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 uVar5;
  undefined4 *puVar6;
  undefined2 *puVar7;
  undefined4 extraout_ECX_09;
  undefined4 extraout_ECX_10;
  undefined4 extraout_ECX_11;
  undefined4 extraout_ECX_12;
  undefined4 extraout_EDX;
  undefined4 uVar8;
  int extraout_EDX_00;
  uint uVar9;
  int extraout_EDX_01;
  int iVar10;
  undefined4 extraout_EDX_02;
  int iVar11;
  undefined4 *puVar12;
  undefined2 *puVar13;
  int *piVar14;
  undefined8 uVar15;
  undefined4 auStack_130 [64];
  undefined4 local_30;
  int local_2c;
  int local_28;
  int local_24;
  uint local_20;
  uint local_1c;
  
  local_2c = DAT_00449021 + 0x27;
  archive_seek_payload_checked(param_1,0x52);
  uVar5 = extraout_ECX;
  uVar8 = extraout_EDX;
  if ((DAT_00449018 & 4) == 0) {
    puVar6 = &DAT_00448250;
    puVar12 = auStack_130;
    for (iVar4 = 0x40; iVar4 != 0; iVar4 = iVar4 + -1) {
      *puVar12 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar12 = puVar12 + 1;
    }
    for (iVar4 = 0; iVar4 != 0; iVar4 = iVar4 + -1) {
      *(undefined1 *)puVar12 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar12 = (undefined4 *)((int)puVar12 + 1);
    }
    DAT_00436fce = 0;
    PTR_s_UHARC_Default_Password_00437000 = s_UHARC_Default_Password_00436414;
    crypto_derive_password_state();
    uVar5 = extraout_ECX_09;
    uVar8 = extraout_EDX_02;
  }
  DAT_0043703c = (uint)DAT_0044901b;
  DAT_00437040 = DAT_00449025 & 0xffffff;
  DAT_00437058 = (uint)CONCAT21(uRam00449029,DAT_00449025._3_1_);
  uVar15 = crt_malloc(uVar5,uVar8);
  DAT_00437010 = (int)uVar15;
  uVar5 = extraout_ECX_00;
  if (DAT_00437010 != 0) {
    uVar15 = crt_malloc(extraout_ECX_00,(int)((ulonglong)uVar15 >> 0x20));
    DAT_00437014 = (int)uVar15;
    uVar5 = extraout_ECX_10;
    if (DAT_00437014 != 0) {
      uVar15 = crt_malloc(extraout_ECX_10,(int)((ulonglong)uVar15 >> 0x20));
      DAT_00437020 = (int)uVar15;
      uVar5 = extraout_ECX_11;
      if (DAT_00437020 != 0) {
        uVar15 = crt_malloc(extraout_ECX_11,DAT_00437040);
        DAT_00437018 = (int)uVar15;
        uVar5 = extraout_ECX_12;
        if (DAT_00437018 != 0) goto LAB_004068af;
      }
    }
  }
  cli_report_error_and_exit(uVar5);
LAB_004068af:
  DAT_00437050 = DAT_00437040 * 0xb;
  if (DAT_00437040 * 0xb < DAT_00437058) {
    DAT_00437050 = DAT_00437058;
  }
  uVar15 = crt_malloc(DAT_00437058,DAT_00437040);
  DAT_00437024 = (undefined4 *)uVar15;
  if (DAT_00437024 == (undefined4 *)0x0) {
    cli_report_error_and_exit(extraout_ECX_01);
  }
  codec_set_io_buffer_limit();
  codec_configure_progress_callback(extraout_ECX_02,0);
  DAT_00448fe4 = DAT_00437040 << 2;
  DAT_00448fe0 = 0xffffffff;
  crypto_reset_stream_state();
  iVar4 = codec_decode_dispatch(DAT_00448fe4,extraout_EDX_00);
  uVar5 = extraout_ECX_03;
  if (iVar4 != 0) {
    archive_report_metadata_decode_error(extraout_ECX_03);
    uVar5 = extraout_ECX_04;
  }
  uVar9 = 0;
  if (DAT_00437040 != 0) {
    iVar4 = 0;
    puVar6 = DAT_00437024;
    do {
      uVar3 = DAT_00437040;
      iVar4 = iVar4 + 0x13;
      uVar9 = uVar9 + 1;
      uVar5 = *puVar6;
      puVar6 = puVar6 + 1;
      *(undefined4 *)(DAT_00437018 + -0xc + iVar4) = uVar5;
    } while (uVar9 < uVar3);
  }
  iVar4 = local_2c + DAT_00448fe4;
  archive_seek_payload_checked(uVar5,0x52);
  DAT_00448fe4 = (uint)CONCAT21(DAT_0044902b._1_2_,(undefined1)DAT_0044902b);
  crypto_reset_stream_state();
  local_2c = iVar4;
  iVar4 = codec_decode_dispatch(DAT_00437058,extraout_EDX_01);
  uVar5 = extraout_ECX_05;
  if (iVar4 != 0) {
    archive_report_metadata_decode_error(extraout_ECX_05);
    uVar5 = extraout_ECX_06;
  }
  if ((ushort)~(ushort)DAT_00448fe0 != CONCAT11(DAT_00449031._1_1_,(undefined1)DAT_00449031)) {
    archive_report_invalid_metadata(uVar5);
  }
  iVar11 = 0;
  iVar4 = 0;
  local_20 = 0;
  if (DAT_0043703c != 0) {
    local_28 = 0;
    iVar10 = iVar4;
    do {
      piVar14 = (int *)(DAT_00437014 + local_28);
      *piVar14 = DAT_00437010 + iVar10;
      bVar1 = *(byte *)(iVar11 + (int)DAT_00437024);
      iVar11 = iVar11 + 1;
      if (bVar1 != 0) {
        puVar6 = (undefined4 *)((int)DAT_00437024 + iVar11);
        puVar12 = (undefined4 *)*piVar14;
        for (uVar9 = (uint)(bVar1 >> 2); uVar9 != 0; uVar9 = uVar9 - 1) {
          *puVar12 = *puVar6;
          puVar6 = puVar6 + 1;
          puVar12 = puVar12 + 1;
        }
        for (uVar9 = bVar1 & 0xffffff03; uVar9 != 0; uVar9 = uVar9 - 1) {
          *(undefined1 *)puVar12 = *(undefined1 *)puVar6;
          puVar6 = (undefined4 *)((int)puVar6 + 1);
          puVar12 = (undefined4 *)((int)puVar12 + 1);
        }
        iVar11 = iVar11 + (uint)bVar1;
        iVar10 = iVar10 + (uint)bVar1;
      }
      uVar9 = DAT_0043703c;
      iVar4 = iVar10 + 1;
      local_28 = local_28 + 4;
      local_20 = local_20 + 1;
      *(undefined1 *)(DAT_00437010 + iVar10) = 0;
      iVar10 = iVar4;
    } while (local_20 < uVar9);
  }
  local_1c = 0;
  if (DAT_00437040 != 0) {
    local_24 = 0;
    do {
      puVar6 = DAT_00437024;
      iVar10 = DAT_00437018 + local_24;
      *(int *)(iVar10 + 0xf) = DAT_00437010 + iVar4;
      bVar1 = *(byte *)((int)puVar6 + iVar11);
      iVar11 = iVar11 + 1;
      if (bVar1 != 0) {
        puVar6 = (undefined4 *)((int)puVar6 + iVar11);
        puVar12 = *(undefined4 **)(iVar10 + 0xf);
        for (uVar9 = (uint)(bVar1 >> 2); uVar9 != 0; uVar9 = uVar9 - 1) {
          *puVar12 = *puVar6;
          puVar6 = puVar6 + 1;
          puVar12 = puVar12 + 1;
        }
        for (uVar9 = bVar1 & 0xffffff03; uVar9 != 0; uVar9 = uVar9 - 1) {
          *(undefined1 *)puVar12 = *(undefined1 *)puVar6;
          puVar6 = (undefined4 *)((int)puVar6 + 1);
          puVar12 = (undefined4 *)((int)puVar12 + 1);
        }
        iVar11 = iVar11 + (uint)bVar1;
        iVar4 = iVar4 + (uint)bVar1;
      }
      local_24 = local_24 + 0x13;
      *(undefined1 *)(iVar4 + DAT_00437010) = 0;
      local_1c = local_1c + 1;
      iVar4 = iVar4 + 1;
    } while (local_1c < DAT_00437040);
  }
  iVar4 = local_2c + DAT_00448fe4;
  archive_seek_payload_checked(DAT_00437040,0x52);
  DAT_00448fe4 = (uint)CONCAT21(uRam0044902f,DAT_0044902b._3_1_);
  DAT_00448fe0 = 0xffffffff;
  crypto_reset_stream_state();
  local_2c = iVar4;
  iVar4 = codec_decode_dispatch(DAT_00437040 * 0xb,0x405d90);
  uVar5 = extraout_ECX_07;
  if (iVar4 != 0) {
    archive_report_metadata_decode_error(extraout_ECX_07);
    uVar5 = extraout_ECX_08;
  }
  if ((ushort)~(ushort)DAT_00448fe0 != DAT_00449033) {
    archive_report_invalid_metadata(uVar5);
  }
  uVar9 = 0;
  puVar6 = DAT_00437024;
  if (DAT_00437040 != 0) {
    iVar4 = 0;
    do {
      iVar4 = iVar4 + 0x13;
      uVar9 = uVar9 + 1;
      *(undefined2 *)(DAT_00437018 + -6 + iVar4) = *(undefined2 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 2);
    } while (uVar9 < DAT_00437040);
  }
  uVar9 = 0;
  if (DAT_00437040 != 0) {
    iVar4 = 0;
    do {
      uVar3 = DAT_00437040;
      uVar9 = uVar9 + 1;
      uVar2 = *(undefined2 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 2);
      *(undefined2 *)(iVar4 + 0xb + DAT_00437018) = uVar2;
      iVar4 = iVar4 + 0x13;
    } while (uVar9 < uVar3);
  }
  iVar4 = 0;
  puVar6 = DAT_00437024 + DAT_00437040;
  uVar9 = 0;
  if (DAT_00437040 != 0) {
    iVar11 = 0;
    puVar12 = puVar6;
    do {
      iVar11 = iVar11 + 0x13;
      local_30._0_2_ =
           CONCAT11(*(undefined1 *)((int)puVar6 + DAT_00437040 + uVar9),*(undefined1 *)puVar12);
      uVar9 = uVar9 + 1;
      *(undefined2 *)(DAT_00437018 + -0x13 + iVar11) = (undefined2)local_30;
      puVar12 = (undefined4 *)((int)puVar12 + 1);
    } while (uVar9 < DAT_00437040);
  }
  uVar9 = 0;
  puVar7 = (undefined2 *)((int)DAT_00437024 + DAT_00437040 * 6);
  if (DAT_00437040 != 0) {
    puVar13 = puVar7;
    iVar11 = 0;
    do {
      local_30._0_2_ =
           CONCAT11(*(undefined1 *)((int)puVar7 + DAT_00437040 + uVar9),*(undefined1 *)puVar13);
      local_30 = CONCAT13(*(undefined1 *)((int)puVar7 + DAT_00437040 * 3 + uVar9),
                          CONCAT12(*(undefined1 *)((int)puVar7 + DAT_00437040 * 2 + uVar9),
                                   (undefined2)local_30));
      iVar4 = iVar4 - local_30;
      uVar9 = uVar9 + 1;
      *(int *)(iVar11 + 3 + DAT_00437018) = iVar4;
      puVar13 = (undefined2 *)((int)puVar13 + 1);
      iVar11 = iVar11 + 0x13;
    } while (uVar9 < DAT_00437040);
  }
  uVar9 = 0;
  if (DAT_00437040 != 0) {
    iVar4 = 0;
    puVar7 = (undefined2 *)((int)DAT_00437024 + DAT_00437040 * 10);
    do {
      uVar3 = DAT_00437040;
      uVar9 = uVar9 + 1;
      iVar11 = DAT_00437018 + iVar4;
      iVar4 = iVar4 + 0x13;
      *(undefined1 *)(iVar11 + 2) = *(undefined1 *)puVar7;
      puVar7 = (undefined2 *)((int)puVar7 + 1);
    } while (uVar9 < uVar3);
  }
  crt_free();
  DAT_00437024 = (undefined4 *)0x0;
  if (((DAT_00449018 & 4) == 0) && ((DAT_00449018 & 2) != 0)) {
    puVar6 = auStack_130;
    puVar12 = &DAT_00448250;
    for (iVar4 = 0x40; iVar4 != 0; iVar4 = iVar4 + -1) {
      *puVar12 = *puVar6;
      puVar6 = puVar6 + 1;
      puVar12 = puVar12 + 1;
    }
    for (iVar4 = 0; iVar4 != 0; iVar4 = iVar4 + -1) {
      *(undefined1 *)puVar12 = *(undefined1 *)puVar6;
      puVar6 = (undefined4 *)((int)puVar6 + 1);
      puVar12 = (undefined4 *)((int)puVar12 + 1);
    }
    DAT_00436fce = 1;
  }
  archive_select_entries();
  return;
}
