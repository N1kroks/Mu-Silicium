.text
.align 3

#include <AsmMacroLib.h>

GCC_ASM_IMPORT (PatchHyp)
GCC_ASM_EXPORT (SecondaryEntryPoint)

ASM_PFX(SecondaryEntryPoint):
  adrp x0, StackTop
  mov  sp, x0
  b    PatchHyp

StackBottom:
.skip 0x400
StackTop: