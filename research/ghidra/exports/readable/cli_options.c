/* Ghidra analysis only: inferred types/calling conventions; not native build input. */
#include "types.h"

/* 00402140 | FUN_00402140 | verified
 * Parse one command-line switch and update archive/compression options.
 */
// [UHARC function map]
// Original: FUN_00402140 @ 00402140
// Responsibility: Parse one command-line switch and update archive/compression options.
// Module: cli_options
// Confidence: verified
// Evidence: Character dispatch handles -, ?, SFX, IDLE, password, display, memory, attribute and
// recursion options; numeric values use 0040d3b0.;
// research/ghidra/exports/uharc-unpacked-decomp.c:2487; function index body size 2867 bytes.
// [/UHARC function map]

ulonglong __fastcall cli_parse_option(undefined4 param_1,uint param_2)

{
  byte bVar1;
  char *in_EAX;
  uint uVar2;
  uint uVar3;
  undefined3 uVar5;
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
  char extraout_DL;
  char cVar6;
  char extraout_DL_00;
  undefined4 uVar7;
  undefined4 uVar8;
  char *pcVar9;
  char *pcVar10;
  undefined8 uVar11;
  longlong lVar12;
  
  uVar11 = crt_toupper_ascii();
  uVar7 = (undefined4)((ulonglong)uVar11 >> 0x20);
  uVar2 = (uint)uVar11;
  uVar5 = (undefined3)((ulonglong)uVar11 >> 8);
  if (uVar2 < 0x49) {
    if (uVar2 < 0x40) {
      if (uVar2 < 0x2d) {
        if (uVar2 == 0x21) {
          DAT_0043700b = in_EAX[2];
          uVar2 = 0;
          if ((DAT_0043700b != '\0') && (in_EAX[3] != '\0')) {
            return (ulonglong)param_2 << 0x20;
          }
          goto LAB_0040217d;
        }
      }
      else if (uVar2 < 0x2e) {
        uVar2 = crt_toupper_ascii();
        uVar5 = (undefined3)(uVar2 >> 8);
        if (uVar2 < 0x45) {
          if (uVar2 == 0) {
            DAT_00436fdd = 1;
            return CONCAT44(param_2,1);
          }
          if (uVar2 == 0x41) {
            DAT_00436fdc = 1;
            DAT_00436fd1 = 0;
            DAT_00436fd4 = 0;
            DAT_00436fd2 = 0;
            DAT_00436fd3 = 0;
            DAT_00436fd5 = 0;
            return CONCAT44(param_2,(uint)(in_EAX[3] == '\0'));
          }
        }
        else {
          if (uVar2 < 0x46) {
            DAT_00436fd4 = 0;
            return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[3] == '\0'));
          }
          if (uVar2 < 0x50) {
            if (uVar2 == 0x4b) {
              DAT_00436fd2 = 0;
              return CONCAT44(param_2,(uint)(in_EAX[3] == '\0'));
            }
          }
          else {
            if (uVar2 < 0x51) {
              DAT_00436fd3 = 0;
              return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[3] == '\0')) & 0xffffffffffff00ff;
            }
            if (uVar2 == 0x54) {
              DAT_00436fd5 = 0;
              return CONCAT44(param_2,(uint)(in_EAX[3] == '\0'));
            }
          }
        }
      }
      else if (uVar2 == 0x3f) {
        DAT_00436fcc = 0;
        return CONCAT44(param_2,1);
      }
      goto LAB_004021a2;
    }
    if (0x40 < uVar2) {
      if (uVar2 < 0x42) {
        uVar3 = crt_toupper_ascii();
        if (0x42 < uVar3) {
          if (uVar3 < 0x44) {
            bVar1 = in_EAX[3];
            uVar5 = (undefined3)(uVar3 >> 8);
            uVar2 = CONCAT31(uVar5,bVar1);
            if (bVar1 < 0x2b) {
              if (bVar1 == 0) {
                DAT_00436fda = 1;
                return CONCAT44(param_2,CONCAT31(uVar5,1));
              }
LAB_00402463:
              return CONCAT44(param_2,uVar2) & 0xffffffffffffff00;
            }
            if (bVar1 < 0x2c) {
              DAT_00436fda = 1;
            }
            else {
              if (bVar1 != 0x2d) goto LAB_00402463;
              uVar2 = uVar3 & 0xffff0000;
              DAT_00436fda = 0;
            }
            return CONCAT44(param_2,CONCAT31((int3)(uVar2 >> 8),in_EAX[4] == '\0'));
          }
          if (uVar3 == 0x45) {
            do {
              while( true ) {
                do {
                  while( true ) {
                    uVar11 = crt_toupper_ascii();
                    uVar2 = (uint)uVar11;
                    pcVar10 = in_EAX + (int)((ulonglong)uVar11 >> 0x20);
                    if (uVar2 < 0x48) {
                      if (uVar2 != 0x41) goto LAB_00402463;
                      if (*pcVar10 == '-') {
                        DAT_00437009 = DAT_00437009 | 0x20;
                      }
                      else {
                        DAT_00437008 = DAT_00437008 | 0x20;
                      }
                    }
                    else if (uVar2 < 0x49) {
                      if (*pcVar10 == '-') {
                        DAT_00437009 = DAT_00437009 | 2;
                      }
                      else {
                        DAT_00437008 = DAT_00437008 | 2;
                      }
                    }
                    else {
                      if (uVar2 < 0x52) goto LAB_00402463;
                      if (uVar2 < 0x53) {
                        if (*pcVar10 == '-') {
                          DAT_00437009 = DAT_00437009 | 1;
                        }
                        else {
                          DAT_00437008 = DAT_00437008 | 1;
                        }
                      }
                      else {
                        if (uVar2 != 0x53) goto LAB_00402463;
                        if (*pcVar10 == '-') {
                          DAT_00437009 = DAT_00437009 | 4;
                        }
                        else {
                          DAT_00437008 = DAT_00437008 | 4;
                        }
                      }
                    }
                    uVar11 = crt_toupper_ascii();
                    uVar3 = (uint)uVar11;
                    uVar5 = (undefined3)((ulonglong)uVar11 >> 8);
                    if (0x40 < uVar3) break;
                    if (uVar3 < 0x2b) {
                      if (uVar3 == 0) {
                        return CONCAT44(param_2,1);
                      }
                      goto LAB_004025bb;
                    }
                    if ((0x2b < uVar3) && (uVar3 != 0x2d)) {
                      return (ulonglong)CONCAT43(param_2,uVar5) << 8;
                    }
                    if (in_EAX[(int)((ulonglong)uVar11 >> 0x20) + 1] == '\0') {
                      return CONCAT44(param_2,CONCAT31((int3)((uint)(in_EAX + (int)((ulonglong)
                                                                                    uVar11 >> 0x20)
                                                                              + 1) >> 8),1));
                    }
                  }
                } while (uVar3 < 0x42);
                if (uVar3 < 0x52) break;
                if ((0x52 < uVar3) && (uVar3 != 0x53)) {
                  return (ulonglong)CONCAT43(param_2,uVar5) << 8;
                }
              }
            } while (uVar3 == 0x48);
          }
        }
LAB_004025bb:
        return CONCAT44(param_2,uVar3) & 0xffffffffffffff00;
      }
      if (uVar2 < 0x43) {
        uVar11 = crt_toupper_ascii();
        uVar8 = (undefined4)((ulonglong)uVar11 >> 0x20);
        uVar7 = extraout_ECX_02;
        if ((int)uVar11 == 0x50) {
          uVar11 = crt_toupper_ascii();
          uVar8 = (undefined4)((ulonglong)uVar11 >> 0x20);
          uVar7 = extraout_ECX_04;
          if ((int)uVar11 == 0x42) {
            bVar1 = in_EAX[4];
            uVar2 = 0;
            if (0x2a < bVar1) {
              if (bVar1 < 0x2c) {
                DAT_00436fe9 = 1;
              }
              else {
                if (bVar1 != 0x2d) goto LAB_00402625;
                DAT_00436fe9 = 0;
              }
              return CONCAT44(param_2,(uint)(in_EAX[5] == '\0'));
            }
            if (bVar1 == 0) {
              DAT_00436fe9 = 1;
              return CONCAT44(param_2,1);
            }
            goto LAB_00402625;
          }
        }
        if ((in_EAX[2] != '0') || (in_EAX[3] != '\0')) {
          uVar11 = crt_atoi(uVar7,uVar8);
          uVar8 = (undefined4)((ulonglong)uVar11 >> 0x20);
          uVar2 = 0;
          uVar7 = extraout_ECX_03;
          if ((int)uVar11 == 0) goto LAB_00402625;
        }
        uVar11 = crt_atoi(uVar7,uVar8);
        DAT_00436ffc = (int)uVar11 << 10;
        return CONCAT44(param_2,CONCAT31((int3)((uint)DAT_00436ffc >> 8),1));
      }
      if (0x43 < uVar2) {
        if (uVar2 < 0x45) {
          uVar2 = crt_toupper_ascii();
          if (uVar2 < 0x31) {
            cVar6 = extraout_DL;
            if (uVar2 != 0x30) goto LAB_00402625;
          }
          else {
            cVar6 = extraout_DL;
            if (0x31 < uVar2) {
              if (uVar2 != 0x32) goto LAB_00402625;
              cVar6 = extraout_DL + '\x01';
            }
            cVar6 = cVar6 + '\x01';
          }
          uVar5 = (undefined3)(uVar2 >> 8);
          if (in_EAX[3] == '\0') {
            DAT_00436ff1 = cVar6;
            return CONCAT44(param_2,CONCAT31(uVar5,1));
          }
          if ((in_EAX[3] == '+') && (in_EAX[4] == '\0')) {
            DAT_00436ff1 = cVar6;
            if (cVar6 != '\0') {
              DAT_00436fdb = 1;
              return CONCAT44(param_2,CONCAT31(uVar5,1));
            }
            goto LAB_0040217d;
          }
        }
        else {
          if (uVar2 != 0x45) goto LAB_004021a2;
          uVar2 = crt_toupper_ascii();
          if (uVar2 == 0x44) {
            bVar1 = in_EAX[3];
            uVar2 = 0;
            if (bVar1 < 0x2b) {
              if (bVar1 == 0) {
                DAT_0043700a = 2;
                return CONCAT44(param_2,1);
              }
            }
            else {
              if (bVar1 < 0x2c) {
                DAT_0043700a = 2;
                return CONCAT44(param_2,(uint)(in_EAX[4] == '\0'));
              }
              if (bVar1 == 0x2d) {
                DAT_0043700a = 0;
                return CONCAT44(param_2,(uint)(in_EAX[4] == '\0'));
              }
            }
          }
        }
LAB_00402625:
        return CONCAT44(param_2,uVar2) & 0xffffffffffffff00;
      }
      goto LAB_004021a2;
    }
    DAT_0043700c = in_EAX[2];
    uVar2 = CONCAT31(uVar5,DAT_0043700c);
    if (DAT_0043700c == '\0') {
      return CONCAT44(param_2,CONCAT31(uVar5,1));
    }
    if (in_EAX[3] != '\0') goto LAB_00402463;
