/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 0040ccad | FUN_0040ccad | verified
 * Convert an unsigned 32-bit integer to IEEE binary64.
 */
// [UHARC function map]
// Original: FUN_0040ccad @ 0040ccad
// Responsibility: Convert an unsigned 32-bit integer to IEEE binary64.
// Module: runtime_math
// Confidence: verified
// Evidence: Finds highest set bit and builds exponent +0x3ff and 52-bit fraction.;
// research/ghidra/exports/uharc-unpacked-decomp.c:11092; function index body size 51 bytes.
// [/UHARC function map]

undefined8 crt_uint32_to_double(void)

{
  uint uVar1;
  uint in_EAX;
  uint uVar2;
  
  if (in_EAX == 0) {
    return 0;
  }
  uVar1 = 0x1f;
  if (in_EAX != 0) {
    for (; in_EAX >> uVar1 == 0; uVar1 = uVar1 - 1) {
    }
  }
  uVar2 = in_EAX << (0x1fU - (char)uVar1 & 0x1f);
  return CONCAT44((uVar2 & 0x7fffffff) >> 0xb | ((uVar1 & 0xff) + 0x3ff) * 0x100000,uVar2 << 0x15);
}

/* 0040cce6 | FUN_0040cce6 | verified
 * Add IEEE binary64 values using hardware or software arithmetic.
 */
// [UHARC function map]
// Original: FUN_0040cce6 @ 0040cce6
// Responsibility: Add IEEE binary64 values using hardware or software arithmetic.
// Module: runtime_math
// Confidence: verified
// Evidence: Hardware path explicitly adds doubles; fallback aligns exponents, adds significands and
// rounds.; research/ghidra/exports/uharc-unpacked-decomp.c:11113; function index body size 439
// bytes.
// [/UHARC function map]

double __fastcall crt_double_add(uint param_1,uint param_2)

{
  uint in_EAX;
  byte bVar1;
  short sVar2;
  ushort uVar3;
  short sVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint unaff_EBX;
  undefined2 uVar10;
  uint uVar11;
  uint uVar12;
  ushort uVar13;
  uint uVar14;
  bool bVar15;
  double dVar16;
  
  if (unaff_EBX == 0) {
    if (param_1 * 2 == 0) goto LAB_0040ccfc;
    param_1 = (uint)(CONCAT14(CARRY4(param_1,param_1),param_1 * 2) >> 1);
  }
  if (in_EAX == 0) {
    if (param_2 * 2 == 0) {
      in_EAX = unaff_EBX;
      param_2 = param_1;
LAB_0040ccfc:
      return (double)CONCAT44(param_2,in_EAX);
    }
    param_2 = (uint)(CONCAT14(CARRY4(param_2,param_2),param_2 * 2) >> 1);
  }
  if (DAT_0043e3a9 != '\0') {
    dVar16 = (double)CONCAT44(param_2,in_EAX) + (double)CONCAT44(param_1,unaff_EBX);
    if ((int)((ulonglong)dVar16 >> 0x20) == -0x80000000) {
      dVar16 = 0.0;
    }
    return dVar16;
  }
  sVar4 = (short)(param_2 >> 0x10);
  uVar5 = (int)param_1 >> 0x14 & 0x800007ff;
  sVar2 = (short)(uVar5 >> 0x10) + (sVar4 >> 0xf & 0x8000U);
  uVar13 = sVar4 >> 4 & 0x7ff;
  uVar3 = (ushort)((int)param_1 >> 0x14) & 0x7ff;
  uVar7 = param_2 & 0xfffff;
  uVar11 = param_1 & 0xfffff;
  if (uVar13 != 0) {
    uVar7 = uVar7 | 0x100000;
  }
  if (uVar3 != 0) {
    uVar11 = uVar11 | 0x100000;
  }
  uVar14 = in_EAX * 2;
  uVar8 = uVar7 * 2 + (uint)CARRY4(in_EAX,in_EAX);
  uVar7 = unaff_EBX * 2;
  uVar12 = uVar11 * 2 + (uint)CARRY4(unaff_EBX,unaff_EBX);
  sVar4 = uVar3 - uVar13;
  iVar6 = CONCAT22(sVar2,sVar4);
  uVar11 = uVar14;
  uVar9 = uVar8;
  if (sVar4 != 0) {
    if (uVar3 < uVar13) {
      iVar6 = CONCAT22(sVar2,-sVar4);
      uVar11 = uVar7;
      uVar9 = uVar12;
      uVar7 = uVar14;
      uVar5 = (int)param_2 >> 0x14 & 0x800007ff;
      uVar12 = uVar8;
    }
    if (0x36 < (ushort)iVar6) {
      return (double)CONCAT44((uint)(CONCAT14(CARRY4(uVar5,uVar5),uVar12) >> 1) & 0x800fffff |
                              uVar5 << 0x14,(int)(CONCAT14((uVar12 & 1) != 0,uVar7) >> 1));
    }
  }
  if (iVar6 < 0) {
    bVar15 = uVar7 != 0;
    uVar7 = -uVar7;
    uVar12 = -(uint)bVar15 - uVar12;
    uVar5 = uVar5 ^ 0x80000000;
  }
  uVar14 = 0;
  bVar1 = (byte)iVar6;
  if (bVar1 != 0) {
    uVar8 = uVar9;
    if (0x1f < bVar1) {
      uVar14 = (uint)(uVar11 != 0);
      uVar8 = 0;
      uVar11 = uVar9;
    }
    uVar14 = uVar14 | 0U >> (bVar1 & 0x1f) | uVar11 << 0x20 - (bVar1 & 0x1f);
    uVar11 = uVar11 >> (bVar1 & 0x1f) | uVar8 << 0x20 - (bVar1 & 0x1f);
    uVar9 = uVar8 >> (bVar1 & 0x1f) | 0 << 0x20 - (bVar1 & 0x1f);
  }
  uVar8 = uVar11 + uVar7;
  uVar7 = uVar9 + uVar12 + (uint)CARRY4(uVar11,uVar7);
  if ((int)uVar7 < 0) {
    if (0x34 < bVar1) {
      uVar11 = (uint)((uVar14 & 0x7fffffff) != 0);
      bVar15 = CARRY4(uVar8,uVar11);
      uVar8 = uVar8 + uVar11;
      uVar7 = uVar7 + bVar15;
    }
    bVar15 = uVar8 != 0;
    uVar8 = -uVar8;
    uVar7 = -(uint)bVar15 - uVar7;
    uVar5 = uVar5 ^ 0x80000000;
  }
  if (uVar8 != 0 || uVar7 != 0) {
    if ((short)uVar5 == 0) {
LAB_0040ce89:
      return (double)CONCAT44((int)(CONCAT14(CARRY4(uVar5,uVar5),uVar7) >> 1),
                              (int)(CONCAT14((uVar7 & 1) != 0,uVar8) >> 1));
    }
    while( true ) {
      uVar10 = (undefined2)(uVar5 >> 0x10);
      if ((uVar7 & 0x7fe00000) != 0) break;
      sVar4 = (short)uVar5 + -1;
      uVar5 = CONCAT22(uVar10,sVar4);
      if (sVar4 == 0) goto LAB_0040ce89;
      bVar15 = CARRY4(uVar8,uVar8);
      uVar8 = uVar8 * 2;
      uVar7 = uVar7 * 2 + (uint)bVar15;
    }
    uVar11 = uVar8;
    if ((uVar7 & 0x400000) != 0) {
      uVar11 = uVar7 & 1;
      uVar7 = uVar7 >> 1;
      uVar11 = (uint)(CONCAT14(uVar11 != 0,uVar8) >> 1);
      uVar14 = uVar14 + ((uVar8 & 1) != 0);
      sVar4 = (short)uVar5 + 1;
      uVar5 = CONCAT22(uVar10,sVar4);
      if (sVar4 == 0x7ff) goto LAB_0040ce93;
    }
    uVar9 = uVar7 & 1;
    uVar7 = uVar7 >> 1;
    uVar8 = (uint)(CONCAT14(uVar9 != 0,uVar11) >> 1);
    if ((uVar11 & 1) != 0) {
      uVar11 = (uint)(uVar14 != 0 || (uVar11 & 2) != 0);
      bVar15 = CARRY4(uVar8,uVar11);
      uVar8 = uVar8 + uVar11;
      uVar7 = uVar7 + bVar15;
      if ((uVar7 & 0x200000) != 0) {
        uVar11 = uVar7 & 1;
        uVar7 = uVar7 >> 1;
        uVar8 = (uint)(CONCAT14(uVar11 != 0,uVar8) >> 1);
        sVar4 = (short)uVar5 + 1;
        uVar5 = CONCAT22((short)(uVar5 >> 0x10),sVar4);
        if (sVar4 == 0x7ff) {
LAB_0040ce93:
          dVar16 = (double)crt_math_error_infinity_result(iVar6,uVar7);
          return dVar16;
        }
      }
    }
    uVar7 = uVar7 & 0xfffff | (uint)(CONCAT14(CARRY4(uVar5,uVar5),uVar5 << 0x15) >> 1);
  }
  return (double)CONCAT44(uVar7,uVar8);
}

/* 0040ce9d | FUN_0040ce9d | verified
 * Multiply IEEE binary64 values using hardware or software arithmetic.
 */
// [UHARC function map]
// Original: FUN_0040ce9d @ 0040ce9d
// Responsibility: Multiply IEEE binary64 values using hardware or software arithmetic.
// Module: runtime_math
// Confidence: verified
// Evidence: Hardware path explicitly multiplies doubles; fallback combines exponents and multiword
// products.; research/ghidra/exports/uharc-unpacked-decomp.c:11277; function index body size 413
// bytes.
// [/UHARC function map]

double __fastcall crt_double_multiply(uint param_1,uint param_2)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  byte bVar4;
  byte bVar5;
  ulonglong uVar6;
  longlong lVar7;
  ulonglong uVar8;
  uint in_EAX;
  ushort uVar9;
  uint uVar10;
  undefined2 uVar11;
  uint uVar12;
  uint uVar13;
  uint uVar14;
  uint unaff_EBX;
  uint uVar15;
  uint uVar16;
  short sVar17;
  uint uVar18;
  uint uVar19;
  bool bVar20;
  double dVar21;
  
  if (in_EAX == 0) {
    if (param_2 * 2 == 0) {
      return 0.0;
    }
    param_2 = (uint)(CONCAT14(CARRY4(param_2,param_2),param_2 * 2) >> 1);
  }
  if (unaff_EBX == 0) {
    if (param_1 * 2 == 0) {
      return 0.0;
    }
    param_1 = (uint)(CONCAT14(CARRY4(param_1,param_1),param_1 * 2) >> 1);
  }
  if (DAT_0043e3a9 != '\0') {
    dVar21 = (double)CONCAT44(param_2,in_EAX) * (double)CONCAT44(param_1,unaff_EBX);
    if ((int)((ulonglong)dVar21 >> 0x20) == -0x80000000) {
      dVar21 = 0.0;
    }
    return dVar21;
  }
  uVar18 = (int)param_2 >> 0x14 & 0x800007ff;
  uVar9 = ((ushort)((int)param_1 >> 0x1f) & 0x8000) + (short)(uVar18 >> 0x10);
  sVar17 = (short)uVar18;
  uVar18 = (int)param_1 >> 0x14 & 0x7ff;
  uVar10 = (uint)uVar9 << 0x10 | uVar18;
  uVar12 = param_2 & 0xfffff;
  uVar15 = param_1 & 0xfffff;
  if (sVar17 == 0) {
    sVar17 = 1;
    do {
      sVar17 = sVar17 + -1;
      bVar20 = CARRY4(in_EAX,in_EAX);
      in_EAX = in_EAX * 2;
      uVar12 = uVar12 * 2 + (uint)bVar20;
    } while ((uVar12 & 0x100000) == 0);
  }
  if ((short)uVar18 == 0) {
    uVar10 = CONCAT22(uVar9,1);
    do {
      uVar10 = CONCAT22((short)(uVar10 >> 0x10),(short)uVar10 + -1);
      bVar20 = CARRY4(unaff_EBX,unaff_EBX);
      unaff_EBX = unaff_EBX * 2;
      uVar15 = uVar15 * 2 + (uint)bVar20;
    } while ((uVar15 & 0x100000) == 0);
  }
  uVar9 = ((short)uVar10 + sVar17) - 0x3ff;
  uVar18 = CONCAT22((short)(uVar10 >> 0x10),uVar9);
  if ((-1 < (short)uVar9) && (0x7fe < uVar9)) {
    dVar21 = (double)crt_math_error_infinity_result(uVar18,uVar12 | 0x100000);
    return dVar21;
  }
  if ((short)uVar9 < -0x35) {
    dVar21 = (double)crt_math_zero_result();
    return dVar21;
  }
  uVar13 = (uVar12 | 0x100000) << 0xb | in_EAX >> 0x15;
  uVar16 = (uVar15 | 0x100000) << 0xb | unaff_EBX >> 0x15;
  lVar1 = (ulonglong)(in_EAX << 0xb) * (ulonglong)(unaff_EBX << 0xb);
  uVar15 = (uint)((ulonglong)lVar1 >> 0x20);
  lVar2 = (ulonglong)uVar16 * (ulonglong)(in_EAX << 0xb);
  lVar7 = lVar2 + (ulonglong)uVar15;
  uVar19 = (uint)((ulonglong)lVar7 >> 0x20);
  lVar3 = (ulonglong)(unaff_EBX << 0xb) * (ulonglong)uVar13;
  uVar14 = (uint)((ulonglong)lVar3 >> 0x20);
  uVar10 = (uint)CARRY4((uint)lVar7,(uint)lVar3);
  uVar12 = uVar19 + uVar14;
  uVar6 = (ulonglong)uVar13 * (ulonglong)uVar16 +
          CONCAT44((uint)CARRY4((uint)((ulonglong)lVar2 >> 0x20),(uint)CARRY4(uVar15,(uint)lVar2)) +
                   (uint)(CARRY4(uVar19,uVar14) || CARRY4(uVar12,uVar10)),uVar12 + uVar10);
  uVar10 = (int)uVar6 << 0x16;
  uVar6 = uVar6 >> 10;
  do {
    uVar11 = (undefined2)(uVar18 >> 0x10);
    if ((uVar6 & 0x20000000000000) == 0) {
      if (CARRY4(uVar10,uVar10)) {
        bVar20 = true;
        if (((uVar10 & 0x7fffffff) == 0) && (bVar20 = (int)lVar1 != 0, !bVar20)) {
          bVar20 = (uVar6 & 1) != 0;
        }
        uVar8 = uVar6 + (uint)bVar20;
        uVar6 = uVar6 + (uint)bVar20;
        if ((uVar8 & 0x20000000000000) != 0) {
          uVar12 = (uint)(uVar8 >> 0x21);
          uVar6 = CONCAT44(uVar12,(int)(CONCAT14((uVar8 & 0x100000000) != 0,(int)uVar8) >> 1));
          sVar17 = (short)uVar18 + 1;
          uVar18 = CONCAT22(uVar11,sVar17);
          if (sVar17 == 0x7ff) break;
        }
      }
      uVar10 = (uint)(uVar6 >> 0x20);
      sVar17 = (short)uVar18;
      if (sVar17 < 1) {
        if (sVar17 == 0) {
          uVar18 = CONCAT31((int3)(uVar18 >> 8),1);
        }
        else {
          uVar18 = CONCAT22((short)(uVar18 >> 0x10),-1 - sVar17);
        }
        bVar4 = (byte)uVar18 & 0x1f;
        bVar5 = (byte)uVar18 & 0x1f;
        uVar6 = CONCAT44(uVar10 >> bVar5 | 0 << 0x20 - bVar5,
                         (uint)uVar6 >> bVar4 | uVar10 << 0x20 - bVar4);
        uVar18 = uVar18 & 0xffff0000;
      }
      return (double)CONCAT44((uint)(uVar6 >> 0x20) & 0xfffff |
                              (uint)(CONCAT14(CARRY4(uVar18,uVar18),uVar18 << 0x15) >> 1),(int)uVar6
                             );
    }
    uVar12 = (uint)(uVar6 >> 0x21);
    uVar10 = (uint)(CONCAT14((uVar6 & 1) != 0,uVar10) >> 1);
    sVar17 = (short)uVar18 + 1;
    uVar18 = CONCAT22(uVar11,sVar17);
    uVar6 = CONCAT44(uVar12,(int)(CONCAT14((uVar6 & 0x100000000) != 0,(int)uVar6) >> 1));
  } while (sVar17 != 0x7ff);
  dVar21 = (double)crt_math_error_infinity_result(uVar18,uVar12);
  return dVar21;
}

/* 0040ec2e | FUN_0040ec2e | verified
 * Convert an IEEE binary32 value in EAX to binary64 in EDX:EAX.
 */
// [UHARC function map]
// Original: FUN_0040ec2e @ 0040ec2e
// Responsibility: Convert an IEEE binary32 value in EAX to binary64 in EDX:EAX.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE 0040ec2e..0040ec83 expands sign/exponent/mantissa, handles infinity
// 0x7f800000 -> 0x7ff00000 and adds exponent-bias adjustment 0x38000000 after shifting.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13522; function index body size 86 bytes.
// [/UHARC function map]

void crt_float_to_double(void)

{
  uint uVar1;
  uint in_EAX;
  uint uVar2;
  
  uVar2 = in_EAX & 0x7fffffff;
  if ((uVar2 != 0) && (uVar2 != 0x7f800000)) {
    uVar1 = in_EAX & 0x7f800000;
    while (uVar1 == 0) {
      uVar2 = uVar2 * 2;
      uVar1 = uVar2 & 0x800000;
    }
  }
  return;
}

/* 0040ec84 | FUN_0040ec84 | verified
 * Convert unsigned 32-bit integer to IEEE binary32.
 */
// [UHARC function map]
// Original: FUN_0040ec84 @ 0040ec84
// Responsibility: Convert unsigned 32-bit integer to IEEE binary32.
// Module: runtime_math
// Confidence: verified
// Evidence: Highest-set-bit scan, exponent +0x7f and 23-bit mantissa construction.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13542; function index body size 43 bytes.
// [/UHARC function map]

uint crt_uint32_to_float(void)

{
  int iVar1;
  uint in_EAX;
  uint uVar2;
  sbyte sVar3;
  
  uVar2 = 0;
  if (in_EAX != 0) {
    iVar1 = 0x1f;
    if (in_EAX != 0) {
      for (; in_EAX >> iVar1 == 0; iVar1 = iVar1 + -1) {
      }
    }
    uVar2 = CONCAT11((char)iVar1,'\x17' - (char)iVar1) & 0xffffff1f;
    sVar3 = (sbyte)uVar2;
    uVar2 = (in_EAX << sVar3 | in_EAX >> 0x20 - sVar3) & 0x7fffff |
            (uint)(byte)((char)(uVar2 >> 8) + 0x7f) << 0x17;
  }
  return uVar2;
}

