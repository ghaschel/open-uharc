/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040dde0 | FUN_0040dde0 | verified
 * Populate DOS-style hour/minute/second/hundredth fields.
 */
// [UHARC function map]
// Original: FUN_0040dde0 @ 0040dde0
// Responsibility: Populate DOS-style hour/minute/second/hundredth fields.
// Module: runtime_time
// Confidence: verified
// Evidence: GetLocalTime writes four bytes, milliseconds divided by 10.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12407; function index body size 67 bytes.
// [/UHARC function map]

void __fastcall crt_dos_gettime(undefined4 param_1,undefined4 param_2)

{
  undefined1 *in_EAX;
  _SYSTEMTIME _Stack_1c;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  uStack_c = param_2;
  uStack_8 = param_1;
  GetLocalTime(&_Stack_1c);
  *in_EAX = (undefined1)_Stack_1c.wHour;
  in_EAX[1] = (undefined1)_Stack_1c.wMinute;
  in_EAX[2] = (undefined1)_Stack_1c.wSecond;
  in_EAX[3] = (char)(_Stack_1c.wMilliseconds / 10);
  return;
}

/* 0040de30 | FUN_0040de30 | verified
 * Populate DOS-style date fields.
 */
// [UHARC function map]
// Original: FUN_0040de30 @ 0040de30
// Responsibility: Populate DOS-style date fields.
// Module: runtime_time
// Confidence: verified
// Evidence: GetLocalTime writes day, month, 16-bit year and weekday.;
// research/ghidra/exports/uharc-unpacked-decomp.c:12427; function index body size 52 bytes.
// [/UHARC function map]

void __fastcall crt_dos_getdate(undefined4 param_1,undefined4 param_2)

{
  undefined1 *in_EAX;
  _SYSTEMTIME local_1c;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  uStack_c = param_2;
  uStack_8 = param_1;
  GetLocalTime(&local_1c);
  *in_EAX = (undefined1)local_1c.wDay;
  in_EAX[1] = (undefined1)local_1c.wMonth;
  *(WORD *)(in_EAX + 2) = local_1c.wYear;
  in_EAX[4] = (undefined1)local_1c.wDayOfWeek;
  return;
}

/* 00424620 | FUN_00424620 | verified
 * Read local wall-clock seconds and millisecond fraction.
 */
// [UHARC function map]
// Original: FUN_00424620 @ 00424620
// Responsibility: Read local wall-clock seconds and millisecond fraction.
// Module: runtime_time
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27754: Calls 0x42c7c0, which uses
// GetLocalTime and returns milliseconds, then 0x42c830, which converts broken-down time to epoch
// seconds, storing both outputs.
// [/UHARC function map]

void __fastcall crt_read_time_with_milliseconds(undefined4 param_1,undefined4 param_2)

{
  undefined4 *in_EAX;
  undefined4 extraout_ECX;
  undefined4 *puVar1;
  undefined8 uVar2;
  
  uVar2 = crt_get_local_tm_and_milliseconds(param_1,param_2);
  puVar1 = (undefined4 *)((ulonglong)uVar2 >> 0x20);
  *puVar1 = (int)uVar2;
  uVar2 = crt_mktime(extraout_ECX,puVar1);
  *in_EAX = (int)uVar2;
  return;
}

/* 00424640 | FUN_00424640 | verified
 * Calculate milliseconds elapsed from stored time baseline.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_00424640 @ 00424640
// Responsibility: Calculate milliseconds elapsed from stored time baseline.
// Module: runtime_time
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:27774: Calls 0x424620, computes
// (seconds-base_seconds)*1000+(milliseconds-base_fraction), returns -1 when seconds delta exceeds
// 0x418937.
// [/UHARC function map]

undefined8 __fastcall crt_elapsed_milliseconds(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int local_14;
  int local_10;
  
  crt_read_time_with_milliseconds(param_1,&local_14);
  if ((uint)(local_10 - _DAT_00483950) < 0x418937) {
    iVar1 = (local_14 - DAT_00483954) + (local_10 - _DAT_00483950) * 1000;
  }
  else {
    iVar1 = -1;
  }
  return CONCAT44(param_2,iVar1);
}

/* 0042c7c0 | FUN_0042c7c0 | verified
 * Fill a struct tm with local system time and return milliseconds.
 */