LAB_0040217d:
    return CONCAT44(param_2,CONCAT31((int3)(uVar2 >> 8),1));
  }
  if (uVar2 < 0x4a) {
    iVar4 = crt_toupper_ascii();
    if (((iVar4 == 0x44) && (iVar4 = crt_toupper_ascii(), iVar4 == 0x4c)) &&
       (iVar4 = crt_toupper_ascii(), iVar4 == 0x45)) {
      bVar1 = in_EAX[5];
      iVar4 = 0;
      if (bVar1 < 0x2b) {
        if (bVar1 == 0) {
          DAT_00436fed = 1;
          return CONCAT44(param_2,1);
        }
      }
      else {
        if (bVar1 < 0x2c) {
          DAT_00436fed = 1;
          return CONCAT44(param_2,(uint)(in_EAX[6] == '\0'));
        }
        if (bVar1 == 0x2d) {
          DAT_00436fed = 0;
          return CONCAT44(param_2,(uint)(in_EAX[6] == '\0'));
        }
      }
    }
    return CONCAT44(param_2,iVar4) & 0xffffffffffffff00;
  }
  if (0x51 < uVar2) {
    if (uVar2 < 0x53) {
      bVar1 = in_EAX[2];
      uVar2 = CONCAT31(uVar5,bVar1);
      if (bVar1 < 0x2b) {
        if (bVar1 == 0) {
          DAT_00436fcd = 1;
          return CONCAT44(param_2,CONCAT31(uVar5,1));
        }
      }
      else {
        if (bVar1 < 0x2c) {
          DAT_00436fcd = 1;
          return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[3] == '\0'));
        }
        if (bVar1 == 0x2d) {
          DAT_00436fcd = 0;
          return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[3] == '\0'));
        }
      }
      goto LAB_004029d2;
    }
    if (uVar2 < 0x54) {
      iVar4 = crt_toupper_ascii();
      if ((iVar4 == 0x46) && (iVar4 = crt_toupper_ascii(), iVar4 == 0x58)) {
        if (in_EAX[4] == '\0') {
          pcVar10 = s_UHARCSFX_EXE_0043582c;
        }
        else {
          pcVar10 = in_EAX + 4;
        }
        pcVar9 = &DAT_00448e8c;
        do {
          cVar6 = *pcVar10;
          *pcVar9 = cVar6;
          if (cVar6 == '\0') break;
          cVar6 = pcVar10[1];
          pcVar10 = pcVar10 + 2;
          pcVar9[1] = cVar6;
          pcVar9 = pcVar9 + 2;
        } while (cVar6 != '\0');
        DAT_00437090 = 1;
        return CONCAT44(param_2,1);
      }
    }
    else {
      if (uVar2 < 0x55) {
        pcVar10 = &DAT_00448a6c;
        do {
          cVar6 = in_EAX[2];
          *pcVar10 = cVar6;
          if (cVar6 == '\0') break;
          cVar6 = in_EAX[3];
          pcVar10[1] = cVar6;
          pcVar10 = pcVar10 + 2;
          in_EAX = in_EAX + 2;
        } while (cVar6 != '\0');
        DAT_00436fd8 = 1;
        uVar2 = 0xffffffff;
        pcVar10 = &DAT_00448a6c;
        do {
          if (uVar2 == 0) break;
          uVar2 = uVar2 - 1;
          cVar6 = *pcVar10;
          pcVar10 = pcVar10 + 1;
        } while (cVar6 != '\0');
        uVar2 = ~uVar2;
        iVar4 = uVar2 - 1;
        if (iVar4 == 0) {
          return (ulonglong)param_2 << 0x20;
        }
        if (*(char *)(uVar2 + 0x448a6a) == '\\') {
          iVar4 = uVar2 - 2;
          *(undefined1 *)(uVar2 + 0x448a6a) = 0;
        }
        return CONCAT44(param_2,CONCAT31((int3)((uint)iVar4 >> 8),iVar4 != 0));
      }
      if (uVar2 < 0x56) goto LAB_004021a2;
      if (uVar2 < 0x57) {
        iVar4 = crt_toupper_ascii();
        if (iVar4 == 0x4d) {
          bVar1 = in_EAX[3];
          iVar4 = 0;
          if (bVar1 < 0x2b) {
            if (bVar1 == 0) {
              DAT_00437318 = bVar1;
              return CONCAT44(param_2,1);
            }
          }
          else {
            if (bVar1 < 0x2c) {
              DAT_00437318 = 0;
              return CONCAT44(param_2,(uint)(in_EAX[4] == '\0'));
            }
            if (bVar1 == 0x2d) {
              DAT_00437318 = 1;
              return CONCAT44(param_2,(uint)(in_EAX[4] == '\0'));
            }
          }
        }
      }
      else {
        if (uVar2 != 0x59) goto LAB_004021a2;
        bVar1 = in_EAX[2];
        iVar4 = 0;
        if (bVar1 < 0x2b) {
          if (bVar1 == 0) {
            DAT_00436fe2 = 1;
            return CONCAT44(param_2,1);
          }
        }
        else {
          if (bVar1 < 0x2c) {
            DAT_00436fe2 = 1;
            return CONCAT44(param_2,(uint)(in_EAX[3] == '\0'));
          }
          if (bVar1 == 0x2d) {
            DAT_00436fe2 = 0;
            return CONCAT44(param_2,(uint)(in_EAX[3] == '\0'));
          }
        }
      }
    }
    return CONCAT44(param_2,iVar4) & 0xffffffffffffff00;
  }
  if (uVar2 < 0x4d) {
    if (uVar2 == 0x4c) {
      iVar4 = crt_toupper_ascii();
      return CONCAT44(param_2,CONCAT31((int3)((uint)iVar4 >> 8),iVar4 == 0x47));
    }
LAB_004021a2:
    return CONCAT44(param_2,uVar2) & 0xffffffffffffff00;
  }
  if (uVar2 < 0x4e) {
    if ((in_EAX[2] != '0') || (uVar8 = extraout_ECX, in_EAX[3] != '\0')) {
      uVar11 = crt_atoi(extraout_ECX,uVar7);
      uVar7 = (undefined4)((ulonglong)uVar11 >> 0x20);
      uVar8 = extraout_ECX_00;
      if ((int)uVar11 == 0) {
        uVar2 = crt_toupper_ascii();
        if (uVar2 < 0x52) {
          if (0x43 < uVar2) {
            if (uVar2 < 0x45) {
              uVar11 = crt_toupper_ascii();
              uVar7 = (undefined4)((ulonglong)uVar11 >> 0x20);
              uVar2 = (uint)uVar11;
              if (uVar2 < 0x47) {
                if (0x41 < uVar2) {
LAB_00402881:
                  cVar6 = crt_toupper_ascii();
                  DAT_00436ff8 = 1 << (cVar6 + 0xbfU & 0x1f);
                  return CONCAT44(param_2,CONCAT31((int3)((uint)DAT_00436ff8 >> 8),in_EAX[4] == '\0'
                                                  ));
                }
                uVar5 = (undefined3)((ulonglong)uVar11 >> 8);
                if (uVar2 < 0x2b) {
                  if (uVar2 == 0) {
                    DAT_00436fd0 = 1;
                    return CONCAT44(param_2,1);
                  }
                }
                else {
                  if (uVar2 < 0x2c) {
                    DAT_00436fd0 = 1;
                    return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[4] == '\0'));
                  }
                  if (0x2c < uVar2) {
                    if (uVar2 < 0x2e) {
                      DAT_00436fd0 = 0;
                      return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[4] == '\0'));
                    }
                    if (uVar2 == 0x41) goto LAB_00402881;
                  }
                }
              }
              else if (((((uVar2 < 0x48) || (uVar2 < 0x4c)) || (uVar2 < 0x4d)) ||
                       ((uVar2 < 0x4e || (uVar2 < 0x4f)))) || ((uVar2 < 0x50 || (uVar2 == 0x50))))
              goto LAB_00402881;
              if ((in_EAX[3] != '0') || (uVar8 = extraout_ECX_05, in_EAX[4] != '\0')) {
                uVar11 = crt_atoi(extraout_ECX_05,uVar7);
                uVar7 = (undefined4)((ulonglong)uVar11 >> 0x20);
                uVar2 = 0;
                uVar8 = extraout_ECX_06;
                if ((int)uVar11 == 0) goto LAB_00402877;
              }
              uVar11 = crt_atoi(uVar8,uVar7);
              DAT_00436ff8 = (int)uVar11;
              return CONCAT44(param_2,CONCAT31((int3)((ulonglong)uVar11 >> 8),1));
            }
            if (uVar2 == 0x4d) {
              bVar1 = in_EAX[3];
              uVar2 = 0;
              if (bVar1 < 0x2b) {
                if (bVar1 == 0) {
                  DAT_00436fd1 = 1;
                  return CONCAT44(param_2,1);
                }
              }
              else {
                if (bVar1 < 0x2c) {
                  DAT_00436fd1 = 1;
                  return CONCAT44(param_2,(uint)(in_EAX[4] == '\0'));
                }
                if (bVar1 == 0x2d) {
                  DAT_00436fd1 = 0;
                  return CONCAT44(param_2,(uint)(in_EAX[4] == '\0'));
                }
              }
            }
          }
        }
        else {
          if (uVar2 < 0x53) {
            DAT_00436ff4 = 7;
            return CONCAT44(param_2,CONCAT31(CONCAT21((short)(uVar2 >> 0x10),in_EAX[3]),
                                             in_EAX[3] == '\0'));
          }
          if (uVar2 < 0x58) {
            if (uVar2 == 0x57) {
              DAT_00436ff4 = 6;
              return CONCAT44(param_2,(uint)(in_EAX[3] == '\0'));
            }
          }
          else {
            if (uVar2 < 0x59) {
              DAT_00436ff4 = 4;
              return CONCAT44(param_2,CONCAT31((int3)(uVar2 >> 8),in_EAX[3] == '\0'));
            }
            if (uVar2 == 0x5a) {
              DAT_00436ff4 = 5;
              return CONCAT44(param_2,CONCAT31(5,in_EAX[3] == '\0'));
            }
          }
        }
