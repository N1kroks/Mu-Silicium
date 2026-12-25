#ifndef _EFI_DALSYS_H_
#define _EFI_DALSYS_H_

typedef UINT64 EFI_DALSYS_PROPERTY_HANDLE[2];

typedef struct {
  UINT32 Type;
  UINT32 Len;
  union {
    CONST VOID *Struct;
  } Value;
} EFI_DALSYS_PROPERTY_VALUE;

typedef
INT32
(*EFI_GET_PROPERTY_HANDLE_BY_STRING) (
  IN  CONST CHAR8  *DeviceName,
  OUT EFI_DALSYS_PROPERTY_HANDLE Handle
  );

typedef
INT32
(*EFI_GET_PROPERTY_VALUE) (
  IN  EFI_DALSYS_PROPERTY_HANDLE  Handle,
  IN  CONST CHAR8                *PropName,
  IN  UINT32                      Id,
  OUT EFI_DALSYS_PROPERTY_VALUE  *PropertyValue
  );

typedef struct {
  VOID                              *Unknown1[24];
  EFI_GET_PROPERTY_HANDLE_BY_STRING  GetPropertyHandleByString;
  VOID                              *Unknown2[6];
  EFI_GET_PROPERTY_VALUE             GetPropertyValue;
} EFI_DALSYS_FUNC_TABLE;

typedef
VOID
(EFIAPI *EFI_DALSYS_INIT) (
  IN  VOID                   *Unknown1,
  IN  VOID                   *Unknown2,
  OUT EFI_DALSYS_FUNC_TABLE **FuncTable
  );

//
// Define Protocol Functions
//
typedef struct {
  UINT64           Revision;
  EFI_DALSYS_INIT  Init;
  VOID            *Deinit;
} EFI_DALSYS_PROTOCOL;

#endif /* _EFI_DALSYS_H_ */