// [UHARC function map]
// Original: FUN_0042c7c0 @ 0042c7c0
// Responsibility: Fill a struct tm with local system time and return milliseconds.
// Module: runtime_time
// Confidence: verified
// Evidence: GetLocalTime, tm_year=year-1900, tm_mon=month-1, tm_isdst=-1 and milliseconds return.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35274; function index body size 103 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_get_local_tm_and_milliseconds(undefined4 param_1,undefined4 param_2)

{
  uint *in_EAX;
  _SYSTEMTIME local_1c;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  uStack_c = param_2;
  uStack_8 = param_1;
  GetLocalTime(&local_1c);
  in_EAX[5] = local_1c.wYear - 0x76c;
  in_EAX[4] = local_1c.wMonth - 1;
  in_EAX[3] = (uint)local_1c.wDay;
  in_EAX[2] = (uint)local_1c.wHour;
  in_EAX[1] = (uint)local_1c.wMinute;
  in_EAX[8] = 0xffffffff;
  *in_EAX = (uint)local_1c.wSecond;
  return CONCAT44(uStack_c,(uint)local_1c.wMilliseconds);
}

/* 0042c830 | FUN_0042c830 | verified
 * Normalize local struct tm and convert it to epoch seconds.
 */
// [UHARC function map]
// Original: FUN_0042c830 @ 0042c830
// Responsibility: Normalize local struct tm and convert it to epoch seconds.
// Module: runtime_time
// Confidence: verified
// Evidence: Month/year normalization, leap-year/month tables, seconds-per-day 0x15180, timezone/DST
// adjustment and Unix epoch day offset 0x63df.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35297; function index body size 431 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_mktime(undefined4 param_1,undefined4 param_2)

{
  uint *in_EAX;
  int iVar1;
  undefined4 extraout_ECX;
  int iVar2;
  int iVar3;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined *puVar4;
  uint uVar5;
  longlong lVar6;
  
  iVar2 = (int)(CONCAT44((int)in_EAX[4] >> 0x1f,in_EAX[4]) % 0xc);
  puVar4 = &DAT_004363a4;
  if ((int)in_EAX[5] < -0xb04815f) {
    iVar1 = -1;
  }
  else {
    iVar1 = in_EAX[5] + (int)in_EAX[4] / 0xc;
    for (; iVar2 < 0; iVar2 = iVar2 + 0xc) {
      iVar1 = iVar1 + -1;
    }
    if (iVar1 < 0) {
      return CONCAT44(param_2,0xffffffff);
    }
    lVar6 = crt_is_leap_year(0xc,(int)in_EAX[4] % 0xc);
    if ((int)lVar6 != 0) {
      puVar4 = &DAT_004363be;
    }
    iVar3 = iVar1 + 3 >> 0x1f;
    iVar2 = (int)*(short *)(puVar4 + iVar2 * 2) +
            ((((int)((iVar1 + 3 + iVar3 * -4) - (uint)(iVar3 << 1 < 0)) >> 2) + iVar1 * 0x16d) -
            (iVar1 + 99) / 100) + (iVar1 + 299) / 400 + in_EAX[3];
    for (uVar5 = *in_EAX + (in_EAX[1] + in_EAX[2] * 0x3c) * 0x3c; iVar2 = iVar2 + -1, (int)uVar5 < 0
        ; uVar5 = uVar5 + 0x15180) {
    }
    crt_break_down_time(in_EAX,uVar5);
    crt_tzset(extraout_ECX,extraout_EDX);
    iVar1 = uVar5 + DAT_004473b0;
    if ((int)in_EAX[8] < 0) {
      crt_determine_daylight_saving(in_EAX[8],extraout_EDX_00);
    }
    if (0 < (int)in_EAX[8]) {
      iVar1 = iVar1 - DAT_004473b8;
    }
    for (; iVar1 < 0; iVar1 = iVar1 + 0x15180) {
      iVar2 = iVar2 + -1;
    }
    if (iVar2 < 0x63de) {
      return CONCAT44(param_2,0xffffffff);
    }
    if (iVar2 == 0x63de) {
      iVar1 = iVar1 + -0x15180;
      if ((DAT_004473b0 < 1) || (iVar1 < 0)) {
        return CONCAT44(param_2,0xffffffff);
      }
    }
    else {
      iVar1 = iVar1 + (iVar2 + -0x63df) * 0x15180;
    }
  }
  return CONCAT44(param_2,iVar1);
}

/* 0042de40 | FUN_0042de40 | verified
 * Return whether a year satisfies Gregorian leap-year rules.
 */
