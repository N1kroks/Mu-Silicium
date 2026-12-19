#ifndef _SETTINGS_H_
#define _SETTINGS_H_

#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DynamicArrayLib.h>
#include <Library/JsonLib.h>

#include <Guid/FileInfo.h>

#include <Protocol/SimpleFileSystem.h>
#include <Protocol/EFISettings.h>

extern SETTING_ENTRY     *mSettings;
extern EFI_FILE_PROTOCOL *mConfigFile;

EFI_STATUS
ReadFile (
  IN  EFI_FILE_PROTOCOL *File,
  OUT UINTN             *BufferSize,
  OUT CHAR8            **Buffer
  );

EFI_STATUS
WriteFile (
  IN EFI_FILE_PROTOCOL *File,
  IN UINTN              BufferSize,
  IN CHAR8             *Buffer
  );

EFI_STATUS
OpenConfigFile (
  IN  EFI_HANDLE         *PartitionHandles,
  IN  UINTN               PartitionCount,
  IN  BOOLEAN             Create,
  OUT EFI_FILE_PROTOCOL **ConfigFile
  );

EFI_STATUS
EFIAPI
SettingsGetOrCreateSetting (
  IN OUT SETTING_ENTRY *Setting
  );

EFI_STATUS
EFIAPI
SettingsSetSetting (
  IN CONST CHAR8        *Key,
  IN SETTING_VALUE_TYPE  Type,
  IN SETTING_VALUE       Value
  );

VOID
EFIAPI
SettingsResetToDefault (
  VOID
  );

EFI_STATUS
EFIAPI
SettingsGetSettingByIndex (
  IN  UINTN          Index,
  OUT SETTING_ENTRY *Entry
  );

UINTN
EFIAPI
SettingsGetSettingCount (
  VOID
  );

VOID
SettingsSetError (
  IN EFI_STATUS   Status,
  IN CONST CHAR8 *Format,
  ...
  );

EFI_STATUS
SettingsSave (
  VOID
  );

EFI_STATUS
SettingsParse (
  IN CHAR8 *Buffer
  );

#endif /* _SETTINGS_H_ */
