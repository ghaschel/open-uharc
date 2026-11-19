/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040d400 | FUN_0040d400 | verified
 * Set the codec I/O-buffer memory limit with a minimum size.
 */
// [UHARC function map]
// Original: FUN_0040d400 @ 0040d400
// Responsibility: Set the codec I/O-buffer memory limit with a minimum size.
// Module: codec_dispatch
// Confidence: verified
// Evidence: Zero becomes 0xffffffff, lower bound DAT_00437378, result stored to DAT_0043737c and
// consumed by 0040d660.; research/ghidra/exports/uharc-unpacked-decomp.c:11746; function index body
// size 36 bytes.
// [/UHARC function map]

void codec_set_io_buffer_limit(void)

{
  uint in_EAX;
  
  if (in_EAX == 0) {
    in_EAX = 0xffffffff;
  }
  if (in_EAX < DAT_00437378) {
    in_EAX = DAT_00437378;
  }
  DAT_0043737c = in_EAX;
  return;
}

/* 0040d440 | FUN_0040d440 | verified
 * Initialize and run the selected decompression method with callbacks.
 */
// [UHARC function map]
// Original: FUN_0040d440 @ 0040d440
// Responsibility: Initialize and run the selected decompression method with callbacks.
// Module: codec_dispatch
// Confidence: verified
// Evidence: Validates methods 0..0x57, switch table DAT_00437320 chooses STORE/RLE/LZ/etc.
// decoders, drains output and releases codec state.;
// research/ghidra/exports/uharc-unpacked-decomp.c:11763; function index body size 250 bytes.
// [/UHARC function map]

int __fastcall codec_decode_dispatch(int param_1,int param_2)

{
  uint in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar1;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_EDX;
  int extraout_EDX_00;
  int iVar2;
  int unaff_EBX;
  
  DAT_00449088 = 0;
  DAT_0044908c = 0;
  DAT_00449080 = 0;
  DAT_00449084 = 0;
  DAT_0043731c = 0;
  if (param_1 == 0) {
    return 0;
  }
  if ((((param_2 == 0) || (unaff_EBX == 0)) || ((int)in_EAX < 0)) || (0x57 < (int)in_EAX)) {
    return 1;
  }
  DAT_00483fc4 = param_1;
  DAT_0043e4b0 = codec_allocate_state_and_io_buffers(param_1,in_EAX);
  if (DAT_0043e4b0 == 0) {
    codec_set_io_callbacks(extraout_ECX,unaff_EBX);
    codec_begin_progress_reporting();
    uVar1 = extraout_ECX_00;
    if (DAT_0043e4b0 == 0) {
      switch((&DAT_00437320)[in_EAX]) {
      case 0:
        codec_copy_stored_stream(extraout_ECX_00,extraout_EDX);
        uVar1 = extraout_ECX_01;
        break;
      case 1:
        rle_decode_stream(extraout_ECX_00,extraout_EDX);
        uVar1 = extraout_ECX_03;
        break;
      case 2:
        lz78_decode_stream();
        uVar1 = extraout_ECX_04;
        break;
      case 3:
        lzp_decode_stream();
        uVar1 = extraout_ECX_05;
        break;
      case 4:
        ppm_decode_stream();
        uVar1 = extraout_ECX_06;
        break;
      case 5:
        alz_decode_stream();
        uVar1 = extraout_ECX_07;
      }
    }
    iVar2 = DAT_0043e4b0;
    if ((((DAT_0043e4b0 == 3) || (DAT_0043e4b0 == 6)) || (DAT_0043e4b0 == 0)) && (DAT_00483fcc != 0)
       ) {
      codec_flush_output(uVar1,DAT_0043e4b0);
      uVar1 = extraout_ECX_02;
      iVar2 = extraout_EDX_00;
    }
    if (DAT_0043e4b0 == 0) {
      codec_finish_progress_reporting(uVar1,iVar2);
    }
  }
  codec_release_state_and_io_buffers();
  return DAT_0043e4b0;
}

/* 0040d560 | FUN_0040d560 | verified
 * Initialize and run the selected compression method with callbacks.
 */