LAB_00402877:
        return CONCAT44(param_2,uVar2) & 0xffffffffffffff00;
      }
    }
    DAT_00436ff4 = 0;
    uVar11 = crt_atoi(uVar8,uVar7);
    DAT_00436ff3 = (char)uVar11;
    return CONCAT44(param_2,CONCAT31((int3)((ulonglong)uVar11 >> 8),1));
  }
  if (uVar2 < 0x4f) goto LAB_004021a2;
  if (0x4f < uVar2) {
    if (uVar2 != 0x50) goto LAB_004021a2;
    uVar11 = crt_toupper_ascii();
    uVar3 = (uint)((ulonglong)uVar11 >> 0x20);
    uVar2 = (uint)uVar11;
    uVar5 = (undefined3)((ulonglong)uVar11 >> 8);
    cVar6 = (char)((ulonglong)uVar11 >> 0x20);
    if (uVar2 < 0x48) {
      if (uVar2 < 0x45) {
        if (uVar2 != 0x2d) goto LAB_004029d2;
      }
      else if (uVar2 < 0x46) {
        uVar3 = (uint)(byte)(cVar6 + 2);
      }
      else {
        if (uVar2 != 0x46) goto LAB_004029d2;
        uVar3 = (uint)(byte)(cVar6 + 3);
      }
    }
    else {
      if (uVar2 < 0x49) {
        bVar1 = in_EAX[3];
        uVar2 = CONCAT31(uVar5,bVar1);
        if (bVar1 < 0x2b) {
          if (bVar1 == 0) {
            DAT_00436fcf = 1;
            return CONCAT44(param_2,CONCAT31(uVar5,1));
          }
        }
        else {
          if (bVar1 < 0x2c) {
            DAT_00436fcf = 1;
            return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[4] == '\0'));
          }
          if (bVar1 == 0x2d) {
            DAT_00436fcf = cVar6;
            return CONCAT44(param_2,CONCAT31(uVar5,in_EAX[4] == '\0'));
          }
        }
        goto LAB_004029d2;
      }
      if (0x56 < uVar2) {
        if (uVar2 < 0x58) {
          if (in_EAX[3] == '\0') {
            lVar12 = cli_prompt_and_confirm_password(extraout_ECX_01,uVar3);
            PTR_s_UHARC_Default_Password_00437000 = (undefined *)lVar12;
            uVar7 = extraout_ECX_07;
          }
          else {
            PTR_s_UHARC_Default_Password_00437000 = in_EAX + 3;
            uVar7 = extraout_ECX_01;
          }
          if (PTR_s_UHARC_Default_Password_00437000 == (undefined *)0x0) {
            cli_report_error_and_exit(uVar7);
          }
          iVar4 = -1;
          pcVar10 = PTR_s_UHARC_Default_Password_00437000;
          do {
            if (iVar4 == 0) break;
            iVar4 = iVar4 + -1;
            cVar6 = *pcVar10;
            pcVar10 = pcVar10 + 1;
          } while (cVar6 != '\0');
          DAT_00436fce = iVar4 != -2;
          uVar2 = 0;
          if (!(bool)DAT_00436fce) {
            PTR_s_UHARC_Default_Password_00437000 = s_UHARC_Default_Password_00436414;
            return CONCAT44(param_2,1);
          }
          goto LAB_0040217d;
        }
        if (uVar2 == 0x58) {
          DAT_00436fe3 = in_EAX[3] == '\0';
          return CONCAT44(param_2,(uint)(in_EAX[3] == '\0'));
        }
        goto LAB_004029d2;
      }
      if (uVar2 != 0x52) goto LAB_004029d2;
      uVar3 = (uint)(byte)(cVar6 + 1);
    }
    if (in_EAX[3] == '\0') {
      if (DAT_00436fcc != '\x02') {
        DAT_00436ff2 = (char)uVar3;
        return CONCAT44(param_2,CONCAT31(uVar5,1));
      }
      goto LAB_0040217d;
    }
    goto LAB_004029d2;
  }
  uVar2 = crt_toupper_ascii();
  if (uVar2 < 0x2b) {
    if (uVar2 == 0) {
      DAT_00436ff0 = 2;
      return CONCAT44(param_2,1);
    }
    goto LAB_004029d2;
  }
  if (uVar2 < 0x2c) {
    cVar6 = extraout_DL_00 + '\x01';
LAB_004029b0:
    cVar6 = cVar6 + '\x01';
  }
  else {
    if (uVar2 < 0x2d) goto LAB_004029d2;
    cVar6 = extraout_DL_00;
    if (0x2d < uVar2) {
      if (uVar2 != 0x50) goto LAB_004029d2;
      goto LAB_004029b0;
    }
  }
  if (in_EAX[3] == '\0') {
    DAT_00436ff0 = cVar6;
    return CONCAT44(param_2,CONCAT31((int3)(uVar2 >> 8),1));
  }