// [UHARC function map]
// Original: FUN_0042de40 @ 0042de40
// Responsibility: Return whether a year satisfies Gregorian leap-year rules.
// Module: runtime_time
// Confidence: verified
// Evidence: Divisible by 4 and not 100 unless divisible by 400.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36325; function index body size 60 bytes.
// [/UHARC function map]

longlong __fastcall crt_is_leap_year(undefined4 param_1,uint param_2)

{
  uint in_EAX;
  
  if ((in_EAX & 3) == 0) {
    if (in_EAX % 100 != 0) {
      return CONCAT44(param_2,1);
    }
    if (in_EAX % 400 == 0) {
      return CONCAT44(param_2,1);
    }
  }
  return (ulonglong)param_2 << 0x20;
}

/* 0042de7c | FUN_0042de7c | verified
 * Resolve a DST transition rule to day-of-year.
 */
// [UHARC function map]
// Original: FUN_0042de7c @ 0042de7c
// Responsibility: Resolve a DST transition rule to day-of-year.
// Module: runtime_time
// Confidence: verified
// Evidence: Supports month/week/weekday rules, last-week special case, Julian day formats and
// leap-year tables.; research/ghidra/exports/uharc-unpacked-decomp.c:36343; function index body
// size 247 bytes.
// [/UHARC function map]

int __fastcall crt_dst_rule_day_of_year(undefined4 param_1,uint param_2)

{
  int in_EAX;
  int iVar1;
  undefined4 extraout_ECX;
  int iVar2;
  int iVar3;
  int iVar4;
  longlong lVar5;
  int local_20;
  int local_1c;
  
  if (*(int *)(in_EAX + 0x20) == 0) {
    lVar5 = crt_is_leap_year(0,param_2);
    if ((int)lVar5 == 0) {
      iVar4 = *(int *)(&DAT_004363a4 + *(int *)(in_EAX + 0x10) * 2);
      iVar1 = *(int *)(&DAT_004363a2 + *(int *)(in_EAX + 0x10) * 2);
    }
    else {
      iVar4 = *(int *)(&DAT_004363be + *(int *)(in_EAX + 0x10) * 2);
      iVar1 = *(int *)(&DAT_004363bc + *(int *)(in_EAX + 0x10) * 2);
    }
    crt_mktime(extraout_ECX,(int)((ulonglong)lVar5 >> 0x20));
    iVar3 = ((*(int *)(in_EAX + 0x18) - local_20) + 7) % 7;
    if (*(int *)(in_EAX + 0xc) == 5) {
      iVar2 = 4;
      if ((iVar4 >> 0x10) - (iVar1 >> 0x10) < iVar3 + 0x1d) {
        iVar2 = *(int *)(in_EAX + 0xc) + -2;
      }
    }
    else {
      iVar2 = *(int *)(in_EAX + 0xc) + -1;
    }
    return iVar2 * 7 + local_1c + iVar3;
  }
  if (*(int *)(in_EAX + 0x20) == 1) {
    return *(int *)(in_EAX + 0x1c) + -1;
  }
  return *(int *)(in_EAX + 0x1c);
}

/* 0042df74 | FUN_0042df74 | verified
 * Compare the ordering of two DST transition dates.
 */
// [UHARC function map]
// Original: FUN_0042df74 @ 0042df74
// Responsibility: Compare the ordering of two DST transition dates.
// Module: runtime_time
// Confidence: verified
// Evidence: Compares months when both are month rules, otherwise resolved day-of-year through
// 0042de7c.; research/ghidra/exports/uharc-unpacked-decomp.c:36387; function index body size 75
// bytes.
// [/UHARC function map]

undefined4 __fastcall crt_compare_dst_transition_order(undefined4 param_1,int param_2)

{
  int in_EAX;
  int iVar1;
  int iVar2;
  undefined4 extraout_ECX;
  uint unaff_EBX;
  
  if ((*(int *)(in_EAX + 0x20) == 0) && (*(int *)(param_2 + 0x20) == 0)) {
    if (*(int *)(param_2 + 0x10) < *(int *)(in_EAX + 0x10)) {
      return 1;
    }
    if (*(int *)(in_EAX + 0x10) < *(int *)(param_2 + 0x10)) {
      return 0;
    }
  }
  iVar1 = crt_dst_rule_day_of_year(param_2,unaff_EBX);
  iVar2 = crt_dst_rule_day_of_year(extraout_ECX,unaff_EBX);
  if (iVar2 < iVar1) {
    return 1;
  }
  return 0;
}

