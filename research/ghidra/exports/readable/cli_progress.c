/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00407ab0 | FUN_00407ab0 | probable
 * Handle codec progress events, display statistics, and poll cancellation.
 */
// [UHARC function map]
// Original: FUN_00407ab0 @ 00407ab0
// Responsibility: Handle codec progress events, display statistics, and poll cancellation.
// Module: cli_progress
// Confidence: probable
// Evidence: Formats memory/progress/status values, updates console title, checks Escape and
// confirmation; used as callback by encode/decode orchestration.;
// research/ghidra/exports/uharc-unpacked-decomp.c:7352; function index body size 5445 bytes.
// [/UHARC function map]

undefined4 __fastcall cli_report_codec_progress(undefined4 param_1,void *param_2)

{
  uint in_EAX;
  uint uVar1;
  void *extraout_ECX;
  void *extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  void *extraout_ECX_05;
  void *extraout_ECX_06;
  void *extraout_ECX_07;
  void *this;
  void *extraout_ECX_08;
  void *extraout_ECX_09;
  void *extraout_ECX_10;
  void *this_00;
  undefined4 extraout_ECX_11;
  void *extraout_ECX_12;
  void *extraout_ECX_13;
  void *extraout_ECX_14;
  void *this_01;
  undefined4 extraout_ECX_15;
  void *extraout_ECX_16;
  void *extraout_ECX_17;
  void *extraout_ECX_18;
  void *this_02;
  void *extraout_ECX_19;
  void *this_03;
  void *extraout_ECX_20;
  void *this_04;
  void *extraout_ECX_21;
  undefined4 extraout_ECX_22;
  void *extraout_ECX_23;
  void *this_05;
  void *extraout_ECX_24;
  void *extraout_ECX_25;
  void *extraout_ECX_26;
  void *extraout_ECX_27;
  void *this_06;
  void *pvVar2;
  void *extraout_ECX_28;
  void *extraout_ECX_29;
  void *extraout_ECX_30;
  void *extraout_ECX_31;
  void *extraout_ECX_32;
  void *extraout_ECX_33;
  void *extraout_ECX_34;
  void *extraout_ECX_35;
  uint extraout_ECX_36;
  uint extraout_ECX_37;
  undefined4 extraout_ECX_38;
  undefined4 extraout_ECX_39;
  uint extraout_ECX_40;
  undefined4 extraout_ECX_41;
  undefined4 extraout_ECX_42;
  uint extraout_ECX_43;
  uint extraout_ECX_44;
  undefined4 extraout_ECX_45;
  undefined4 extraout_ECX_46;
  void *extraout_ECX_47;
  void *extraout_ECX_48;
  uint extraout_ECX_49;
  undefined4 extraout_ECX_50;
  undefined4 extraout_ECX_51;
  void *extraout_ECX_52;
  void *extraout_ECX_53;
  void *extraout_ECX_54;
  uint extraout_ECX_55;
  undefined4 extraout_ECX_56;
  undefined4 extraout_ECX_57;
  uint extraout_ECX_58;
  undefined4 extraout_ECX_59;
  undefined4 extraout_ECX_60;
  undefined4 uVar3;
  undefined4 extraout_EDX;
  undefined4 uVar4;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  void *extraout_EDX_02;
  void *extraout_EDX_03;
  void *extraout_EDX_04;
  undefined4 extraout_EDX_05;
  void *extraout_EDX_06;
  void *extraout_EDX_07;
  void *extraout_EDX_08;
  undefined4 extraout_EDX_09;
  undefined4 extraout_EDX_10;
  void *extraout_EDX_11;
  void *extraout_EDX_12;
  void *extraout_EDX_13;
  void *extraout_EDX_14;
  void *extraout_EDX_15;
  void *extraout_EDX_16;
  void *extraout_EDX_17;
  void *extraout_EDX_18;
  void *extraout_EDX_19;
  void *extraout_EDX_20;
  void *extraout_EDX_21;
  void *extraout_EDX_22;
  void *pvVar5;
  void *extraout_EDX_23;
  void *extraout_EDX_24;
  undefined4 unaff_EBX;
  bool bVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  double dVar9;
  undefined8 uVar10;
  longlong lVar11;
  
  pvVar2 = (void *)CONCAT31((int3)((uint)param_1 >> 8),(char)in_EAX);
  uVar3 = CONCAT31((int3)((uint)param_2 >> 8),DAT_00436fef);
  bVar6 = false;
  pvVar5 = (void *)(in_EAX & 0xffff0000);
  if (DAT_00436fef != '\0') goto LAB_00407b0e;
  if ((char)in_EAX != '\x01') {
    uVar3 = 0;
    while( true ) {
      uVar7 = crt_kbhit(pvVar2,uVar3);
      uVar3 = (undefined4)((ulonglong)uVar7 >> 0x20);
      pvVar2 = extraout_ECX;
      if ((int)uVar7 == 0) break;
      uVar7 = crt_getch(extraout_ECX,uVar3);
      uVar3 = (undefined4)((ulonglong)uVar7 >> 0x20);
      pvVar2 = extraout_ECX_00;
      if (((int)uVar7 == 0x1b) &&
         (pvVar2 = (void *)CONCAT22((short)((uint)extraout_ECX_00 >> 0x10),
                                    CONCAT11(DAT_00436fee,(char)extraout_ECX_00)),
         (char)((ulonglong)uVar7 >> 0x20) == DAT_00436fee)) {
        if (DAT_00436fee == DAT_00436fe2) {
          crt_printf();
          uVar8 = crt_fflush(extraout_ECX_01,extraout_EDX);
          uVar4 = (undefined4)(uVar8 >> 0x20);
          uVar3 = extraout_ECX_02;
          do {
            uVar8 = cli_read_confirmation_choice(uVar3,uVar4);
            uVar4 = (undefined4)(uVar8 >> 0x20);
            uVar3 = extraout_ECX_03;
          } while ((char)uVar8 == '\0');
          bVar6 = (char)uVar8 == '\x01';
          crt_printf();
          uVar8 = crt_fflush(extraout_ECX_04,extraout_EDX_00);
          uVar3 = (undefined4)(uVar8 >> 0x20);
          pvVar2 = extraout_ECX_05;
        }
        else {
          bVar6 = true;
        }
      }
    }
  }
  pvVar5 = (void *)CONCAT31((int3)((uint)uVar3 >> 8),DAT_00436ff1);
  if (DAT_00436ff1 != '\0') {
    switch((char)pvVar2) {
    case '\x01':
      if (DAT_00436fce != '\0') {
        crt_printf();
        pvVar5 = (void *)CONCAT31((int3)((uint)extraout_EDX_01 >> 8),DAT_00436fe1);
        pvVar2 = extraout_ECX_06;
        if (DAT_00436fe1 != '\0') {
          crt_fprintf();
          pvVar2 = extraout_ECX_07;
          pvVar5 = extraout_EDX_02;
        }
      }
      if (DAT_00436fcc != 0) {
        if (1 < DAT_00436fcc) {
          if (DAT_00436fcc == 2) {
            uVar7 = cli_format_memory_size(pvVar2,pvVar5);
            cli_format_memory_size(extraout_ECX_14,(int)((ulonglong)uVar7 >> 0x20));
            crt_sprintf(this_01,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 0x1d4));
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            crt_sprintf(DAT_00437048,&DAT_00448d84,
                        *(byte **)(PTR_PTR_00437004 + (uint)DAT_00436fe0 * 4 + 0x20c));
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            crt_printf();
            pvVar2 = (void *)CONCAT31((int3)((uint)extraout_ECX_15 >> 8),DAT_00436fe1);
            pvVar5 = extraout_EDX_07;
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
              pvVar2 = extraout_ECX_16;
              pvVar5 = extraout_EDX_08;
            }
          }
          goto LAB_00407bea;
        }
        switch(DAT_00436ff3) {
        case 0:
          crt_printf();
          pvVar2 = extraout_ECX_08;
          pvVar5 = extraout_EDX_03;
          if (DAT_00436fe1 == '\0') goto switchD_00407cb0_default;
          goto LAB_00407cf2;
        case 1:
        case 2:
        case 3:
        case 4:
          crt_sprintf(*(void **)(PTR_PTR_00437004 + 0x1ac),&DAT_00448d84,
                      *(void **)(PTR_PTR_00437004 + 0x1ac));
          crt_printf();
          uVar3 = CONCAT31((int3)((uint)extraout_EDX_09 >> 8),DAT_00436fe1);
          pvVar2 = extraout_ECX_17;
          if (DAT_00436fe1 != '\0') {
            crt_fprintf();
            pvVar2 = extraout_ECX_18;
            uVar3 = extraout_EDX_10;
          }
          cli_format_memory_size(pvVar2,uVar3);
          crt_sprintf(this_02,&DAT_00448d84,
                      *(byte **)(PTR_PTR_00437004 + (uint)DAT_00436fd0 * 4 + 0x1b0));
          crt_printf();
          if (DAT_00436fe1 != '\0') {
            crt_fprintf();
          }
          crt_sprintf(*(void **)(PTR_PTR_00437004 + (uint)DAT_00436fd1 * 4 + 0x1b8),&DAT_00448d84,
                      *(byte **)(PTR_PTR_00437004 + 0x1c0));
          crt_printf();
          pvVar2 = extraout_ECX_19;
          pvVar5 = extraout_EDX_11;
          break;
        case 5:
          cli_format_memory_size(pvVar2,pvVar5);
          crt_sprintf(this_03,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 0x1c4));
          crt_printf();
          pvVar2 = extraout_ECX_20;
          pvVar5 = extraout_EDX_12;
          break;
        case 6:
          cli_format_memory_size(pvVar2,pvVar5);
          crt_sprintf(this_04,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 0x1c8));
          crt_printf();
          pvVar2 = extraout_ECX_21;
          pvVar5 = extraout_EDX_13;
          break;
        case 7:
          crt_printf();
          pvVar2 = (void *)CONCAT22((short)((uint)extraout_ECX_22 >> 0x10),
                                    CONCAT11(DAT_00436fe1,(char)extraout_ECX_22));
          pvVar5 = extraout_EDX_14;
          break;
        default:
          goto switchD_00407cb0_default;
        }
        if (DAT_00436fe1 != '\0') {
LAB_00407cf2:
          crt_fprintf();
          pvVar2 = extraout_ECX_09;
          pvVar5 = extraout_EDX_04;
        }
