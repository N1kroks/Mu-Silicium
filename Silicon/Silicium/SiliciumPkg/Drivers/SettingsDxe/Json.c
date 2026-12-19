#include "Settings.h"

STATIC
EFI_STATUS
SetJsonString (
  IN EDKII_JSON_OBJECT Object,
  IN CONST CHAR8      *Key,
  IN CONST CHAR8      *Value
  )
{
  EFI_STATUS       Status;
  EDKII_JSON_VALUE JsonValue;

  if (Object == NULL || Key == NULL || Value == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Create JSON String
  JsonValue = JsonValueInitAsciiString (Value);
  if (JsonValue == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  // Set JSON Value
  Status = JsonObjectSetValue (Object, Key, JsonValue);
  JsonValueFree (JsonValue);

  return Status;
}

STATIC
EFI_STATUS
SetJsonInteger (
  IN EDKII_JSON_OBJECT Object,
  IN CONST CHAR8      *Key,
  IN INT64             Value
  )
{
  EFI_STATUS       Status;
  EDKII_JSON_VALUE JsonValue;

  if (Object == NULL || Key == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Create JSON Integer
  JsonValue = JsonValueInitInteger (Value);
  if (JsonValue == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  // Set JSON Value
  Status = JsonObjectSetValue (Object, Key, JsonValue);
  JsonValueFree (JsonValue);

  return Status;
}

STATIC
EFI_STATUS
SetJsonBoolean (
  IN EDKII_JSON_OBJECT Object,
  IN CONST CHAR8      *Key,
  IN BOOLEAN           Value
  )
{
  EFI_STATUS       Status;
  EDKII_JSON_VALUE JsonValue;

  if (Object == NULL || Key == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Create JSON Boolean
  JsonValue = JsonValueInitBoolean (Value);
  if (JsonValue == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  // Set JSON Value
  Status = JsonObjectSetValue (Object, Key, JsonValue);
  JsonValueFree (JsonValue);

  return Status;
}

EFI_STATUS
EFIAPI
SettingsSave (
  VOID
  )
{
  EFI_STATUS       Status;
  EDKII_JSON_VALUE Root     = NULL;
  EDKII_JSON_VALUE Settings = NULL;
  EDKII_JSON_VALUE Setting  = NULL;
  CHAR8            *Buffer  = NULL;

  // Verify Config File
  if (mConfigFile == NULL) {
    Status = EFI_NOT_READY;
    SettingsSetError (Status, "Config File is Not Open");
    return Status;
  }

  // Create JSON Root
  Root = JsonValueInitObject ();
  if (Root == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Cleanup;
  }

  // Create Settings Array
  Settings = JsonValueInitArray ();
  if (Settings == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Cleanup;
  }

  // Set Settings Array
  Status = JsonObjectSetValue (JsonValueGetObject (Root), "settings", Settings);
  if (EFI_ERROR (Status)) {
    goto Cleanup;
  }

  // Serialize Each Setting
  DYN_ARR_FOREACH (SETTING_ENTRY, Entry, mSettings) {
    // Create Setting Object
    Setting = JsonValueInitObject ();
    if (Setting == NULL) {
      Status = EFI_OUT_OF_RESOURCES;
      goto Cleanup;
    }

    // Set Setting Name Info
    Status = SetJsonString (JsonValueGetObject (Setting), "key", Entry->Key);
    if (!EFI_ERROR (Status)) {
      Status = SetJsonString (JsonValueGetObject (Setting), "name", Entry->Name);
    }

    if (!EFI_ERROR (Status)) {
      Status = SetJsonString (JsonValueGetObject (Setting), "category", Entry->Category);
    }

    if (EFI_ERROR (Status)) {
      goto Cleanup;
    }

    // Set Setting Value
    if (Entry->Type == VALUE_TYPE_BOOLEAN) {
      Status = SetJsonBoolean (JsonValueGetObject (Setting), "value", Entry->Value.Boolean);
    } else if (Entry->Type == VALUE_TYPE_INT) {
      Status = SetJsonInteger (JsonValueGetObject (Setting), "value", Entry->Value.Int);
    } else {
      DEBUG ((EFI_D_ERROR, "%a: Invalid Value Type %d!\n", __FUNCTION__, Entry->Type));
      Status = EFI_COMPROMISED_DATA;
    }

    if (EFI_ERROR (Status)) {
      goto Cleanup;
    }

    // Append Setting
    Status = JsonArrayAppendValue (JsonValueGetArray (Settings), Setting);
    if (EFI_ERROR (Status)) {
      goto Cleanup;
    }

    JsonValueFree (Setting);
    Setting = NULL;
  }

  // Dump JSON to String
  Buffer = JsonDumpString (Root, EDKII_JSON_INDENT (4));
  if (Buffer == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Cleanup;
  }

  // Write Config File
  Status = WriteFile (mConfigFile, AsciiStrLen (Buffer), Buffer);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Write Config File! Status = %r\n", __FUNCTION__, Status));
  }

Cleanup:
  if (Buffer != NULL) {
    FreePool (Buffer);
  }

  if (Setting != NULL) {
    JsonValueFree (Setting);
  }

  if (Settings != NULL) {
    JsonValueFree (Settings);
  }

  if (Root != NULL) {
    JsonValueFree (Root);
  }

  if (EFI_ERROR (Status)) {
    SettingsSetError (Status, "Failed to Save Settings");
  }

  return Status;
}

STATIC
EFI_STATUS
ParseSettingEntry (
  IN  EDKII_JSON_OBJECT SettingObject,
  OUT SETTING_ENTRY     *Entry
  )
{
  EDKII_JSON_VALUE   Value;
  CONST CHAR8        *Key;
  CONST CHAR8        *Name;
  CONST CHAR8        *Category;
  SETTING_VALUE      SettingValue;
  SETTING_VALUE_TYPE Type;

  if (SettingObject == NULL || Entry == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Parse Key
  Value = JsonObjectGetValue (SettingObject, "key");
  if (!JsonValueIsString (Value)) {
    return EFI_COMPROMISED_DATA;
  }

  // Get Key String
  Key = JsonValueGetString (Value);
  if (Key == NULL) {
    return EFI_COMPROMISED_DATA;
  }

  // Parse Name
  Value = JsonObjectGetValue (SettingObject, "name");
  if (!JsonValueIsString (Value)) {
    return EFI_COMPROMISED_DATA;
  }

  // Get Name String
  Name = JsonValueGetString (Value);
  if (Name == NULL) {
    return EFI_COMPROMISED_DATA;
  }

  // Parse Category
  Value = JsonObjectGetValue (SettingObject, "category");
  if (!JsonValueIsString (Value)) {
    return EFI_COMPROMISED_DATA;
  }

  // Get Category String
  Category = JsonValueGetString (Value);
  if (Category == NULL) {
    return EFI_COMPROMISED_DATA;
  }

  // Parse Value
  Value = JsonObjectGetValue (SettingObject, "value");
  if (JsonValueIsBoolean (Value)) {
    Type = VALUE_TYPE_BOOLEAN;
    SettingValue.Boolean = JsonValueGetBoolean (Value);
  } else if (JsonValueIsInteger (Value)) {
    Type = VALUE_TYPE_INT;
    SettingValue.Int = JsonValueGetInteger (Value);
  } else {
    return EFI_COMPROMISED_DATA;
  }

  // Fill Setting Entry
  Entry->Key = AllocateCopyPool (AsciiStrSize (Key), Key);
  if (Entry->Key == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Entry->Name = AllocateCopyPool (AsciiStrSize (Name), Name);
  if (Entry->Name == NULL) {
    FreePool ((VOID *)Entry->Key);
    return EFI_OUT_OF_RESOURCES;
  }

  Entry->Category = AllocateCopyPool (AsciiStrSize (Category), Category);
  if (Entry->Category == NULL) {
    FreePool ((VOID *)Entry->Key);
    FreePool ((VOID *)Entry->Name);
    return EFI_OUT_OF_RESOURCES;
  }

  Entry->Type  = Type;
  Entry->Value = SettingValue;

  return EFI_SUCCESS;
}

EFI_STATUS
SettingsParse (
  IN CHAR8 *Buffer
  )
{
  EFI_STATUS       Status;
  EDKII_JSON_VALUE Root     = NULL;
  EDKII_JSON_VALUE Settings = NULL;
  EDKII_JSON_VALUE Setting;
  EDKII_JSON_ERROR Error = { 0 };
  SETTING_ENTRY    Entry;
  UINTN            Index;

  if (Buffer == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Status = EFI_SUCCESS;

  // Load JSON From String
  Root = JsonLoadString (Buffer, 0, &Error);
  if (Root == NULL) {
    Status = EFI_LOAD_ERROR;
    DEBUG ((EFI_D_ERROR, "%a: Failed to Parse Config At %d:%d!\n", __FUNCTION__, Error.Line, Error.Column));
    SettingsSetError (Status, "Failed to Parse Config At %d:%d", Error.Line, Error.Column);
    return Status;
  }

  // Verify Root Object
  if (!JsonValueIsObject (Root)) {
    Status = EFI_COMPROMISED_DATA;
    goto Cleanup;
  }

  // Get Settings Array
  Settings = JsonObjectGetValue (Root, "settings");
  if (!JsonValueIsArray (Settings)) {
    Status = EFI_COMPROMISED_DATA;
    goto Cleanup;
  }

  // Parse Each Setting
  EDKII_JSON_ARRAY_FOREACH (JsonValueGetArray (Settings), Index, Setting) {
    if (!JsonValueIsObject (Setting)) {
      Status = EFI_COMPROMISED_DATA;
      goto Cleanup;
    }

    // Parse Setting Entry
    Status = ParseSettingEntry (JsonValueGetObject (Setting), &Entry);
    if (EFI_ERROR (Status)) {
      goto Cleanup;
    }

    // Append Setting
    DYN_ARR_APPEND (mSettings, Entry);
  }

  Status = EFI_SUCCESS;

Cleanup:
  if (Settings != NULL) {
    JsonValueFree (Settings);
  }

  if (Root != NULL) {
    JsonValueFree (Root);
  }

  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Parse Settings! Status = %r\n", __FUNCTION__, Status));
    SettingsSetError (Status, "Failed to Parse Settings");
  }

  return Status;
}