/* 0040ecaf | FUN_0040ecaf | probable
 * Convert signed 32-bit integer to IEEE binary32.
 */
// [UHARC function map]
// Original: FUN_0040ecaf @ 0040ecaf
// Responsibility: Convert signed 32-bit integer to IEEE binary32.
// Module: runtime_math
// Confidence: probable
// Evidence: Negative branch invokes 0040ec84 then ORs sign bit 0x80000000; register negation is
// omitted by decompiler.; research/ghidra/exports/uharc-unpacked-decomp.c:13567; function index
// body size 17 bytes.
// [/UHARC function map]

uint crt_int32_to_float(void)

{
  int iVar1;
  uint in_EAX;
  uint uVar2;
  sbyte sVar3;
  
  if ((int)in_EAX < 0) {
    uVar2 = crt_uint32_to_float();
    return uVar2 | 0x80000000;
  }
  uVar2 = 0;
  if (in_EAX != 0) {
    iVar1 = 0x1f;
    if (in_EAX != 0) {
      for (; in_EAX >> iVar1 == 0; iVar1 = iVar1 + -1) {
      }
    }
    uVar2 = CONCAT11((char)iVar1,'\x17' - (char)iVar1) & 0xffffff1f;
    sVar3 = (sbyte)uVar2;
    uVar2 = (in_EAX << sVar3 | in_EAX >> 0x20 - sVar3) & 0x7fffff |
            (uint)(byte)((char)(uVar2 >> 8) + 0x7f) << 0x17;
  }
  return uVar2;
}

/* 0040ece6 | FUN_0040ece6 | verified
 * Store an x87 result as binary32, canonicalize negative zero, and return through the shared arithmetic frame.
 */
// [UHARC function map]
// Original: FUN_0040ece6 @ 0040ece6
// Responsibility: Store an x87 result as binary32, canonicalize negative zero, and return through
// the shared arithmetic frame.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE FSTP dword [EBP-4], restores ESP/EAX, compares result with 0x80000000 and
// zeroes it, then pops EBP and returns; 0040edac and 0040ee3b jump here.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13596; function index body size 19 bytes.
// [/UHARC function map]

int __cdecl crt_x87_float_result_epilogue(int param_1)

{
  int unaff_EBP;
  float10 in_ST0;
  
  *(float *)(unaff_EBP + -4) = (float)in_ST0;
  if (param_1 == -0x80000000) {
    param_1 = 0;
  }
  return param_1;
}

/* 0040ed9b | FUN_0040ed9b | verified
 * Multiply binary32 operands through the selected software or x87 backend.
 */
// [UHARC function map]
// Original: FUN_0040ed9b @ 0040ed9b
// Responsibility: Multiply binary32 operands through the selected software or x87 backend.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE checks EAX/EDX zero operands then jumps via 004373b4. Initializer 0040eeea
// selects 0040edac, whose 0040edb4 instruction is FMUL dword [EBP-8], or software multiply
// 0040edbc.; research/ghidra/exports/uharc-unpacked-decomp.c:13611; function index body size 17
// bytes.
// [/UHARC function map]

undefined4 __fastcall crt_float_multiply(undefined4 param_1,int param_2)

{
  int in_EAX;
  undefined4 uVar1;
  
  if ((in_EAX == 0) || (param_2 == 0)) {
    return 0;
  }
                    // WARNING: Could not recover jumptable at 0x0040eda3. Too many branches
                    // WARNING: Treating indirect jump as call
  uVar1 = (*(code *)PTR_LAB_004373b4)();
  return uVar1;
}

/* 0040edac | FUN_0040edac | verified
 * Multiply two register-passed binary32 values using x87.
 */
// [UHARC function map]
// Original: FUN_0040edac @ 0040edac
// Responsibility: Multiply two register-passed binary32 values using x87.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE stores EAX/EDX on stack, FLD dword [EBP-4], FMUL dword [EBP-8] at
// 0040edb4, then jumps to shared result epilogue 0040ece6.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13628; function index body size 16 bytes.
// [/UHARC function map]

void crt_float_multiply_x87(void)

{
  int in_EAX;
  
  crt_x87_float_result_epilogue(in_EAX);
  return;
}

/* 0040ee22 | thunk_FUN_0040eedf | verified
 * Dispatch binary32 division through the selected floating-point backend.
 */
// [UHARC function map]
// Original: thunk_FUN_0040eedf @ 0040ee22
// Responsibility: Dispatch binary32 division through the selected floating-point backend.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE jumps through 004373b8; 0040eeea selects hardware FDIV backend 0040ee3b,
// Pentium-workaround backend 0040ee28, or software division 0040ee4b.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13639; function index body size 6 bytes.
// [/UHARC function map]

void crt_float_divide_dispatch(void)

{
                    // WARNING: Could not recover jumptable at 0x0040ee22. Too many branches
                    // WARNING: Treating indirect jump as call
  (*(code *)PTR_crt_float_divide_lazy_initialize_004373b8)();
  return;
}

/* 0040eedf | FUN_0040eedf | verified
 * Initialize the floating-point division backend and dispatch the first operation.
 */
// [UHARC function map]
// Original: FUN_0040eedf @ 0040eedf
// Responsibility: Initialize the floating-point division backend and dispatch the first operation.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE calls 0040eeea and jumps through 004373b8; selected hardware body executes
// FDIV dword [EBP-8] at 0040ee43.; research/ghidra/exports/uharc-unpacked-decomp.c:13650; function
// index body size 11 bytes.
// [/UHARC function map]

void crt_float_divide_lazy_initialize(void)

{
  crt_initialize_float_dispatch();
                    // WARNING: Could not recover jumptable at 0x0040eee4. Too many branches
                    // WARNING: Treating indirect jump as call
  (*(code *)PTR_crt_float_divide_lazy_initialize_004373b8)();
  return;
}

/* 0040eeea | FUN_0040eeea | verified
 * Select software/hardware single-precision arithmetic implementations.
 */
// [UHARC function map]
// Original: FUN_0040eeea @ 0040eeea
// Responsibility: Select software/hardware single-precision arithmetic implementations.
// Module: runtime_math
// Confidence: verified
// Evidence: Populates PTR_LAB_004373b0/004373b4 and PTR_FUN_004373b8 based on FPU availability
// DAT_0043e3a9 and FDIV workaround flag.; research/ghidra/exports/uharc-unpacked-decomp.c:13662;
// function index body size 90 bytes.
// [/UHARC function map]

undefined4 crt_initialize_float_dispatch(void)

{
  undefined4 in_EAX;
  
  if (DAT_0043e3a9 == '\0') {
    PTR_LAB_004373b0 = &DAT_0040ecf9;
    PTR_LAB_004373b4 = &DAT_0040edbc;
    PTR_crt_float_divide_lazy_initialize_004373b8 = &DAT_0040ee4b;
  }
  else {
    PTR_LAB_004373b0 = &DAT_0040ecdb;
    PTR_LAB_004373b4 = crt_float_multiply_x87;
    if ((DAT_0043f150 & 1) == 0) {
      PTR_crt_float_divide_lazy_initialize_004373b8 = &LAB_0040ee3b;
    }
    else {
      PTR_crt_float_divide_lazy_initialize_004373b8 = &LAB_0040ee28;
    }
  }
  return in_EAX;
}

/* 0040ef44 | FUN_0040ef44 | verified
 * Compare two binary64 values and return signed ordering.
 */
// [UHARC function map]
// Original: FUN_0040ef44 @ 0040ef44
// Responsibility: Compare two binary64 values and return signed ordering.
// Module: runtime_math
// Confidence: verified
// Evidence: Compares exponent/significand pairs, handles signs and zero exponent, returns -1/0/1.;
// research/ghidra/exports/uharc-unpacked-decomp.c:13687; function index body size 56 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_double_compare(uint param_1,uint param_2)

{
  uint in_EAX;
  uint unaff_EBX;
  int iVar1;
  bool bVar2;
  
  if ((param_2 & 0x7ff00000) == 0) {
    param_2 = 0;
  }
  if ((param_1 & 0x7ff00000) == 0) {
    param_1 = 0;
  }
  iVar1 = 0;
  if (-1 < (int)(param_1 ^ param_2)) {
    bVar2 = param_2 < param_1;
    if (param_2 == param_1) {
      bVar2 = in_EAX < unaff_EBX;
    }
    if (param_2 == param_1 && in_EAX == unaff_EBX) goto LAB_0040ef78;
    param_2 = param_2 ^ (uint)(CONCAT14(bVar2,param_1) >> 1);
  }
  bVar2 = CARRY4(param_2,param_2);
  param_2 = param_2 * 2;
  iVar1 = (uint)bVar2 * -2 + 1;
LAB_0040ef78:
  return CONCAT44(param_2,iVar1);
}

/* 0040ef7c | FUN_0040ef7c | verified
 * Divide binary64 values with software/hardware and FDIV-workaround paths.
 */
// [UHARC function map]
// Original: FUN_0040ef7c @ 0040ef7c
// Responsibility: Divide binary64 values with software/hardware and FDIV-workaround paths.
// Module: runtime_math
// Confidence: verified
// Evidence: Explicit hardware double division, __adj_fdiv_m64 path and normalized multiword
// software quotient.; research/ghidra/exports/uharc-unpacked-decomp.c:13719; function index body
// size 518 bytes.
// [/UHARC function map]

double __fastcall crt_double_divide(uint param_1,uint param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  longlong lVar3;
  uint in_EAX;
  int iVar4;
  uint uVar5;
  byte bVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint unaff_EBX;
  uint uVar12;
  uint uVar13;
  uint uVar14;
  short sVar15;
  ushort uVar16;
  uint uVar17;
  bool bVar18;
  bool bVar19;
  bool bVar20;
  float10 extraout_ST0;
  float10 fVar21;
  double dVar22;
  uint local_24;
  uint local_20;
  
  if (unaff_EBX == 0) {
    if (param_1 * 2 == 0) {
      dVar22 = (double)crt_math_infinity_result_alternate();
      return dVar22;
    }
    param_1 = (uint)(CONCAT14(CARRY4(param_1,param_1),param_1 * 2) >> 1);
  }
  if (in_EAX == 0) {
    if (param_2 * 2 == 0) {
      return 0.0;
    }
    param_2 = (uint)(CONCAT14(CARRY4(param_2,param_2),param_2 * 2) >> 1);
  }
  if (DAT_0043e3a9 != '\0') {
    if ((DAT_0043f150 & 1) == 0) {
      fVar21 = (float10)(double)CONCAT44(param_2,in_EAX) /
               (float10)(double)CONCAT44(param_1,unaff_EBX);
    }
    else {
      crt_adjusted_fdiv_m64(unaff_EBX,param_1);
      fVar21 = extraout_ST0;
    }
    dVar22 = (double)fVar21;
    if ((int)((ulonglong)dVar22 >> 0x20) == -0x80000000) {
      dVar22 = 0.0;
    }
    return dVar22;
  }
  sVar15 = (short)(param_1 >> 0x10);
  uVar11 = (int)param_2 >> 0x14 & 0x7ff;
  uVar17 = (uint)(ushort)(((ushort)((int)param_2 >> 0x1f) & 0x8000) + (sVar15 >> 0xf & 0x8000U)) <<
           0x10 | uVar11;
  uVar7 = (int)param_1 >> 0x14 & 0x800007ff;
  uVar9 = param_2 & 0xfffff;
  uVar12 = param_1 & 0xfffff;
  if ((short)uVar11 == 0) {
    do {
      bVar18 = CARRY4(in_EAX,in_EAX);
      in_EAX = in_EAX * 2;
      uVar9 = uVar9 * 2 + (uint)bVar18;
      uVar17 = CONCAT22((short)(uVar17 >> 0x10),(short)uVar17 + -1);
    } while ((uVar9 & 0x100000) == 0);
  }
  else {
    uVar9 = uVar9 | 0x100000;
  }
  if ((sVar15 >> 4 & 0x7ffU) == 0) {
    do {
      bVar18 = CARRY4(unaff_EBX,unaff_EBX);
      unaff_EBX = unaff_EBX * 2;
      uVar12 = uVar12 * 2 + (uint)bVar18;
      uVar7 = CONCAT22((short)(uVar7 >> 0x10),(short)uVar7 + -1);
    } while ((uVar12 & 0x100000) == 0);
  }
  else {
    uVar12 = uVar12 | 0x100000;
  }
  sVar15 = (short)uVar17 - (short)uVar7;
  uVar16 = sVar15 + 0x3ff;
  if ((-1 < (short)uVar16) && (0x7fe < uVar16)) {
    dVar22 = (double)crt_math_error_infinity_result(uVar7,uVar9);
    return dVar22;
  }
  if ((short)uVar16 < -0x34) {
    dVar22 = (double)crt_math_zero_result();
    return dVar22;
  }
  uVar10 = uVar9 << 0xb | in_EAX >> 0x15;
  uVar11 = in_EAX * 0x800;
  uVar12 = uVar12 << 0xb | unaff_EBX >> 0x15;
  uVar7 = unaff_EBX * 0x800;
  bVar18 = uVar12 <= uVar10;
  uVar9 = uVar10;
  if (bVar18) {
    uVar9 = uVar10 - uVar12;
  }
  uVar1 = CONCAT44(uVar9,uVar11) / (ulonglong)uVar12;
  local_20 = (uint)uVar1;
  uVar2 = (ulonglong)uVar7 * (uVar1 & 0xffffffff);
  iVar4 = (int)uVar2;
  lVar3 = (ulonglong)uVar12 * (uVar1 & 0xffffffff) + (uVar2 >> 0x20);
  if (bVar18) {
    lVar3 = lVar3 + CONCAT44(uVar12,uVar7);
  }
  uVar8 = -iVar4;
  uVar9 = (uint)(iVar4 != 0);
  uVar14 = uVar11 - (uint)lVar3;
  uVar13 = uVar14 - uVar9;
  for (iVar4 = (uVar10 - (int)((ulonglong)lVar3 >> 0x20)) -
               (uint)(uVar11 < (uint)lVar3 || uVar14 < uVar9); iVar4 != 0;
      iVar4 = iVar4 + (uint)(bVar20 || CARRY4(uVar11,(uint)bVar19))) {
    bVar19 = local_20 == 0;
    local_20 = local_20 - 1;
    bVar18 = (bool)(bVar18 ^ bVar19);
    bVar19 = CARRY4(uVar8,uVar7);
    uVar8 = uVar8 + uVar7;
    bVar20 = CARRY4(uVar13,uVar12);
    uVar11 = uVar13 + uVar12;
    uVar13 = uVar11 + bVar19;
  }
  if (uVar12 <= uVar13) {
    uVar13 = uVar13 - uVar12;
    bVar19 = 0xfffffffe < local_20;
    local_20 = local_20 + 1;
    bVar18 = (bool)(bVar18 ^ bVar19);
  }
  uVar1 = CONCAT44(uVar13,uVar8) / (ulonglong)uVar12;
  local_24 = (uint)uVar1;
  if (local_24 != 0) {
    uVar2 = (ulonglong)uVar7 * (uVar1 & 0xffffffff);
    iVar4 = (int)uVar2;
    lVar3 = (ulonglong)uVar12 * (uVar1 & 0xffffffff) + (uVar2 >> 0x20);
    uVar5 = (uint)lVar3;
    uVar10 = -iVar4;
    uVar11 = (uint)(iVar4 != 0);
    uVar9 = uVar8 - uVar5;
    uVar14 = uVar9 - uVar11;
    for (iVar4 = (uVar13 - (int)((ulonglong)lVar3 >> 0x20)) -
                 (uint)(uVar8 < uVar5 || uVar9 < uVar11); iVar4 != 0;
        iVar4 = iVar4 + (uint)(bVar20 || CARRY4(uVar11,(uint)bVar19))) {
      bVar20 = local_24 == 0;
      local_24 = local_24 - 1;
      bVar19 = local_20 < bVar20;
      local_20 = local_20 - bVar20;
      bVar18 = (bool)(bVar18 ^ bVar19);
      bVar19 = CARRY4(uVar10,uVar7);
      uVar10 = uVar10 + uVar7;
      bVar20 = CARRY4(uVar14,uVar12);
      uVar11 = uVar14 + uVar12;
      uVar14 = uVar11 + bVar19;
    }
  }
  iVar4 = CONCAT22((short)(uVar17 >> 0x10),sVar15 + 0x3fe);
  uVar11 = local_20;
  if (bVar18) {
    uVar11 = (uint)(CONCAT14(1,local_20) >> 1);
    local_24 = (uint)(CONCAT14((local_20 & 1) != 0,local_24) >> 1);
    iVar4 = iVar4 + 1;
  }
  uVar9 = local_24 >> 0xb | uVar11 << 0x15;
  uVar7 = (uint)((local_24 >> 10 & 1) != 0) << 0x1f;
  uVar12 = uVar11 >> 0xb | 0xfff00000;
  uVar11 = (uint)CARRY4(uVar7,uVar7);
  uVar7 = uVar9 + uVar11;
  uVar11 = (uint)CARRY4(uVar9,uVar11);
  uVar9 = uVar12 + uVar11;
  uVar11 = iVar4 + (uint)CARRY4(uVar12,uVar11);
  sVar15 = (short)uVar11;
  if (sVar15 < 1) {
    if (sVar15 == 0) {
      bVar6 = 1;
    }
    else {
      uVar11 = CONCAT22((short)(uVar11 >> 0x10),-sVar15);
      bVar6 = (byte)-sVar15;
    }
    uVar7 = uVar7 >> (bVar6 & 0x1f) | (uVar9 & 0x1fffff) << 0x20 - (bVar6 & 0x1f);
    uVar9 = (uVar9 & 0x1fffff) >> (bVar6 & 0x1f) | 0 << 0x20 - (bVar6 & 0x1f);
    uVar11 = uVar11 & 0xffff0000;
  }
  return (double)CONCAT44(uVar9 & 0xfffff |
                          (uint)(CONCAT14(CARRY4(uVar11,uVar11),uVar11 << 0x15) >> 1),uVar7);
}

/* 0040f182 | FUN_0040f182 | verified
 * Round a binary64 value toward negative infinity.
 */
// [UHARC function map]
// Original: FUN_0040f182 @ 0040f182
// Responsibility: Round a binary64 value toward negative infinity.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE calls modf-like 0042c0f4, checks fractional-result high word EDX sign,
// adds -1.0 (ECX=0xbff00000, EBX=0) to integer part when negative, and returns integer part in
// EDX:EAX.; research/ghidra/exports/uharc-unpacked-decomp.c:13916; function index body size 57
// bytes.
// [/UHARC function map]

double __fastcall crt_floor(undefined4 param_1,undefined4 param_2)