// [UHARC function map]
// Original: FUN_0040d560 @ 0040d560
// Responsibility: Initialize and run the selected compression method with callbacks.
// Module: codec_dispatch
// Confidence: verified
// Evidence: Parallel to 0040d440 but dispatches 00427410/00428110/004299c0/00421ab0/004133c0
// encoders.; research/ghidra/exports/uharc-unpacked-decomp.c:11843; function index body size 240
// bytes.
// [/UHARC function map]

int __fastcall codec_encode_dispatch(int param_1,int param_2)

{
  uint in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 uVar1;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  undefined4 extraout_ECX_07;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 uVar2;
  undefined4 extraout_EDX_02;
  undefined4 extraout_EDX_03;
  undefined4 extraout_EDX_04;
  undefined4 extraout_EDX_05;
  undefined4 extraout_EDX_06;
  int unaff_EBX;
  
  DAT_00449088 = 0;
  DAT_0044908c = 0;
  DAT_00449080 = 0;
  DAT_00449084 = 0;
  if (param_1 == 0) {
    return 0;
  }
  if ((((param_2 == 0) || (unaff_EBX == 0)) || ((int)in_EAX < 0)) || (0x57 < (int)in_EAX)) {
    return 1;
  }
  DAT_00483fc4 = param_1;
  DAT_0043e4b0 = codec_allocate_state_and_io_buffers(param_1,in_EAX);
  if (DAT_0043e4b0 == 0) {
    codec_set_io_callbacks(extraout_ECX,unaff_EBX);
    codec_begin_progress_reporting();
    uVar1 = extraout_ECX_00;
    uVar2 = extraout_EDX;
    if (DAT_0043e4b0 == 0) {
      switch((&DAT_00437320)[in_EAX]) {
      case 0:
        codec_copy_stored_stream(extraout_ECX_00,extraout_EDX);
        uVar1 = extraout_ECX_01;
        uVar2 = extraout_EDX_00;
        break;
      case 1:
        rle_encode_stream(extraout_ECX_00,extraout_EDX);
        uVar1 = extraout_ECX_03;
        uVar2 = extraout_EDX_02;
        break;
      case 2:
        lz78_encode_stream();
        uVar1 = extraout_ECX_04;
        uVar2 = extraout_EDX_03;
        break;
      case 3:
        lzp_encode_stream();
        uVar1 = extraout_ECX_05;
        uVar2 = extraout_EDX_04;
        break;
      case 4:
        ppm_encode_stream();
        uVar1 = extraout_ECX_06;
        uVar2 = extraout_EDX_05;
        break;
      case 5:
        alz_encode_stream();
        uVar1 = extraout_ECX_07;
        uVar2 = extraout_EDX_06;
      }
    }
    if ((DAT_0043e4b0 == 0) && (DAT_00483fcc != 0)) {
      codec_flush_output(uVar1,uVar2);
      uVar1 = extraout_ECX_02;
      uVar2 = extraout_EDX_01;
    }
    if (DAT_0043e4b0 == 0) {
      codec_finish_progress_reporting(uVar1,uVar2);
    }
  }
  codec_release_state_and_io_buffers();
  return DAT_0043e4b0;
}

/* 0040d660 | FUN_0040d660 | verified
 * Allocate method state and partition the shared input/output buffer according to available memory.
 */
// [UHARC function map]
// Original: FUN_0040d660 @ 0040d660
// Responsibility: Allocate method state and partition the shared input/output buffer according to
// available memory.
// Module: codec_dispatch
// Confidence: verified
// Evidence: Method initialization switch, memory accounting DAT_00449088, retry allocation at 15/16
// sizes and set DAT_0043e4b8/0043e4bc.; research/ghidra/exports/uharc-unpacked-decomp.c:11933;
// function index body size 602 bytes.
// [/UHARC function map]

int __fastcall codec_allocate_state_and_io_buffers(undefined4 param_1,uint param_2)