switchD_00407cb0_default:
        uVar7 = cli_format_memory_size(pvVar2,pvVar5);
        cli_format_memory_size(extraout_ECX_10,(int)((ulonglong)uVar7 >> 0x20));
        crt_sprintf(this_00,&DAT_00448d84,*(byte **)(PTR_PTR_00437004 + 0x1d0));
        crt_printf();
        if (DAT_00436fe1 != '\0') {
          crt_fprintf();
        }
        crt_sprintf(DAT_00437040,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0x1d8));
        crt_sprintf((void *)CONCAT22((short)((uint)extraout_ECX_11 >> 0x10),
                                     CONCAT11(DAT_00436fe9,(char)extraout_ECX_11)),&DAT_00448d84,
                    *(byte **)(PTR_PTR_00437004 + (uint)DAT_00436fdf * 4 + 0x1dc));
        crt_printf();
        if (DAT_00436fe1 != '\0') {
          crt_fprintf();
        }
        crt_printf();
        if (DAT_00436fe1 != '\0') {
          crt_fprintf();
        }
        crt_printf();
        pvVar5 = (void *)CONCAT31((int3)((uint)extraout_EDX_05 >> 8),DAT_00436fe1);
        pvVar2 = extraout_ECX_12;
        if (DAT_00436fe1 != '\0') {
          crt_fprintf();
          pvVar2 = extraout_ECX_13;
          pvVar5 = extraout_EDX_06;
        }
      }