{
  longlong lVar1;
  undefined8 local_14;
  
  lVar1 = crt_modf(param_1,param_2);
  if (lVar1 < 0) {
    local_14 = crt_double_add(0xbff00000,local_14._4_4_);
  }
  return local_14;
}

/* 0040f1c8 | FUN_0040f1c8 | verified
 * Convert a binary64 value through the unsigned 32-bit integer conversion entry.
 */
// [UHARC function map]
// Original: FUN_0040f1c8 @ 0040f1c8
// Responsibility: Convert a binary64 value through the unsigned 32-bit integer conversion entry.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE entry loads AL=0x20 at 0040f1c8 and joins shared conversion at 0040f1ca.
// Nearby signed entry 0040f1c4 loads AL=0x1f; the limit comparison at 0040f1ee distinguishes the
// unsigned 32-bit range.; research/ghidra/exports/uharc-unpacked-decomp.c:13931; function index
// body size 117 bytes.
// [/UHARC function map]

longlong __fastcall crt_double_to_uint32(undefined4 param_1,uint param_2)

{
  byte bVar1;
  uint in_EAX;
  uint uVar2;
  int iVar3;
  ushort uVar4;
  short sVar5;
  byte bVar6;
  uint uVar7;
  bool bVar8;
  
  uVar4 = (short)(ushort)(param_2 * 2 >> 0x11) >> 4;
  sVar5 = uVar4 - 0x3fe;
  if (uVar4 < 0x3fe) {
    return (ulonglong)(param_2 & 0x7fffffff) << 0x20;
  }
  if ((0x20 < sVar5) || (bVar6 = (byte)sVar5, ' ' < (char)bVar6)) {
    return CONCAT44(param_2 & 0x7fffffff,0x80000000);
  }
  uVar7 = (uint)(((ulonglong)(param_2 << 0xc | in_EAX >> 0x14) | 0x100000000) >> 1);
  bVar1 = (byte)((ushort)(CONCAT11((in_EAX >> 0x14 & 1) != 0,
                                   (byte)(CONCAT11(CARRY4(param_2,param_2),(char)(in_EAX >> 8)) >> 1
                                         ) >> 1) | 0x20) >> 1);
  if (bVar6 == 0x20) {
    bVar8 = CARRY1(bVar1,bVar1);
    uVar2 = uVar7;
  }
  else {
    uVar2 = 0 << (bVar6 & 0x1f) | uVar7 >> 0x20 - (bVar6 & 0x1f);
    uVar7 = uVar7 << (bVar6 & 0x1f);
    bVar8 = CARRY4(uVar7,uVar7);
    uVar7 = uVar7 * 2;
  }
  bVar6 = bVar1 * '\x02' & (byte)(CONCAT11(bVar8,0xff) >> 1);
  iVar3 = uVar2 + CARRY1(bVar6,bVar6);
  if (CARRY1(bVar6 * '\x02',bVar6 * '\x02')) {
    iVar3 = -iVar3;
  }
  return CONCAT44(uVar7,iVar3);
}

/* 00424aff | FUN_00424aff | verified
 * Provide the default no-op math-error callback.
 */
// [UHARC function map]
// Original: FUN_00424aff @ 00424aff
// Responsibility: Provide the default no-op math-error callback.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28072: Canonical PE contains only RET,
// and pointer 0x43e36f initially points here. Dispatcher 0x42d730 invokes this pointer;
// floating-result helpers 0x42693b/0x426947/0x426953 invoke it with error codes 0x83/0x84. The
// default callback ignores those codes; no unproved public library alias is asserted.
// [/UHARC function map]

void crt_noop_math_error_hook(void)

{
  return;
}

/* 00424b80 | FUN_00424b80 | verified
 * Read or update the x87 control word under a requested bit mask.
 */
// [UHARC function map]
// Original: FUN_00424b80 @ 00424b80
// Responsibility: Read or update the x87 control word under a requested bit mask.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:28125: Canonical PE executes FNSTCW,
// combines old bits with requested EAX value under EDX mask, executes FLDCW and FNSTCW again, and
// returns the resulting word. Returns zero when FPU support flag 0x43e3a8 is clear.
// [/UHARC function map]

uint __fastcall crt_mask_fpu_control_word(undefined4 param_1,uint param_2)

{
  uint in_EAX;
  ushort in_FPUControlWord;
  uint local_14;
  
  local_14 = 0;
  if ((DAT_0043e3a8 != '\0') && (local_14 = (uint)in_FPUControlWord, param_2 != 0)) {
    local_14 = ~param_2 & local_14 | param_2 & in_EAX & 0xffff;
  }
  return local_14;
}

/* 00426936 | FUN_00426936 | verified
 * Return the 64-bit zero bit pattern for a floating result.
 */
// [UHARC function map]
// Original: FUN_00426936 @ 00426936
// Responsibility: Return the 64-bit zero bit pattern for a floating result.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30102: Canonical PE is SUB EDX,EDX; SUB
// EAX,EAX; RET, verifying the EDX:EAX zero result. It is adjacent to the runtime floating
// infinity/error entries; no exact public libm branch alias is asserted.
// [/UHARC function map]

undefined8 crt_math_zero_result(void)

{
  return 0;
}

/* 0042693b | FUN_0042693b | verified
 * Notify the math-error hook with code 0x83 and return infinity bits.
 */
// [UHARC function map]
// Original: FUN_0042693b @ 0042693b
// Responsibility: Notify the math-error hook with code 0x83 and return infinity bits.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30110: Canonical PE loads EAX=0x83,
// calls 0x42d730, then jumps to 0x426964: keep EAX sign bit, OR 0x7ff00000, move high word to EDX
// and clear EAX. Default hook preserves 0x83 so result is positive infinity; a replacement hook can
// alter sign.
// [/UHARC function map]

longlong crt_math_infinity_result(void)

{
  uint uVar1;
  
  uVar1 = crt_invoke_math_error_hook();
  return (ulonglong)(uVar1 & 0x80000000 | 0x7ff00000) << 0x20;
}

/* 00426947 | FUN_00426947 | verified
 * Alternate entry notifying the math-error hook with code 0x83 and returning infinity bits.
 */
// [UHARC function map]
// Original: FUN_00426947 @ 00426947
// Responsibility: Alternate entry notifying the math-error hook with code 0x83 and returning
// infinity bits.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30121: Canonical PE body is identical
// in behavior to 0x42693b: load 0x83, call 0x42d730, jump to common infinity construction at
// 0x426964. Distinct entry preserved without inventing an original exception classification.
// [/UHARC function map]

longlong crt_math_infinity_result_alternate(void)

{
  uint uVar1;
  
  uVar1 = crt_invoke_math_error_hook();
  return (ulonglong)(uVar1 & 0x80000000 | 0x7ff00000) << 0x20;
}

/* 00426953 | FUN_00426953 | verified
 * Set runtime error 14, notify math error 0x84 and return infinity with the incoming sign.
 */
// [UHARC function map]
// Original: FUN_00426953 @ 00426953
// Responsibility: Set runtime error 14, notify math error 0x84 and return infinity with the
// incoming sign.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:30132: Assembly saves incoming EAX,
// calls 0x424b24 which sets errno 14, calls 0x42d730 with EAX=0x84, restores incoming EAX, and
// constructs sign plus 0x7ff00000 in EDX with low EAX zero.
// [/UHARC function map]

longlong __fastcall crt_math_error_infinity_result(undefined4 param_1,undefined4 param_2)

{
  uint in_EAX;
  
  crt_set_errno_to_fourteen(param_1,param_2);
  crt_invoke_math_error_hook();
  return (ulonglong)(in_EAX & 0x80000000 | 0x7ff00000) << 0x20;
}

/* 0042b9d8 | FUN_0042b9d8 | probable
 * Check or normalize extended-precision operands for adjusted x87 division.
 */
// WARNING: Globals starting with '_' overlap smaller symbols at the same address
// [UHARC function map]
// Original: FUN_0042b9d8 @ 0042b9d8
// Responsibility: Check or normalize extended-precision operands for adjusted x87 division.
// Module: runtime_math
// Confidence: probable
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34564: Examines 80-bit
// significand/exponent, normalizes subnormal operand with multiplication, checks a significand
// pattern table 0x447574; called by existing __fdivp_sti_st/__fdivrp_sti_st. Full FPU operation is
// imperfectly recovered.
// [/UHARC function map]

uint __cdecl
crt_check_extended_division_operands
          (int param_1,uint param_2,ushort param_3,undefined4 param_4,uint param_5,uint param_6)

{
  float10 fVar1;
  uint uVar2;
  float10 fVar3;
  
  fVar1 = (float10)CONCAT28(param_3,CONCAT44(param_2,param_1));
  while (!CARRY4(param_2,param_2)) {
    if (param_1 == 0 && param_2 == 0) {
      return 0;
    }
    if ((param_3 & 0x7fff) != 0) {
      return param_3 & 0x7fff;
    }
    uVar2 = param_6 & 0x7fff;
    if (uVar2 == 0) {
      if (CARRY4(param_5,param_5)) {
        return param_5 * 2;
      }
    }
    else if ((uVar2 == 0x7fff) || (uVar2 = param_5 * 2, !CARRY4(param_5,param_5))) {
      return uVar2;
    }
    fVar3 = fVar1 * (float10)_DAT_0044758c;
    param_1 = SUB104(fVar3,0);
    param_3 = (ushort)((unkuint10)fVar3 >> 0x40);
    param_2 = (uint)((unkuint10)fVar3 >> 0x20);
  }
  uVar2 = param_2 * 2 ^ 0xe000000;
  if ((uVar2 & 0xe000000) != 0) {
    return uVar2;
  }
  uVar2 = (param_2 & 0x7fffffff) >> 0x1b;
  if ((&DAT_00447574)[uVar2] == '\0') {
    return uVar2;
  }
  if (((param_3 & 0x7fff) == 0) || ((param_3 & 0x7fff) == 0x7fff)) {
    return param_3 & 0x7fff;
  }
  if ((param_6 & 0x7fff) == 1) {
    return 1;
  }
  return param_6 & 0x7fff;
}

/* 0042bf8b | __fdivp_sti_st | verified
 * Existing runtime helper for adjusted x87 divide-and-pop.
 */
// Library Function - Single Match
//  __fdivp_sti_st
// 
// Library: Visual Studio
// 
// [UHARC function map]
// Original: __fdivp_sti_st @ 0042bf8b
// Responsibility: Existing runtime helper for adjusted x87 divide-and-pop.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34617: Existing meaningful symbol;
// forwards ST0/ST1 extended operands to 0x42b9d8. Preserve existing recognized runtime name.
// [/UHARC function map]

void __fdivp_sti_st(void)

{
  unkbyte10 in_ST0;
  unkbyte10 in_ST1;
  undefined2 in_stack_ffffffea;
  
  crt_check_extended_division_operands
            ((int)in_ST0,(uint)((unkuint10)in_ST0 >> 0x20),(ushort)((unkuint10)in_ST0 >> 0x40),
             (int)in_ST1,(uint)((unkuint10)in_ST1 >> 0x20),
             CONCAT22(in_stack_ffffffea,(short)((unkuint10)in_ST1 >> 0x40)));
  return;
}

/* 0042bf9e | __fdivrp_sti_st | verified
 * Existing runtime helper for adjusted reverse x87 divide-and-pop.
 */
// Library Function - Single Match
//  __fdivrp_sti_st
// 
// Library: Visual Studio
// 
// [UHARC function map]
// Original: __fdivrp_sti_st @ 0042bf9e
// Responsibility: Existing runtime helper for adjusted reverse x87 divide-and-pop.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34637: Existing meaningful symbol;
// forwards ST1/ST0 in reverse order to 0x42b9d8. Preserve existing recognized runtime name.
// [/UHARC function map]

void __fdivrp_sti_st(void)

{
  unkbyte10 in_ST0;
  unkbyte10 in_ST1;
  undefined2 in_stack_ffffffea;
  
  crt_check_extended_division_operands
            ((int)in_ST1,(uint)((unkuint10)in_ST1 >> 0x20),(ushort)((unkuint10)in_ST1 >> 0x40),
             (int)in_ST0,(uint)((unkuint10)in_ST0 >> 0x20),
             CONCAT22(in_stack_ffffffea,(short)((unkuint10)in_ST0 >> 0x40)));
  return;
}

/* 0042bfc4 | __adj_fdiv_m32 | verified
 * Existing runtime helper for adjusted division by a 32-bit float.
 */
// Library Function - Single Match
//  __adj_fdiv_m32
// 
// Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Release, Visual Studio 2003 Debug, Visual
// Studio 2003 Release
// 
// [UHARC function map]
// Original: __adj_fdiv_m32 @ 0042bfc4
// Responsibility: Existing runtime helper for adjusted division by a 32-bit float.
// Module: runtime_math
// Confidence: verified
// Evidence: research/ghidra/exports/uharc-unpacked-decomp.c:34658: Checks single-precision exponent
// mask 0x7f800000 and FPU stack status before __fdivp_sti_st. Preserve recognized runtime name.
// [/UHARC function map]

undefined4 __adj_fdiv_m32(uint param_1)

{
  undefined4 in_EAX;
  ushort in_FPUStatusWord;
  
  if ((param_1 & 0x7f800000) == 0x7f800000) {
    return in_EAX;
  }
  if ((in_FPUStatusWord & 0x3800) == 0) {
    __fdivp_sti_st();
    return in_EAX;
  }
  __fdivp_sti_st();
  return in_EAX;
}

/* 0042c010 | __adj_fdiv_m64 | verified
 * Apply the x87 double-memory division workaround.
 */
// Library Function - Single Match
//  __adj_fdiv_m64
// 
// Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Release, Visual Studio 2003 Debug, Visual
// Studio 2003 Release
// 
// [UHARC function map]
// Original: __adj_fdiv_m64 @ 0042c010
// Responsibility: Apply the x87 double-memory division workaround.
// Module: runtime_math
// Confidence: verified
// Evidence: Existing recognized name __adj_fdiv_m64; checks binary64 exponent 0x7ff and FPU stack
// state before __fdivp_sti_st.; research/ghidra/exports/uharc-unpacked-decomp.c:34683; function
// index body size 76 bytes.
// [/UHARC function map]

undefined4 crt_adjusted_fdiv_m64(undefined4 param_1,uint param_2)

{
  undefined4 in_EAX;
  ushort in_FPUStatusWord;
  
  if ((param_2 & 0x7ff00000) == 0x7ff00000) {
    return in_EAX;
  }
  if ((in_FPUStatusWord & 0x3800) == 0) {
    __fdivp_sti_st();
    return in_EAX;
  }
  __fdivp_sti_st();
  return in_EAX;
}

/* 0042c05c | __adj_fdivr_m32 | verified
 * Apply the x87 reverse single-memory division workaround.
 */
// Library Function - Single Match
//  __adj_fdivr_m32
// 
// Libraries: Visual Studio 1998 Debug, Visual Studio 1998 Release, Visual Studio 2003 Debug, Visual
// Studio 2003 Release
// 
// [UHARC function map]
// Original: __adj_fdivr_m32 @ 0042c05c
// Responsibility: Apply the x87 reverse single-memory division workaround.
// Module: runtime_math
// Confidence: verified
// Evidence: Existing recognized name __adj_fdivr_m32; checks binary32 exponent 0x7f800000 and calls
// __fdivrp_sti_st.; research/ghidra/exports/uharc-unpacked-decomp.c:34708; function index body size
// 76 bytes.
// [/UHARC function map]

undefined4 crt_adjusted_fdivr_m32(uint param_1)

{
  undefined4 in_EAX;
  ushort in_FPUStatusWord;
  
  if ((param_1 & 0x7f800000) == 0x7f800000) {
    return in_EAX;
  }
  if ((in_FPUStatusWord & 0x3800) == 0) {
    __fdivrp_sti_st();
    return in_EAX;
  }
  __fdivrp_sti_st();
  return in_EAX;
}

/* 0042c0a8 | FUN_0042c0a8 | verified
 * Apply the x87 reverse double-memory division workaround.
 */
// [UHARC function map]
// Original: FUN_0042c0a8 @ 0042c0a8
// Responsibility: Apply the x87 reverse double-memory division workaround.
// Module: runtime_math
// Confidence: verified
// Evidence: Same structure as __adj_fdiv_m64 but calls __fdivrp_sti_st and checks binary64 exponent
// 0x7ff00000.; research/ghidra/exports/uharc-unpacked-decomp.c:34727; function index body size 76
// bytes.
// [/UHARC function map]

undefined4 crt_adjusted_fdivr_m64(undefined4 param_1,uint param_2)

{
  undefined4 in_EAX;
  ushort in_FPUStatusWord;
  
  if ((param_2 & 0x7ff00000) == 0x7ff00000) {
    return in_EAX;
  }
  if ((in_FPUStatusWord & 0x3800) == 0) {
    __fdivrp_sti_st();
    return in_EAX;
  }
  __fdivrp_sti_st();
  return in_EAX;
}

/* 0042c0f4 | FUN_0042c0f4 | probable
 * Split a double into integer and fractional parts.
 */
// [UHARC function map]
// Original: FUN_0042c0f4 @ 0042c0f4
// Responsibility: Split a double into integer and fractional parts.
// Module: runtime_math
// Confidence: probable
// Evidence: Calls 0042dc8e on a local copy and copies the integer component to an output pointer;
// caller 0040f182 implements floor.; research/ghidra/exports/uharc-unpacked-decomp.c:34746;
// function index body size 44 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_modf(undefined4 param_1,undefined4 param_2)

{
  undefined4 in_EAX;
  uint *unaff_EBX;
  uint local_14;
  uint local_10;
  undefined4 local_c;
  undefined4 local_8;
  
  local_c = in_EAX;
  local_8 = param_2;
  crt_split_double_fraction_bits(param_1,&local_14);
  *unaff_EBX = local_14;
  unaff_EBX[1] = local_10;
  return CONCAT44(local_8,local_c);
}

/* 0042d3e0 | FUN_0042d3e0 | verified
 * Clear pending x87 floating-point exceptions.
 */
// [UHARC function map]
// Original: FUN_0042d3e0 @ 0042d3e0
// Responsibility: Clear pending x87 floating-point exceptions.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE bytes DB E2 C3 decode as FNCLEX; RET. Ghidra C export incorrectly appears
// empty because the FPU status side effect is omitted.;
// research/ghidra/exports/uharc-unpacked-decomp.c:35738; function index body size 3 bytes.
// [/UHARC function map]

void crt_clear_x87_exceptions(void)

{
  return;
}

/* 0042d730 | FUN_0042d730 | probable
 * Invoke the configured floating-point math error callback.
 */
// [UHARC function map]
// Original: FUN_0042d730 @ 0042d730
// Responsibility: Invoke the configured floating-point math error callback.
// Module: runtime_math
// Confidence: probable
// Evidence: Calls PTR_FUN_0043e36f, initially no-op 00424aff in the canonical PE; callers 0042693b,
// 00426947 and 00426953 are invalid/divide-by-zero/overflow result handlers. Exact callback
// ABI/source symbol remains unrecovered.; research/ghidra/exports/uharc-unpacked-decomp.c:35922;
// function index body size 7 bytes.
// [/UHARC function map]