{
  char in_AL;
  undefined4 extraout_ECX;
  int iVar1;
  uint uVar2;
  undefined8 uVar3;
  
  crt_query_memory_status(DAT_0044908c,param_2);
  iVar1 = 0;
  uVar2 = DAT_00489218 - 5500000;
  DAT_00449088 = 0;
  switch((&DAT_00437320)[param_2]) {
  case 2:
    uVar3 = lz78_initialize(extraout_ECX,param_2);
    iVar1 = (int)uVar3;
    break;
  case 3:
    uVar3 = lzp_initialize(extraout_ECX,param_2);
    iVar1 = (int)uVar3;
    break;
  case 4:
    uVar3 = ppm_initialize(extraout_ECX,param_2);
    iVar1 = (int)uVar3;
    break;
  case 5:
    iVar1 = alz_initialize(extraout_ECX,param_2);
  }
  if (iVar1 == 0) {
    if ((DAT_00437318 == '\0') || (DAT_00449088 + DAT_00437378 < uVar2)) {
      uVar2 = uVar2 - DAT_00449088;
      if ((int)uVar2 < 0) {
        uVar2 = 0;
      }
      if (param_2 == 0) {
        DAT_0044908c = DAT_00483fc4 + 0x405;
      }
      else {
        DAT_0044908c = DAT_00483fc4 * 2 + 0x40a;
      }
      if (uVar2 < DAT_0044908c) {
        DAT_0044908c = uVar2;
      }
      if (DAT_0043737c < DAT_0044908c) {
        DAT_0044908c = DAT_0043737c;
      }
      if (DAT_0044908c < DAT_00437378) {
        DAT_0044908c = DAT_00437378;
      }
      for (; DAT_00437378 <= DAT_0044908c; DAT_0044908c = DAT_0044908c * 0xf >> 4) {
        DAT_0044908c = DAT_0044908c & 0xfffffc00;
        if (DAT_0044908c < DAT_00437378) {
          DAT_0044908c = DAT_00437378;
        }
        uVar3 = crt_malloc(DAT_0044908c,DAT_00437378);
        DAT_0043e4b8 = (int)uVar3;
        if (DAT_0043e4b8 != 0) break;
      }
      if (DAT_0043e4b8 != 0) {
        if (param_2 == 0) {
          DAT_00483fc0 = DAT_0044908c - 5;
          DAT_0043e4bc = DAT_0043e4b8;
          DAT_00483fd0 = DAT_00483fc0;
        }
        else {
          DAT_00483fc0 = DAT_0044908c >> 2;
          uVar2 = DAT_00483fc4 + 5;
          DAT_00483fd0 = DAT_0044908c - DAT_00483fc0;
          if (uVar2 < DAT_0044908c - DAT_00483fc0) {
            DAT_00483fc0 = DAT_0044908c - uVar2;
            DAT_00483fd0 = uVar2;
          }
          uVar2 = DAT_00483fd0;
          if (in_AL == '\0') {
            DAT_00483fd0 = DAT_00483fc0;
            DAT_00483fc0 = uVar2;
          }
          DAT_0043e4bc = DAT_0043e4b8 + DAT_00483fd0;
          DAT_00483fd0 = DAT_00483fd0 - 5;
          DAT_00483fc0 = DAT_00483fc0 - 5;
        }
        DAT_00483fdc = DAT_00483fd0;
        DAT_00483fc8 = DAT_00483fd0;
        DAT_00483fcc = 0;
        DAT_00483fd4 = 0;
        DAT_00483fd8 = 0;
        DAT_00483fe3 = 0;
        DAT_00483fe1 = 0;
        DAT_00483fe2 = 0;
        DAT_00483fe0 = 0;
        return 0;
      }
    }
    iVar1 = 2;
  }
  return iVar1;
}

/* 0040d8d0 | FUN_0040d8d0 | verified
 * Free shared codec buffers and method-specific allocations.
 */
// [UHARC function map]
// Original: FUN_0040d8d0 @ 0040d8d0
// Responsibility: Free shared codec buffers and method-specific allocations.
// Module: codec_dispatch
// Confidence: verified
// Evidence: Frees DAT_0043e4b8, switches method family to release routines and resets
// DAT_0043731c.; research/ghidra/exports/uharc-unpacked-decomp.c:12034; function index body size
// 137 bytes.
// [/UHARC function map]

void codec_release_state_and_io_buffers(void)