/* 0042dfc0 | FUN_0042dfc0 | verified
 * Determine whether local broken-down time falls in daylight saving time.
 */
// [UHARC function map]
// Original: FUN_0042dfc0 @ 0042dfc0
// Responsibility: Determine whether local broken-down time falls in daylight saving time.
// Module: runtime_time
// Confidence: verified
// Evidence: Uses start/end rules DAT_0044725c/00447280, hemisphere ordering, day and clock
// comparisons, writes tm_isdst +0x20.; research/ghidra/exports/uharc-unpacked-decomp.c:36414;
// function index body size 711 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_determine_daylight_saving(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  uint uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int extraout_ECX;
  int extraout_ECX_00;
  int extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int extraout_ECX_04;
  uint extraout_EDX;
  uint uVar7;
  int *piVar8;
  int iVar9;
  uint uVar10;
  int *piVar11;
  longlong lVar12;
  
  uVar10 = 0;
  if (DAT_004473b4 == 0) {
    *(undefined4 *)(in_EAX + 0x20) = 0;
    uVar10 = 0;
    goto LAB_0042e27d;
  }
  uVar1 = crt_compare_dst_transition_order(in_EAX,0x447280);
  if (uVar1 == 0) {
    piVar8 = (int *)&DAT_0044725c;
    piVar11 = &DAT_00447280;
  }
  else {
    piVar8 = &DAT_00447280;
    piVar11 = (int *)&DAT_0044725c;
  }
  iVar6 = *(int *)(extraout_ECX + 0x10);
  lVar12 = crt_is_leap_year(extraout_ECX,extraout_EDX);
  iVar5 = iVar6 * 2;
  if ((int)lVar12 == 0) {
    iVar2 = *(int *)(&DAT_004363a4 + iVar5);
    iVar5 = *(int *)(&DAT_004363a2 + iVar5);
  }
  else {
    iVar2 = *(int *)(&DAT_004363be + iVar5);
    iVar5 = *(int *)(&DAT_004363bc + iVar5);
  }
  iVar2 = (iVar2 >> 0x10) - (iVar5 >> 0x10);
  iVar5 = extraout_ECX_00;
  if (piVar8[8] == 0) {
    if (piVar8[4] < iVar6) {
      uVar10 = 1;
    }
    else if (iVar6 == piVar8[4]) {
      iVar9 = *(int *)(extraout_ECX_00 + 0xc) -
              ((*(int *)(extraout_ECX_00 + 0x18) + 7) - piVar8[6]) % 7;
      iVar3 = (*(int *)(extraout_ECX_00 + 0xc) + -1) -
              ((*(int *)(extraout_ECX_00 + 0x18) + 6) - piVar8[6]) % 7;
      if (piVar8[3] == 5) {
        iVar4 = iVar2 + -7;
        if ((iVar4 < iVar9) && (uVar10 = 1, iVar3 <= iVar4)) {
LAB_0042e157:
          iVar5 = crt_time_of_day_before(iVar5,piVar8);
          uVar10 = (uint)(iVar5 == 0);
          iVar5 = extraout_ECX_02;
        }
      }
      else {
        iVar4 = (piVar8[3] + -1) * 7 + 1;
        if ((iVar4 <= iVar9) && (uVar10 = 1, iVar3 < iVar4)) goto LAB_0042e157;
      }
    }
  }
  else {
    uVar7 = piVar8[7];
    if (piVar8[8] == 1) {
      lVar12 = crt_is_leap_year(extraout_ECX_00,uVar7);
      iVar5 = (int)((ulonglong)lVar12 >> 0x20);
      if (((int)lVar12 != 0) && (DAT_004363a6 >> 0x10 < iVar5)) {
        iVar5 = iVar5 + 1;
      }
      uVar7 = iVar5 - 1;
      iVar5 = extraout_ECX_01;
    }
    if (((int)uVar7 <= (int)*(uint *)(iVar5 + 0x1c)) &&
       (uVar10 = 1, uVar7 == *(uint *)(iVar5 + 0x1c))) goto LAB_0042e157;
  }
  if (uVar10 == 0) {
    if (uVar1 != 0) {
      uVar10 = uVar1;
    }
  }
  else {
    if (piVar11[8] == 0) {
      if (piVar11[4] < iVar6) {
        uVar10 = 0;
      }
      else if (iVar6 == piVar11[4]) {
        iVar9 = *(int *)(iVar5 + 0xc) - ((*(int *)(iVar5 + 0x18) + 7) - piVar11[6]) % 7;
        iVar6 = (*(int *)(iVar5 + 0xc) + -1) - ((*(int *)(iVar5 + 0x18) + 6) - piVar11[6]) % 7;
        uVar10 = 0;
        if (piVar11[3] == 5) {
          iVar2 = iVar2 + -7;
          if (iVar2 < iVar9) {
            if (iVar6 <= iVar2) {
LAB_0042e25f:
              uVar10 = crt_time_of_day_before(iVar5,piVar11);
              iVar5 = extraout_ECX_04;
            }
          }
          else {
            uVar10 = 1;
          }
        }
        else {
          iVar2 = (piVar11[3] + -1) * 7 + 1;
          if (iVar9 < iVar2) {
            uVar10 = 1;
          }
          else if (iVar6 < iVar2) goto LAB_0042e25f;
        }
      }
    }
    else {
      iVar6 = piVar11[7];
      if (piVar11[8] == 1) {
        lVar12 = crt_is_leap_year(iVar5,0);
        if (((int)lVar12 != 0) && (DAT_004363a6 >> 0x10 < iVar6)) {
          iVar6 = iVar6 + 1;
        }
        iVar6 = iVar6 + -1;
        iVar5 = extraout_ECX_03;
      }
      if ((iVar6 <= *(int *)(iVar5 + 0x1c)) && (uVar10 = 0, iVar6 == *(int *)(iVar5 + 0x1c)))
      goto LAB_0042e25f;
    }
    if (uVar1 != 0) {
      uVar10 = uVar1 - uVar10;
    }
  }
  *(uint *)(iVar5 + 0x20) = uVar10;
