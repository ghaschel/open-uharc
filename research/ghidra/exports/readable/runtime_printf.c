/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040c960 | FUN_0040c960 | verified
 * Format variadic text into a caller-provided buffer.
 */
// [UHARC function map]
// Original: FUN_0040c960 @ 0040c960
// Responsibility: Format variadic text into a caller-provided buffer.
// Module: runtime_printf
// Confidence: verified
// Evidence: Calls 00425f94 formatting backend; application passes output buffers and formats such
// as "%lu KB".; Canonical PE 0040c965 builds varargs pointer from ESP+0x18 and loads destination
// and format from stack before 00425f94; this is cdecl variadic, not the guessed __thiscall
// export.; research/ghidra/exports/uharc-unpacked-decomp.c:10771; function index body size 33
// bytes.
// [/UHARC function map]

void __thiscall crt_sprintf(void *this,undefined4 param_1,byte *param_2)

{
  crt_format_to_string(this,param_2);
  return;
}

/* 0040c990 | FUN_0040c990 | verified
 * Format text to the default output stream.
 */
// [UHARC function map]
// Original: FUN_0040c990 @ 0040c990
// Responsibility: Format text to the default output stream.
// Module: runtime_printf
// Confidence: verified
// Evidence: Variadic wrapper around 00425fc4; primary CLI output calls this entry.; Canonical PE
// 0040c9a2 loads fixed FILE pointer 00437126 (stdout), passes format and varargs into 00425fc4.;
// research/ghidra/exports/uharc-unpacked-decomp.c:10780; function index body size 34 bytes.
// [/UHARC function map]

void crt_printf(void)

{
  crt_format_to_stream();
  return;
}

/* 0040c9c0 | FUN_0040c9c0 | verified
 * Format text to an explicitly selected stream.
 */
// [UHARC function map]
// Original: FUN_0040c9c0 @ 0040c9c0
// Responsibility: Format text to an explicitly selected stream.
// Module: runtime_printf
// Confidence: verified
// Evidence: Same formatting backend 00425fc4; CLI calls it for optional log stream output after
// printf.; Canonical PE 0040c9d2 loads caller FILE pointer from stack and passes format/varargs
// into the same backend as printf.; research/ghidra/exports/uharc-unpacked-decomp.c:10789; function
// index body size 33 bytes.
// [/UHARC function map]

void crt_fprintf(void)

{
  crt_format_to_stream();
  return;
}

/* 0042e9be | FUN_0042e9be | verified
 * Determine additional zero padding for a formatted numeric value.
 */
// [UHARC function map]
// Original: FUN_0042e9be @ 0042e9be
// Responsibility: Determine additional zero padding for a formatted numeric value.
// Module: runtime_printf
// Confidence: verified
// Evidence: Checks formatting flags and pad character '0', subtracts component widths from field
// width, increases zero-pad component.; research/ghidra/exports/uharc-unpacked-decomp.c:36926;
// function index body size 67 bytes.
// [/UHARC function map]

void crt_printf_compute_zero_padding(void)

{
  int in_EAX;
  int iVar1;
  
  if (((*(byte *)(in_EAX + 0x1e) & 8) == 0) && (*(char *)(in_EAX + 0x16) == '0')) {
    iVar1 = (((((*(int *)(in_EAX + 4) - *(int *)(in_EAX + 0x20)) - *(int *)(in_EAX + 0x24)) -
              *(int *)(in_EAX + 0x28)) - *(int *)(in_EAX + 0x2c)) - *(int *)(in_EAX + 0x30)) -
            *(int *)(in_EAX + 0x34);
    if (0 < iVar1) {
      *(int *)(in_EAX + 0x24) = *(int *)(in_EAX + 0x24) + iVar1;
    }
  }
  return;
}

/* 0042ea01 | FUN_0042ea01 | verified
 * Shift a string right and insert repeated padding characters.
 */
// [UHARC function map]
// Original: FUN_0042ea01 @ 0042ea01
// Responsibility: Shift a string right and insert repeated padding characters.
// Module: runtime_printf
// Confidence: verified
// Evidence: Finds NUL, moves string backward by param_2, fills prefix with unaff_BL.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36945; function index body size 84 bytes.
// [/UHARC function map]

char * __fastcall crt_prepend_repeated_character(undefined4 param_1,int param_2)