LAB_004029d2:
  return CONCAT44(param_2,uVar2) & 0xffffffffffffff00;
}

/* 00402c80 | FUN_00402c80 | verified
 * Parse the command, command-line arguments, environment options, and file specifications.
 */
// [UHARC function map]
// Original: FUN_00402c80 @ 00402c80
// Responsibility: Parse the command, command-line arguments, environment options, and file
// specifications.
// Module: cli_options
// Confidence: verified
// Evidence: CharToOemA, getenv-like 0040d960 with UHARC_OPT, tokenization 0040d9c0, command letter
// dispatch and repeated 00402140 option parsing.;
// research/ghidra/exports/uharc-unpacked-decomp.c:3175; function index body size 3415 bytes.
// [/UHARC function map]

void __fastcall cli_parse_arguments_and_environment(undefined4 param_1,undefined4 *param_2)

{
  char cVar1;
  byte bVar2;
  bool bVar3;
  undefined8 uVar4;
  undefined *puVar5;
  int in_EAX;
  byte *pbVar6;
  int iVar7;
  undefined1 *puVar8;
  int *piVar9;
  undefined4 *puVar10;
  HANDLE hProcess;
  undefined4 extraout_ECX;
  undefined4 extraout_ECX_00;
  undefined4 extraout_ECX_01;
  undefined4 extraout_ECX_02;
  undefined4 extraout_ECX_03;
  undefined4 extraout_ECX_04;
  undefined4 extraout_ECX_05;
  void *pvVar11;
  int extraout_ECX_06;
  void *extraout_ECX_07;
  undefined4 extraout_ECX_08;
  undefined4 extraout_ECX_09;
  void *extraout_ECX_10;
  undefined4 extraout_ECX_11;
  void *extraout_ECX_12;
  void *this;
  int *extraout_ECX_13;
  int *extraout_ECX_14;
  int extraout_ECX_15;
  undefined4 extraout_ECX_16;
  void *extraout_ECX_17;
  int *extraout_ECX_18;
  int *extraout_ECX_19;
  undefined4 extraout_ECX_20;
  int *extraout_ECX_21;
  void *this_00;
  undefined4 extraout_ECX_22;
  void *extraout_ECX_23;
  int *extraout_ECX_24;
  char *this_01;
  char *extraout_ECX_25;
  uint3 uVar12;
  undefined4 extraout_ECX_26;
  int *extraout_ECX_27;
  undefined4 extraout_ECX_28;
  undefined4 extraout_ECX_29;
  int extraout_ECX_30;
  char *extraout_ECX_31;
  char *extraout_ECX_32;
  int *extraout_ECX_33;
  int *extraout_ECX_34;
  int *extraout_ECX_35;
  int *extraout_ECX_36;
  int *extraout_ECX_37;
  undefined4 extraout_ECX_38;
  undefined4 extraout_ECX_39;
  undefined4 extraout_ECX_40;
  undefined4 extraout_EDX;
  undefined4 extraout_EDX_00;
  uint uVar13;
  undefined4 extraout_EDX_01;
  byte *extraout_EDX_02;
  uint extraout_EDX_03;
  int extraout_EDX_04;
  int extraout_EDX_05;
  int extraout_EDX_06;
  uint extraout_EDX_07;
  undefined4 uVar14;
  undefined4 extraout_EDX_08;
  short sVar15;
  char *pcVar16;
  int *piVar17;
  char *pcVar18;
  int iVar19;
  char *pcVar20;
  byte *pbVar21;
  undefined8 uVar22;
  ulonglong uVar23;
  longlong lVar24;
  DWORD dwPriorityClass;
  byte local_2448 [4096];
  byte local_1448 [4096];
  char local_448 [260];
  byte local_344 [512];
  char local_144 [256];
  byte local_44;
  byte local_43;
  undefined4 local_42;
  int *local_38;
  char *local_34;
  int *local_30;
  int local_2c;
  int local_28;
  int local_24;
  byte local_20 [4];
  bool local_1c;
  bool local_18;
  
  bVar3 = false;
  local_28 = 0;
  local_38 = param_2;
  if (in_EAX == 0) {
    cli_report_error_and_exit(param_1);
    return;
  }
  iVar19 = 0;
  iVar7 = 0;
  local_24 = in_EAX;
  if (0 < in_EAX) {
    do {
      iVar19 = iVar19 + 1;
      CharToOemA((LPCSTR)*param_2,(LPCSTR)*param_2);
      param_2 = param_2 + 1;
      param_1 = extraout_ECX;
      iVar7 = local_24;
    } while (iVar19 < local_24);
  }
  pcVar20 = &DAT_00448454;
  pcVar18 = (char *)*local_38;
  do {
    cVar1 = *pcVar18;
    *pcVar20 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar18[1];
    pcVar18 = pcVar18 + 2;
    pcVar20[1] = cVar1;
    pcVar20 = pcVar20 + 2;
  } while (cVar1 != '\0');
  uVar22 = crt_getenv(param_1,iVar7);
  if ((int)uVar22 != 0) {
    uVar22 = crt_strdup_thunk(extraout_ECX_00,(int)((ulonglong)uVar22 >> 0x20));
    local_28 = (int)uVar22;
    if (local_28 != 0) {
      pbVar6 = crt_strtok(extraout_ECX_01,&DAT_0043583c);
      uVar14 = extraout_ECX_02;
      while (pbVar6 != (byte *)0x0) {
        if ((*pbVar6 == 0x2d) || (*pbVar6 == 0x2f)) {
          iVar7 = crt_toupper_ascii();
          uVar14 = extraout_ECX_03;
          if (iVar7 == 0x4c) {
            uVar22 = crt_toupper_ascii();
            uVar14 = extraout_ECX_04;
            if ((int)uVar22 == 0x47) {
              pcVar20 = local_448;
              pcVar18 = (char *)((int)((ulonglong)uVar22 >> 0x20) + 3);
              bVar3 = true;
              do {
                cVar1 = *pcVar18;
                *pcVar20 = cVar1;
                if (cVar1 == '\0') break;
                cVar1 = pcVar18[1];
                pcVar18 = pcVar18 + 2;
                pcVar20[1] = cVar1;
                pcVar20 = pcVar20 + 2;
              } while (cVar1 != '\0');
            }
          }
        }
        pbVar6 = crt_strtok(uVar14,&DAT_0043583c);
        uVar14 = extraout_ECX_05;
      }
      crt_free();
    }
  }
  iVar7 = local_24 + -1;
  piVar9 = local_38 + 1;
  if (iVar7 < 1) goto LAB_00402db7;
  do {
    piVar9 = piVar9 + 1;
LAB_00402db7:
    uVar22 = CONCAT44(piVar9,DAT_00448ff4);
    pvVar11 = (void *)(iVar7 + -1);
    if (((int)pvVar11 < 1) || ((*(char *)*piVar9 != '-' && (*(char *)*piVar9 != '/'))))
    goto LAB_00402e0e;
    uVar22 = crt_toupper_ascii();
    piVar9 = (int *)((ulonglong)uVar22 >> 0x20);
    iVar7 = extraout_ECX_06;
    if ((int)uVar22 == 0x4c) {
      uVar22 = crt_toupper_ascii();
      piVar9 = (int *)((ulonglong)uVar22 >> 0x20);
      iVar7 = extraout_ECX_15;
      if ((int)uVar22 == 0x47) {
        pcVar18 = local_448;
        pcVar20 = (char *)(*piVar9 + 3);
        bVar3 = true;
        do {
          cVar1 = *pcVar20;
          *pcVar18 = cVar1;
          if (cVar1 == '\0') break;
          cVar1 = pcVar20[1];
          pcVar20 = pcVar20 + 2;
          pcVar18[1] = cVar1;
          pcVar18 = pcVar18 + 2;
        } while (cVar1 != '\0');
      }
    }
  } while( true );
  while( true ) {
    cVar1 = pcVar18[1];
    pcVar18 = pcVar18 + 2;
    pcVar20[1] = cVar1;
    pcVar20 = pcVar20 + 2;
    if (cVar1 == '\0') break;
LAB_0040327b:
    cVar1 = *pcVar18;
    *pcVar20 = cVar1;
    if (cVar1 == '\0') break;
  }
  goto LAB_0040329b;
LAB_00402e0e:
  if (bVar3) {
    uVar22 = crt_fopen(pvVar11,&DAT_00435840);
    DAT_00448ff4 = (int)uVar22;
    DAT_00436fe1 = DAT_00448ff4 != 0;
    pvVar11 = extraout_ECX_07;
    if ((bool)DAT_00436fe1) {
      crt_dos_gettime(extraout_ECX_07,(int)((ulonglong)uVar22 >> 0x20));
      crt_dos_getdate(extraout_ECX_08,extraout_EDX);
      sVar15 = (short)local_42 + -0x7bc;
      local_42 = CONCAT22(local_42._2_2_,sVar15);
      uVar22 = crt_getenv(extraout_ECX_09,
                          (CONCAT31((int3)(((uint)local_42._2_2_ << 0x10) >> 8),(char)sVar15) &
                          0xffffff7f) * 0x200 + (uint)(local_43 & 0xf) * 0x20 +
                          (uint)(local_44 & 0x1f));
      uVar22 = cli_format_hours_minutes_seconds(extraout_ECX_10,(int)((ulonglong)uVar22 >> 0x20));
      cli_format_dos_date(extraout_ECX_11,(int)((ulonglong)uVar22 >> 0x20));
      crt_fprintf();
      iVar7 = local_24;
      iVar19 = 0;
      if (0 < local_24) {
        do {
          iVar19 = iVar19 + 1;
          crt_fprintf();
        } while (iVar19 < iVar7);
      }
      crt_fprintf();
      uVar22 = CONCAT44(extraout_EDX_00,DAT_00448ff4);
      pvVar11 = extraout_ECX_12;
    }
  }
  uVar14 = (undefined4)((ulonglong)uVar22 >> 0x20);
  DAT_00448ff4 = (int)uVar22;
  pcVar18 = &DAT_0043576c;
  local_38 = local_38 + 1;
  local_24 = local_24 + -1;
  pcVar20 = &DAT_00448760;
  do {
    cVar1 = *pcVar18;
    *pcVar20 = cVar1;
    if (cVar1 == '\0') break;
    cVar1 = pcVar18[1];
    pcVar18 = pcVar18 + 2;
    pcVar20[1] = cVar1;
    pcVar20 = pcVar20 + 2;
  } while (cVar1 != '\0');
  if (0 < local_24) {
    uVar22 = crt_toupper_ascii();
    uVar14 = (undefined4)((ulonglong)uVar22 >> 0x20);
    uVar13 = (uint)uVar22;
    pvVar11 = this;
    if (uVar13 < 0x45) {
      if (uVar13 < 0x2f) {
        if (uVar13 == 0x2d) goto LAB_00402fe4;
      }
      else if (uVar13 < 0x30) {
LAB_00402fe4:
        if (*(char *)(*local_38 + 1) == '?') goto LAB_00402ff7;
      }
      else if (0x3e < uVar13) {
        if (uVar13 < 0x40) goto LAB_00402ff7;
        if (uVar13 == 0x41) goto LAB_00403104;
      }
LAB_00403115:
      crt_sprintf(this,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0xb8));
      cli_report_error_and_exit(extraout_ECX_16);
      pvVar11 = extraout_ECX_17;
      uVar14 = extraout_EDX_01;
    }
    else if (uVar13 < 0x46) {
      DAT_00436ff2 = 0;
      DAT_00436fcc = '\x02';
    }
    else if (uVar13 < 0x4d) {
      if (uVar13 != 0x4c) goto LAB_00403115;
      DAT_00436fcc = '\x03';
    }
    else if (uVar13 < 0x4e) {
      DAT_00436fdf = 1;
LAB_00403104:
      DAT_00436fcc = '\x01';
    }
    else {
      if (uVar13 < 0x54) goto LAB_00403115;
      if (uVar13 < 0x55) {
        DAT_00436fe0 = '\x01';
        DAT_00436fcc = '\x02';
      }
      else {
        if (uVar13 != 0x58) goto LAB_00403115;
        DAT_00436ff2 = 1;
        DAT_00436fcc = '\x02';
      }
    }
LAB_00402ff7:
    local_38 = local_38 + 1;
  }
  DAT_00437318 = DAT_00436fcc == '\x01';
  uVar22 = crt_getenv(pvVar11,uVar14);
  piVar9 = extraout_ECX_13;
  if ((int)uVar22 != 0) {
    uVar22 = crt_strdup_thunk(extraout_ECX_13,(int)((ulonglong)uVar22 >> 0x20));
    local_28 = (int)uVar22;
    piVar9 = extraout_ECX_18;
    if (local_28 != 0) {
      pbVar6 = crt_strtok(extraout_ECX_18,&DAT_0043583c);
      piVar9 = extraout_ECX_19;
      while (pbVar6 != (byte *)0x0) {
        if ((DAT_00436fdd != '\0') || ((*pbVar6 != 0x2d && (*pbVar6 != 0x2f)))) {
          crt_sprintf(piVar9,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0xc4));
          cli_report_error_and_exit(extraout_ECX_20);
          piVar9 = extraout_ECX_21;
          pbVar6 = extraout_EDX_02;
        }
        uVar23 = cli_parse_option(piVar9,(uint)pbVar6);
        pvVar11 = this_00;
        if ((char)uVar23 == '\0') {
          crt_sprintf(this_00,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0xc0));
          cli_report_error_and_exit(extraout_ECX_22);
          pvVar11 = extraout_ECX_23;
        }
        pbVar6 = crt_strtok(pvVar11,&DAT_0043583c);
        piVar9 = extraout_ECX_24;
      }
    }
  }
  uVar13 = 0;
  while ((int)uVar13 < local_24 + -1) {
    if (((char)uVar13 != DAT_00436fdd) ||
       ((*(char *)*local_38 != '-' && (*(char *)*local_38 != '/')))) {
      pcVar20 = &DAT_00448760;
      pcVar18 = (char *)*local_38;
      local_38 = local_38 + 1;
      goto LAB_0040327b;
    }
    local_24 = local_24 + -1;
    uVar23 = cli_parse_option(piVar9,uVar13);
    uVar13 = (uint)(uVar23 >> 0x20);
    if ((char)uVar23 == '\0') {
      crt_sprintf((void *)*local_38,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0xbc));
      cli_report_error_and_exit(extraout_ECX_26);
      local_38 = local_38 + 1;
      piVar9 = extraout_ECX_27;
      uVar13 = extraout_EDX_03;
    }
    else {
      local_38 = local_38 + 1;
      piVar9 = extraout_ECX_14;
    }
  }
