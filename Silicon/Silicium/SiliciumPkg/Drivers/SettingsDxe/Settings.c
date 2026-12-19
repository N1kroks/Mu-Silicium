/**
  Settings DXE Driver.

  Provides persistent settings storage backed by a JSON configuration file.
**/

#include "Settings.h"

//
// Global Variables
//
SETTING_ENTRY     *mSettings   = NULL;
EFI_FILE_PROTOCOL *mConfigFile = NULL;

EFI_SETTINGS_PROTOCOL mSettingsProtocol = {
  SettingsGetOrCreateSetting,
  SettingsSetSetting,
  SettingsResetToDefault,
  SettingsSave,
  SettingsGetSettingByIndex,
  SettingsGetSettingCount,
};

VOID
SettingsSetError (
  IN EFI_STATUS   Status,
  IN CONST CHAR8 *Format,
  ...
  )
{
  VA_LIST Marker;

  // Format Error Message
  VA_START (Marker, Format);
  AsciiVSPrint (mSettingsProtocol.Error.Message, sizeof (mSettingsProtocol.Error.Message), Format, Marker);
  VA_END (Marker);

  // Set Status
  mSettingsProtocol.Error.Status = Status;
}

STATIC
EFI_STATUS
FindSetting (
  IN  CONST CHAR8    *Key,
  OUT SETTING_ENTRY **Entry
  )
{
  if (Key == NULL || Entry == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Search Settings
  DYN_ARR_FOREACH (SETTING_ENTRY, Setting, mSettings) {
    if (AsciiStrCmp (Setting->Key, Key) == 0) {
      *Entry = Setting;
      return EFI_SUCCESS;
    }
  }

  *Entry = NULL;
  return EFI_NOT_FOUND;
}

EFI_STATUS
EFIAPI
SettingsGetOrCreateSetting (
  IN OUT SETTING_ENTRY *Setting
  )
{
  EFI_STATUS     Status;
  SETTING_ENTRY *Entry;

  if (Setting == NULL || Setting->Key == NULL || Setting->Name == NULL || Setting->Category == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Find Existing Setting
  Status = FindSetting (Setting->Key, &Entry);
  if (!EFI_ERROR (Status)) {
    if (Entry->Type == Setting->Type) {
      // Return Existing Setting
      CopyMem (Setting, Entry, sizeof (SETTING_ENTRY));
      return EFI_SUCCESS;
    }

    // Reset Setting to Default Value
    CopyMem (Entry, Setting, sizeof (SETTING_ENTRY));
    return SettingsSave ();
  }

  // Append New Setting
  DYN_ARR_APPEND (mSettings, *Setting);

  // Save Settings
  return SettingsSave ();
}

EFI_STATUS
EFIAPI
SettingsSetSetting (
  IN CONST CHAR8        *Key,
  IN SETTING_VALUE_TYPE  Type,
  IN SETTING_VALUE       Value
  )
{
  EFI_STATUS     Status;
  SETTING_ENTRY *Entry;

  if (Key == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Find Existing Setting
  Status = FindSetting (Key, &Entry);
  if (EFI_ERROR (Status)) {
    return EFI_NOT_FOUND;
  }

  // Update Existing Setting
  Entry->Type  = Type;
  Entry->Value = Value;

  return EFI_SUCCESS;
}

VOID
EFIAPI
SettingsResetToDefault (
  VOID
  )
{
  // Free Settings Array
  DYN_ARR_FREE (mSettings);
}

EFI_STATUS
EFIAPI
SettingsGetSettingByIndex (
  IN  UINTN          Index,
  OUT SETTING_ENTRY *Entry
  )
{
  if (Entry == NULL || Index >= DYN_ARR_LEN (mSettings)) {
    return EFI_INVALID_PARAMETER;
  }

  // Pass Setting Entry
  *Entry = mSettings[Index];
  return EFI_SUCCESS;
}

UINTN
EFIAPI
SettingsGetSettingCount (
  VOID
  )
{
  return DYN_ARR_LEN (mSettings);
}

EFI_STATUS
EFIAPI
InitSettings (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE *PartitionHandles = NULL;
  UINTN       PartitionCount    = 0;
  CHAR8      *ConfigBuffer     = NULL;
  UINTN       ConfigBufferSize  = 0;

  // Locate All Partitions
  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiDiskIoProtocolGuid,
                  NULL,
                  &PartitionCount,
                  &PartitionHandles
                  );
  if (EFI_ERROR (Status)) {
    SettingsSetError (Status, "Failed to Locate Partition Handles");
    DEBUG ((EFI_D_ERROR, "%a: Failed to Locate Handle Buffers of all Partitions! Status = %r\n", __FUNCTION__, Status));
    goto InstallProtocol;
  }

  // Open Existing Config File
  Status = OpenConfigFile (PartitionHandles, PartitionCount, FALSE, &mConfigFile);
  if (EFI_ERROR (Status)) {
    // Create New Config File
    Status = OpenConfigFile (PartitionHandles, PartitionCount, TRUE, &mConfigFile);
    if (EFI_ERROR (Status)) {
      SettingsSetError (Status, "Failed to Open Config File");
      DEBUG ((EFI_D_ERROR, "%a: Failed to Open Config File! Status = %r\n", __FUNCTION__, Status));
      goto InstallProtocol;
    }
  }

  // Read Config File
  Status = ReadFile (mConfigFile, &ConfigBufferSize, &ConfigBuffer);
  if (Status == EFI_BAD_BUFFER_SIZE) {
    // Save Empty Config File
    Status = SettingsSave ();
    if (EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "%a: Failed to Save Settings! Status = %r\n", __FUNCTION__, Status));
      goto InstallProtocol;
    }
  } else if (EFI_ERROR (Status)) {
    SettingsSetError (Status, "Failed to Read Config File");
    DEBUG ((EFI_D_ERROR, "%a: Failed to Read Config File! Status = %r\n", __FUNCTION__, Status));
    goto InstallProtocol;
  } else {
    // Parse Config File
    Status = SettingsParse (ConfigBuffer);
    if (EFI_ERROR (Status)) {
      SettingsResetToDefault ();
    }
  }

InstallProtocol:
  // Free Buffers
  if (ConfigBuffer != NULL) {
    FreePool (ConfigBuffer);
  }

  if (PartitionHandles != NULL) {
    FreePool (PartitionHandles);
  }

  // Install Settings Protocol
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &ImageHandle,
                  &gEfiSettingsProtocolGuid,
                  &mSettingsProtocol,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Install Settings Protocol! Status = %r\n", __FUNCTION__, Status));
    return Status;
  }

  return EFI_SUCCESS;
}
