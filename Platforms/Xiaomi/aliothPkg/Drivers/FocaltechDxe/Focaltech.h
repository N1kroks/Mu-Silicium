#ifndef _FOCALTECH_H_
#define _FOCALTECH_H_

#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>

EFI_STATUS
FocaltechRpmhInit(
    VOID
);

EFI_STATUS
FocaltechSpiRead (
  IN  UINT8  Cmd,
  OUT UINT8 *Value,
  IN  UINT16 ValueSize
);

EFI_STATUS
FocaltechSpiWrite (
  IN UINT8 *Cmd,
  IN UINT16 ValueSize
);

EFI_STATUS
FocaltechSpiInit (
    VOID
);

#endif /* _FOCALTECH_H_ */