LAB_0040329b:
  piVar17 = (int *)&DAT_00448148;
  local_30 = (int *)&DAT_00448140;
  local_24 = local_24 + -2;
  lVar24 = CONCAT44(uVar13,local_24);
  DAT_00448144 = 0;
  if (0 < local_24) {
    piVar9 = (int *)CONCAT31((int3)((uint)piVar9 >> 8),DAT_00436fe0);
    DAT_00436fd9 = DAT_00436fe0 == '\0';
    do {
      pcVar18 = (char *)*local_38;
      uVar14 = CONCAT22((short)((uint)piVar9 >> 0x10),CONCAT11(DAT_0043700c,(char)piVar9));
      if (*pcVar18 == DAT_0043700c) {
        uVar22 = crt_fopen(uVar14,&DAT_00435854);
        local_2c = (int)uVar22;
        pcVar18 = this_01;
        if (local_2c == 0) {
          crt_sprintf(this_01,&DAT_00448350,*(byte **)(PTR_PTR_00437004 + 0xf4));
          cli_report_error_and_exit(extraout_ECX_38);
          lVar24 = (ulonglong)extraout_EDX_07 << 0x20;
        }
        else {
LAB_00403310:
          local_2c = (int)uVar22;
          uVar4 = uVar22;
          if ((*(byte *)(local_2c + 0xc) & 0x10) == 0) {
            puVar8 = crt_fgets();
            uVar4 = CONCAT44(local_2448,local_2c);
            uVar22 = CONCAT44(local_2448,local_2c);
            pcVar18 = extraout_ECX_25;
            if (puVar8 != local_2448) goto LAB_0040353e;
            uVar13 = 0xffffffff;
            pbVar6 = local_2448;
            do {
              if (uVar13 == 0) break;
              uVar13 = uVar13 - 1;
              cVar1 = *pbVar6;
              pbVar6 = pbVar6 + 1;
            } while (cVar1 != '\0');
            pcVar18 = (char *)(~uVar13 - 1);
            pcVar20 = pcVar18;
            if ((pcVar18 != (char *)0x0) && (pcVar18[(int)(local_2448 + -1)] == '\n')) {
              pcVar20 = (char *)(~uVar13 - 2);
              pcVar18 = (char *)((uint)pcVar18 & 0xffffff00);
              local_2448[(int)pcVar20] = 0;
            }
            if (pcVar20 != (char *)0x0) {
              pcVar16 = (char *)0x0;
              iVar7 = 0;
              pcVar18 = (char *)((uint)pcVar18 & 0xffff0000);
              local_1c = false;
              local_18 = false;
LAB_00403374:
              do {
                bVar2 = local_2448[(int)pcVar16];
                uVar12 = (uint3)((uint)pcVar18 >> 8);
                pcVar18 = (char *)CONCAT31(uVar12,bVar2);
                if (bVar2 < 0x20) {
                  if (bVar2 == 9) goto LAB_00403385;
LAB_0040340f:
                  iVar7 = iVar7 + 1;
                  (local_2448 + 0xfff)[iVar7] = local_2448[(int)pcVar16];
                }
                else if (bVar2 < 0x21) {
LAB_00403385:
                  if (local_1c != false) {
                    local_2448[(int)pcVar16] = 0x20;
                    goto LAB_0040340f;
                  }
                  local_18 = iVar7 != 0;
                }
                else {
                  if (bVar2 != 0x22) goto LAB_0040340f;
                  local_1c = local_1c == false;
                }
                uVar22 = CONCAT44(iVar7,local_2c);
                pcVar16 = pcVar16 + 1;
                if ((pcVar20 <= pcVar16) || (local_18 != false)) {
                  if ((local_18 != false) || (iVar7 != 0)) {
                    local_1448[iVar7] = 0;
                    uVar22 = crt_strdup_thunk((uint)uVar12 << 8,iVar7);
                    local_34 = (char *)uVar22;
                    uVar14 = CONCAT22((short)((uint)extraout_ECX_28 >> 0x10),
                                      (ushort)(byte)extraout_ECX_28);
                    iVar7 = 0;
                    local_18 = false;
                    if ((char *)uVar22 == (char *)0x0) {
                      cli_report_error_and_exit(uVar14);
                      uVar14 = extraout_ECX_29;
                      iVar7 = extraout_EDX_04;
                    }
                    if (*local_34 == DAT_0043700b) {
                      iVar19 = -1;
                      pcVar18 = local_34;
                      do {
                        pcVar18 = pcVar18 + 1;
                        if (iVar19 == 0) break;
                        iVar19 = iVar19 + -1;
                      } while (*pcVar18 != '\0');
                      pcVar18 = (char *)0x0;
                      if (iVar19 == -2) goto LAB_004033b2;
                      uVar22 = crt_malloc(local_30,iVar7);
                      iVar7 = (int)((ulonglong)uVar22 >> 0x20);
                      local_30 = (int *)uVar22;
                      *(int **)(extraout_ECX_30 + 4) = local_30;
                      if (local_30 == (int *)0x0) {
                        cli_report_error_and_exit(extraout_ECX_30);
                        iVar7 = extraout_EDX_05;
                      }
                      uVar22 = CONCAT44(iVar7,local_2c);
                      pcVar18 = local_34 + 1;
                      local_30[1] = 0;
                      *local_30 = (int)pcVar18;
                    }
                    else {
                      uVar22 = crt_malloc(uVar14,iVar7);
                      iVar7 = (int)((ulonglong)uVar22 >> 0x20);
                      piVar9 = (int *)uVar22;
                      piVar17[1] = (int)piVar9;
                      pcVar18 = extraout_ECX_31;
                      if (piVar9 == (int *)0x0) {
                        cli_report_error_and_exit(extraout_ECX_31);
                        pcVar18 = extraout_ECX_32;
                        iVar7 = extraout_EDX_06;
                      }
                      uVar22 = CONCAT44(iVar7,local_2c);
                      piVar9[1] = 0;
                      *piVar9 = (int)local_34;
                      piVar17 = piVar9;
                    }
                  }
                  if (pcVar20 <= pcVar16) break;
                  goto LAB_00403374;
                }
LAB_004033b2:
                uVar22 = CONCAT44(iVar7,local_2c);
              } while (pcVar16 < pcVar20);
            }
            goto LAB_00403310;
          }
LAB_0040353e:
          local_2c = (int)uVar4;
          lVar24 = crt_fclose(pcVar18,(int)((ulonglong)uVar4 >> 0x20));
        }
      }
      else if (*pcVar18 == DAT_0043700b) {
        uVar13 = 0xffffffff;
        lVar24 = ZEXT48(pcVar18) << 0x20;
        do {
          pcVar18 = pcVar18 + 1;
          if (uVar13 == 0) break;
          uVar13 = uVar13 - 1;
        } while (*pcVar18 != '\0');
        if (~uVar13 - 1 != 0) {
          uVar22 = crt_malloc(~uVar13 - 1,local_30);
          local_30 = (int *)uVar22;
          *(int **)((int)((ulonglong)uVar22 >> 0x20) + 4) = local_30;
          if (local_30 == (int *)0x0) {
            cli_report_error_and_exit(extraout_ECX_40);
          }
          iVar7 = *local_38;
          lVar24 = CONCAT44(local_30,iVar7 + 1);
          local_30[1] = 0;
          *local_30 = iVar7 + 1;
        }
      }
      else {
        uVar22 = crt_malloc(uVar14,pcVar18);
        uVar14 = (undefined4)((ulonglong)uVar22 >> 0x20);
        piVar9 = (int *)uVar22;
        piVar17[1] = (int)piVar9;
        if (piVar9 == (int *)0x0) {
          cli_report_error_and_exit(extraout_ECX_39);
          uVar14 = extraout_EDX_08;
        }
        iVar7 = *local_38;
        lVar24 = CONCAT44(uVar14,iVar7);
        piVar9[1] = 0;
        *piVar9 = iVar7;
        piVar17 = piVar9;
      }
      piVar9 = local_38 + 1;
      local_24 = local_24 + -1;
      local_38 = piVar9;
    } while (local_24 != 0);
  }
  if (piVar17 == (int *)&DAT_00448148) {
    uVar22 = crt_malloc(piVar9,(int)((ulonglong)lVar24 >> 0x20));
    puVar10 = (undefined4 *)uVar22;
    piVar9 = extraout_ECX_33;
    DAT_0044814c = puVar10;
    if (puVar10 == (undefined4 *)0x0) {
      cli_report_error_and_exit(extraout_ECX_33);
      piVar9 = extraout_ECX_34;
    }
    puVar5 = PTR_DAT_004363f0;
    puVar10[1] = 0;
    *puVar10 = puVar5;
  }
  if ((DAT_00448144 == 0) && (DAT_0043700a == '\x01')) {
    uVar13 = 0xffffffff;
    pcVar18 = (char *)*DAT_0044814c;
    do {
      if (uVar13 == 0) break;
      uVar13 = uVar13 - 1;
      cVar1 = *pcVar18;
      pcVar18 = pcVar18 + 1;
    } while (cVar1 != '\0');
    uVar13 = crt_strcmp(~uVar13 - 1,(uint *)PTR_DAT_004363f0);
    piVar9 = extraout_ECX_35;
    if (uVar13 == 0) {
      DAT_0043700a = '\x03';
    }
  }
  if (DAT_00436ffc < 0xc800) {
    cli_report_error_and_exit(piVar9);
    piVar9 = extraout_ECX_36;
  }
  if (DAT_00436fcc == '\x01') {
    if (3 < DAT_00436ff3) {
      cli_report_error_and_exit(piVar9);
      piVar9 = extraout_ECX_37;
    }
    if (DAT_00436ff4 != 0) {
      DAT_00436ff3 = DAT_00436ff4;
    }
    if (DAT_00436fd0 == '\0') {
      DAT_00436ff8 = 1;
    }
    else if ((DAT_00436ff3 != 0) &&
            ((((DAT_00436ff4 == 0 || (DAT_00436ff4 == 4)) || (DAT_00436ff4 == 5)) ||
             (DAT_00436ff4 == 6)))) {
      if (((((DAT_00436ff8 != 1) && (DAT_00436ff8 != 2)) && (DAT_00436ff8 != 4)) &&
          (((DAT_00436ff8 != 8 && (DAT_00436ff8 != 0x10)) &&
           ((((DAT_00436ff8 != 0x20 &&
              (((DAT_00436ff8 != 0x40 && (DAT_00436ff8 != 0x80)) && (DAT_00436ff8 != 0x100)))) &&
             ((DAT_00436ff8 != 0x200 && (DAT_00436ff8 != 0x400)))) && (DAT_00436ff8 != 0x800))))))
         && (((DAT_00436ff8 != 0x1000 && (DAT_00436ff8 != 0x2000)) &&
             ((DAT_00436ff8 != 0x4000 && (DAT_00436ff8 != 0x8000)))))) {
        cli_report_error_and_exit(CONCAT31((int3)((uint)piVar9 >> 8),DAT_00436ff4));
      }
      if ((DAT_00436ff3 == 6) && (0x20 < DAT_00436ff8)) {
        DAT_00436ff8 = 0x20;
      }
    }
    if (DAT_00436ff3 != 4) {
      DAT_00436fd2 = 0;
      DAT_00436fd5 = 0;
    }
  }
  if ((DAT_00436fe2 != '\0') && (DAT_00436ff0 == '\x01')) {
    DAT_00436ff0 = '\x02';
  }
  if (DAT_00436fcc != '\0') {
    iVar7 = -1;
    pcVar18 = &DAT_00448760;
    do {
      if (iVar7 == 0) break;
      iVar7 = iVar7 + -1;
      cVar1 = *pcVar18;
      pcVar18 = pcVar18 + 1;
    } while (cVar1 != '\0');
    if (iVar7 == -2) {
      cli_report_error_and_exit(0);
    }
  }
  crt_splitpath(local_144,(char *)local_20);
  if (local_344[0] == 0) {
    if (DAT_00437090 == '\0') {
      pbVar6 = &DAT_00435860;
    }
    else {
      pbVar6 = &DAT_00435858;
    }
    pbVar21 = local_344;
    do {
      bVar2 = *pbVar6;
      *pbVar21 = bVar2;
      if (bVar2 == 0) break;
      bVar2 = pbVar6[1];
      pbVar6 = pbVar6 + 2;
      pbVar21[1] = bVar2;
      pbVar21 = pbVar21 + 2;
    } while (bVar2 != 0);
  }
  crt_makepath(local_144,local_20,local_344);
  if (DAT_00436fcc == '\x01') {
    iVar7 = -1;
    pcVar18 = local_144;
    do {
      if (iVar7 == 0) break;
      iVar7 = iVar7 + -1;
      cVar1 = *pcVar18;
      pcVar18 = pcVar18 + 1;
    } while (cVar1 != '\0');
    if (iVar7 == -2) {
      cli_report_error_and_exit(0);
    }
  }
  cli_measure_localized_label_widths();
  iVar7 = local_28;
  crypto_derive_password_state();
  if (iVar7 != 0) {
    crt_free();
  }
  if ((DAT_00436fed == '\0') || (DAT_00436fcc == '\0')) {
    return;
  }
  if ((DAT_00436ff1 != '\0') && (crt_printf(), DAT_00436fe1 != '\0')) {
    crt_fprintf();
  }
  dwPriorityClass = 0x40;
  hProcess = GetCurrentProcess();
  SetPriorityClass(hProcess,dwPriorityClass);
  return;
}