LAB_0042e27d:
  return CONCAT44(param_2,uVar10);
}

/* 0042e288 | FUN_0042e288 | verified
 * Compare hour/minute/second fields of two broken-down times.
 */
// [UHARC function map]
// Original: FUN_0042e288 @ 0042e288
// Responsibility: Compare hour/minute/second fields of two broken-down times.
// Module: runtime_time
// Confidence: verified
// Evidence: Lexicographic comparison of indices 2,1,0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36564; function index body size 48 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_time_of_day_before(undefined4 param_1,int *param_2)

{
  int *in_EAX;
  undefined4 uVar1;
  
  uVar1 = 0;
  if ((in_EAX[2] < param_2[2]) ||
     ((in_EAX[2] == param_2[2] &&
      ((in_EAX[1] < param_2[1] || ((in_EAX[1] == param_2[1] && (*in_EAX < *param_2)))))))) {
    uVar1 = 1;
  }
  return uVar1;
}

/* 0042e2c0 | FUN_0042e2c0 | verified
 * Calculate cumulative Gregorian days before a tm_year value.
 */
// [UHARC function map]
// Original: FUN_0042e2c0 @ 0042e2c0
// Responsibility: Calculate cumulative Gregorian days before a tm_year value.
// Module: runtime_time
// Confidence: verified
// Evidence: year*365 plus leap corrections using year+1899 and /4,/100,/400.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36581; function index body size 83 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_days_before_tm_year(undefined4 param_1,undefined4 param_2)

{
  uint uVar1;
  int in_EAX;
  
  uVar1 = in_EAX + 0x76b;
  return CONCAT44(param_2,in_EAX * 0x16d + uVar1 / 400 + ((uVar1 >> 2) - uVar1 / 100) + -0x1cc);
}

/* 0042e314 | FUN_0042e314 | verified
 * Convert absolute day count and seconds into struct tm fields.
 */
// [UHARC function map]
// Original: FUN_0042e314 @ 0042e314
// Responsibility: Convert absolute day count and seconds into struct tm fields.
// Module: runtime_time
// Confidence: verified
// Evidence: Computes hour/minute/second, year/day-of-year, month/day and weekday using
// 86400,3600,60 and leap tables.; research/ghidra/exports/uharc-unpacked-decomp.c:36593; function
// index body size 262 bytes.
// [/UHARC function map]

uint * __fastcall crt_break_down_time(uint *param_1,uint param_2)