{
  char cVar1;
  char *in_EAX;
  char *pcVar2;
  uint uVar3;
  char *pcVar4;
  char unaff_BL;
  int local_14;
  
  uVar3 = 0xffffffff;
  pcVar2 = in_EAX;
  do {
    if (uVar3 == 0) break;
    uVar3 = uVar3 - 1;
    cVar1 = *pcVar2;
    pcVar2 = pcVar2 + 1;
  } while (cVar1 != '\0');
  pcVar2 = in_EAX + (~uVar3 - 1);
  pcVar4 = pcVar2 + param_2;
  if (0 < param_2) {
    for (; local_14 = param_2, in_EAX <= pcVar2; pcVar2 = pcVar2 + -1) {
      *pcVar4 = *pcVar2;
      pcVar4 = pcVar4 + -1;
    }
    while (0 < local_14) {
      local_14 = local_14 + -1;
      *in_EAX = unaff_BL;
      in_EAX = in_EAX + 1;
    }
  }
  return in_EAX;
}

/* 0042ea55 | FUN_0042ea55 | verified
 * Assemble float sign/digits/padding into the formatting buffer.
 */
// [UHARC function map]
// Original: FUN_0042ea55 @ 0042ea55
// Responsibility: Assemble float sign/digits/padding into the formatting buffer.
// Module: runtime_printf
// Confidence: verified
// Evidence: Calls zero-padding and repeated-prefix helpers, handles left/right padding; overflow
// fills 0x27 characters with '*'.; research/ghidra/exports/uharc-unpacked-decomp.c:36982; function
// index body size 248 bytes.
// [/UHARC function map]

void __fastcall crt_printf_assemble_float_padding(undefined4 param_1,char *param_2)

{
  char cVar1;
  int extraout_ECX;
  int extraout_ECX_00;
  int iVar2;
  int extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int iVar3;
  char *pcVar4;
  
  crt_printf_compute_zero_padding();
  iVar3 = *(int *)(extraout_ECX + 0x30) +
          *(int *)(extraout_ECX + 0x20) + *(int *)(extraout_ECX + 0x24) +
          *(int *)(extraout_ECX + 0x28) + *(int *)(extraout_ECX + 0x2c) +
          *(int *)(extraout_ECX + 0x34);
  if (iVar3 < 0x28) {
    if (*(int *)(extraout_ECX + 0x20) == 0) {
      pcVar4 = param_2 + 1;
      do {
        cVar1 = *pcVar4;
        *param_2 = cVar1;
        if (cVar1 == '\0') break;
        cVar1 = pcVar4[1];
        pcVar4 = pcVar4 + 2;
        param_2[1] = cVar1;
        param_2 = param_2 + 2;
      } while (cVar1 != '\0');
    }
    iVar3 = *(int *)(extraout_ECX + 4) - iVar3;
    *(int *)(extraout_ECX + 4) = iVar3;
    iVar2 = extraout_ECX;
    if (((*(byte *)(extraout_ECX + 0x1e) & 8) == 0) && (*(char *)(extraout_ECX + 0x16) == ' ')) {
      crt_prepend_repeated_character(extraout_ECX,iVar3);
      iVar2 = extraout_ECX_00;
    }
    crt_prepend_repeated_character(iVar2,*(int *)(iVar2 + 0x24));
    crt_prepend_repeated_character(extraout_ECX_01,*(int *)(extraout_ECX_01 + 0x2c));
    pcVar4 = crt_prepend_repeated_character(extraout_ECX_02,*(int *)(extraout_ECX_02 + 0x34));
    if ((*(byte *)(extraout_ECX_03 + 0x1e) & 8) != 0) {
      pcVar4 = crt_prepend_repeated_character(extraout_ECX_03,*(int *)(extraout_ECX_03 + 4));
    }
    *pcVar4 = '\0';
  }
  else {
    crt_memset(extraout_ECX,0x2a);
    param_2[0x27] = '\0';
  }
  return;
}

/* 0042eb4d | FUN_0042eb4d | verified
 * Format a variadic floating-point argument for printf.
 */
// [UHARC function map]
// Original: FUN_0042eb4d @ 0042eb4d
// Responsibility: Format a variadic floating-point argument for printf.
// Module: runtime_printf
// Confidence: verified
// Evidence: Recognizes E/F/G conversion, consumes double argument, converts to extended format,
// formats digits and inserts sign/padding.; research/ghidra/exports/uharc-unpacked-decomp.c:37037;
// function index body size 456 bytes.
// [/UHARC function map]

ulonglong __fastcall crt_printf_format_float(undefined4 param_1,int *param_2)

