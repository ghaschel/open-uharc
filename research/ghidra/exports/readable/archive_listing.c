/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00406e40 | FUN_00406e40 | probable
 * Wait at an archive-listing page break and detect cancellation.
 */
// [UHARC function map]
// Original: FUN_00406e40 @ 00406e40
// Responsibility: Wait at an archive-listing page break and detect cancellation.
// Module: archive_listing
// Confidence: probable
// Evidence: Console polling and key reading; handles Enter, tab, form feed and Escape; called from
// 00406ed0.; research/ghidra/exports/uharc-unpacked-decomp.c:6670; function index body size 144
// bytes.
// [/UHARC function map]

undefined8 __fastcall cli_wait_listing_page(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 uVar2;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  int extraout_EDX;
  undefined4 uVar3;
  undefined4 extraout_EDX_00;
  ulonglong uVar4;
  undefined8 uVar5;
  
  crt_printf();
  uVar4 = crt_fflush(extraout_ECX,extraout_EDX + -2);
  uVar3 = (undefined4)(uVar4 >> 0x20);
  uVar2 = extraout_ECX_00;
  do {
    uVar5 = crt_kbhit(uVar2,uVar3);
    uVar3 = (undefined4)((ulonglong)uVar5 >> 0x20);
    if ((int)uVar5 != 0) break;
    uVar2 = extraout_ECX_01;
  } while (DAT_00436fef == '\0');
  if (DAT_00436fef == '\0') {
    uVar5 = crt_getch(extraout_ECX_01,uVar3);
    uVar1 = (uint)uVar5;
    if (uVar1 < 9) {
      if (uVar1 == 0) {
        crt_getch(extraout_ECX_02,(int)((ulonglong)uVar5 >> 0x20));
      }
    }
    else if ((((9 < uVar1) && (0xc < uVar1)) && (0xd < uVar1)) && (uVar1 == 0x1b)) {
      DAT_00436fef = '\x01';
    }
  }
  crt_printf();
  return CONCAT44(param_2,extraout_EDX_00);
}

/* 00406ed0 | FUN_00406ed0 | verified
 * Print archive-entry listings and totals with optional pagination.
 */
// [UHARC function map]
// Original: FUN_00406ed0 @ 00406ed0
// Responsibility: Print archive-entry listings and totals with optional pagination.
// Module: archive_listing
// Confidence: verified
// Evidence: Console height, name sorting, attribute/date/time formatters and formats containing
// filename, byte count and CRC; STORE/mode summary.;
// research/ghidra/exports/uharc-unpacked-decomp.c:6713; function index body size 2042 bytes.
// [/UHARC function map]