{
  int in_EAX;
  uint extraout_ECX;
  int extraout_ECX_00;
  uint uVar1;
  int unaff_EBX;
  uint uVar2;
  uint uVar3;
  undefined *puVar4;
  uint uVar5;
  undefined8 uVar6;
  longlong lVar7;
  
  if ((param_2 < 0xa8c0) && (0 < unaff_EBX)) {
    uVar3 = (param_2 + 0x15180) - unaff_EBX;
    uVar5 = (in_EAX + uVar3 / 0x15180) - 1;
  }
  else {
    uVar3 = param_2 - unaff_EBX;
    uVar5 = in_EAX + uVar3 / 0x15180;
  }
  param_1[2] = (uVar3 % 0x15180) / 0xe10;
  uVar3 = (uVar3 % 0x15180) % 0xe10;
  param_1[1] = uVar3 / 0x3c;
  *param_1 = uVar3 % 0x3c;
  uVar6 = crt_days_before_tm_year(uVar5 / 0x16d,uVar5 % 0x16d);
  uVar3 = (uint)((ulonglong)uVar6 >> 0x20);
  uVar2 = uVar5 - (int)uVar6;
  uVar1 = extraout_ECX;
  if ((int)uVar2 < 0) {
    uVar3 = extraout_ECX + 0x76b;
    do {
      lVar7 = crt_is_leap_year(uVar1,uVar3);
      uVar1 = extraout_ECX_00 - 1;
      uVar2 = uVar2 + (int)lVar7 + 0x16d;
      uVar3 = (int)((ulonglong)lVar7 >> 0x20) - 1;
    } while ((int)uVar2 < 0);
  }
  puVar4 = &DAT_004363a4;
  param_1[5] = uVar1;
  param_1[7] = uVar2;
  lVar7 = crt_is_leap_year(uVar1,uVar3);
  if ((int)lVar7 != 0) {
    puVar4 = &DAT_004363be;
  }
  uVar3 = (int)uVar2 / 0x1f;
  if (*(int *)(puVar4 + uVar3 * 2) >> 0x10 <= (int)uVar2) {
    uVar3 = uVar3 + 1;
  }
  param_1[4] = uVar3;
  param_1[3] = (uVar2 - (int)*(short *)(puVar4 + uVar3 * 2)) + 1;
  param_1[6] = (uVar5 + 1) % 7;
  return param_1;
}

/* 0042e5bc | FUN_0042e5bc | verified
 * Load timezone and daylight-saving rules from TZ or Windows.
 */
// [UHARC function map]
// Original: FUN_0042e5bc @ 0042e5bc
// Responsibility: Load timezone and daylight-saving rules from TZ or Windows.
// Module: runtime_time
// Confidence: verified
// Evidence: getenv-like call followed by timezone parsers; fallback GetTimeZoneInformation and
// timezone-name conversion.; research/ghidra/exports/uharc-unpacked-decomp.c:36652; function index
// body size 587 bytes.
// [/UHARC function map]

void __fastcall crt_tzset(undefined4 param_1,undefined4 param_2)