{
  byte bVar1;
  char *in_EAX;
  uint extraout_ECX;
  uint uVar2;
  undefined4 extraout_ECX_00;
  uint extraout_ECX_01;
  undefined4 *unaff_EBX;
  int iVar3;
  undefined4 *puVar4;
  undefined4 *puVar5;
  undefined2 in_DS;
  undefined4 local_8c [5];
  byte local_78;
  ushort local_6e;
  int local_54 [4];
  undefined4 local_44;
  int local_40;
  undefined4 local_38;
  undefined4 local_34;
  undefined4 local_30;
  undefined4 local_2c;
  uint local_28 [3];
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 *in_stack_ffffffec;
  
  puVar4 = unaff_EBX;
  if (*(char *)((int)unaff_EBX + 0x17) == '\0') {
    crt_memset(0x1a,0);
    puVar5 = local_8c;
    for (uVar2 = extraout_ECX >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar5 = *puVar4;
      puVar4 = puVar4 + 1;
      puVar5 = puVar5 + 1;
    }
    for (uVar2 = extraout_ECX & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined1 *)puVar5 = *(undefined1 *)puVar4;
      puVar4 = (undefined4 *)((int)puVar4 + 1);
      puVar5 = (undefined4 *)((int)puVar5 + 1);
    }
    puVar4 = local_8c;
    local_6e = (ushort)local_78;
    param_1 = 0;
    in_stack_ffffffec = unaff_EBX;
  }
  bVar1 = *(byte *)((int)puVar4 + 0x15);
  local_54[3] = (uint)bVar1;
  iVar3 = puVar4[2];
  if ((bVar1 & 0x5f) == 0x47) {
    if (iVar3 == 0) {
      iVar3 = 1;
    }
    param_1 = 1;
    local_54[2] = 4;
    local_54[1] = 1;
    local_54[3] = bVar1 - 2;
  }
  else if ((bVar1 & 0x5f) == 0x45) {
    local_54[2] = 1;
    local_54[1] = 1;
  }
  else {
    param_1 = 0;
    local_54[2] = 2;
    local_54[1] = 0;
  }
  if ((*(byte *)((int)puVar4 + 0x1e) & 1) != 0) {
    local_54[2] = local_54[2] | 0x10;
  }
  puVar5 = (undefined4 *)*param_2;
  *param_2 = (int)(puVar5 + 2);
  local_1c = *puVar5;
  local_18 = puVar5[1];
  crt_double_to_extended(param_1,local_28);
  if (iVar3 == -1) {
    iVar3 = 6;
  }
  local_44 = 0;
  local_54[0] = iVar3;
  crt_extended_to_decimal_text(extraout_ECX_00,local_54);
  puVar4[10] = local_38;
  puVar4[0xb] = local_34;
  puVar4[0xc] = local_30;
  puVar4[0xd] = local_2c;
  if (local_40 < 0) {
    iVar3 = puVar4[8];
    puVar4[8] = iVar3 + 1;
    in_EAX[iVar3] = '-';
  }
  else if ((*(byte *)((int)puVar4 + 0x1e) & 4) == 0) {
    if ((*(byte *)((int)puVar4 + 0x1e) & 2) != 0) {
      iVar3 = puVar4[8];
      puVar4[8] = iVar3 + 1;
      in_EAX[iVar3] = ' ';
    }
  }
  else {
    iVar3 = puVar4[8];
    puVar4[8] = iVar3 + 1;
    in_EAX[iVar3] = '+';
  }
  if (*(char *)((int)puVar4 + 0x17) == '\0') {
    crt_printf_assemble_float_padding(0x1a,in_EAX);
    local_78 = (undefined1)local_6e;
    puVar4 = local_8c;
    puVar5 = in_stack_ffffffec;
    for (uVar2 = extraout_ECX_01 >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
      *puVar5 = *puVar4;
      puVar4 = puVar4 + 1;
      puVar5 = puVar5 + 1;
    }
    for (uVar2 = extraout_ECX_01 & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined1 *)puVar5 = *(undefined1 *)puVar4;
      puVar4 = (undefined4 *)((int)puVar4 + 1);
      puVar5 = (undefined4 *)((int)puVar5 + 1);
    }
    *(undefined1 *)(in_stack_ffffffec + 5) = 0;
    in_stack_ffffffec[2] = 0;
  }
  else {
    *(undefined1 *)((int)puVar4 + 0x17) = 0;
  }
  return (ulonglong)CONCAT24(in_DS,in_EAX);
}