void __fastcall cli_list_archive_entries(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  int iVar2;
  uint uVar3;
  uint extraout_ECX;
  void *this;
  int extraout_ECX_00;
  int extraout_ECX_01;
  undefined4 uVar4;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  void *pvVar5;
  uint uVar6;
  void *extraout_ECX_05;
  void *extraout_ECX_06;
  undefined4 extraout_ECX_07;
  void *extraout_ECX_08;
  undefined4 extraout_ECX_09;
  undefined4 extraout_ECX_10;
  void *extraout_ECX_11;
  void *extraout_ECX_12;
  undefined4 extraout_ECX_13;
  void *extraout_ECX_14;
  undefined4 extraout_ECX_15;
  void *extraout_ECX_16;
  uint extraout_ECX_17;
  uint extraout_ECX_18;
  void *extraout_ECX_19;
  void *extraout_ECX_20;
  undefined4 extraout_ECX_21;
  undefined4 extraout_ECX_22;
  void *this_00;
  void *extraout_ECX_23;
  void *this_01;
  undefined4 extraout_ECX_24;
  int iVar7;
  int extraout_EDX;
  undefined4 extraout_EDX_00;
  uint extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 uVar8;
  undefined4 extraout_EDX_03;
  ushort *puVar9;
  char *pcVar10;
  char *pcVar11;
  char *pcVar12;
  undefined8 uVar13;
  uint local_34;
  int local_30;
  int local_2c;
  int local_28;
  uint local_1c;
  
  if (DAT_00436ff1 != 0) {
    iVar2 = DAT_00436ff1 - 1;
    uVar13 = cli_get_console_height(param_1,param_2);
    if (DAT_00436fe2 == '\0') {
      local_28 = (int)uVar13 + -5;
    }
    else {
      local_28 = 0x7fffffff;
    }
    uVar3 = 0;
    uVar6 = extraout_ECX;
    if (DAT_00437040 != 0) {
      iVar7 = 0;
      do {
        *(uint *)(DAT_00437020 + iVar7) = uVar3;
        uVar3 = uVar3 + 1;
        iVar7 = iVar7 + 4;
        uVar6 = DAT_00437040;
      } while (uVar3 < DAT_00437040);
    }
    archive_sort_entries_by_name(uVar6,DAT_00437040 - 1);
    crt_sprintf(this,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + iVar2 * 4 + 0x150));
    crt_printf();
    iVar7 = extraout_ECX_00;
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      iVar7 = extraout_ECX_01;
    }
    local_34 = 0;
    if (DAT_00437040 != 0) {
      local_30 = 0;
      do {
        puVar9 = (ushort *)(*(int *)(DAT_00437020 + local_30) * 0x13 + DAT_00437018);
        if ((char)puVar9[1] != -1) {
          uVar4 = CONCAT31((int3)((uint)iVar7 >> 8),1);
          iVar7 = local_30;
          while( true ) {
            uVar13 = crt_kbhit(uVar4,iVar7);
            if ((int)uVar13 == 0) break;
            uVar13 = crt_getch(extraout_ECX_02,(int)((ulonglong)uVar13 >> 0x20));
            iVar7 = (int)((ulonglong)uVar13 >> 0x20);
            uVar4 = extraout_ECX_03;
            if ((int)uVar13 == 0x1b) {
              DAT_00436fef = (char)extraout_ECX_03;
              crt_printf();
              uVar4 = extraout_ECX_04;
              iVar7 = extraout_EDX;
            }
          }
          if (DAT_00436fef != '\0') {
            cli_report_error_and_exit(extraout_ECX_02);
          }
          iVar7 = DAT_00437014;
          pcVar11 = &DAT_00448350;
          pcVar10 = *(char **)(DAT_00437014 + (uint)*puVar9 * 4);
          do {
            cVar1 = *pcVar10;
            *pcVar11 = cVar1;
            if (cVar1 == '\0') break;
            cVar1 = pcVar10[1];
            pcVar10 = pcVar10 + 2;
            pcVar11[1] = cVar1;
            pcVar11 = pcVar11 + 2;
          } while (cVar1 != '\0');
          pcVar10 = *(char **)((int)puVar9 + 0xf);
          pvVar5 = (void *)0xffffffff;
          pcVar11 = &DAT_00448350;
          do {
            pcVar12 = pcVar11;
            if (pvVar5 == (void *)0x0) break;
            pvVar5 = (void *)((int)pvVar5 + -1);
            pcVar12 = pcVar11 + 1;
            cVar1 = *pcVar11;
            pcVar11 = pcVar12;
          } while (cVar1 != '\0');
          pcVar12 = pcVar12 + -1;
          do {
            cVar1 = *pcVar10;
            *pcVar12 = cVar1;
            if (cVar1 == '\0') break;
            cVar1 = pcVar10[1];
            pcVar10 = pcVar10 + 2;
            pcVar12[1] = cVar1;
            pcVar12 = pcVar12 + 2;
          } while (cVar1 != '\0');
          if (DAT_00436ff1 == 2) {
            crt_sprintf(pvVar5,&DAT_00448d84,&DAT_004358f8);
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            uVar6 = 0xffffffff;
            pcVar10 = &DAT_00448350;
            do {
              if (uVar6 == 0) break;
              uVar6 = uVar6 - 1;
              cVar1 = *pcVar10;
              pcVar10 = pcVar10 + 1;
            } while (cVar1 != '\0');
            pvVar5 = (void *)0x50;
            local_28 = local_28 - ((~uVar6 - 1) / 0x50 + 1);
            uVar13 = CONCAT44(local_28,local_28);
            if (local_28 < 1) {
              uVar13 = cli_wait_listing_page(0x50,local_28);
              pvVar5 = extraout_ECX_11;
            }
            uVar4 = (undefined4)((ulonglong)uVar13 >> 0x20);
            local_28 = (int)uVar13;
            if (DAT_00436fef != '\0') {
              cli_report_error_and_exit(pvVar5);
              pvVar5 = extraout_ECX_05;
              uVar4 = extraout_EDX_00;
            }
            uVar13 = cli_format_file_attributes(pvVar5,uVar4);
            uVar13 = cli_format_hours_minutes_seconds
                               (extraout_ECX_06,(int)((ulonglong)uVar13 >> 0x20));
            cli_format_dos_date(extraout_ECX_07,(int)((ulonglong)uVar13 >> 0x20));
            pcVar10 = s__40lu__s__s__s__08X_004358fc;
            pvVar5 = extraout_ECX_08;
          }
          else {
            uVar13 = cli_format_file_attributes(pvVar5,iVar7);
            uVar13 = cli_format_hours_minutes(extraout_ECX_12,(int)((ulonglong)uVar13 >> 0x20));
            cli_format_dos_date(extraout_ECX_13,(int)((ulonglong)uVar13 >> 0x20));
            uVar6 = 0xffffffff;
            pcVar10 = &DAT_00448350;
            do {
              if (uVar6 == 0) break;
              uVar6 = uVar6 - 1;
              cVar1 = *pcVar10;
              pcVar10 = pcVar10 + 1;
            } while (cVar1 != '\0');
            cli_abbreviate_long_path(~uVar6 - 1,(ushort)(~uVar6 - 1));
            pcVar10 = s___42s__10lu__s__s__s_00435918;
            pvVar5 = extraout_ECX_14;
          }
          crt_sprintf(pvVar5,&DAT_00448d84,(byte *)pcVar10);
          crt_printf();
          uVar4 = extraout_ECX_09;
          if (DAT_00436fe1 != '\0') {
            crt_fprintf();
            uVar4 = extraout_ECX_10;
          }
          local_28 = local_28 + -1;
          if (local_28 < 1) {
            uVar13 = cli_wait_listing_page(uVar4,local_28);
            local_28 = (int)uVar13;
            uVar4 = extraout_ECX_15;
          }
          if (DAT_00436fef != '\0') {
            cli_report_error_and_exit(uVar4);
          }
        }
        iVar7 = local_30 + 4;
        local_34 = local_34 + 1;
        local_30 = iVar7;
      } while (local_34 < DAT_00437040);
    }
    if (DAT_0043700a == '\x02') {
      local_1c = 0;
    }
    else {
      local_1c = DAT_0043703c;
    }
    if (local_1c < DAT_0043703c) {
      local_2c = local_1c << 2;
      do {
        uVar3 = 0;
        uVar6 = 0xffffffff;
        pcVar10 = *(char **)(DAT_00437014 + local_2c);
        do {
          if (uVar6 == 0) break;
          uVar6 = uVar6 - 1;
          cVar1 = *pcVar10;
          pcVar10 = pcVar10 + 1;
        } while (cVar1 != '\0');
        uVar6 = ~uVar6 - 1;
        if (uVar6 != 0) {
          for (iVar7 = 0;
              (uVar3 < DAT_00437040 &&
              (uVar6 = (uint)*(ushort *)(DAT_00437018 + iVar7), uVar6 != local_1c));
              iVar7 = iVar7 + 0x13) {
            uVar3 = uVar3 + 1;
          }
          if (uVar3 == DAT_00437040) {
            while( true ) {
              uVar13 = crt_kbhit(uVar6,uVar3);
              if ((int)uVar13 == 0) break;
              uVar13 = crt_getch(extraout_ECX_16,(int)((ulonglong)uVar13 >> 0x20));
              uVar3 = (uint)((ulonglong)uVar13 >> 0x20);
              uVar6 = extraout_ECX_17;
              if ((int)uVar13 == 0x1b) {
                DAT_00436fef = '\x01';
                crt_printf();
                uVar6 = extraout_ECX_18;
                uVar3 = extraout_EDX_01;
              }
            }
            pvVar5 = extraout_ECX_16;
            if (DAT_00436fef != '\0') {
              cli_report_error_and_exit(extraout_ECX_16);
              pvVar5 = extraout_ECX_19;
            }
            pcVar11 = &DAT_00448350;
            pcVar10 = *(char **)(DAT_00437014 + local_2c);
            do {
              cVar1 = *pcVar10;
              *pcVar11 = cVar1;
              if (cVar1 == '\0') break;
              cVar1 = pcVar10[1];
              pcVar10 = pcVar10 + 2;
              pcVar11[1] = cVar1;
              pcVar11 = pcVar11 + 2;
            } while (cVar1 != '\0');
            if (DAT_00436ff1 == 2) {
              crt_sprintf(pvVar5,&DAT_00448d84,&DAT_004358f8);
              crt_printf();
              if (DAT_00436fe1 != '\0') {
                crt_fprintf();
              }
              uVar6 = 0xffffffff;
              pcVar10 = &DAT_00448350;
              do {
                if (uVar6 == 0) break;
                uVar6 = uVar6 - 1;
                cVar1 = *pcVar10;
                pcVar10 = pcVar10 + 1;
              } while (cVar1 != '\0');
              pvVar5 = (void *)0x50;
              local_28 = local_28 - ((~uVar6 - 1) / 0x50 + 1);
              if (local_28 < 1) {
                uVar13 = cli_wait_listing_page(0x50,local_28);
                local_28 = (int)uVar13;
                pvVar5 = extraout_ECX_23;
              }
              if (DAT_00436fef != '\0') {
                cli_report_error_and_exit(pvVar5);
                pvVar5 = extraout_ECX_20;
              }
              crt_sprintf(pvVar5,&DAT_00448d84,(byte *)s__40lu__38s_00435934);
            }
            else {
              uVar6 = 0xffffffff;
              pcVar10 = &DAT_00448350;
              do {
                if (uVar6 == 0) break;
                uVar6 = uVar6 - 1;
                cVar1 = *pcVar10;
                pcVar10 = pcVar10 + 1;
              } while (cVar1 != '\0');
              cli_abbreviate_long_path(~uVar6 - 1,(ushort)(~uVar6 - 1));
              crt_sprintf(this_01,&DAT_00448d84,(byte *)s___42s__10lu__25s_00435940);
            }
            crt_printf();
            uVar8 = CONCAT22((short)((uint)extraout_EDX_02 >> 0x10),
                             CONCAT11(DAT_00436fe1,(char)extraout_EDX_02));
            uVar4 = extraout_ECX_21;
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
              uVar4 = extraout_ECX_22;
              uVar8 = extraout_EDX_03;
            }
            local_28 = local_28 + -1;
            if (local_28 < 1) {
              uVar13 = cli_wait_listing_page(uVar4,uVar8);
              local_28 = (int)uVar13;
              uVar4 = extraout_ECX_24;
            }
            if (DAT_00436fef != '\0') {
              cli_report_error_and_exit(uVar4);
            }
          }
        }
        local_2c = local_2c + 4;
        local_1c = local_1c + 1;
      } while (local_1c < DAT_0043703c);
    }
    crt_sprintf(*(void **)(PTR_PTR_00437004 + 0x170),&DAT_00448350,
                *(void **)(PTR_PTR_00437004 + 0x170));
    crt_sprintf(this_00,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + iVar2 * 4 + 0x158));
    crt_printf();
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
    }
    if ((DAT_00436fd9 != '\0') && (DAT_00437044 != DAT_00437040)) {
      return;
    }
    if (DAT_00436ff1 == 2) {
      crt_sprintf((&PTR_s_STORE_004363f4)[(byte)(&DAT_00436f74)[DAT_0044901a]],&DAT_00448350,
                  (byte *)s___s_mode___00435954);
    }
    else {
      pcVar10 = &DAT_00435960;
      pcVar11 = &DAT_00448350;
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
    if (DAT_0044901d != 0) {
      crt_uint32_to_float();
      crt_uint32_to_float();
      crt_float_divide_dispatch();
      uVar6 = crt_int32_to_float();
      crt_float_multiply(uVar6,uVar6);
    }
    crt_float_to_double();
    if (DAT_00436fe9 == '\0') {
      iVar7 = 0x58;
    }
    else {
      iVar7 = 0x5a;
    }
    crt_sprintf(*(void **)(PTR_PTR_00437004 + (iVar7 + iVar2) * 4),&DAT_00448d84,
                *(void **)(PTR_PTR_00437004 + (iVar7 + iVar2) * 4));
    crt_printf();
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      return;
    }
  }
  return;
}