void crt_invoke_math_error_hook(void)

{
  (*(code *)PTR_crt_noop_math_error_hook_0043e36f)();
  return;
}

/* 0042dc8e | FUN_0042dc8e | verified
 * Separate a binary64 value into its integer and fractional bit representations.
 */
// [UHARC function map]
// Original: FUN_0042dc8e @ 0042dc8e
// Responsibility: Separate a binary64 value into its integer and fractional bit representations.
// Module: runtime_math
// Confidence: verified
// Evidence: Masks exponent/significand according to exponent <0x43300000, writes integer output,
// normalizes remaining fraction through 0042dd69.;
// research/ghidra/exports/uharc-unpacked-decomp.c:36196; function index body size 144 bytes.
// [/UHARC function map]

void __fastcall crt_split_double_fraction_bits(undefined4 param_1,uint *param_2)

{
  uint uVar1;
  uint *in_EAX;
  byte bVar2;
  ushort uVar4;
  ushort uVar3;
  uint uVar5;
  uint uVar6;
  undefined8 uVar7;
  
  uVar1 = in_EAX[1];
  *param_2 = *in_EAX;
  param_2[1] = uVar1;
  uVar5 = uVar1 & 0x7ff00000;
  if (uVar5 != 0) {
    if (uVar5 < 0x43300000) {
      uVar4 = (ushort)(uVar5 >> 0x14);
      uVar3 = uVar4 - 0x3ff;
      if (0x3fe < uVar4) {
        uVar5 = 0;
        bVar2 = (byte)uVar3;
        if (bVar2 < 0x15) {
          uVar6 = -0x100000 >> (bVar2 & 0x1f);
        }
        else {
          uVar6 = 0xffffffff;
          uVar3 = CONCAT11((char)(uVar3 >> 8),bVar2 - 0x15);
          uVar5 = -0x80000000 >> (bVar2 - 0x15 & 0x1f);
        }
        param_2[1] = param_2[1] & uVar6;
        *param_2 = *param_2 & uVar5;
        uVar7 = crt_normalize_double_fraction((uint)uVar3,~uVar6 & in_EAX[1]);
        uVar6 = (uint)((ulonglong)uVar7 >> 0x20);
        uVar5 = 0;
        if (uVar6 != 0) {
          uVar5 = uVar6 | uVar1 & 0x80000000;
        }
        in_EAX[1] = uVar5;
        *in_EAX = (uint)uVar7;
        return;
      }
    }
    else {
      param_2 = in_EAX;
    }
  }
  param_2[1] = 0;
  *param_2 = 0;
  return;
}

/* 0042dd69 | FUN_0042dd69 | probable
 * Normalize the residual double significand after integer/fraction splitting.
 */
// [UHARC function map]
// Original: FUN_0042dd69 @ 0042dd69
// Responsibility: Normalize the residual double significand after integer/fraction splitting.
// Module: runtime_math
// Confidence: probable
// Evidence: Shifts a 64-bit significand until high word has normalized 0x100000 bit; only called by
// 0042dc8e in exported bodies.; research/ghidra/exports/uharc-unpacked-decomp.c:36251; function
// index body size 81 bytes.
// [/UHARC function map]

void __fastcall crt_normalize_double_fraction(undefined4 param_1,uint param_2)

{
  uint in_EAX;
  bool bVar1;
  
  if (in_EAX != 0 || param_2 != 0) {
    if ((param_2 & 0xfff00000) == 0) {
      do {
        bVar1 = CARRY4(in_EAX,in_EAX);
        in_EAX = in_EAX * 2;
        param_2 = param_2 * 2 + (uint)bVar1;
      } while ((param_2 & 0xfff00000) == 0);
    }
    else {
      for (; (param_2 & 0xffe00000) != 0; param_2 = param_2 >> 1) {
      }
    }
  }
  return;
}

/* 0042f1f9 | FUN_0042f1f9 | verified
 * Perform unsigned 64-bit integer division with a 32-bit fast path.
 */
// [UHARC function map]
// Original: FUN_0042f1f9 @ 0042f1f9
// Responsibility: Perform unsigned 64-bit integer division with a 32-bit fast path.
// Module: runtime_math
// Confidence: verified
// Evidence: Divides EDX:EAX by ECX:EBX, handles high divisor zero and uses multiword shift/subtract
// quotient loop.; research/ghidra/exports/uharc-unpacked-decomp.c:37325; function index body size
// 142 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_uint64_divide(uint param_1,uint param_2)

{
  uint uVar1;
  uint in_EAX;
  uint uVar2;
  uint uVar3;
  uint unaff_EBX;
  int iVar4;
  uint uVar5;
  bool bVar6;
  bool bVar7;
  bool bVar8;
  
  if (param_1 == 0) {
    uVar2 = param_2;
    if (unaff_EBX != 1) {
      uVar2 = 0;
      if (unaff_EBX <= param_2) {
        uVar2 = param_2 / unaff_EBX;
        param_2 = param_2 % unaff_EBX;
      }
      in_EAX = (uint)(CONCAT44(param_2,in_EAX) / (ulonglong)unaff_EBX);
    }
    return CONCAT44(uVar2,in_EAX);
  }
  if (param_2 <= param_1) {
    if ((param_1 == param_2) && (unaff_EBX <= in_EAX)) {
      return 1;
    }
    return 0;
  }
  uVar2 = 0;
  uVar5 = 0;
  iVar4 = 0;
  do {
    bVar6 = CARRY4(unaff_EBX,unaff_EBX);
    unaff_EBX = unaff_EBX * 2;
    bVar7 = CARRY4(param_1,param_1);
    uVar1 = param_1 * 2;
    param_1 = uVar1 + bVar6;
    bVar8 = true;
    uVar3 = param_1;
    if (bVar7 || CARRY4(uVar1,(uint)bVar6)) goto LAB_0042f259;
    iVar4 = iVar4 + 1;
  } while ((param_1 < param_2) || ((param_1 <= param_2 && (unaff_EBX <= in_EAX))));
  bVar8 = false;
  while( true ) {
    bVar6 = CARRY4(uVar2,uVar2);
    uVar1 = uVar2 * 2;
    uVar2 = uVar1 + bVar8;
    uVar1 = (uint)(bVar6 || CARRY4(uVar1,(uint)bVar8));
    bVar8 = CARRY4(uVar5,uVar5) || CARRY4(uVar5 * 2,uVar1);
    uVar5 = uVar5 * 2 + uVar1;
    iVar4 = iVar4 + -1;
    uVar3 = param_1;
    if (iVar4 < 0) break;
LAB_0042f259:
    param_1 = (uint)(CONCAT14(bVar8,uVar3) >> 1);
    unaff_EBX = (uint)(CONCAT14((uVar3 & 1) != 0,unaff_EBX) >> 1);
    bVar6 = in_EAX < unaff_EBX;
    in_EAX = in_EAX - unaff_EBX;
    bVar7 = param_2 < param_1;
    uVar1 = param_2 - param_1;
    param_2 = uVar1 - bVar6;
    bVar8 = true;
    if (bVar7 || uVar1 < bVar6) {
      do {
        bVar8 = CARRY4(uVar2,uVar2);
        uVar2 = uVar2 * 2;
        uVar5 = uVar5 * 2 + (uint)bVar8;
        iVar4 = iVar4 + -1;
        if (iVar4 < 0) goto LAB_0042f27b;
        uVar1 = param_1 & 1;
        param_1 = param_1 >> 1;
        unaff_EBX = (uint)(CONCAT14(uVar1 != 0,unaff_EBX) >> 1);
        bVar8 = CARRY4(in_EAX,unaff_EBX);
        in_EAX = in_EAX + unaff_EBX;
        uVar1 = (uint)bVar8;
        bVar6 = CARRY4(param_2,param_1);
        uVar3 = param_2 + param_1;
        bVar8 = bVar6 || CARRY4(uVar3,uVar1);
        param_2 = uVar3 + uVar1;
      } while (!bVar6 && !CARRY4(uVar3,uVar1));
    }
  }
LAB_0042f27b:
  return CONCAT44(uVar5,uVar2);
}

/* 0042f8b4 | FUN_0042f8b4 | verified
 * Convert IEEE binary64 to 80-bit extended representation.
 */
// [UHARC function map]
// Original: FUN_0042f8b4 @ 0042f8b4
// Responsibility: Convert IEEE binary64 to 80-bit extended representation.
// Module: runtime_math
// Confidence: verified
// Evidence: Rebiases exponent by 0x3c00, expands mantissa with explicit integer bit and handles
// zero/denormals/NaN/infinity.; research/ghidra/exports/uharc-unpacked-decomp.c:37697; function
// index body size 135 bytes.
// [/UHARC function map]

void __fastcall crt_double_to_extended(undefined4 param_1,uint *param_2)

{
  uint uVar1;
  uint uVar2;
  short sVar3;
  uint *in_EAX;
  uint uVar4;
  uint uVar5;
  ushort uVar7;
  ushort uVar6;
  undefined2 uVar9;
  uint extraout_ECX;
  uint uVar8;
  uint uVar10;
  bool bVar11;
  
  uVar1 = in_EAX[1] << 0xb;
  uVar2 = *in_EAX >> 0x15;
  uVar10 = uVar1 | uVar2;
  uVar4 = *in_EAX << 0xb;
  sVar3 = (short)(in_EAX[1] >> 0x10);
  uVar7 = sVar3 >> 4;
  uVar6 = uVar7 & 0x7ff;
  uVar8 = CONCAT22(sVar3 >> 0xf,uVar7) & 0xffff07ff;
  uVar9 = (undefined2)(uVar8 >> 0x10);
  uVar5 = uVar4;
  if (uVar6 == 0) {
    if ((uVar10 == 0) && (uVar4 == 0)) {
      uVar8 = 0;
    }
    else {
      uVar8 = CONCAT22(uVar9,0x3c01);
      if (uVar10 == 0) {
        uVar8 = CONCAT22(uVar9,0x3be1);
        uVar5 = 0;
        uVar10 = uVar4;
      }
      for (; -1 < (int)uVar10; uVar10 = uVar10 * 2 + (uint)bVar11) {
        bVar11 = CARRY4(uVar5,uVar5);
        uVar5 = uVar5 * 2;
        uVar8 = CONCAT22((short)(uVar8 >> 0x10),(short)uVar8 + -1);
      }
    }
  }
  else {
    if (uVar6 == 0x7ff) {
      uVar8 = CONCAT22(uVar9,0x7fff);
      if (((uVar1 & 0x7fffffff) != 0 || uVar2 != 0) || uVar4 != 0) {
        crt_math_infinity_result();
        uVar10 = uVar10 | 0x40000000;
        uVar8 = extraout_ECX;
      }
    }
    else {
      uVar8 = CONCAT22(uVar9,(short)uVar8 + 0x3c00);
    }
    uVar10 = uVar10 | 0x80000000;
  }
  *param_2 = uVar5;
  param_2[1] = uVar10;
  *(short *)(param_2 + 2) = (short)(((uint)CARRY4(uVar8,uVar8) << 0x10 | uVar8 * 2 & 0xffff) >> 1);
  return;
}

/* 0042f93b | FUN_0042f93b | probable
 * Multiply an extended value by a positive power of ten using binary decomposition.
 */
// [UHARC function map]
// Original: FUN_0042f93b @ 0042f93b
// Responsibility: Multiply an extended value by a positive power of ten using binary decomposition.
// Module: runtime_math
// Confidence: probable
// Evidence: Walks ten-byte constants DAT_004473ec and calls 00430cd8 for each set exponent bit;
// used in decimal parsing/formatting.; research/ghidra/exports/uharc-unpacked-decomp.c:37764;
// function index body size 90 bytes.
// [/UHARC function map]

void __fastcall crt_extended_multiply_power_of_ten(undefined4 param_1,uint param_2)

{
  undefined4 *puVar1;
  undefined4 *extraout_ECX;
  undefined4 local_20;
  undefined4 local_1c;
  undefined2 local_18;
  
  if (0x1fff < (int)param_2) {
    param_2 = 0x2000;
  }
  puVar1 = &DAT_004473ec;
  for (; 0 < (int)param_2; param_2 = (int)param_2 >> 1) {
    if ((param_2 & 1) != 0) {
      local_18 = *(undefined2 *)(puVar1 + 2);
      local_1c = puVar1[1];
      local_20 = *puVar1;
      crt_extended_multiply(puVar1,(int)&local_20);
      puVar1 = extraout_ECX;
    }
    puVar1 = (undefined4 *)((int)puVar1 + 10);
  }
  return;
}

/* 0042f995 | FUN_0042f995 | verified
 * Scale an extended value by a signed decimal exponent.
 */
// [UHARC function map]
// Original: FUN_0042f995 @ 0042f995
// Responsibility: Scale an extended value by a signed decimal exponent.
// Module: runtime_math
// Confidence: verified
// Evidence: Builds extended 1.0, accumulates positive power via 0042f93b, chooses multiply 00430cd8
// or divide 00430eb4 by sign.; research/ghidra/exports/uharc-unpacked-decomp.c:37792; function
// index body size 93 bytes.
// [/UHARC function map]

void __fastcall crt_extended_scale_decimal(undefined4 param_1,uint param_2)

{
  undefined4 in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 local_1c;
  undefined4 local_18;
  undefined2 local_14;
  
  if (param_2 != 0) {
    local_14 = 0x3fff;
    local_1c = 0;
    local_18 = 0x80000000;
    if ((int)param_2 < 0) {
      crt_extended_multiply_power_of_ten(in_EAX,-param_2);
      crt_extended_divide(extraout_ECX,(int)&local_1c);
    }
    else {
      crt_extended_multiply_power_of_ten(in_EAX,param_2);
      crt_extended_multiply(extraout_ECX_00,(int)&local_1c);
    }
  }
  return;
}

/* 0042f9f2 | FUN_0042f9f2 | verified
 * Scale extended values by large decimal powers in bounded steps.
 */
// [UHARC function map]
// Original: FUN_0042f9f2 @ 0042f9f2
// Responsibility: Scale extended values by large decimal powers in bounded steps.
// Module: runtime_math
// Confidence: verified
// Evidence: Splits exponent outside +/-0x1000 then calls 0042f995 for each part.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37820; function index body size 68 bytes.
// [/UHARC function map]

void __fastcall crt_extended_scale_decimal_wide(undefined4 param_1,uint param_2)

{
  undefined4 in_EAX;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  
  if ((int)param_2 < 0x1001) {
    if ((int)param_2 < -0x1000) {
      crt_extended_scale_decimal(in_EAX,0xfffff000);
      param_2 = param_2 + 0x1000;
      in_EAX = extraout_ECX_00;
    }
  }
  else {
    crt_extended_scale_decimal(in_EAX,0x1000);
    param_2 = param_2 - 0x1000;
    in_EAX = extraout_ECX;
  }
  crt_extended_scale_decimal(in_EAX,param_2);
  return;
}

/* 0042fa4b | FUN_0042fa4b | verified
 * Convert extended floating-point values to rounded fixed/scientific decimal text.
 */
// [UHARC function map]
// Original: FUN_0042fa4b @ 0042fa4b
// Responsibility: Convert extended floating-point values to rounded fixed/scientific decimal text.
// Module: runtime_math
// Confidence: verified
// Evidence: Classifies zero/normal/NaN/infinity, decimal exponent estimate using 0x7597/100000,
// emits nan/inf, rounds digits and dispatches fixed/scientific assembly.;
// research/ghidra/exports/uharc-unpacked-decomp.c:37845; function index body size 634 bytes.
// [/UHARC function map]

void __fastcall crt_extended_to_decimal_text(undefined4 param_1,int *param_2)

