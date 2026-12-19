/**
  Copyright (C) DuoWoA authors. All rights reserved.
  Copyright (C) Microsoft Corporation. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Library/PcdLib.h>
#include <Library/DebugLib.h>
#include <Library/AcpiTableUpdateLib.h>
#include <Library/DeviceBootManagerLib.h>
#include <Library/PlatformBootManagerLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/SecureBootHandlerLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/MsBootOptionsLib.h>
#include <Library/BootGraphicsLib.h>
#include <Library/BootGraphics.h>
#include <Library/PrintLib.h>

#include <Protocol/EFISettings.h>

#include <Guid/GlobalVariable.h>

#include <Configuration/BootDevices.h>

#include "BootManager.h"

//
// Global Variables
//
STATIC UINTN XPos = 0;
STATIC UINTN YPos = 0;
STATIC EFI_SETTINGS_PROTOCOL *mSettingsProtocol;

//
// BDS Combo Message
//
STATIC CONST CHAR8 *ComboMessage = "[Volume Up] Xenon GUI";

//
// Settings
//
STATIC SETTING_ENTRY mBootTimeoutSetting = {
  .Key = "BootTimeout",
  .Name = "Boot Timeout",
  .Category = "BOOT",
  .Type = VALUE_TYPE_INT,
  .Value = {
    .Int = 3,
  },
};

STATIC SETTING_ENTRY mFirstBootOptionSetting = {
  .Key = "FirstBootOption",
  .Name = "First Boot Option",
  .Category = "BOOT",
  .Type = VALUE_TYPE_INT,
  .Value = {
    .Int = 0,
  },
};

STATIC SETTING_ENTRY mSecondBootOptionSetting = {
  .Key = "SecondBootOption",
  .Name = "Second Boot Option",
  .Category = "BOOT",
  .Type = VALUE_TYPE_INT,
  .Value = {
    .Int = 1,
  },
};

STATIC SETTING_ENTRY mThirdBootOptionSetting = {
  .Key = "ThirdBootOption",
  .Name = "Third Boot Option",
  .Category = "BOOT",
  .Type = VALUE_TYPE_INT,
  .Value = {
    .Int = 2,
  },
};

STATIC
VOID
LocateSettingsProtocol (
  VOID
  )
{
  EFI_STATUS Status;

  Status = gBS->LocateProtocol (&gEfiSettingsProtocolGuid, NULL, (VOID *)&mSettingsProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Locate Settings Protocol!\n", __FUNCTION__));
    return;
  }
}

STATIC
EFI_STATUS
ApplyBootTimeoutSetting (
  VOID
  )
{
  EFI_STATUS Status;

  if (mSettingsProtocol == NULL) {
    return EFI_SUCCESS;
  }

  Status = mSettingsProtocol->GetOrCreate (&mBootTimeoutSetting);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return PcdSet16S (PcdPlatformBootTimeOut, (UINT16)mBootTimeoutSetting.Value.Int);
}

STATIC
EFI_STATUS
ApplyBootOrderSettings (
  VOID
  )
{
  EFI_STATUS                    Status;
  UINT16                        Preferred[3];
  EFI_BOOT_MANAGER_LOAD_OPTION *Options;
  UINTN                         OptionCount;
  UINT16                       *NewOrder;
  UINTN                         OutIndex;

  if (mSettingsProtocol == NULL) {
    return EFI_SUCCESS;
  }

  Status = mSettingsProtocol->GetOrCreate (&mFirstBootOptionSetting);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Get or Create First Boot Option Setting! Status = %r\n", __FUNCTION__, Status));
    return Status;
  }

  Status = mSettingsProtocol->GetOrCreate (&mSecondBootOptionSetting);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Get or Create Second Boot Option Setting! Status = %r\n", __FUNCTION__, Status));
    return Status;
  }

  Status = mSettingsProtocol->GetOrCreate (&mThirdBootOptionSetting);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Get or Create Third Boot Option Setting! Status = %r\n", __FUNCTION__, Status));
    return Status;
  }

  Preferred[0] = (UINT16)mFirstBootOptionSetting.Value.Int;
  Preferred[1] = (UINT16)mSecondBootOptionSetting.Value.Int;
  Preferred[2] = (UINT16)mThirdBootOptionSetting.Value.Int;

  OptionCount = 0;
  Options = EfiBootManagerGetLoadOptions (&OptionCount, LoadOptionTypeBoot);
  if (Options == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  NewOrder = AllocatePool ((OptionCount + ARRAY_SIZE (Preferred)) * sizeof (UINT16));
  if (NewOrder == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Cleanup;
  }

  OutIndex = 0;
  for (UINTN Index = 0; Index < ARRAY_SIZE (Preferred); Index++) {
    NewOrder[OutIndex++] = Preferred[Index];
  }

  for (UINTN OptionIndex = 0; OptionIndex < OptionCount; OptionIndex++) {
    UINT16  Option = Options[OptionIndex].OptionNumber;
    BOOLEAN AlreadyAdded = FALSE;

    for (UINTN Index = 0; Index < OutIndex; Index++) {
      if (NewOrder[Index] == Option) {
        AlreadyAdded = TRUE;
        break;
      }
    }

    if (!AlreadyAdded) {
      NewOrder[OutIndex++] = Option;
    }
  }

  Status = gRT->SetVariable (L"BootOrder", &gEfiGlobalVariableGuid, EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS | EFI_VARIABLE_NON_VOLATILE, OutIndex * sizeof (UINT16), NewOrder);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "%a: Failed to Update BootOrder! Status = %r\n", __FUNCTION__, Status));
  }

Cleanup:
  if (NewOrder != NULL) {
    FreePool (NewOrder);
  }

  if (Options != NULL) {
    EfiBootManagerFreeLoadOptions (Options, OptionCount);
  }

  return Status;
}

VOID
EFIAPI
PlatformBootManagerBeforeConsole ()
{
  // Signal End Of DXE
  EfiEventGroupSignal (&gEfiEndOfDxeEventGroupGuid);

  // Dispatch Deferred Images
  EfiBootManagerDispatchDeferredImages ();

  // Register Boot Options
  MsBootOptionsLibRegisterDefaultBootOptions ();

  // Apply Boot Order Settings
  ApplyBootOrderSettings ();

  // Register Console Variables
  EfiBootManagerUpdateConsoleVariable (ConIn,  (EFI_DEVICE_PATH_PROTOCOL *)&KeypadDevicePath,  NULL);
  EfiBootManagerUpdateConsoleVariable (ConIn,  (EFI_DEVICE_PATH_PROTOCOL *)&UsbKeyboardDevicePath, NULL);
  EfiBootManagerUpdateConsoleVariable (ConOut, (EFI_DEVICE_PATH_PROTOCOL *)&DisplayDevicePath, NULL);
  EfiBootManagerUpdateConsoleVariable (ErrOut, (EFI_DEVICE_PATH_PROTOCOL *)&DisplayDevicePath, NULL);

  // Execute Secondary Before Console
  DeviceBootManagerBeforeConsole (NULL, NULL);

  // Initialise USB controller
  EfiEventGroupSignal (&gUsbControllerInitGuid);
}

VOID
PostGopSetup (OUT EFI_GRAPHICS_OUTPUT_PROTOCOL **GopProtocol)
{
  EFI_STATUS                    Status;
  EFI_GRAPHICS_OUTPUT_PROTOCOL *LocalGopProtocol;

  // Verify Parameters
  if (GopProtocol == NULL) {
    return;
  }

  // Locate GOP Protocol
  Status = gBS->HandleProtocol (gST->ConsoleOutHandle, &gEfiGraphicsOutputProtocolGuid, (VOID *)&LocalGopProtocol);
  if (EFI_ERROR (Status) && Status != EFI_UNSUPPORTED) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Locate GOP Protocol from Handle! Status = %r\n", __FUNCTION__, Status));
    return;
  }

  // Check Status
  if (Status == EFI_UNSUPPORTED) {
    // Locate GOP Protocol
    Status = gBS->LocateProtocol (&gEfiGraphicsOutputProtocolGuid, NULL, (VOID *)&LocalGopProtocol);
    if (EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "%a: Failed to Locate GOP Protocol! Status = %r\n", __FUNCTION__, Status));
      return;
    }

    // Install GOP Protocol
    Status = gBS->InstallProtocolInterface (&gST->ConsoleOutHandle, &gEfiGraphicsOutputProtocolGuid, EFI_NATIVE_INTERFACE, LocalGopProtocol);
    if (EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "%a: Failed to Install GOP Protocol onto \"ConsoleOutHandle\"! Status = %r\n", __FUNCTION__, Status));
    }
  }

  // Pass GOP Protocol
  *GopProtocol = LocalGopProtocol;
}

VOID
EFIAPI
PlatformBootManagerAfterConsole ()
{
  EFI_STATUS                    Status      = EFI_SUCCESS;
  EFI_GRAPHICS_OUTPUT_PROTOCOL *GopProtocol = NULL;

  // Post Setup GOP
  PostGopSetup (&GopProtocol);

  // Display Boot Logo
  Status = DisplayBootGraphic (BG_SYSTEM_LOGO);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Display Boot Logo! Status = %r\n", __FUNCTION__, Status));
  }

  // Register Key Callback
  Status = RegisterKeyCallback ((EFI_DEVICE_PATH_PROTOCOL *)&KeypadDevicePath);
  if (!EFI_ERROR (Status) && GopProtocol != NULL) {
    // Set Screen Resolution
    UINT32 ScreenWidth  = GopProtocol->Mode->Info->HorizontalResolution;
    UINT32 ScreenHeight = GopProtocol->Mode->Info->VerticalResolution;

    // Set Combo Message Position
    XPos = (ScreenWidth - AsciiStrLen (ComboMessage) * EFI_GLYPH_WIDTH) / 2;
    YPos = ScreenHeight * 48 / 50;
  }

  // Execute Secondary After Console
  DeviceBootManagerAfterConsole ();
}

VOID
EFIAPI
PlatformBootManagerOnDemandConInConnect ()
{
  // Execute Secondary On Demand
  DeviceBootManagerOnDemandConInConnect ();
}

VOID
EFIAPI
PlatformBootManagerProcessBootCompletion (OUT EFI_BOOT_MANAGER_LOAD_OPTION *BootOption)
{
  return;
}

VOID
EFIAPI
PlatformBootManagerPriorityBoot (IN OUT UINT16 **BootNext)
{
  EFI_STATUS                   Status;
  EFI_BOOT_MANAGER_LOAD_OPTION LoadOption;
  BOOLEAN                      BootManagerFlag;

  // Unregister Key Callback
  UnregisterKeyCallback ();

  // Get Boot Manager Flag
  BootManagerFlag = EnterBootManager ();
  if (BootManagerFlag == FALSE) {
    return;
  }

  // Get Boot Manager Load Option
  Status = MsBootOptionsLibGetBootManagerMenu (&LoadOption, NULL);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to get Boot Manager Load Option! Status = %r", __FUNCTION__, Status));
    return;
  }

  // Execute Boot Manager Load Option
  EfiBootManagerBoot           (&LoadOption);
  EfiBootManagerFreeLoadOption (&LoadOption);

  // Re-Apply Boot Order Settings
  ApplyBootOrderSettings ();
}

VOID
EFIAPI
PlatformBootManagerWaitCallback (IN UINT16 TimeoutRemain)
{
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL Color;

  // Verify Combo Message Position
  if (XPos == 0 && YPos == 0) {
    return;
  }

  // Get Timeout Time
  UINT16 Timeout = PcdGet16 (PcdPlatformBootTimeOut);

  // Check Remaining Timeout
  if (TimeoutRemain == Timeout || TimeoutRemain == 0) {
    // Set Draw Color
    UINT8 DrawColor = (TimeoutRemain == Timeout) ? 0xFF : 0x00;

    // Set GOP Draw Color
    Color.Red = Color.Green = Color.Blue = DrawColor;

    // Print Combo Message
    AsciiPrintXY (XPos, YPos, &Color, NULL, ComboMessage);
  }
}

VOID
EFIAPI
PlatformBootManagerUnableToBoot ()
{
  EFI_STATUS Status;

  // Execute Secondary Unable To Boot
  DeviceBootManagerUnableToBoot ();

  // Display No Boot OS Logo
  Status = DisplayBootGraphic (BG_NO_BOOT_OS);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Display No Boot OS Logo! Status = %r\n", __FUNCTION__, Status));
    Print (L"No Operating System Found! Please make sure that an OS is Installed.\n");
  }

  // Wait 10s
  gBS->Stall (10000000);

  // Shutdown
  gRT->ResetSystem (EfiResetShutdown, EFI_SUCCESS, 0, NULL);

  // Do Cpu Dead Loop
  CpuDeadLoop ();
}

VOID
EFIAPI
PlatformBootManagerBdsEntry ()
{
  EFI_STATUS Status;

  // Locate Settings Protocol
  LocateSettingsProtocol ();

  // Apply Boot Timeout Setting
  Status = ApplyBootTimeoutSetting ();
  ASSERT_EFI_ERROR (Status);

  // Setup Secure Boot
  Status = SetupSecureBoot ();
  ASSERT_EFI_ERROR (Status);

  // Update ACPI Tables
  UpdateAcpiTables ();

  // Execute Secondary BDS Entry
  DeviceBootManagerBdsEntry ();
}