LAB_00407bea:
      DAT_0043706c = (void *)0xffffffff;
      DAT_00437070 = (void *)0x0;
      DAT_00437074 = 0;
      break;
    case '\x02':
      if (DAT_00436fcc != 0) {
        if (DAT_00436fcc < 2) {
          if (DAT_00436ff1 == '\x02') {
            if (DAT_0043706c < DAT_00437040) {
              while( true ) {
                if (*(int *)(*(int *)(DAT_0043701c + (int)DAT_0043706c * 4) + 3) == 0) {
                  dVar9 = 0.0;
                }
                else {
                  uVar7 = crt_uint32_to_double();
                  uVar10 = crt_uint32_to_double();
                  dVar9 = crt_double_divide((uint)((ulonglong)uVar10 >> 0x20),
                                            (uint)((ulonglong)uVar7 >> 0x20));
                  dVar9 = crt_double_multiply(0x40590000,(uint)((ulonglong)dVar9 >> 0x20));
                }
                uVar1 = (uint)((ulonglong)dVar9 >> 0x20);
                if (DAT_00436fe9 == 0) {
                  crt_double_compare(0x40c387f3,uVar1);
                }
                else {
                  dVar9 = crt_double_multiply(0x3fb47ae1,uVar1);
                  crt_double_compare(0x4058ffef,(uint)((ulonglong)dVar9 >> 0x20));
                }
                crt_printf();
                crt_sprintf(*(void **)(PTR_PTR_00437004 +
                                      ((uint)DAT_00436fe9 * 2 + (uint)DAT_00436fdf) * 4 + 0x1e4),
                            &DAT_00448d84,
                            *(void **)(PTR_PTR_00437004 +
                                      ((uint)DAT_00436fe9 * 2 + (uint)DAT_00436fdf) * 4 + 0x1e4));
                crt_printf();
                if (DAT_00436fe1 != '\0') {
                  crt_fprintf();
                }
                DAT_0043706c = (void *)((int)DAT_0043706c + 1);
                if (DAT_00437040 <= DAT_0043706c) break;
                crt_printf();
                if (DAT_00436fe1 != '\0') {
                  crt_fprintf();
                }
                archive_prepare_source_entry_path();
                DAT_00437074 = unaff_EBX;
              }
            }
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
          }
          else {
            crt_printf();
          }
          if (param_2 == (void *)0x0) {
            dVar9 = 0.0;
          }
          else {
            uVar7 = crt_uint32_to_double();
            uVar10 = crt_uint32_to_double();
            dVar9 = crt_double_divide((uint)((ulonglong)uVar10 >> 0x20),
                                      (uint)((ulonglong)uVar7 >> 0x20));
            dVar9 = crt_double_multiply(0x40590000,(uint)((ulonglong)dVar9 >> 0x20));
          }
          uVar1 = (uint)((ulonglong)dVar9 >> 0x20);
          if (DAT_00436fe9 == 0) {
            crt_double_compare(0x40c387f3,uVar1);
          }
          else {
            dVar9 = crt_double_multiply(0x3fb47ae1,uVar1);
            crt_double_compare(0x4058ffef,(uint)((ulonglong)dVar9 >> 0x20));
          }
          crt_sprintf(param_2,&DAT_00448b70,
                      *(byte **)(PTR_PTR_00437004 + (uint)DAT_00436fe9 * 4 + 0x204));
          pvVar2 = extraout_ECX_23;
          pvVar5 = extraout_EDX_15;
        }
        else if (DAT_00436fcc == 2) {
          if (DAT_00436ff1 == '\x02') {
            if (DAT_0043706c < DAT_00437040) {
              while( true ) {
                crt_printf();
                crt_sprintf(this_05,&DAT_00448d84,
                            *(byte **)(PTR_PTR_00437004 +
                                      ((DAT_00436fe0 + 0x86) - (uint)DAT_00436fe8) * 4));
                crt_printf();
                if (DAT_00436fe1 != '\0') {
                  crt_fprintf();
                }
                DAT_0043706c = (void *)((int)DAT_0043706c + 1);
                if (DAT_00437040 <= DAT_0043706c) break;
                crt_printf();
                if (DAT_00436fe1 != '\0') {
                  crt_fprintf();
                }
                archive_prepare_extract_entry_path();
              }
            }
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            crt_printf();
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
            }
            crt_printf();
            pvVar2 = extraout_ECX_24;
            if (DAT_00436fe1 != '\0') {
              crt_fprintf();
              pvVar2 = extraout_ECX_25;
            }
          }
          else {
            crt_printf();
            pvVar2 = extraout_ECX_27;
          }
          crt_sprintf(pvVar2,&DAT_00448b70,&DAT_00435978);
          pvVar2 = extraout_ECX_26;
          pvVar5 = extraout_EDX_16;
        }
      }
      break;
    case '\x04':
      if (((void *)0xff < param_2) && (DAT_00436fcc != 0)) {
        pvVar5 = (void *)((int)param_2 - (int)DAT_00437070);
        pvVar2 = DAT_00437070;
        if (DAT_00436fcc < 2) {
          if (DAT_0043706c < DAT_00437040) {
            if (DAT_00448fd8 != 0) {
              uVar7 = crt_uint32_to_double();
              crt_double_multiply(extraout_ECX_43,(uint)((ulonglong)uVar7 >> 0x20));
              uVar7 = crt_uint32_to_double();
              dVar9 = crt_double_divide((uint)((ulonglong)uVar7 >> 0x20),extraout_ECX_44);
              dVar9 = crt_floor(extraout_ECX_45,(int)((ulonglong)dVar9 >> 0x20));
              crt_double_to_uint32(extraout_ECX_46,(uint)((ulonglong)dVar9 >> 0x20));
            }
            if (param_2 == (void *)0x0) {
              dVar9 = 0.0;
            }
            else {
              uVar7 = crt_uint32_to_double();
              uVar10 = crt_uint32_to_double();
              dVar9 = crt_double_divide((uint)((ulonglong)uVar10 >> 0x20),
                                        (uint)((ulonglong)uVar7 >> 0x20));
              dVar9 = crt_double_multiply(0x40590000,(uint)((ulonglong)dVar9 >> 0x20));
            }
            uVar1 = (uint)((ulonglong)dVar9 >> 0x20);
            if (DAT_00436fe9 == 0) {
              crt_double_compare(0x40c387f3,uVar1);
              pvVar2 = extraout_ECX_54;
            }
            else {
              dVar9 = crt_double_multiply(0x3fb47ae1,uVar1);
              crt_double_compare(0x4058ffef,(uint)((ulonglong)dVar9 >> 0x20));
              pvVar2 = extraout_ECX_47;
            }
            crt_sprintf(pvVar2,&DAT_00448350,(byte *)s__s___lu____00435980);
            uVar1 = 0;
            if (DAT_00448fdc != 0) {
              uVar7 = crt_uint32_to_double();
              dVar9 = crt_double_multiply(extraout_ECX_55,(uint)((ulonglong)uVar7 >> 0x20));
              uVar7 = crt_uint32_to_double();
              dVar9 = crt_double_divide((uint)((ulonglong)uVar7 >> 0x20),
                                        (uint)((ulonglong)dVar9 >> 0x20));
              dVar9 = crt_floor(extraout_ECX_56,(int)((ulonglong)dVar9 >> 0x20));
              lVar11 = crt_double_to_uint32(extraout_ECX_57,(uint)((ulonglong)dVar9 >> 0x20));
              uVar1 = (uint)lVar11;
            }
            DAT_00437080 = uVar1;
            crt_printf();
            pvVar2 = extraout_ECX_48;
            pvVar5 = extraout_EDX_23;
          }
        }
        else if ((DAT_00436fcc == 2) && (DAT_0043706c < DAT_00437040)) {
          if (DAT_00448fd8 != 0) {
            uVar7 = crt_uint32_to_double();
            dVar9 = crt_double_multiply(extraout_ECX_49,(uint)((ulonglong)uVar7 >> 0x20));
            uVar7 = crt_uint32_to_double();
            dVar9 = crt_double_divide((uint)((ulonglong)uVar7 >> 0x20),
                                      (uint)((ulonglong)dVar9 >> 0x20));
            dVar9 = crt_floor(extraout_ECX_50,(int)((ulonglong)dVar9 >> 0x20));
            crt_double_to_uint32(extraout_ECX_51,(uint)((ulonglong)dVar9 >> 0x20));
            pvVar2 = extraout_ECX_52;
          }
          crt_sprintf(pvVar2,&DAT_00448350,(byte *)s__s___lu____00435980);
          if (DAT_00448fdc == 0) {
            DAT_00437080 = 0;
          }
          else {
            uVar7 = crt_uint32_to_double();
            dVar9 = crt_double_multiply(extraout_ECX_58,(uint)((ulonglong)uVar7 >> 0x20));
            uVar7 = crt_uint32_to_double();
            dVar9 = crt_double_divide((uint)((ulonglong)uVar7 >> 0x20),
                                      (uint)((ulonglong)dVar9 >> 0x20));
            dVar9 = crt_floor(extraout_ECX_59,(int)((ulonglong)dVar9 >> 0x20));
            lVar11 = crt_double_to_uint32(extraout_ECX_60,(uint)((ulonglong)dVar9 >> 0x20));
            DAT_00437080 = (uint)lVar11;
          }
          crt_printf();
          pvVar2 = extraout_ECX_53;
          pvVar5 = extraout_EDX_24;
        }
      }
      break;
    case '\b':
      if (DAT_00436fcc != 0) {
        if (DAT_00436fcc < 2) {
          if (DAT_0043706c < DAT_00437040) {
            if (DAT_00436ff1 == '\x02') {
              if (DAT_00448fd8 == 0) {
                dVar9 = 0.0;
              }
              else {
                uVar7 = crt_uint32_to_double();
                uVar10 = crt_uint32_to_double();
                dVar9 = crt_double_divide((uint)((ulonglong)uVar10 >> 0x20),
                                          (uint)((ulonglong)uVar7 >> 0x20));
                dVar9 = crt_double_multiply(0x40590000,(uint)((ulonglong)dVar9 >> 0x20));
              }
              uVar1 = (uint)((ulonglong)dVar9 >> 0x20);
              if (DAT_00436fe9 == 0) {
                crt_double_compare(0x40c387f3,uVar1);
              }
              else {
                dVar9 = crt_double_multiply(0x3fb47ae1,uVar1);
                crt_double_compare(0x4058ffef,(uint)((ulonglong)dVar9 >> 0x20));
              }
              crt_printf();
              crt_sprintf(this_06,&DAT_00448d84,
                          *(byte **)(PTR_PTR_00437004 +
                                    ((uint)DAT_00436fe9 * 2 + (uint)DAT_00436fdf) * 4 + 0x1e4));
              crt_printf();
              if (DAT_00436fe1 != '\0') {
                crt_fprintf();
              }
              crt_printf();
              pvVar5 = extraout_EDX_17;
              if (DAT_00436fe1 != '\0') {
                crt_fprintf();
                pvVar5 = extraout_EDX_18;
              }
            }
            pvVar2 = (void *)((int)DAT_00437070 + DAT_00448fd8);
            DAT_00437070 = pvVar2;
            DAT_00437074 = unaff_EBX;
          }
          DAT_0043706c = (void *)((int)DAT_0043706c + 1);
          if (DAT_0043706c < DAT_00437040) {
            archive_prepare_source_entry_path();
            pvVar2 = extraout_ECX_28;
            pvVar5 = extraout_EDX_19;
          }
          if (DAT_0043706c < DAT_00437040) {
            if (param_2 == (void *)0x0) {
              dVar9 = 0.0;
            }
            else {
              uVar7 = crt_uint32_to_double();
              uVar10 = crt_uint32_to_double();
              dVar9 = crt_double_divide((uint)((ulonglong)uVar10 >> 0x20),
                                        (uint)((ulonglong)uVar7 >> 0x20));
              dVar9 = crt_double_multiply(0x40590000,(uint)((ulonglong)dVar9 >> 0x20));
            }
            uVar1 = (uint)((ulonglong)dVar9 >> 0x20);
            if (DAT_00436fe9 == 0) {
              crt_double_compare(0x40c387f3,uVar1);
              pvVar2 = extraout_ECX_35;
            }
            else {
              dVar9 = crt_double_multiply(0x3fb47ae1,uVar1);
              crt_double_compare(0x4058ffef,(uint)((ulonglong)dVar9 >> 0x20));
              pvVar2 = extraout_ECX_29;
            }
            crt_sprintf(pvVar2,&DAT_00448350,&DAT_00435774);
            if (DAT_00448fdc == 0) {
              DAT_00437080 = 0;
            }
            else {
              uVar7 = crt_uint32_to_double();
              crt_double_multiply(extraout_ECX_36,(uint)((ulonglong)uVar7 >> 0x20));
              uVar7 = crt_uint32_to_double();
              dVar9 = crt_double_divide((uint)((ulonglong)uVar7 >> 0x20),extraout_ECX_37);
              dVar9 = crt_floor(extraout_ECX_38,(int)((ulonglong)dVar9 >> 0x20));
              lVar11 = crt_double_to_uint32(extraout_ECX_39,(uint)((ulonglong)dVar9 >> 0x20));
              DAT_00437080 = (uint)lVar11;
            }
            crt_printf();
            pvVar2 = extraout_ECX_30;
            pvVar5 = extraout_EDX_20;
          }
        }
        else if (DAT_00436fcc == 2) {
          if (DAT_0043706c < DAT_00437040) {
            if (DAT_00436ff1 == '\x02') {
              crt_printf();
              crt_sprintf(*(void **)(PTR_PTR_00437004 +
                                    ((DAT_00436fe0 + 0x86) - (uint)DAT_00436fe8) * 4),&DAT_00448d84,
                          *(void **)(PTR_PTR_00437004 +
                                    ((DAT_00436fe0 + 0x86) - (uint)DAT_00436fe8) * 4));
              crt_printf();
              if (DAT_00436fe1 != '\0') {
                crt_fprintf();
              }
              crt_printf();
              pvVar2 = extraout_ECX_31;
              if (DAT_00436fe1 != '\0') {
                crt_fprintf();
                pvVar2 = extraout_ECX_32;
              }
            }
            DAT_00437070 = (void *)((int)DAT_00437070 + DAT_00448fd8);
          }
          DAT_0043706c = (void *)((int)DAT_0043706c + 1);
          pvVar5 = DAT_00437040;
          if (DAT_0043706c < DAT_00437040) {
            archive_prepare_extract_entry_path();
            pvVar2 = extraout_ECX_33;
            pvVar5 = extraout_EDX_21;
          }
          if (DAT_0043706c < DAT_00437040) {
            crt_sprintf(pvVar2,&DAT_00448350,&DAT_00435774);
            if (DAT_00448fdc == 0) {
              DAT_00437080 = 0;
            }
            else {
              uVar7 = crt_uint32_to_double();
              dVar9 = crt_double_multiply(extraout_ECX_40,(uint)((ulonglong)uVar7 >> 0x20));
              uVar7 = crt_uint32_to_double();
              dVar9 = crt_double_divide((uint)((ulonglong)uVar7 >> 0x20),
                                        (uint)((ulonglong)dVar9 >> 0x20));
              dVar9 = crt_floor(extraout_ECX_41,(int)((ulonglong)dVar9 >> 0x20));
              lVar11 = crt_double_to_uint32(extraout_ECX_42,(uint)((ulonglong)dVar9 >> 0x20));
              DAT_00437080 = (uint)lVar11;
            }
            crt_printf();
            pvVar2 = extraout_ECX_34;
            pvVar5 = extraout_EDX_22;
          }
        }
      }
    }
    crt_fflush(pvVar2,pvVar5);
    if (DAT_00437084 < DAT_00437080) {
      DAT_00437084 = DAT_00437080;
      crt_sprintf(this,&DAT_00448350,(byte *)s_UHARC__lu___0043598c);
      SetConsoleTitleA(&DAT_00448350);
    }
  }
  DAT_00437078 = param_2;
  DAT_0043707c = unaff_EBX;
  if ((DAT_00436fee != '\0') || (bVar6)) {
    if (DAT_00436ff1 != '\0') {
      crt_printf();
    }
    if (bVar6) {
      unaff_EBX = 4;
    }
    else {
      unaff_EBX = 1;
    }
    DAT_00436fef = (char)unaff_EBX;
  }
  if (DAT_00436fef != '\0') {
    return CONCAT31((int3)((uint)unaff_EBX >> 8),1);
  }
  pvVar5 = param_2;
  if (param_2 < DAT_0043704c) {
    return (uint)param_2 & 0xffffff00;
  }