{
  uint *in_EAX;
  int iVar1;
  char *pcVar2;
  int extraout_ECX;
  uint uVar3;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  int extraout_ECX_02;
  int extraout_ECX_03;
  int extraout_ECX_04;
  undefined4 extraout_ECX_05;
  undefined4 extraout_ECX_06;
  int extraout_ECX_07;
  int iVar4;
  undefined4 *extraout_EDX;
  char *pcVar5;
  char *unaff_EBX;
  int iVar6;
  int iVar7;
  longlong lVar8;
  char local_98 [64];
  undefined4 local_58;
  undefined4 local_54;
  undefined2 local_50;
  undefined4 local_4c;
  undefined4 local_48;
  undefined2 local_44;
  uint local_34;
  uint local_30;
  undefined4 local_2c;
  int iStack_20;
  int local_18;
  char cStack_14;
  
  param_2[5] = 0;
  uVar3 = in_EAX[2];
  local_30 = in_EAX[1];
  local_34 = *in_EAX;
  if (((ushort)uVar3 & 0x8000) != 0) {
    param_2[5] = -1;
  }
  local_2c = CONCAT22(local_2c._2_2_,(ushort)uVar3) & 0xffff7fff;
  param_2[7] = 0;
  param_2[8] = 0;
  param_2[9] = 0;
  param_2[10] = 0;
  iVar7 = 0;
  param_2[6] = 0;
  lVar8 = crt_classify_extended(param_1,(uint)param_2);
  iVar4 = extraout_ECX;
  switch((int)lVar8) {
  case 0:
  case 4:
    param_2[5] = 0;
LAB_0042face:
    iVar4 = 0;
    break;
  case 1:
    uVar3 = (int)(((local_2c & 0xffff) - 0x3ffe) * 0x7597) / 100000 - 4;
    iVar4 = 0;
    if (uVar3 != 0) {
      if ((int)uVar3 < 0) {
        uVar3 = -(3 - uVar3 & 0xfffffffc);
      }
      else {
        if (((ushort)local_2c < 0x4019) || (((ushort)local_2c == 0x4019 && (local_30 < 3200000000)))
           ) goto LAB_0042face;
        if (((ushort)local_2c < 0x4034) ||
           (((ushort)local_2c == 0x4034 &&
            ((local_30 < 0x8e1bc9bf || ((local_30 == 0x8e1bc9bf && (local_34 < 0x4000000)))))))) {
          local_50 = 0x4019;
          local_54 = 3200000000;
          local_58 = 0;
          crt_extended_divide(0,(int)&local_58);
          iVar7 = crt_extended_to_int32();
          crt_int32_to_extended(extraout_ECX_00,extraout_EDX);
          crt_extended_multiply(extraout_ECX_01,(int)&local_58);
          crt_extended_subtract(8,(int)&local_58);
          iVar4 = extraout_ECX_02;
          break;
        }
        uVar3 = uVar3 & 0xfffffffc;
      }
      crt_extended_scale_decimal_wide(uVar3,-uVar3);
      iVar4 = extraout_ECX_03;
    }
    break;
  case 2:
    *unaff_EBX = 'n';
    unaff_EBX[1] = 'a';
    unaff_EBX[2] = 'n';
    goto LAB_0042fae3;
  case 3:
    *unaff_EBX = 'i';
    unaff_EBX[1] = 'n';
    unaff_EBX[2] = 'f';
LAB_0042fae3:
    unaff_EBX[3] = '\0';
    param_2[7] = 3;
    return;
  }
  if ((*(byte *)(param_2 + 2) & 2) == 0) {
    local_18 = *param_2 + 7;
  }
  else {
    local_18 = *param_2 + iVar4 + 10;
    if (0 < param_2[1]) {
      local_18 = local_18 + param_2[1];
    }
  }
  iVar1 = 0xf;
  if ((*(byte *)(param_2 + 2) & 0x20) != 0) {
    iVar1 = 0x14;
  }
  if ((*(byte *)(param_2 + 2) & 0x40) != 0) {
    iVar1 = iVar1 * 2;
  }
  if (iVar1 + 4 < local_18) {
    local_18 = iVar1 + 4;
  }
  local_98[0] = '0';
  local_98[1] = 0;
  if (0 < local_18) {
    if (iVar7 == 0) {
      if ((local_2c & 0x7fff) == 0) goto LAB_0042fd20;
      crt_extended_to_int32();
      iVar4 = extraout_ECX_04;
      if (0 < local_18 + -8) {
        crt_int32_to_extended(extraout_ECX_04,&local_4c);
        crt_extended_subtract(extraout_ECX_05,(int)&local_4c);
        local_44 = 0x4019;
        local_48 = 3200000000;
        local_4c = 0;
        crt_extended_multiply(extraout_ECX_06,(int)&local_4c);
        iVar4 = extraout_ECX_07;
      }
    }
    crt_emit_decimal_eight_digits();
    crt_continue_decimal_digit_conversion(iVar4);
    return;
  }
LAB_0042fd20:
  iVar7 = 0;
  pcVar5 = local_98;
  iVar4 = iVar4 + 7;
  while (pcVar5 = pcVar5 + 1, *pcVar5 == '0') {
    iVar7 = iVar7 + -1;
    iVar4 = iVar4 + -1;
  }
  iVar1 = *param_2;
  if ((*(byte *)(param_2 + 2) & 2) == 0) {
    if ((*(byte *)(param_2 + 2) & 1) != 0) {
      if (param_2[1] < 1) {
        iVar1 = iVar1 + param_2[1];
      }
      else {
        iVar1 = iVar1 + 1;
      }
      iVar4 = (iVar4 + 1) - param_2[1];
    }
  }
  else {
    iVar4 = iVar4 + param_2[1];
    iVar1 = iVar1 + iVar4 + 1;
  }
  if (-1 < iVar1) {
    if (iVar7 < iVar1) {
      iVar1 = iVar7;
    }
    iVar6 = 0xf;
    if ((*(byte *)(param_2 + 2) & 0x20) != 0) {
      iVar6 = 0x14;
    }
    if ((*(byte *)(param_2 + 2) & 0x40) != 0) {
      iVar6 = iVar6 * 2;
    }
    if (iVar6 < iVar1) {
      iVar1 = iVar6 + 1;
    }
    cStack_14 = '0';
    if ((iVar1 < iVar7) && (0x34 < (byte)pcVar5[iVar1])) {
      cStack_14 = '9';
    }
    pcVar2 = pcVar5 + iVar1;
    iStack_20 = iVar1;
    while( true ) {
      iStack_20 = iStack_20 + -1;
      pcVar2 = pcVar2 + -1;
      if (*pcVar2 != cStack_14) break;
      iVar1 = iVar1 + -1;
    }
    if (cStack_14 == '9') {
      *pcVar2 = *pcVar2 + '\x01';
    }
    if (iStack_20 < 0) {
      pcVar5 = pcVar5 + -1;
      iVar1 = iVar1 + 1;
      iVar4 = iVar4 + 1;
    }
  }
  if (iVar1 < 1) {
    iVar4 = 0;
    local_98[0] = '0';
    pcVar5 = local_98;
    param_2[5] = 0;
  }
  if (((*(byte *)(param_2 + 2) & 2) == 0) &&
     (((*(byte *)(param_2 + 2) & 4) == 0 ||
      (((iVar4 < -4 || (*param_2 <= iVar4)) && ((*(byte *)(param_2 + 2) & 8) == 0)))))) {
    crt_assemble_scientific_decimal(iVar4,(undefined4 *)pcVar5,(undefined4 *)unaff_EBX);
  }
  else {
    crt_assemble_fixed_decimal(iVar4,pcVar5,unaff_EBX);
  }
  return;
}

/* 0042fcc5 | FUN_0042fcc5 | verified
 * Write an eight-digit zero-padded decimal group.
 */
// [UHARC function map]
// Original: FUN_0042fcc5 @ 0042fcc5
// Responsibility: Write an eight-digit zero-padded decimal group.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE divides by 10000, invokes four-digit emitter 0042fcdb for quotient,
// restores remainder then falls through the same four-digit emitter; EBX advances by eight output
// bytes.; research/ghidra/exports/uharc-unpacked-decomp.c:38067; function index body size 22 bytes.
// [/UHARC function map]

void crt_emit_decimal_eight_digits(void)

{
  undefined2 uVar1;
  uint in_EAX;
  char *unaff_EBX;
  
  if (9999 < in_EAX) {
    in_EAX = in_EAX % 10000;
  }
  crt_emit_decimal_four_digits();
  if (99 < in_EAX) {
    in_EAX = (in_EAX & 0xffff) % 100;
  }
  crt_emit_decimal_two_digits();
  uVar1 = (undefined2)CONCAT31((int3)in_EAX,(char)(in_EAX >> 8));
  if (9 < (byte)in_EAX) {
    uVar1 = CONCAT11((char)((ushort)in_EAX % 10),(char)((ushort)in_EAX / 10));
  }
  *unaff_EBX = (char)uVar1 + '0';
  unaff_EBX[1] = (char)((ushort)uVar1 >> 8) + '0';
  return;
}

/* 0042fcdb | FUN_0042fcdb | verified
 * Write a four-digit zero-padded decimal group.
 */
// [UHARC function map]
// Original: FUN_0042fcdb @ 0042fcdb
// Responsibility: Write a four-digit zero-padded decimal group.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE divides by 100, invokes two-digit emitter 0042fcf2 for quotient, restores
// remainder then falls through the same two-digit emitter; EBX advances by four.;
// research/ghidra/exports/uharc-unpacked-decomp.c:38093; function index body size 23 bytes.
// [/UHARC function map]

void crt_emit_decimal_four_digits(void)

{
  undefined2 uVar1;
  uint in_EAX;
  char *unaff_EBX;
  
  if (99 < in_EAX) {
    in_EAX = (in_EAX & 0xffff) % 100;
  }
  crt_emit_decimal_two_digits();
  uVar1 = (undefined2)CONCAT31((int3)in_EAX,(char)(in_EAX >> 8));
  if (9 < (byte)in_EAX) {
    uVar1 = CONCAT11((char)((ushort)in_EAX % 10),(char)((ushort)in_EAX / 10));
  }
  *unaff_EBX = (char)uVar1 + '0';
  unaff_EBX[1] = (char)((ushort)uVar1 >> 8) + '0';
  return;
}

/* 0042fcf2 | FUN_0042fcf2 | verified
 * Write a two-digit zero-padded decimal byte pair.
 */
// [UHARC function map]
// Original: FUN_0042fcf2 @ 0042fcf2
// Responsibility: Write a two-digit zero-padded decimal byte pair.
// Module: runtime_math
// Confidence: verified
// Evidence: Divides by ten when needed and writes quotient+'0' then remainder+'0'.;
// research/ghidra/exports/uharc-unpacked-decomp.c:38115; function index body size 24 bytes.
// [/UHARC function map]

void crt_emit_decimal_two_digits(void)

{
  ushort in_AX;
  char cVar1;
  byte bVar2;
  char *unaff_EBX;
  
  bVar2 = (byte)in_AX;
  cVar1 = (char)(in_AX >> 8);
  if (9 < bVar2) {
    cVar1 = (char)(in_AX / 10);
    bVar2 = (byte)(in_AX % 10);
  }
  *unaff_EBX = cVar1 + '0';
  unaff_EBX[1] = bVar2 + 0x30;
  return;
}

/* 0042fd0a | FUN_0042fd0a | probable
 * Continue extended decimal digit extraction and rounding in the parent formatter's frame.
 */
// [UHARC function map]
// Original: FUN_0042fd0a @ 0042fd0a
// Responsibility: Continue extended decimal digit extraction and rounding in the parent formatter's
// frame.
// Module: runtime_math
// Confidence: probable
// Evidence: Uses caller EBP locals, emits eight-digit groups recursively, rounds digits and
// dispatches 00430047/0042fe28; shared frame fragment rather than ordinary C calling convention.;
// research/ghidra/exports/uharc-unpacked-decomp.c:38136; function index body size 286 bytes.
// [/UHARC function map]

void __cdecl crt_continue_decimal_digit_conversion(int param_1)

{
  int iVar1;
  char *pcVar2;
  int extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  int extraout_ECX_02;
  int iVar3;
  char *pcVar4;
  undefined1 *unaff_EBX;
  int iVar5;
  int unaff_EBP;
  int *unaff_ESI;
  int iVar6;
  int unaff_retaddr;
  
  *unaff_EBX = 0;
  *(undefined1 **)(unaff_EBP + -0x20) = unaff_EBX;
  *(int *)(unaff_EBP + -0x18) = unaff_retaddr + 8;
  if (0 < *(int *)(unaff_EBP + -0x14)) {
    iVar1 = *(int *)(unaff_EBP + -0x14) + -8;
    *(int *)(unaff_EBP + -0x14) = iVar1;
    if ((*(ushort *)(unaff_EBP + -0x28) & 0x7fff) != 0) {
      crt_extended_to_int32();
      iVar3 = extraout_ECX;
      if (0 < iVar1) {
        crt_int32_to_extended(extraout_ECX,(undefined4 *)(unaff_EBP + -0x48));
        crt_extended_subtract(extraout_ECX_00,unaff_EBP + -0x48);
        *(undefined2 *)(unaff_EBP + -0x40) = 0x4019;
        *(undefined4 *)(unaff_EBP + -0x44) = 3200000000;
        *(undefined4 *)(unaff_EBP + -0x48) = 0;
        crt_extended_multiply(extraout_ECX_01,unaff_EBP + -0x48);
        iVar3 = extraout_ECX_02;
      }
      crt_emit_decimal_eight_digits();
      crt_continue_decimal_digit_conversion(iVar3);
      return;
    }
  }
  iVar1 = *(int *)(unaff_EBP + -0x18);
  iVar3 = param_1 + 7;
  for (pcVar4 = (char *)(unaff_EBP + -0x93); *pcVar4 == '0'; pcVar4 = pcVar4 + 1) {
    iVar1 = iVar1 + -1;
    iVar3 = iVar3 + -1;
  }
  iVar6 = *unaff_ESI;
  if ((*(byte *)(unaff_ESI + 2) & 2) == 0) {
    if ((*(byte *)(unaff_ESI + 2) & 1) != 0) {
      if (unaff_ESI[1] < 1) {
        iVar6 = iVar6 + unaff_ESI[1];
      }
      else {
        iVar6 = iVar6 + 1;
      }
      iVar3 = (iVar3 + 1) - unaff_ESI[1];
    }
  }
  else {
    iVar3 = iVar3 + unaff_ESI[1];
    iVar6 = iVar6 + iVar3 + 1;
  }
  if (-1 < iVar6) {
    if (iVar1 < iVar6) {
      iVar6 = iVar1;
    }
    iVar5 = 0xf;
    if ((*(byte *)(unaff_ESI + 2) & 0x20) != 0) {
      iVar5 = 0x14;
    }
    if ((*(byte *)(unaff_ESI + 2) & 0x40) != 0) {
      iVar5 = iVar5 * 2;
    }
    if (iVar5 < iVar6) {
      iVar6 = iVar5 + 1;
    }
    *(undefined1 *)(unaff_EBP + -0x10) = 0x30;
    if ((iVar6 < iVar1) && (0x34 < (byte)pcVar4[iVar6])) {
      *(undefined1 *)(unaff_EBP + -0x10) = 0x39;
    }
    *(int *)(unaff_EBP + -0x1c) = iVar6;
    pcVar2 = pcVar4 + iVar6;
    while( true ) {
      pcVar2 = pcVar2 + -1;
      *(int *)(unaff_EBP + -0x1c) = *(int *)(unaff_EBP + -0x1c) + -1;
      if (*pcVar2 != *(char *)(unaff_EBP + -0x10)) break;
      iVar6 = iVar6 + -1;
    }
    if (*(char *)(unaff_EBP + -0x10) == '9') {
      *pcVar2 = *pcVar2 + '\x01';
    }
    if (*(int *)(unaff_EBP + -0x1c) < 0) {
      pcVar4 = pcVar4 + -1;
      iVar6 = iVar6 + 1;
      iVar3 = iVar3 + 1;
    }
  }
  if (iVar6 < 1) {
    iVar3 = 0;
    *(undefined1 *)(unaff_EBP + -0x94) = 0x30;
    pcVar4 = (char *)(unaff_EBP + -0x94);
    unaff_ESI[5] = 0;
  }
  if (((*(byte *)(unaff_ESI + 2) & 2) == 0) &&
     (((*(byte *)(unaff_ESI + 2) & 4) == 0 ||
      (((iVar3 < -4 || (*unaff_ESI <= iVar3)) && ((*(byte *)(unaff_ESI + 2) & 8) == 0)))))) {
    crt_assemble_scientific_decimal(iVar3,(undefined4 *)pcVar4,*(undefined4 **)(unaff_EBP + -0x24));
  }
  else {
    crt_assemble_fixed_decimal(iVar3,pcVar4,*(char **)(unaff_EBP + -0x24));
  }
  return;
}

/* 0042fe28 | FUN_0042fe28 | verified
 * Assemble fixed-point decimal digits and track leading/trailing zero fields.
 */
// [UHARC function map]
// Original: FUN_0042fe28 @ 0042fe28
// Responsibility: Assemble fixed-point decimal digits and track leading/trailing zero fields.
// Module: runtime_math
// Confidence: verified
// Evidence: Places decimal point according to exponent, handles values below one, computes zero
// counts and terminates output.; research/ghidra/exports/uharc-unpacked-decomp.c:38253; function
// index body size 526 bytes.
// [/UHARC function map]

void __fastcall crt_assemble_fixed_decimal(int param_1,char *param_2,char *param_3)

{
  uint *in_EAX;
  uint uVar1;
  uint uVar2;
  uint unaff_EBX;
  uint uVar3;
  char *pcVar4;
  uint uVar5;
  char *pcVar6;
  uint local_1c;
  
  uVar5 = *in_EAX;
  local_1c = param_1 + 1;
  uVar2 = 0;
  if ((in_EAX[2] & 4) != 0) {
    if (((int)unaff_EBX < (int)uVar5) && ((in_EAX[2] & 0x10) == 0)) {
      uVar5 = unaff_EBX;
    }
    uVar5 = uVar5 - local_1c;
    if ((int)uVar5 < 0) {
      uVar5 = 0;
    }
  }
  if ((int)local_1c < 1) {
    if ((in_EAX[2] & 8) == 0) {
      uVar2 = 1;
      *param_3 = '0';
      if ((0 < (int)uVar5) || ((in_EAX[2] & 0x10) != 0)) {
        uVar2 = 2;
        param_3[1] = '.';
      }
    }
    in_EAX[7] = uVar2;
    if (-uVar5 != local_1c && (int)uVar5 <= (int)-local_1c) {
      local_1c = -uVar5;
    }
    in_EAX[6] = local_1c;
    in_EAX[8] = local_1c;
    in_EAX[8] = -local_1c;
    uVar5 = uVar5 + local_1c;
    uVar3 = unaff_EBX;
    if ((int)uVar5 < (int)unaff_EBX) {
      uVar3 = uVar5;
    }
    pcVar4 = param_3 + uVar2;
    for (uVar1 = uVar3 >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
      *(undefined4 *)pcVar4 = *(undefined4 *)param_2;
      param_2 = param_2 + 4;
      pcVar4 = pcVar4 + 4;
    }
    for (uVar1 = uVar3 & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
      *pcVar4 = *param_2;
      param_2 = param_2 + 1;
      pcVar4 = pcVar4 + 1;
    }
    in_EAX[9] = uVar3;
    unaff_EBX = uVar2 + uVar3;
    in_EAX[10] = uVar5 - uVar3;
  }
  else if ((int)unaff_EBX < (int)local_1c) {
    pcVar4 = param_3;
    for (uVar2 = unaff_EBX >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined4 *)pcVar4 = *(undefined4 *)param_2;
      param_2 = param_2 + 4;
      pcVar4 = pcVar4 + 4;
    }
    for (uVar2 = unaff_EBX & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
      *pcVar4 = *param_2;
      param_2 = param_2 + 1;
      pcVar4 = pcVar4 + 1;
    }
    in_EAX[7] = unaff_EBX;
    in_EAX[8] = local_1c - unaff_EBX;
    in_EAX[6] = local_1c;
    if (((in_EAX[2] & 8) == 0) && ((0 < (int)uVar5 || ((in_EAX[2] & 0x10) != 0)))) {
      param_3[unaff_EBX] = '.';
      unaff_EBX = unaff_EBX + 1;
      in_EAX[9] = 1;
    }
    in_EAX[10] = uVar5;
  }
  else {
    pcVar4 = param_2;
    pcVar6 = param_3;
    for (uVar2 = local_1c >> 2; uVar2 != 0; uVar2 = uVar2 - 1) {
      *(undefined4 *)pcVar6 = *(undefined4 *)pcVar4;
      pcVar4 = pcVar4 + 4;
      pcVar6 = pcVar6 + 4;
    }
    for (uVar2 = local_1c & 3; uVar2 != 0; uVar2 = uVar2 - 1) {
      *pcVar6 = *pcVar4;
      pcVar4 = pcVar4 + 1;
      pcVar6 = pcVar6 + 1;
    }
    in_EAX[6] = local_1c;
    uVar2 = local_1c;
    if ((in_EAX[2] & 8) == 0) {
      if ((0 < (int)uVar5) || ((in_EAX[2] & 0x10) != 0)) {
        param_3[local_1c] = '.';
        uVar2 = param_1 + 2;
      }
    }
    else if (*param_3 == '0') {
      in_EAX[6] = 0;
    }
    uVar3 = unaff_EBX - local_1c;
    if ((int)uVar5 < (int)(unaff_EBX - local_1c)) {
      uVar3 = uVar5;
    }
    pcVar4 = param_2 + local_1c;
    pcVar6 = param_3 + uVar2;
    for (uVar1 = uVar3 >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
      *(undefined4 *)pcVar6 = *(undefined4 *)pcVar4;
      pcVar4 = pcVar4 + 4;
      pcVar6 = pcVar6 + 4;
    }
    for (uVar1 = uVar3 & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
      *pcVar6 = *pcVar4;
      pcVar4 = pcVar4 + 1;
      pcVar6 = pcVar6 + 1;
    }
    unaff_EBX = uVar2 + uVar3;
    in_EAX[7] = unaff_EBX;
    in_EAX[8] = uVar5 - uVar3;
  }
  param_3[unaff_EBX] = '\0';
  return;
}