{
  DWORD DVar1;
  int iVar2;
  byte *pbVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  int extraout_ECX_02;
  undefined8 uVar4;
  int local_c0;
  ushort local_bc [40];
  int local_6c;
  ushort local_68 [36];
  undefined4 uStack_20;
  int local_1c;
  int in_stack_ffffffe8;
  
  uVar4 = crt_getenv(param_1,param_2);
  if ((int)uVar4 != 0) {
    DAT_004473b4 = 0;
    uStack_20._0_2_ = 0xe5f6;
    uStack_20._2_2_ = 0x42;
    pbVar3 = crt_parse_timezone_name_offset(extraout_ECX_01,&DAT_004472a4);
    if (*pbVar3 == 0) {
      DAT_00447325 = *pbVar3;
      return;
    }
    DAT_004473b4 = 1;
    local_1c = DAT_004473b0 + -0xe10;
    uStack_20._0_2_ = 0xe878;
    uStack_20._2_2_ = 0x42;
    pbVar3 = crt_parse_timezone_name_offset(pbVar3,&DAT_00447325);
    DAT_004473b8 = DAT_004473b0 - local_1c;
    iVar2 = local_1c;
    if (*pbVar3 == 0x2c) {
      uStack_20._0_2_ = 0xe89d;
      uStack_20._2_2_ = 0x42;
      pbVar3 = (byte *)crt_parse_dst_transition_rule(local_1c,0x44725c);
      iVar2 = extraout_ECX_02;
    }
    if (*pbVar3 == 0x2c) {
      uStack_20._0_2_ = 0xe8b9;
      uStack_20._2_2_ = 0x42;
      crt_parse_dst_transition_rule(iVar2,0x447280);
      DAT_00447288 = DAT_00447288 - DAT_004473b8 / 0xe10;
      DAT_00447284 = DAT_00447284 - (DAT_004473b8 / 0x3c) % 0x3c;
      DAT_00447280 = DAT_00447280 - DAT_004473b8 % 0x3c;
    }
    return;
  }
  if (((DAT_004473bc & 1) == 0) || ((DAT_004473bc & 2) == 0)) {
    DAT_004473bc = DAT_004473bc | 2;
    DAT_004473b4 = 1;
    DVar1 = GetTimeZoneInformation((LPTIME_ZONE_INFORMATION)&local_c0);
    if (DVar1 < 3) {
      DAT_004473b0 = (local_c0 + local_6c) * 0x3c;
      DAT_004473b8 = (in_stack_ffffffe8 - local_6c) * -0x3c;
      if (in_stack_ffffffe8 == 0) {
        DAT_004473b4 = 0;
      }
      iVar2 = crt_wcstombs(extraout_ECX,local_bc);
      if (iVar2 == -1) {
        DAT_004472a4 = 0;
      }
      else {
        DAT_00447324 = 0;
      }
      iVar2 = crt_wcstombs(extraout_ECX_00,local_68);
      if (iVar2 != -1) {
        DAT_004473a5 = 0;
        return;
      }
      DAT_00447325 = 0;
    }
    else {
      DAT_004473b0 = 18000;
      DAT_004473b8 = 0xe10;
    }
  }
  return;
}

/* 0042e620 | FUN_0042e620 | verified
 * Read a decimal integer from a timezone string.
 */
// [UHARC function map]
// Original: FUN_0042e620 @ 0042e620
// Responsibility: Read a decimal integer from a timezone string.
// Module: runtime_time
// Confidence: verified
// Evidence: Consumes ASCII 0..9, multiplies by ten and stores through output pointer.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36738; function index body size 43 bytes.
// [/UHARC function map]

void __fastcall crt_parse_timezone_decimal(undefined4 param_1,int *param_2)

{
  byte bVar1;
  byte bVar2;
  byte *in_EAX;
  int iVar3;
  
  bVar1 = *in_EAX;
  iVar3 = 0;
  while ((0x2f < bVar1 && (*in_EAX < 0x3a))) {
    bVar2 = *in_EAX;
    in_EAX = in_EAX + 1;
    bVar1 = *in_EAX;
    iVar3 = iVar3 * 10 + (uint)bVar2 + -0x30;
  }
  *param_2 = iVar3;
  return;
}

/* 0042e64c | FUN_0042e64c | verified
 * Parse a timezone name and optional signed hh:mm:ss offset.
 */
// [UHARC function map]
// Original: FUN_0042e64c @ 0042e64c
// Responsibility: Parse a timezone name and optional signed hh:mm:ss offset.
// Module: runtime_time
// Confidence: verified
// Evidence: Copies up to 0x80 name bytes, accepts optional colon prefix and +/-, invokes 0042e620
// for time components.; research/ghidra/exports/uharc-unpacked-decomp.c:36760; function index body
// size 278 bytes.
// [/UHARC function map]

byte * __fastcall crt_parse_timezone_name_offset(undefined4 param_1,byte *param_2)