LAB_00407b0e:
  return CONCAT31((int3)((uint)pvVar5 >> 8),1);
}

/* 0040c120 | FUN_0040c120 | verified
 * Save the operation start time.
 */
// [UHARC function map]
// Original: FUN_0040c120 @ 0040c120
// Responsibility: Save the operation start time.
// Module: cli_progress
// Confidence: verified
// Evidence: Stores return from 00424640 in DAT_00437034; paired subtraction in 0040c130.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10157; function index body size 11 bytes.
// [/UHARC function map]

void __fastcall cli_start_operation_timer(undefined4 param_1,undefined4 param_2)

{
  undefined8 uVar1;
  
  uVar1 = crt_elapsed_milliseconds(param_1,param_2);
  DAT_00437034 = (int)uVar1;
  return;
}

/* 0040c130 | FUN_0040c130 | probable
 * Calculate elapsed operation time and print the completion summary.
 */
// [UHARC function map]
// Original: FUN_0040c130 @ 0040c130
// Responsibility: Calculate elapsed operation time and print the completion summary.
// Module: cli_progress
// Confidence: probable
// Evidence: Subtracts saved DAT_00437034 from 00424640 time value and formats localized summary
// output.; research/ghidra/exports/uharc-unpacked-decomp.c:10169; function index body size 260
// bytes.
// [/UHARC function map]