{
  int extraout_EDX;
  
  crt_free();
  DAT_0043e4b8 = 0;
  DAT_0043e4bc = 0;
  switch((&DAT_00437320)[extraout_EDX]) {
  case 2:
    lz78_release(0,extraout_EDX);
    break;
  case 3:
    lzp_release();
    DAT_0043731c = 0;
    return;
  case 4:
    ppm_release();
    DAT_0043731c = 0;
    return;
  case 5:
    alz_release();
    DAT_0043731c = 0;
    return;
  }
  DAT_0043731c = 0;
  return;
}

/* 0040e840 | FUN_0040e840 | verified
 * Translate codec status values to diagnostic strings.
 */
// [UHARC function map]
// Original: FUN_0040e840 @ 0040e840
// Responsibility: Translate codec status values to diagnostic strings.
// Module: codec_dispatch
// Confidence: verified
// Evidence: Returns Get data error, Put data error, Break signaled, formats Internal error %lu and
// uses 0042b8c0 fallback.; research/ghidra/exports/uharc-unpacked-decomp.c:13216; function index
// body size 127 bytes.
// [/UHARC function map]

undefined8 __fastcall codec_error_string(undefined4 param_1,undefined4 param_2)

{
  int in_EAX;
  char *pcVar1;
  undefined4 extraout_EDX;
  
  if (in_EAX == 5) {
    crt_sprintf(DAT_0043e4b4,&DAT_00449090,(byte *)s_Internal_error___lu_004359a0);
    switch(extraout_EDX) {
    case 0:
      goto switchD_0040e84e_caseD_0;
    case 1:
      goto switchD_0040e84e_caseD_1;
    case 2:
      goto switchD_0040e84e_caseD_2;
    case 3:
      goto switchD_0040e84e_caseD_3;
    case 4:
      goto switchD_0040e84e_caseD_4;
    case 5:
      goto switchD_0040e84e_caseD_5;
    case 6:
      goto switchD_0040e84e_caseD_6;
    default:
      goto switchD_0040e84e_default;
    }
  }
  switch(in_EAX) {
  case 0:
switchD_0040e84e_caseD_0:
    break;
  case 1:
switchD_0040e84e_caseD_1:
    break;
  case 2:
switchD_0040e84e_caseD_2:
    break;
  case 3:
switchD_0040e84e_caseD_3:
    return CONCAT44(param_2,s_Get_data_error_004359b4);
  case 4:
switchD_0040e84e_caseD_4:
    return CONCAT44(param_2,s_Put_data_error_004359c4);
  case 5:
switchD_0040e84e_caseD_5:
    return CONCAT44(param_2,&DAT_00449090);
  case 6:
switchD_0040e84e_caseD_6:
    return CONCAT44(param_2,s_Break_signaled_004359d4);
  default:
switchD_0040e84e_default:
    pcVar1 = crt_error_string();
    return CONCAT44(param_2,pcVar1);
  }
  pcVar1 = crt_error_string();
  return CONCAT44(param_2,pcVar1);
}

/* 0042c120 | FUN_0042c120 | verified
 * Expand a delta-encoded 16-bit lookup table once.
 */
// [UHARC function map]
// Original: FUN_0042c120 @ 0042c120
// Responsibility: Expand a delta-encoded 16-bit lookup table once.
// Module: codec_dispatch
// Confidence: verified
// Evidence: Adds preceding entry cumulatively across DAT_0043f154 indices 1..0x3fff and clears
// one-time flag DAT_00447154; ALZ initializer calls it.;
// research/ghidra/exports/uharc-unpacked-decomp.c:34766; function index body size 67 bytes.
// [/UHARC function map]

void codec_expand_cumulative_lookup_table(void)

{
  ushort uVar1;
  uint uVar2;
  
  if (DAT_00447154 != '\0') {
    uVar1 = 1;
    do {
      uVar2 = (uint)uVar1;
      uVar1 = uVar1 + 1;
      (&DAT_0043f154)[uVar2] = (&DAT_0043f154)[uVar2] + *(short *)(uVar2 * 2 + 0x43f152);
    } while (uVar1 < 0x4000);
    DAT_00447154 = '\0';
  }
  return;
}
