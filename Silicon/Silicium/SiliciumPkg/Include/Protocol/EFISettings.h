#ifndef _EFI_SETTINGS_H_
#define _EFI_SETTINGS_H_

#define SETTINGS_ERROR_MESSAGE_LENGTH  128

typedef enum {
  VALUE_TYPE_BOOLEAN,
  VALUE_TYPE_INT,
} SETTING_VALUE_TYPE;

typedef union {
  BOOLEAN Boolean;
  INT64 Int;
} SETTING_VALUE;

typedef struct {
  CONST CHAR8 *Key;
  CONST CHAR8 *Name;
  CONST CHAR8 *Category;

  SETTING_VALUE_TYPE Type;
  SETTING_VALUE Value;
} SETTING_ENTRY;

/**
  Gets an Existing Setting or Creates It Using the Supplied Default Value.

  When the Setting Already Exists and Has the Same Type, Its Stored Data Is
  Written Back to the Supplied Structure. If the Type Differs, the Stored
  Setting Is Reset to the Supplied Default Value and Saved.

  @param[in,out] Setting  - Setting Entry Containing the Key and Default Value.

  @retval EFI_SUCCESS             - The Setting Was Retrieved or Created Successfully.
  @retval EFI_INVALID_PARAMETER   - Setting or Its Key Is NULL or the Type Is Invalid.
  @retval EFI_OUT_OF_RESOURCES    - Memory or Configuration File Could Not Be Allocated.
  @retval EFI_NOT_READY           - Configuration File Is Not Open.
  @retval Other                   - Failed to Save the Configuration File.
**/
typedef
EFI_STATUS
(EFIAPI *EFI_SETTINGS_GET_OR_CREATE) (
  IN OUT SETTING_ENTRY *Setting
  );

/**
  Sets the Value of Existing Setting.

  @param[in] Key    - Setting Key.
  @param[in] Type   - Type of the Value Being Stored.
  @param[in] Value  - New Value for the Setting.

  @retval EFI_SUCCESS             - The Setting Was Updated Successfully.
  @retval EFI_INVALID_PARAMETER   - Key Is NULL or the Type Is Invalid.
  @retval EFI_NOT_FOUND           - No Setting With the Specified Key Exists.
**/
typedef
EFI_STATUS
(EFIAPI *EFI_SETTINGS_SET) (
  IN CONST CHAR8        *Key,
  IN SETTING_VALUE_TYPE  Type,
  IN SETTING_VALUE       Value
  );

/**
  Resets All Stored Settings to Their Default State.

  Clears the In Memory Settings Array.
**/
typedef
VOID
(EFIAPI *EFI_SETTINGS_RESET_TO_DEFAULT) (
  VOID
  );

/**
  Saves Current Settings to the Configuration File.

  @retval EFI_SUCCESS             - The Configuration File Was Saved Successfully.
  @retval EFI_NOT_READY           - Configuration File Is Not Open.
  @retval EFI_OUT_OF_RESOURCES    - Memory for JSON Data Could Not Be Allocated.
  @retval Other                   - Failed to Write or Update the Configuration File.
**/
typedef
EFI_STATUS
(EFIAPI *EFI_SETTINGS_SAVE) (
  VOID
  );

/**
  Gets Setting Entry by Index in the Settings Array.

  @param[in]  Index  - Index of the Setting.
  @param[out] Entry  - Buffer That Receives the Setting Entry.

  @retval EFI_SUCCESS             - The Setting Entry Was Returned Successfully.
  @retval EFI_INVALID_PARAMETER   - Entry Is NULL or Index Is Out of Range.
**/
typedef
EFI_STATUS
(EFIAPI *EFI_SETTINGS_GET_BY_INDEX) (
  IN  UINTN          Index,
  OUT SETTING_ENTRY *Entry
  );

/**
  Gets the Number of Stored Settings.

  @return The Number of Entries in the Settings Array.
**/
typedef
UINTN
(EFIAPI *EFI_SETTINGS_GET_COUNT) (
  VOID
  );

typedef struct {
  EFI_SETTINGS_GET_OR_CREATE GetOrCreate;
  EFI_SETTINGS_SET Set;
  EFI_SETTINGS_RESET_TO_DEFAULT ResetToDefault;
  EFI_SETTINGS_SAVE Save;
  EFI_SETTINGS_GET_BY_INDEX GetByIndex;
  EFI_SETTINGS_GET_COUNT GetCount;

  struct {
    EFI_STATUS Status;
    CHAR8 Message[SETTINGS_ERROR_MESSAGE_LENGTH];
  } Error;
} EFI_SETTINGS_PROTOCOL;

#endif /* _EFI_SETTINGS_H_ */