/* 00430047 | FUN_00430047 | verified
 * Assemble mantissa and signed decimal exponent text.
 */
// [UHARC function map]
// Original: FUN_00430047 @ 00430047
// Responsibility: Assemble mantissa and signed decimal exponent text.
// Module: runtime_math
// Confidence: verified
// Evidence: Writes decimal point, exponent marker, +/- and one-to-four exponent digits; tracks
// formatter component widths.; research/ghidra/exports/uharc-unpacked-decomp.c:38386; function
// index body size 864 bytes.
// [/UHARC function map]

void __fastcall crt_assemble_scientific_decimal(int param_1,undefined4 *param_2,undefined4 *param_3)

{
  int *in_EAX;
  int extraout_ECX;
  uint uVar1;
  uint unaff_EBX;
  int iVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  int local_28;
  undefined4 *local_20;
  uint local_18;
  uint local_14;
  uint local_10;
  
  iVar2 = in_EAX[1];
  if (iVar2 < 1) {
    local_18 = *in_EAX + iVar2;
  }
  else {
    local_18 = (*in_EAX - iVar2) + 1;
  }
  if ((*(byte *)(in_EAX + 2) & 4) != 0) {
    if (((int)unaff_EBX < (int)local_18) && ((*(byte *)(in_EAX + 2) & 0x10) == 0)) {
      local_18 = unaff_EBX;
    }
    local_18 = local_18 - 1;
    if ((int)local_18 < 0) {
      local_18 = 0;
    }
  }
  local_14 = in_EAX[1];
  if ((int)local_14 < 1) {
    local_10 = 1;
    *(undefined1 *)param_3 = 0x30;
    local_20 = param_2;
  }
  else {
    if ((int)unaff_EBX < (int)local_14) {
      local_14 = unaff_EBX;
    }
    puVar3 = param_2;
    puVar4 = param_3;
    for (uVar1 = local_14 >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
      *puVar4 = *puVar3;
      puVar3 = puVar3 + 1;
      puVar4 = puVar4 + 1;
    }
    for (uVar1 = local_14 & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
      *(undefined1 *)puVar4 = *(undefined1 *)puVar3;
      puVar3 = (undefined4 *)((int)puVar3 + 1);
      puVar4 = (undefined4 *)((int)puVar4 + 1);
    }
    local_20 = (undefined4 *)((int)param_2 + local_14);
    unaff_EBX = unaff_EBX - local_14;
    local_10 = local_14;
    uVar1 = in_EAX[1];
    if ((int)local_14 < (int)uVar1) {
      crt_memset(local_14,0x30);
      local_10 = uVar1;
    }
  }
  in_EAX[6] = local_10;
  if (((*(byte *)(in_EAX + 2) & 8) == 0) &&
     ((0 < (int)local_18 || ((*(byte *)(in_EAX + 2) & 0x10) != 0)))) {
    *(undefined1 *)(local_10 + (int)param_3) = 0x2e;
    local_10 = local_10 + 1;
  }
  iVar2 = in_EAX[1];
  if (iVar2 < 0) {
    crt_memset(local_10,0x30);
    local_10 = extraout_ECX - iVar2;
  }
  if (0 < (int)local_18) {
    if ((int)local_18 < (int)unaff_EBX) {
      unaff_EBX = local_18;
    }
    if (unaff_EBX != 0) {
      puVar3 = (undefined4 *)((int)param_3 + local_10);
      for (uVar1 = unaff_EBX >> 2; uVar1 != 0; uVar1 = uVar1 - 1) {
        *puVar3 = *local_20;
        local_20 = local_20 + 1;
        puVar3 = puVar3 + 1;
      }
      for (uVar1 = unaff_EBX & 3; uVar1 != 0; uVar1 = uVar1 - 1) {
        *(undefined1 *)puVar3 = *(undefined1 *)local_20;
        local_20 = (undefined4 *)((int)local_20 + 1);
        puVar3 = (undefined4 *)((int)puVar3 + 1);
      }
      local_10 = local_10 + unaff_EBX;
    }
    in_EAX[7] = local_10;
    in_EAX[8] = local_18 - unaff_EBX;
  }
  if (in_EAX[3] != 0) {
    *(char *)(local_10 + (int)param_3) = (char)in_EAX[3];
    local_10 = local_10 + 1;
  }
  if (param_1 < 0) {
    local_28 = -param_1;
    *(undefined1 *)(local_10 + (int)param_3) = 0x2d;
  }
  else {
    *(undefined1 *)(local_10 + (int)param_3) = 0x2b;
    local_28 = param_1;
  }
  iVar2 = in_EAX[4];
  switch(iVar2) {
  case 0:
    if (local_28 < 1000) {
      iVar2 = 3;
      goto switchD_0043024e_default;
    }
    goto LAB_00430285;
  case 1:
    if (9 < local_28) {
      iVar2 = 2;
    }
  case 2:
    break;
  case 3:
    goto switchD_0043024e_caseD_3;
  default:
    goto switchD_0043024e_default;
  }
  if (99 < local_28) {
    iVar2 = 3;
  }
switchD_0043024e_caseD_3:
  if (999 < local_28) {
LAB_00430285:
    iVar2 = 4;
  }
switchD_0043024e_default:
  in_EAX[4] = iVar2;
  uVar1 = local_10 + 1;
  if (3 < iVar2) {
    local_14._0_1_ = '\0';
    if (999 < local_28) {
      local_14._0_1_ = (char)(local_28 / 1000);
      local_28 = local_28 % 1000;
    }
    *(char *)(local_10 + 1 + (int)param_3) = (char)local_14 + '0';
    uVar1 = local_10 + 2;
  }
  local_10 = uVar1;
  if (2 < iVar2) {
    local_14._0_1_ = '\0';
    if (99 < local_28) {
      local_14._0_1_ = (char)(local_28 / 100);
      local_28 = local_28 % 100;
    }
    *(char *)(local_10 + (int)param_3) = (char)local_14 + '0';
    local_10 = local_10 + 1;
  }
  if (1 < iVar2) {
    local_14._0_1_ = '\0';
    if (9 < local_28) {
      local_14._0_1_ = (char)(local_28 / 10);
      local_28 = local_28 % 10;
    }
    *(char *)(local_10 + (int)param_3) = (char)local_14 + '0';
    local_10 = local_10 + 1;
  }
  *(char *)(local_10 + (int)param_3) = (char)local_28 + '0';
  in_EAX[9] = (local_10 + 1) - in_EAX[7];
  *(undefined1 *)((int)param_3 + local_10 + 1) = 0;
  return;
}

/* 004303a7 | FUN_004303a7 | verified
 * Parse an ASCII decimal number and exponent into extended precision.
 */
// [UHARC function map]
// Original: FUN_004303a7 @ 004303a7
// Responsibility: Parse an ASCII decimal number and exponent into extended precision.
// Module: runtime_math
// Confidence: verified
// Evidence: Whitespace/sign handling, decimal point, e/E exponent, up to 19 digits, 00431500
// conversion and power-of-ten scaling; optional end pointer.;
// research/ghidra/exports/uharc-unpacked-decomp.c:38559; function index body size 404 bytes.
// [/UHARC function map]

undefined4 __fastcall crt_parse_decimal_to_extended(uint param_1,undefined4 *param_2)

{
  byte bVar1;
  byte *in_EAX;
  byte *pbVar2;
  byte *pbVar3;
  undefined4 uVar4;
  uint uVar5;
  uint extraout_ECX;
  uint extraout_ECX_00;
  byte bVar6;
  undefined4 *unaff_EBX;
  int iVar7;
  int iVar8;
  uint uVar9;
  undefined4 uStack_48;
  byte local_44 [20];
  undefined4 local_30;
  undefined4 local_2c;
  ushort local_28;
  byte *local_24;
  int local_20;
  
  for (pbVar2 = in_EAX; (bVar6 = *pbVar2, bVar6 == 0x20 || ((8 < bVar6 && (bVar6 < 0xe))));
      pbVar2 = pbVar2 + 1) {
  }
  uVar5 = param_1 & 0xffffff00;
  if (bVar6 == 0x2b) {
LAB_004303dd:
    pbVar2 = pbVar2 + 1;
  }
  else if (bVar6 == 0x2d) {
    uVar5 = CONCAT31((int3)(param_1 >> 8),1);
    goto LAB_004303dd;
  }
  iVar7 = 0;
  bVar6 = 0x30;
  local_20 = 0;
  local_24 = in_EAX;
  while( true ) {
    while( true ) {
      bVar1 = *pbVar2;
      pbVar3 = pbVar2 + 1;
      if (bVar1 != 0x2e) break;
      if ((uVar5 & 8) != 0) goto LAB_00430420;
      uVar5 = uVar5 | 8;
      pbVar2 = pbVar3;
    }
    if ((bVar1 < 0x30) || (0x39 < bVar1)) break;
    if ((uVar5 & 8) != 0) {
      local_20 = local_20 + 1;
    }
    bVar6 = bVar6 | bVar1;
    if (bVar6 != 0x30) {
      if (iVar7 < 0x13) {
        local_44[iVar7] = bVar1;
      }
      iVar7 = iVar7 + 1;
    }
    uVar5 = uVar5 | 4;
    pbVar2 = pbVar3;
  }
LAB_00430420:
  iVar8 = 0;
  if ((uVar5 & 4) == 0) goto LAB_00430490;
  if ((bVar1 != 0x65) && (bVar1 != 0x45)) {
    local_24 = pbVar2;
    goto LAB_00430490;
  }
  bVar6 = *pbVar3;
  uVar9 = CONCAT22((short)(uVar5 >> 0x10),CONCAT11(bVar6,(char)uVar5));
  if (bVar6 == 0x2b) {
LAB_0043044d:
    pbVar3 = pbVar2 + 2;
  }
  else if (bVar6 == 0x2d) {
    uVar9 = CONCAT31((int3)(uVar9 >> 8),(char)uVar5) | 2;
    goto LAB_0043044d;
  }
  uVar5 = uVar9 & 0xfffffffb;
  while( true ) {
    bVar6 = *pbVar3;
    if ((bVar6 < 0x30) || (0x39 < bVar6)) break;
    if (iVar8 < 1000) {
      iVar8 = (uint)bVar6 + iVar8 * 10 + -0x30;
    }
    uVar5 = uVar5 | 4;
    pbVar3 = pbVar3 + 1;
  }
  if ((uVar5 & 2) != 0) {
    iVar8 = -iVar8;
  }
  local_24 = pbVar3;
  if ((uVar5 & 4) == 0) {
    local_24 = pbVar2;
  }
LAB_00430490:
  if (unaff_EBX != (undefined4 *)0x0) {
    *unaff_EBX = local_24;
  }
  uVar9 = iVar8 - local_20;
  if (0x13 < iVar7) {
    uVar9 = uVar9 + iVar7 + -0x13;
    iVar7 = 0x13;
  }
  for (; (0 < iVar7 && (local_44[iVar7 + -1] == 0x30)); iVar7 = iVar7 + -1) {
    uVar9 = uVar9 + 1;
  }
  if (iVar7 == 0) {
    *(undefined2 *)(param_2 + 2) = 0;
    param_2[1] = 0;
    *param_2 = 0;
    uVar4 = 0;
  }
  else {
    local_44[iVar7] = 0;
    uStack_48 = 0x4304e5;
    crt_decimal_digits_to_extended(uVar5,(undefined8 *)&local_30);
    uVar5 = extraout_ECX;
    if (uVar9 != 0) {
      uStack_48 = 0x4304f3;
      crt_extended_scale_decimal_wide(extraout_ECX,uVar9);
      uVar5 = extraout_ECX_00;
    }
    if ((uVar5 & 1) != 0) {
      local_28 = local_28 | 0x8000;
    }
    *(ushort *)(param_2 + 2) = local_28;
    param_2[1] = local_2c;
    *param_2 = local_30;
    iVar7 = (uVar9 - 1) + iVar7;
    if (iVar7 < 0x135) {
      if (iVar7 < -0x134) {
        uVar4 = 2;
      }
      else {
        uVar4 = 1;
      }
    }
    else {
      uVar4 = 3;
    }
  }
  return uVar4;
}

/* 0043053b | FUN_0043053b | verified
 * Convert an ASCII decimal string to double and report range errors.
 */
// [UHARC function map]
// Original: FUN_0043053b @ 0043053b
// Responsibility: Convert an ASCII decimal string to double and report range errors.
// Module: runtime_math
// Confidence: verified
// Evidence: Calls decimal-to-extended parser, converts via 004315c0, checks exponent
// overflow/underflow and calls 00424b24 error setter.;
// research/ghidra/exports/uharc-unpacked-decomp.c:38708; function index body size 242 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_strtod(uint param_1)

{
  int iVar1;
  undefined4 uVar2;
  uint uVar3;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 uVar4;
  undefined8 uVar5;
  undefined4 local_2c [2];
  uint local_24;
  uint local_20;
  uint local_1c;
  uint local_18;
  uint local_14;
  uint local_10;
  uint local_c;
  
  iVar1 = crt_parse_decimal_to_extended(param_1,local_2c);
  if (iVar1 == 0) {
    local_18 = 0;
    uVar2 = 0;
  }
  else {
    uVar3 = (uint)((ushort)local_24 & 0x7fff);
    if (uVar3 < 0x43ff) {
      if (uVar3 < 0x3bcd) {
        if ((int)uVar3 < -0x34) {
          crt_set_errno_to_fourteen(extraout_ECX,extraout_EDX);
          return 0;
        }
        crt_extended_to_double(extraout_ECX,&local_18);
        local_10 = local_18;
        local_c = local_14;
        uVar2 = extraout_ECX_00;
        uVar4 = extraout_EDX_00;
        if ((local_14 != 0) && ((local_14 & 0x7ff00000) != 0)) {
          return CONCAT44(local_14,local_18);
        }
      }
      else {
        crt_extended_to_double(extraout_ECX,&local_18);
        uVar2 = extraout_ECX_01;
        uVar4 = extraout_EDX_01;
        if (iVar1 != 3) {
          local_20 = local_18;
          local_1c = local_14;
          if ((local_14 & 0x7ff00000) == 0) {
            crt_set_errno_to_fourteen(extraout_ECX_01,extraout_EDX_01);
            uVar2 = extraout_ECX_02;
            uVar4 = extraout_EDX_02;
          }
          if ((local_1c & 0x7ff00000) != 0x7ff00000) {
            return CONCAT44(local_14,local_18);
          }
        }
      }
      crt_set_errno_to_fourteen(uVar2,uVar4);
      return CONCAT44(local_14,local_18);
    }
    crt_set_errno_to_fourteen(extraout_ECX,extraout_EDX);
    if ((local_24 & 0x8000) != 0) {
      uVar5 = crt_double_negate();
      return uVar5;
    }
    local_18 = DAT_004363d8;
    uVar2 = DAT_004363dc;
  }
  return CONCAT44(uVar2,local_18);
}

/* 00430cd8 | FUN_00430cd8 | verified
 * Multiply memory operands in 80-bit extended precision.
 */
// [UHARC function map]
// Original: FUN_00430cd8 @ 00430cd8
// Responsibility: Multiply memory operands in 80-bit extended precision.
// Module: runtime_math
// Confidence: verified
// Evidence: Loads two extended significands, calls 00430d9e arithmetic core, stores 64-bit mantissa
// and exponent word.; research/ghidra/exports/uharc-unpacked-decomp.c:38814; function index body
// size 42 bytes.
// [/UHARC function map]

void __fastcall crt_extended_multiply(undefined4 param_1,int param_2)

{
  undefined2 uVar1;
  int in_EAX;
  ulonglong *unaff_EBX;
  ulonglong uVar2;
  
  uVar1 = *(undefined2 *)(in_EAX + 8);
  uVar2 = crt_extended_multiply_core(*(uint *)(param_2 + 4),*(uint *)(in_EAX + 4));
  *unaff_EBX = uVar2;
  *(undefined2 *)(unaff_EBX + 1) = uVar1;
  return;
}

/* 00430d9e | FUN_00430d9e | verified
 * Compute extended-precision significand multiplication and normalization.
 */
// [UHARC function map]
// Original: FUN_00430d9e @ 00430d9e
// Responsibility: Compute extended-precision significand multiplication and normalization.
// Module: runtime_math
// Confidence: verified
// Evidence: Four 32-bit partial products, exponent bias 0x3ffe/0x3fff, rounding and special
// values.; research/ghidra/exports/uharc-unpacked-decomp.c:38831; function index body size 433
// bytes.
// [/UHARC function map]

ulonglong __fastcall crt_extended_multiply_core(uint param_1,uint param_2)