{
  byte bVar1;
  bool bVar2;
  byte *in_EAX;
  uint uVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  int *unaff_EBX;
  uint uVar4;
  byte *pbVar5;
  byte *pbVar6;
  int local_20;
  int local_1c;
  int local_18;
  
  pbVar5 = in_EAX;
  if (*in_EAX == 0x3a) {
    in_EAX = in_EAX + 1;
    pbVar5 = in_EAX;
  }
  for (; ((((bVar1 = *in_EAX, bVar1 != 0 && (bVar1 != 0x2c)) && (bVar1 != 0x2d)) && (bVar1 != 0x2b))
         && ((bVar1 < 0x30 || (0x39 < bVar1)))); in_EAX = in_EAX + 1) {
  }
  uVar4 = (int)in_EAX - (int)pbVar5;
  if (0x80 < (int)uVar4) {
    uVar4 = 0x80;
  }
  pbVar6 = param_2;
  for (uVar3 = uVar4 >> 2; uVar3 != 0; uVar3 = uVar3 - 1) {
    *(undefined4 *)pbVar6 = *(undefined4 *)pbVar5;
    pbVar5 = pbVar5 + 4;
    pbVar6 = pbVar6 + 4;
  }
  for (uVar3 = uVar4 & 3; uVar3 != 0; uVar3 = uVar3 - 1) {
    *pbVar6 = *pbVar5;
    pbVar5 = pbVar5 + 1;
    pbVar6 = pbVar6 + 1;
  }
  bVar2 = false;
  param_2[uVar4] = 0;
  if (bVar1 == 0x2d) {
    bVar2 = true;
  }
  else if (bVar1 != 0x2b) goto LAB_0042e6d0;
  in_EAX = in_EAX + 1;
LAB_0042e6d0:
  if ((0x2f < *in_EAX) && (*in_EAX < 0x3a)) {
    local_20 = 0;
    local_1c = 0;
    local_18 = 0;
    in_EAX = (byte *)crt_parse_timezone_decimal(0,&local_18);
    if ((*in_EAX == 0x3a) &&
       (in_EAX = (byte *)crt_parse_timezone_decimal(extraout_ECX,&local_1c), *in_EAX == 0x3a)) {
      in_EAX = (byte *)crt_parse_timezone_decimal(extraout_ECX_00,&local_20);
    }
    local_20 = local_20 + (local_1c + local_18 * 0x3c) * 0x3c;
    *unaff_EBX = local_20;
    if (bVar2) {
      *unaff_EBX = -local_20;
    }
  }
  return in_EAX;
}

/* 0042e764 | FUN_0042e764 | verified
 * Parse a POSIX timezone transition date and optional time.
 */
// [UHARC function map]
// Original: FUN_0042e764 @ 0042e764
// Responsibility: Parse a POSIX timezone transition date and optional time.
// Module: runtime_time
// Confidence: verified
// Evidence: Recognizes J and M rules, dot-separated month/week/day and slash-separated hh:mm:ss,
// default hour 2.; research/ghidra/exports/uharc-unpacked-decomp.c:36828; function index body size
// 238 bytes.
// [/UHARC function map]

char * __fastcall crt_parse_dst_transition_rule(undefined4 param_1,int param_2)

{
  char *in_EAX;
  char *pcVar1;
  int *extraout_ECX;
  int *extraout_ECX_00;
  int *extraout_ECX_01;
  int *extraout_ECX_02;
  int *extraout_ECX_03;
  int *extraout_ECX_04;
  int *piVar2;
  int iVar3;
  int local_1c;
  int local_18;
  int local_14;
  int local_10;
  
  iVar3 = -1;
  if (*in_EAX == 'J') {
    iVar3 = 1;
    in_EAX = in_EAX + 1;
  }
  if (*in_EAX == 'M') {
    iVar3 = 0;
  }
  *(int *)(param_2 + 0x20) = iVar3;
  pcVar1 = (char *)crt_parse_timezone_decimal(param_2,&local_10);
  piVar2 = extraout_ECX;
  if (iVar3 == 0) {
    extraout_ECX[4] = local_10 + -1;
    if (*pcVar1 == '.') {
      pcVar1 = (char *)crt_parse_timezone_decimal(extraout_ECX,&local_10);
      extraout_ECX_00[3] = local_10;
      piVar2 = extraout_ECX_00;
      if (*pcVar1 == '.') {
        pcVar1 = (char *)crt_parse_timezone_decimal(extraout_ECX_00,&local_10);
        extraout_ECX_01[6] = local_10;
        piVar2 = extraout_ECX_01;
      }
    }
    piVar2[7] = 0;
  }
  else {
    extraout_ECX[7] = local_10;
  }
  local_14 = 2;
  local_1c = 0;
  local_18 = 0;
  if (*pcVar1 == '/') {
    pcVar1 = (char *)crt_parse_timezone_decimal(piVar2,&local_14);
    piVar2 = extraout_ECX_02;
    if (*pcVar1 == ':') {
      pcVar1 = (char *)crt_parse_timezone_decimal(extraout_ECX_02,&local_18);
      piVar2 = extraout_ECX_03;
      if (*pcVar1 == ':') {
        pcVar1 = (char *)crt_parse_timezone_decimal(extraout_ECX_03,&local_1c);
        piVar2 = extraout_ECX_04;
      }
    }
  }
  *piVar2 = local_1c;
  piVar2[1] = local_18;
  piVar2[2] = local_14;
  return pcVar1;
}