void __fastcall cli_print_elapsed_time(undefined4 param_1,undefined4 param_2)

{
  char cVar1;
  uint uVar2;
  int iVar3;
  char *pcVar4;
  char *pcVar5;
  char *pcVar6;
  undefined8 uVar7;
  
  if (DAT_00436ff1 != '\0') {
    uVar7 = crt_elapsed_milliseconds(param_1,param_2);
    DAT_00437034 = (int)uVar7 - DAT_00437034;
    crt_sprintf(*(void **)(PTR_PTR_00437004 + 0x19c),&DAT_00448d84,
                *(void **)(PTR_PTR_00437004 + 0x19c));
    uVar2 = 0xffffffff;
    pcVar6 = &DAT_00448d84;
    do {
      if (uVar2 == 0) break;
      uVar2 = uVar2 - 1;
      cVar1 = *pcVar6;
      pcVar6 = pcVar6 + 1;
    } while (cVar1 != '\0');
    pcVar4 = (char *)(~uVar2 + 0x448b6f);
    iVar3 = -1;
    pcVar6 = &DAT_00448d84;
    do {
      pcVar5 = pcVar6;
      if (iVar3 == 0) break;
      iVar3 = iVar3 + -1;
      pcVar5 = pcVar6 + 1;
      cVar1 = *pcVar6;
      pcVar6 = pcVar5;
    } while (cVar1 != '\0');
    pcVar5 = pcVar5 + -1;
    do {
      cVar1 = *pcVar4;
      *pcVar5 = cVar1;
      if (cVar1 == '\0') break;
      cVar1 = pcVar4[1];
      pcVar4 = pcVar4 + 2;
      pcVar5[1] = cVar1;
      pcVar5 = pcVar5 + 2;
    } while (cVar1 != '\0');
    pcVar4 = &DAT_00435770;
    iVar3 = -1;
    pcVar6 = &DAT_00448d84;
    do {
      pcVar5 = pcVar6;
      if (iVar3 == 0) break;
      iVar3 = iVar3 + -1;
      pcVar5 = pcVar6 + 1;
      cVar1 = *pcVar6;
      pcVar6 = pcVar5;
    } while (cVar1 != '\0');
    pcVar5 = pcVar5 + -1;
    do {
      cVar1 = *pcVar4;
      *pcVar5 = cVar1;
      if (cVar1 == '\0') break;
      cVar1 = pcVar4[1];
      pcVar4 = pcVar4 + 2;
      pcVar5[1] = cVar1;
      pcVar5 = pcVar5 + 2;
    } while (cVar1 != '\0');
    crt_printf();
    if (DAT_00436fe1 != '\0') {
      crt_fprintf();
      return;
    }
  }
  return;
}