{
  longlong lVar1;
  ulonglong uVar2;
  longlong lVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  uint in_EAX;
  byte bVar6;
  ushort uVar8;
  ushort uVar7;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  uint unaff_EBX;
  uint unaff_ESI;
  uint uVar13;
  uint uVar14;
  bool bVar15;
  bool bVar16;
  
  uVar8 = (ushort)unaff_ESI;
  uVar13 = CONCAT22((short)(unaff_ESI >> 0x10),uVar8 + 1);
  if ((0xfffe < uVar8) || (SCARRY2(uVar8,1))) {
    if ((in_EAX == 0) && (((param_2 == 0x80000000 && (unaff_EBX == 0)) && (param_1 == 0)))) {
      return 0xc000000000000000;
    }
    if ((unaff_ESI < 0xffff0000) && (!SCARRY4(unaff_ESI,0x10000))) {
      return CONCAT44(param_2,in_EAX);
    }
    bVar15 = param_2 < param_1;
    bVar16 = param_2 == param_1;
    if (bVar16) {
      bVar15 = in_EAX < unaff_EBX;
    }
    if (bVar15 || bVar16 && in_EAX == unaff_EBX) {
      if ((bVar16 && in_EAX == unaff_EBX) && (in_EAX != 0 || param_2 != 0x80000000)) {
        return CONCAT44(param_2,in_EAX);
      }
      in_EAX = unaff_EBX;
      param_2 = param_1;
    }
    return CONCAT44(param_2,in_EAX);
  }
  if ((0xffff0000 < uVar13) || (SCARRY4(uVar13,0xffff))) {
    if ((unaff_EBX == 0) && ((param_1 == 0x80000000 && (in_EAX == 0 && param_2 == 0)))) {
      param_1 = 0xc0000000;
    }
    return CONCAT44(param_1,unaff_EBX);
  }
  uVar13 = uVar13 - 1;
  if ((in_EAX == 0) && (param_2 == 0)) {
    uVar8 = (ushort)uVar13;
    if ((ushort)(uVar8 * 2) == 0) {
      return 0;
    }
    uVar13 = CONCAT22((short)(uVar13 >> 0x10),(short)(CONCAT12(CARRY2(uVar8,uVar8),uVar8 * 2) >> 1))
    ;
  }
  if (((param_1 == 0) && (unaff_EBX == 0)) && ((uVar13 & 0x7fff0000) == 0)) {
    return 0;
  }
  uVar8 = (ushort)(((int)uVar13 >> 0x10 & 0x80007fffU) +
                  ((int)(uVar13 << 0x10 | uVar13 >> 0x10) >> 0x10 & 0x80007fffU));
  uVar7 = uVar8 + 0xc002;
  if ((uVar8 < 0x3ffe) || (uVar7 < 0x7fff)) {
    if ((short)uVar7 < -0x40) {
      return 0;
    }
    uVar11 = (uint)((ulonglong)in_EAX * (ulonglong)unaff_EBX >> 0x20);
    lVar1 = (ulonglong)param_1 * (ulonglong)in_EAX;
    lVar3 = lVar1 + (ulonglong)uVar11;
    uVar9 = (uint)lVar3;
    uVar14 = (uint)((ulonglong)lVar3 >> 0x20);
    uVar12 = (uint)((ulonglong)unaff_EBX * (ulonglong)param_2 >> 0x20);
    uVar13 = (uint)((ulonglong)unaff_EBX * (ulonglong)param_2);
    uVar10 = uVar9 + uVar13;
    uVar13 = (uint)CARRY4(uVar9,uVar13);
    uVar9 = uVar14 + uVar12;
    uVar2 = (ulonglong)param_2 * (ulonglong)param_1 +
            CONCAT44((uint)CARRY4((uint)((ulonglong)lVar1 >> 0x20),(uint)CARRY4(uVar11,(uint)lVar1))
                     + (uint)(CARRY4(uVar14,uVar12) || CARRY4(uVar9,uVar13)),uVar9 + uVar13);
    uVar13 = (uint)uVar2;
    if (-1 < (longlong)uVar2) {
      bVar15 = CARRY4(uVar10,uVar10);
      uVar10 = uVar10 * 2;
      uVar2 = CONCAT44((int)(uVar2 >> 0x20) * 2 +
                       (uint)(CARRY4(uVar13,uVar13) || CARRY4(uVar13 * 2,(uint)bVar15)),
                       uVar13 * 2 + (uint)bVar15);
      uVar7 = uVar8 + 0xc001;
    }
    uVar5 = uVar2 >> 0x20;
    uVar13 = (uint)uVar2;
    if (CARRY4(uVar10,uVar10)) {
      bVar15 = true;
      if (((uVar10 & 0x7fffffff) == 0) &&
         (bVar15 = (int)((ulonglong)in_EAX * (ulonglong)unaff_EBX) != 0, !bVar15)) {
        bVar15 = (uVar2 & 1) != 0;
      }
      uVar9 = (uint)bVar15;
      uVar4 = uVar2 + uVar9;
      uVar2 = uVar2 + uVar9;
      if (CARRY4((uint)uVar5,(uint)CARRY4(uVar13,uVar9))) {
        uVar2 = CONCAT44((int)(CONCAT14(1,(int)(uVar4 >> 0x20)) >> 1),
                         (int)(CONCAT14((uVar4 & 0x100000000) != 0,(int)uVar4) >> 1));
        uVar7 = uVar7 + 1;
        if (uVar7 == 0x7fff) goto LAB_00430ea6;
      }
    }
    uVar13 = (uint)(uVar2 >> 0x20);
    if ((short)uVar7 < 1) {
      if (uVar7 == 0) {
        bVar6 = 1;
      }
      else {
        bVar6 = -(char)uVar7;
      }
      uVar2 = CONCAT44(uVar13 >> (bVar6 & 0x1f) | 0 << 0x20 - (bVar6 & 0x1f),
                       (uint)uVar2 >> (bVar6 & 0x1f) | uVar13 << 0x20 - (bVar6 & 0x1f));
    }
  }
  else {
LAB_00430ea6:
    uVar2 = 0x8000000000000000;
  }
  return uVar2;
}

/* 00430eb4 | FUN_00430eb4 | verified
 * Divide memory operands in 80-bit extended precision.
 */
// [UHARC function map]
// Original: FUN_00430eb4 @ 00430eb4
// Responsibility: Divide memory operands in 80-bit extended precision.
// Module: runtime_math
// Confidence: verified
// Evidence: Calls 00430f54 on two significands and stores extended result.;
// research/ghidra/exports/uharc-unpacked-decomp.c:38963; function index body size 42 bytes.
// [/UHARC function map]

void __fastcall crt_extended_divide(undefined4 param_1,int param_2)

{
  undefined2 uVar1;
  int in_EAX;
  longlong *unaff_EBX;
  longlong lVar2;
  
  uVar1 = *(undefined2 *)(in_EAX + 8);
  lVar2 = crt_extended_divide_core(*(uint *)(param_2 + 4),*(uint *)(in_EAX + 4));
  *unaff_EBX = lVar2;
  *(undefined2 *)(unaff_EBX + 1) = uVar1;
  return;
}

/* 00430f54 | FUN_00430f54 | verified
 * Compute extended-precision quotient and normalize its significand.
 */
// [UHARC function map]
// Original: FUN_00430f54 @ 00430f54
// Responsibility: Compute extended-precision quotient and normalize its significand.
// Module: runtime_math
// Confidence: verified
// Evidence: Multiword quotient/refinement, exponent difference +0x3fff, zero-divisor and
// infinity/NaN paths.; research/ghidra/exports/uharc-unpacked-decomp.c:38980; function index body
// size 561 bytes.
// [/UHARC function map]

longlong __fastcall crt_extended_divide_core(uint param_1,uint param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  longlong lVar3;
  uint in_EAX;
  int iVar4;
  uint uVar5;
  ushort uVar6;
  uint uVar7;
  uint uVar8;
  uint unaff_EBX;
  short sVar9;
  uint unaff_ESI;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  byte bVar13;
  ushort uVar14;
  ushort uVar15;
  uint uVar16;
  bool bVar17;
  bool bVar18;
  bool bVar19;
  uint local_20;
  uint local_1c;
  
  sVar9 = (short)unaff_ESI;
  uVar10 = CONCAT22((short)(unaff_ESI >> 0x10),sVar9 + 1);
  if ((sVar9 != -1) && (!SCARRY2(sVar9,1))) {
    if ((0xffff0000 < uVar10) || (SCARRY4(uVar10,0xffff))) {
      if ((unaff_EBX == 0) && (param_1 == 0x80000000)) {
        param_1 = 0;
      }
      return CONCAT44(param_1,unaff_EBX);
    }
    uVar10 = uVar10 - 1;
    uVar6 = (ushort)uVar10;
    if (((param_1 == 0) && (unaff_EBX == 0)) && ((uVar10 & 0x7fff0000) == 0)) {
      if (((in_EAX == 0) && (param_2 == 0)) && ((uVar10 & 0x7fff) == 0)) {
        crt_math_infinity_result();
        uVar10 = 0xc0000000;
      }
      else {
        crt_math_infinity_result_alternate();
        uVar10 = 0x80000000;
      }
      return (ulonglong)uVar10 << 0x20;
    }
    if ((in_EAX == 0) && (param_2 == 0)) {
      if ((ushort)(uVar6 * 2) == 0) {
        return 0;
      }
      uVar10 = CONCAT22((short)(uVar10 >> 0x10),
                        (short)(CONCAT12(CARRY2(uVar6,uVar6),uVar6 * 2) >> 1));
    }
    uVar6 = (ushort)(uVar10 >> 0x10) & 0x7fff;
    uVar16 = (int)(uVar10 << 0x10 | uVar10 >> 0x10) >> 0x10 & 0x7fff;
    uVar14 = (ushort)uVar16;
    if (uVar14 == 0) {
      do {
        bVar17 = CARRY4(in_EAX,in_EAX);
        in_EAX = in_EAX * 2;
        param_2 = param_2 * 2 + (uint)bVar17;
        uVar14 = (short)uVar16 - 1;
        uVar16 = (uint)uVar14;
      } while (-1 < (int)param_2);
    }
    if ((uVar10 & 0x7fff0000) == 0) {
      do {
        bVar17 = CARRY4(unaff_EBX,unaff_EBX);
        unaff_EBX = unaff_EBX * 2;
        param_1 = param_1 * 2 + (uint)bVar17;
        uVar6 = uVar6 - 1;
      } while (-1 < (int)param_1);
    }
    uVar15 = (uVar14 - uVar6) + 0x3fff;
    if (((short)uVar15 < 0) || (uVar15 < 0x7fff)) {
      if ((short)uVar15 < -0x40) {
        local_20 = 0;
        uVar10 = 0;
      }
      else {
        bVar17 = param_1 <= param_2;
        uVar10 = param_2;
        if (bVar17) {
          uVar10 = param_2 - param_1;
        }
        uVar1 = CONCAT44(uVar10,in_EAX) / (ulonglong)param_1;
        local_1c = (uint)uVar1;
        uVar2 = (ulonglong)unaff_EBX * (uVar1 & 0xffffffff);
        iVar4 = (int)uVar2;
        lVar3 = (ulonglong)param_1 * (uVar1 & 0xffffffff) + (uVar2 >> 0x20);
        if (bVar17) {
          lVar3 = lVar3 + CONCAT44(param_1,unaff_EBX);
        }
        uVar7 = -iVar4;
        uVar10 = (uint)(iVar4 != 0);
        uVar16 = in_EAX - (uint)lVar3;
        uVar11 = uVar16 - uVar10;
        for (iVar4 = (param_2 - (int)((ulonglong)lVar3 >> 0x20)) -
                     (uint)(in_EAX < (uint)lVar3 || uVar16 < uVar10); iVar4 != 0;
            iVar4 = iVar4 + (uint)(bVar19 || CARRY4(uVar10,(uint)bVar18))) {
          bVar18 = local_1c == 0;
          local_1c = local_1c - 1;
          bVar17 = (bool)(bVar17 ^ bVar18);
          bVar18 = CARRY4(uVar7,unaff_EBX);
          uVar7 = uVar7 + unaff_EBX;
          bVar19 = CARRY4(uVar11,param_1);
          uVar10 = uVar11 + param_1;
          uVar11 = uVar10 + bVar18;
        }
        if (param_1 <= uVar11) {
          uVar11 = uVar11 - param_1;
          bVar18 = 0xfffffffe < local_1c;
          local_1c = local_1c + 1;
          bVar17 = (bool)(bVar17 ^ bVar18);
        }
        uVar1 = CONCAT44(uVar11,uVar7) / (ulonglong)param_1;
        local_20 = (uint)uVar1;
        if (local_20 != 0) {
          uVar2 = (ulonglong)unaff_EBX * (uVar1 & 0xffffffff);
          iVar4 = (int)uVar2;
          lVar3 = (ulonglong)param_1 * (uVar1 & 0xffffffff) + (uVar2 >> 0x20);
          uVar5 = (uint)lVar3;
          uVar8 = -iVar4;
          uVar10 = (uint)(iVar4 != 0);
          uVar16 = uVar7 - uVar5;
          uVar12 = uVar16 - uVar10;
          for (iVar4 = (uVar11 - (int)((ulonglong)lVar3 >> 0x20)) -
                       (uint)(uVar7 < uVar5 || uVar16 < uVar10); iVar4 != 0;
              iVar4 = iVar4 + (uint)(bVar19 || CARRY4(uVar10,(uint)bVar18))) {
            bVar19 = local_20 == 0;
            local_20 = local_20 - 1;
            bVar18 = local_1c < bVar19;
            local_1c = local_1c - bVar19;
            bVar17 = (bool)(bVar17 ^ bVar18);
            bVar18 = CARRY4(uVar8,unaff_EBX);
            uVar8 = uVar8 + unaff_EBX;
            bVar19 = CARRY4(uVar12,param_1);
            uVar10 = uVar12 + param_1;
            uVar12 = uVar10 + bVar18;
          }
        }
        uVar10 = local_1c;
        uVar6 = (uVar14 - uVar6) + 0x3ffe;
        if (bVar17) {
          uVar10 = (uint)(CONCAT14(1,local_1c) >> 1);
          local_20 = (uint)(CONCAT14((local_1c & 1) != 0,local_20) >> 1);
          uVar6 = uVar15;
        }
        if ((short)uVar6 < 1) {
          if (uVar6 == 0) {
            bVar13 = 1;
          }
          else {
            bVar13 = -(char)uVar6;
          }
          local_20 = local_20 >> (bVar13 & 0x1f) | uVar10 << 0x20 - (bVar13 & 0x1f);
          uVar10 = uVar10 >> (bVar13 & 0x1f) | 0 << 0x20 - (bVar13 & 0x1f);
        }
      }
    }
    else {
      uVar10 = 0x80000000;
      local_20 = 0;
    }
    return CONCAT44(uVar10,local_20);
  }
  if ((unaff_ESI < 0xffff0000) && (!SCARRY4(unaff_ESI,0x10000))) {
    return CONCAT44(param_2,in_EAX);
  }
  if ((((in_EAX == 0) && (unaff_EBX == 0)) && (param_2 == 0x80000000)) && (param_1 == 0x80000000)) {
    return -0x4000000000000000;
  }
  bVar17 = param_2 < param_1;
  if (param_2 == param_1) {
    bVar17 = in_EAX < unaff_EBX;
  }
  if (bVar17 || param_2 == param_1 && in_EAX == unaff_EBX) {
    in_EAX = unaff_EBX;
    param_2 = param_1;
  }
  return CONCAT44(param_2,in_EAX);
}

/* 0043110f | FUN_0043110f | verified
 * Classify an 80-bit value as zero, normal, NaN, infinity, or denormal.
 */
// [UHARC function map]
// Original: FUN_0043110f @ 0043110f
// Responsibility: Classify an 80-bit value as zero, normal, NaN, infinity, or denormal.
// Module: runtime_math
// Confidence: verified
// Evidence: Exponent mask 0x7fff; explicit integer bit 0x80000000 distinguishes infinity; returns
// classes 0..4.; research/ghidra/exports/uharc-unpacked-decomp.c:39169; function index body size 80
// bytes.
// [/UHARC function map]

longlong __fastcall crt_classify_extended(undefined4 param_1,uint param_2)

{
  int *in_EAX;
  
  if ((*(ushort *)(in_EAX + 2) & 0x7fff) == 0x7fff) {
    if ((in_EAX[1] == -0x80000000) && (*in_EAX == 0)) {
      return CONCAT44(param_2,3);
    }
    return CONCAT44(param_2,2);
  }
  if ((*(ushort *)(in_EAX + 2) & 0x7fff) != 0) {
    return CONCAT44(param_2,1);
  }
  if ((in_EAX[1] == 0) && (*in_EAX == 0)) {
    return (ulonglong)param_2 << 0x20;
  }
  return CONCAT44(param_2,4);
}

/* 004311b5 | FUN_004311b5 | probable
 * Convert an extended value to signed 32-bit integer.
 */
// [UHARC function map]
// Original: FUN_004311b5 @ 004311b5
// Responsibility: Convert an extended value to signed 32-bit integer.
// Module: runtime_math
// Confidence: probable
// Evidence: Uses exponent bias 0x3ffe and top mantissa bits, sign/rounding handling; returns
// 0x80000000 for out-of-range.; research/ghidra/exports/uharc-unpacked-decomp.c:39191; function
// index body size 108 bytes.
// [/UHARC function map]

int crt_extended_to_int32(void)

{
  byte bVar1;
  uint *in_EAX;
  uint uVar2;
  int iVar3;
  ushort uVar4;
  short sVar5;
  byte bVar6;
  uint uVar7;
  bool bVar8;
  
  uVar4 = (ushort)in_EAX[2] & 0x7fff;
  sVar5 = uVar4 + 0xc002;
  if (uVar4 < 0x3ffe) {
    return 0;
  }
  if ((0x20 < sVar5) || (bVar6 = (byte)sVar5, '\x1f' < (char)bVar6)) {
    return -0x80000000;
  }
  uVar2 = in_EAX[1];
  bVar1 = (byte)((ushort)(CONCAT11(CARRY4(*in_EAX,*in_EAX),*(byte *)((int)in_EAX + 9) >> 1) | 0x1f)
                >> 1);
  if (bVar6 == 0x20) {
    bVar8 = CARRY1(bVar1,bVar1);
    uVar7 = uVar2;
  }
  else {
    uVar7 = 0 << (bVar6 & 0x1f) | uVar2 >> 0x20 - (bVar6 & 0x1f);
    uVar2 = uVar2 << (bVar6 & 0x1f);
    bVar8 = CARRY4(uVar2,uVar2);
  }
  bVar6 = bVar1 * '\x02' & (byte)(CONCAT11(bVar8,0xff) >> 1);
  iVar3 = uVar7 + CARRY1(bVar6,bVar6);
  if (CARRY1(bVar6 * '\x02',bVar6 * '\x02')) {
    iVar3 = -iVar3;
  }
  return iVar3;
}

/* 00431224 | FUN_00431224 | verified
 * Convert signed 32-bit integer to 80-bit extended precision.
 */
// [UHARC function map]
// Original: FUN_00431224 @ 00431224
// Responsibility: Convert signed 32-bit integer to 80-bit extended precision.
// Module: runtime_math
// Confidence: verified
// Evidence: Extracts sign, highest set bit, normalizes mantissa and adds exponent bias 0x3fff.;
// research/ghidra/exports/uharc-unpacked-decomp.c:39234; function index body size 70 bytes.
// [/UHARC function map]

void __fastcall crt_int32_to_extended(undefined4 param_1,undefined4 *param_2)

{
  int iVar1;
  uint in_EAX;
  int iVar2;
  short sVar3;
  
  if ((int)in_EAX < 0) {
    in_EAX = -in_EAX;
    sVar3 = -0x4001;
  }
  else {
    sVar3 = 0x3fff;
  }
  if (in_EAX == 0) {
    iVar2 = 0;
    sVar3 = 0;
  }
  else {
    iVar1 = 0x1f;
    if (in_EAX != 0) {
      for (; in_EAX >> iVar1 == 0; iVar1 = iVar1 + -1) {
      }
    }
    iVar2 = in_EAX << (0x1fU - (char)iVar1 & 0x1f);
    sVar3 = ((ushort)iVar1 & 0xff) + sVar3;
  }
  *param_2 = 0;
  param_2[1] = iVar2;
  *(short *)(param_2 + 2) = sVar3;
  return;
}

