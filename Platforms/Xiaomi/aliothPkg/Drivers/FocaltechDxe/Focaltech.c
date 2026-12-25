#include <Focaltech.h>
#include <Library/BaseMemoryLib.h>

#include <Protocol/AbsolutePointer.h>

#define FOCALTECH_TOUCH_POINTS 10
#define FOCALTECH_TOUCH_DATA_SIZE (FOCALTECH_TOUCH_POINTS * 6 + 4)

STATIC EFI_ABSOLUTE_POINTER_PROTOCOL mAbsolutePointerProtocol;
STATIC EFI_ABSOLUTE_POINTER_STATE    mLastState;
STATIC EFI_EVENT                     mWaitForInput;

STATIC EFI_ABSOLUTE_POINTER_MODE mAbsolutePointerMode = {
  0,
  0,
  0,
  1080,
  2400,
  0,
  0
};

STATIC
EFI_STATUS
EFIAPI
FocaltechAbsolutePointerReset (
  IN EFI_ABSOLUTE_POINTER_PROTOCOL *This,
  IN BOOLEAN                       ExtendedVerification
  )
{
  ZeroMem (&mLastState, sizeof (mLastState));
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
FocaltechAbsolutePointerGetState (
  IN  EFI_ABSOLUTE_POINTER_PROTOCOL *This,
  OUT EFI_ABSOLUTE_POINTER_STATE    *State
  )
{
  EFI_STATUS                    Status;
  UINT8                         TouchData[FOCALTECH_TOUCH_DATA_SIZE];
  EFI_ABSOLUTE_POINTER_STATE    NewState;
  BOOLEAN                       TouchActive;

  if (State == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = FocaltechSpiRead (0x1, TouchData, FOCALTECH_TOUCH_DATA_SIZE);
  if (EFI_ERROR (Status)) {
    return EFI_DEVICE_ERROR;
  }

  ZeroMem (&NewState, sizeof (NewState));
  TouchActive = FALSE;

  for (UINTN i = 0; i < FOCALTECH_TOUCH_POINTS; i++) {
    UINTN Base = 6 * i + 2;
    UINT8 Id = (TouchData[Base + 2] & 0xF0) >> 4;
    UINT8 Flag = (TouchData[Base + 0] & 0xC0) >> 6;

    if (Id >= FOCALTECH_TOUCH_POINTS) {
      continue;
    }

    if (Flag == 0 || Flag == 2) {
      UINT32 X = ((TouchData[Base + 0] & 0xF) << 8) | TouchData[Base + 1];
      UINT32 Y = ((TouchData[Base + 2] & 0xF) << 8) | TouchData[Base + 3];

      NewState.CurrentX = X;
      NewState.CurrentY = Y;
      NewState.ActiveButtons = EFI_ABSP_TouchActive;
      TouchActive = TRUE;
      break;
    }
  }

  if (!TouchActive) {
    NewState.CurrentX = mLastState.CurrentX;
    NewState.CurrentY = mLastState.CurrentY;
    NewState.ActiveButtons = 0;
  }

  if (CompareMem (&NewState, &mLastState, sizeof (NewState)) == 0) {
    return EFI_NOT_READY;
  }

  CopyMem (&mLastState, &NewState, sizeof (NewState));
  CopyMem (State, &NewState, sizeof (NewState));

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
FocaltechInit (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable)
{
  EFI_STATUS Status;
  EFI_HANDLE Handle = NULL;

  Status = FocaltechRpmhInit ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = FocaltechSpiInit ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = gBS->CreateEvent (EVT_TIMER, TPL_CALLBACK, NULL, NULL, &mWaitForInput);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Create Wait Event! Status = %r\n", Status));
    return Status;
  }

  Status = gBS->SetTimer (mWaitForInput, TimerPeriodic, 5 * 1000 * 10);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Setup Timer! Status = %r\n", Status));
    gBS->CloseEvent (mWaitForInput);
    return Status;
  }

  mAbsolutePointerProtocol.Reset = FocaltechAbsolutePointerReset;
  mAbsolutePointerProtocol.GetState = FocaltechAbsolutePointerGetState;
  mAbsolutePointerProtocol.WaitForInput = mWaitForInput;
  mAbsolutePointerProtocol.Mode = &mAbsolutePointerMode;

  Status = gBS->InstallMultipleProtocolInterfaces (&Handle, &gEfiAbsolutePointerProtocolGuid, &mAbsolutePointerProtocol, NULL);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Install Pointer Protocol! Status = %r\n", Status));
    return Status;
  }

  return EFI_SUCCESS;
}