/* 0043126c | FUN_0043126c | verified
 * Subtract two memory operands in extended precision.
 */
// [UHARC function map]
// Original: FUN_0043126c @ 0043126c
// Responsibility: Subtract two memory operands in extended precision.
// Module: runtime_math
// Confidence: verified
// Evidence: Calls 004312f0 core, which flips second sign before aligned addition/subtraction, and
// stores extended result.; research/ghidra/exports/uharc-unpacked-decomp.c:39270; function index
// body size 42 bytes.
// [/UHARC function map]

void __fastcall crt_extended_subtract(undefined4 param_1,int param_2)

{
  undefined2 uVar1;
  int in_EAX;
  undefined8 *unaff_EBX;
  undefined8 uVar2;
  
  uVar1 = *(undefined2 *)(in_EAX + 8);
  uVar2 = crt_extended_subtract_core(*(uint *)(param_2 + 4),*(uint *)(in_EAX + 4));
  *unaff_EBX = uVar2;
  *(undefined2 *)(unaff_EBX + 1) = uVar1;
  return;
}

/* 004312f0 | FUN_004312f0 | verified
 * Perform extended-precision subtraction with normalization and rounding.
 */
// WARNING: Removing unreachable block (ram,0x00431333)
// [UHARC function map]
// Original: FUN_004312f0 @ 004312f0
// Responsibility: Perform extended-precision subtraction with normalization and rounding.
// Module: runtime_math
// Confidence: verified
// Evidence: Flips sign via XOR 0x80000000 on packed exponents, aligns significands and
// adds/subtracts with carry and normalization.;
// research/ghidra/exports/uharc-unpacked-decomp.c:39289; function index body size 524 bytes.
// [/UHARC function map]

undefined8 __fastcall crt_extended_subtract_core(uint param_1,uint param_2)

{
  uint uVar1;
  uint in_EAX;
  uint uVar2;
  byte bVar3;
  short sVar4;
  ushort uVar5;
  short sVar6;
  byte bVar9;
  uint uVar7;
  int iVar8;
  uint uVar10;
  uint uVar11;
  uint unaff_EBX;
  uint unaff_ESI;
  uint uVar12;
  ushort uVar13;
  uint uVar14;
  bool bVar15;
  bool bVar16;
  bool bVar17;
  
  sVar4 = (short)unaff_ESI;
  sVar6 = (short)(unaff_ESI >> 0x10);
  uVar14 = CONCAT22(sVar6,sVar4 + 1);
  if ((sVar4 == -1) || (SCARRY2(sVar4,1))) {
    if ((unaff_ESI < 0xffff0000) && (!SCARRY4(unaff_ESI,0x10000))) {
      return CONCAT44(param_2,in_EAX);
    }
    if ((((in_EAX == 0) && (unaff_EBX == 0)) && (param_2 == 0x80000000)) && (param_1 == 0x80000000))
    {
      in_EAX = unaff_EBX;
      if (sVar4 == sVar6) {
        param_2 = 0xc0000000;
      }
    }
    else {
      bVar15 = param_2 < param_1;
      bVar16 = param_2 == param_1;
      if (bVar16) {
        bVar15 = in_EAX < unaff_EBX;
      }
      bVar17 = in_EAX == unaff_EBX;
      if ((bVar15 || bVar16 && bVar17) && (!bVar16 || (bVar17 || !bVar17))) {
        in_EAX = unaff_EBX;
        param_2 = param_1;
      }
    }
    return CONCAT44(param_2,in_EAX);
  }
  if ((0xffff0000 < uVar14) || (SCARRY4(uVar14,0xffff))) {
    return CONCAT44(param_1,unaff_EBX);
  }
  uVar12 = uVar14 - 1 ^ 0x80000000;
  if ((in_EAX == 0) && (param_2 == 0)) {
    uVar5 = (ushort)(uVar14 - 1);
    if ((ushort)(uVar5 * 2) == 0) {
      return CONCAT44(param_1,unaff_EBX);
    }
    uVar12 = CONCAT22((short)(uVar12 >> 0x10),(short)(CONCAT12(CARRY2(uVar5,uVar5),uVar5 * 2) >> 1))
    ;
  }
  if (((param_1 == 0) && (unaff_EBX == 0)) && ((uVar12 & 0x7fff0000) == 0)) {
    return CONCAT44(param_2,in_EAX);
  }
  uVar7 = (int)uVar12 >> 0x10 & 0x80007fff;
  sVar4 = (short)(uVar7 >> 0x10) + ((short)uVar12 >> 0xf & 0x8000U);
  uVar14 = (int)(uVar12 << 0x10 | uVar12 >> 0x10) >> 0x10 & 0x7fff;
  uVar5 = (ushort)(uVar12 >> 0x10) & 0x7fff;
  uVar13 = (ushort)uVar14;
  sVar6 = uVar5 - uVar13;
  iVar8 = CONCAT22(sVar4,sVar6);
  uVar12 = in_EAX;
  uVar10 = param_2;
  if (sVar6 != 0) {
    if (uVar5 < uVar13) {
      iVar8 = CONCAT22(sVar4,-sVar6);
      uVar12 = unaff_EBX;
      uVar10 = param_1;
      unaff_EBX = in_EAX;
      uVar7 = uVar14;
      param_1 = param_2;
    }
    if (0x40 < (ushort)iVar8) {
      return CONCAT44(param_1,unaff_EBX);
    }
  }
  uVar5 = (ushort)iVar8 & 0xff;
  if (iVar8 < 0) {
    uVar5 = CONCAT11(0xff,(char)iVar8);
    bVar15 = unaff_EBX != 0;
    unaff_EBX = -unaff_EBX;
    param_1 = -(uint)bVar15 - param_1;
  }
  uVar14 = 0;
  bVar3 = (byte)uVar5;
  if (bVar3 != 0) {
    if (0x1f < bVar3) {
      uVar14 = (uint)(uVar12 != 0);
      uVar12 = uVar10;
      if (bVar3 == 0x40) {
        uVar14 = uVar14 | uVar10;
        uVar12 = 0;
      }
      uVar10 = 0;
    }
    uVar14 = uVar14 | 0U >> (bVar3 & 0x1f) | uVar12 << 0x20 - (bVar3 & 0x1f);
    uVar12 = uVar12 >> (bVar3 & 0x1f) | uVar10 << 0x20 - (bVar3 & 0x1f);
    uVar10 = uVar10 >> (bVar3 & 0x1f) | 0 << 0x20 - (bVar3 & 0x1f);
  }
  uVar2 = uVar12 + unaff_EBX;
  uVar11 = uVar10 + param_1 + (uint)CARRY4(uVar12,unaff_EBX);
  bVar9 = (char)(uVar5 >> 8) +
          (CARRY4(uVar10,param_1) || CARRY4(uVar10 + param_1,(uint)CARRY4(uVar12,unaff_EBX)));
  if ((char)bVar9 < '\0') {
    if (bVar3 == 0x40) {
      uVar12 = (uint)((uVar14 & 0x7fffffff) != 0);
      bVar15 = CARRY4(uVar2,uVar12);
      uVar2 = uVar2 + uVar12;
      uVar11 = uVar11 + bVar15;
    }
    bVar15 = uVar2 != 0;
    uVar2 = -uVar2;
    uVar11 = -(uint)bVar15 - uVar11;
    bVar9 = 0;
  }
  if (CONCAT31((int3)(uVar2 >> 8),(byte)uVar2 | bVar9) != 0 || uVar11 != 0) {
    uVar5 = (ushort)uVar7;
    uVar7 = uVar7 & 0xffff;
    if (uVar5 != 0) {
      uVar12 = uVar2;
      if (bVar9 == 0) {
        bVar15 = (int)uVar14 < 0;
        uVar14 = uVar14 & 0x7fffffff | (uint)bVar15 << 0x1f;
        do {
          uVar5 = (short)uVar7 - 1;
          uVar7 = (uint)uVar5;
          if (uVar5 == 0) goto LAB_004314e8;
          uVar12 = uVar2 * 2 + (uint)bVar15;
          uVar10 = (uint)(CARRY4(uVar2,uVar2) || CARRY4(uVar2 * 2,(uint)bVar15));
          bVar16 = CARRY4(uVar11,uVar11);
          uVar1 = uVar11 * 2;
          bVar15 = bVar16 || CARRY4(uVar1,uVar10);
          uVar11 = uVar1 + uVar10;
          uVar2 = uVar12;
        } while (!bVar16 && !CARRY4(uVar1,uVar10));
      }
      if (uVar5 != 0x7ffe) {
        uVar10 = (uint)(((ulonglong)uVar11 | 0x100000000) >> 1);
        uVar2 = (uint)(CONCAT14((uVar11 & 1) != 0,uVar12) >> 1);
        uVar11 = uVar10;
        if ((uVar12 & 1) == 0) goto LAB_004314e8;
        bVar15 = CARRY4(uVar14,uVar14);
        if ((uVar14 & 0x7fffffff) == 0) {
          bVar15 = (uVar12 & 2) != 0;
          uVar2 = uVar2 & 0xfffffffe | (uint)bVar15;
        }
        bVar16 = CARRY4(uVar2,(uint)bVar15);
        uVar2 = uVar2 + bVar15;
        uVar14 = (uint)bVar16;
        uVar12 = uVar10 + uVar14;
        uVar11 = uVar12;
        if (!CARRY4(uVar10,uVar14)) goto LAB_004314e8;
        uVar11 = (uint)(CONCAT14(1,uVar12) >> 1);
        uVar2 = (uint)(CONCAT14((uVar12 & 1) != 0,uVar2) >> 1);
        if (uVar5 != 0x7ffd) goto LAB_004314e8;
      }
      uVar2 = 0;
      uVar11 = 0x80000000;
    }
  }
LAB_004314e8:
  return CONCAT44(uVar11,uVar2);
}

/* 00431500 | FUN_00431500 | verified
 * Accumulate decimal digits into a wide integer and normalize as extended precision.
 */
// [UHARC function map]
// Original: FUN_00431500 @ 00431500
// Responsibility: Accumulate decimal digits into a wide integer and normalize as extended
// precision.
// Module: runtime_math
// Confidence: verified
// Evidence: Three-word multiply-by-ten/add-digit loop then 00431562 normalization; called by
// decimal parser.; research/ghidra/exports/uharc-unpacked-decomp.c:39468; function index body size
// 98 bytes.
// [/UHARC function map]

void __fastcall crt_decimal_digits_to_extended(undefined4 param_1,undefined8 *param_2)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  byte *in_EAX;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  bool bVar13;
  bool bVar14;
  bool bVar15;
  undefined8 uVar16;
  
  uVar11 = 0;
  uVar6 = 0;
  uVar12 = 0;
  for (; *in_EAX != 0; in_EAX = in_EAX + 1) {
    bVar13 = CARRY4(uVar12,uVar12);
    bVar14 = CARRY4(uVar6,uVar6);
    uVar5 = uVar6 * 2;
    uVar7 = uVar5 + bVar13;
    uVar1 = (uint)CARRY4(uVar12 * 2,uVar12 * 2);
    uVar8 = uVar7 * 2 + uVar1;
    uVar2 = (uint)CARRY4(uVar12 * 4,uVar12);
    bVar15 = CARRY4(uVar8,uVar6);
    uVar8 = uVar8 + uVar6;
    uVar9 = uVar8 + uVar2;
    uVar6 = uVar12 * 10;
    uVar3 = (uint)CARRY4(uVar12 * 5,uVar12 * 5);
    uVar10 = uVar9 * 2 + uVar3;
    uVar12 = uVar6 + (*in_EAX & 0xf);
    uVar4 = (uint)CARRY4(uVar6,(uint)(*in_EAX & 0xf));
    uVar6 = uVar10 + uVar4;
    uVar11 = (uVar11 * 5 + (uint)(bVar14 || CARRY4(uVar5,(uint)bVar13)) * 2 +
              (uint)(CARRY4(uVar7,uVar7) || CARRY4(uVar7 * 2,uVar1)) +
             (uint)(bVar15 || CARRY4(uVar8,uVar2))) * 2 +
             (uint)(CARRY4(uVar9,uVar9) || CARRY4(uVar9 * 2,uVar3)) + (uint)CARRY4(uVar10,uVar4);
  }
  uVar16 = crt_normalize_wide_integer_mantissa(uVar6,uVar11);
  *param_2 = uVar16;
  *(short *)(param_2 + 1) = (short)in_EAX;
  return;
}

/* 00431562 | FUN_00431562 | probable
 * Normalize a three-word integer for conversion to extended precision.
 */
// [UHARC function map]
// Original: FUN_00431562 @ 00431562
// Responsibility: Normalize a three-word integer for conversion to extended precision.
// Module: runtime_math
// Confidence: probable
// Evidence: Shifts across three 32-bit registers until highest sign bit set; called by 00431500,
// but exponent register result is omitted by decompiler.;
// research/ghidra/exports/uharc-unpacked-decomp.c:39522; function index body size 65 bytes.
// [/UHARC function map]

void __fastcall crt_normalize_wide_integer_mantissa(undefined4 param_1,uint param_2)

{
  uint in_EAX;
  uint uVar1;
  uint uVar2;
  uint unaff_EBP;
  uint uVar3;
  uint uVar4;
  bool bVar5;
  bool bVar6;
  
  if ((in_EAX != 0 || param_2 != 0) || unaff_EBP != 0) {
    uVar1 = in_EAX;
    uVar3 = unaff_EBP;
    if (param_2 == 0) {
      uVar3 = 0;
      uVar1 = unaff_EBP;
      param_2 = in_EAX;
    }
    uVar2 = uVar1;
    uVar4 = uVar3;
    if (param_2 == 0) {
      uVar4 = 0;
      uVar2 = uVar3;
      param_2 = uVar1;
    }
    for (; -1 < (int)param_2; param_2 = param_2 * 2 + (uint)(bVar6 || CARRY4(uVar1,(uint)bVar5))) {
      bVar5 = CARRY4(uVar4,uVar4);
      uVar4 = uVar4 * 2;
      bVar6 = CARRY4(uVar2,uVar2);
      uVar1 = uVar2 * 2;
      uVar2 = uVar1 + bVar5;
    }
  }
  return;
}

/* 004315b0 | FUN_004315b0 | verified
 * Toggle the sign of a nonzero binary64 bit pattern.
 */
// [UHARC function map]
// Original: FUN_004315b0 @ 004315b0
// Responsibility: Toggle the sign of a nonzero binary64 bit pattern.
// Module: runtime_math
// Confidence: verified
// Evidence: Canonical PE tests EDX then EAX; unless both are zero, XOR EDX,0x80000000; returns
// result in EDX:EAX. Used by strtod for negative overflow.;
// research/ghidra/exports/uharc-unpacked-decomp.c:39562; function index body size 15 bytes.
// [/UHARC function map]

void crt_double_negate(void)

{
  return;
}

/* 004315c0 | FUN_004315c0 | verified
 * Round and convert 80-bit extended precision to binary64.
 */
// [UHARC function map]
// Original: FUN_004315c0 @ 004315c0
// Responsibility: Round and convert 80-bit extended precision to binary64.
// Module: runtime_math
// Confidence: verified
// Evidence: Rounds discarded 11 mantissa bits, rebiases exponent by -0x3c00, handles
// underflow/overflow and stores two dwords.; research/ghidra/exports/uharc-unpacked-decomp.c:39570;
// function index body size 209 bytes.
// [/UHARC function map]

void __fastcall crt_extended_to_double(undefined4 param_1,uint *param_2)

{
  bool bVar1;
  uint *in_EAX;
  uint uVar2;
  uint uVar3;
  byte bVar4;
  ushort uVar5;
  ushort uVar6;
  undefined2 uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  bool bVar11;
  
  uVar7 = (undefined2)((uint)param_1 >> 0x10);
  uVar3 = CONCAT22(uVar7,(short)in_EAX[2]);
  uVar8 = in_EAX[1];
  uVar2 = *in_EAX;
  uVar10 = 0xfffff800;
  if ((int)(uVar2 << 0x15) < 0) {
    if ((uVar2 & 0x3ff) == 0) {
      uVar10 = 0xfffff000;
    }
    bVar11 = 0xfffff7ff < uVar2;
    uVar2 = uVar2 + 0x800;
    bVar1 = CARRY4(uVar8,(uint)bVar11);
    uVar8 = uVar8 + bVar11;
    if (bVar1) {
      uVar8 = 0x80000000;
      uVar3 = CONCAT22(uVar7,(short)in_EAX[2] + 1);
    }
  }
  uVar2 = uVar2 & uVar10;
  uVar5 = (ushort)uVar3;
  uVar9 = uVar3 & 0xffff7fff;
  uVar7 = (undefined2)(uVar9 >> 0x10);
  uVar6 = (short)uVar9 + 0xc400;
  if (uVar6 < 0x7ff) {
    if (uVar6 == 0) {
      uVar2 = uVar2 >> 0xc | uVar8 << 0x14;
      uVar8 = (uVar8 & 0x7fffffff) >> 0xb;
    }
    else {
      uVar2 = uVar2 >> 0xb | uVar8 << 0x15;
      uVar8 = (uVar8 & 0x7fffffff) >> 10 | CONCAT22(uVar7,uVar6) << 0x15;
    }
    uVar8 = (uint)(CONCAT14(CARRY2(uVar5,uVar5),uVar8) >> 1);
  }
  else if (uVar6 < 0xc400) {
    uVar2 = uVar2 >> 0xb | uVar8 << 0x15;
    uVar8 = (uint)(CONCAT14(CARRY2(uVar5,uVar5),(uVar8 & 0x7fffffff) >> 10) >> 1) | 0x7ff00000;
    if (uVar6 != 0x43ff) {
      crt_math_error_infinity_result(CONCAT22(uVar7,uVar6),uVar8);
    }
  }
  else if ((short)uVar6 < -0x34) {
    uVar2 = 0;
    uVar8 = (uint)((int)(uVar3 << 0x10) < 0) << 0x1f;
  }
  else {
    bVar4 = -((char)uVar9 + -0xc);
    uVar3 = uVar2;
    uVar9 = uVar8;
    if (0x1f < bVar4) {
      bVar4 = bVar4 - 0x20;
      uVar9 = 0;
      uVar3 = uVar8;
      uVar10 = uVar2;
    }
    uVar8 = uVar10 >> (bVar4 & 0x1f) | uVar3 << 0x20 - (bVar4 & 0x1f);
    uVar10 = uVar3 >> (bVar4 & 0x1f) | uVar9 << 0x20 - (bVar4 & 0x1f);
    uVar8 = (uint)CARRY4(uVar8,uVar8);
    uVar2 = uVar10 + uVar8;
    uVar8 = (uVar9 >> (bVar4 & 0x1f)) + (uint)CARRY4(uVar10,uVar8);
  }
  *param_2 = uVar2;
  param_2[1] = uVar8;
  return;
}
