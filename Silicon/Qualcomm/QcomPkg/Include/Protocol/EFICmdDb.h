#ifndef _EFI_CMD_DB_H_
#define _EFI_CMD_DB_H_

//
// Declare forward reference to the Cmd Db Protocol
//
typedef struct _EFI_CMD_DB_PROTOCOL EFI_CMD_DB_PROTOCOL;

typedef
EFI_STATUS
(EFIAPI *EFI_CMD_DB_QUERY_ADDRESS) (
  IN  EFI_CMD_DB_PROTOCOL *This,
  IN  CONST CHAR8         *ResourceName,
  OUT UINT32              *Address
  );

//
// Define Protocol Functions
//
struct _EFI_CMD_DB_PROTOCOL {
  UINT64                   Revision;
  VOID                    *Query;
  EFI_CMD_DB_QUERY_ADDRESS QueryAddress;
  VOID                    *QueryPriority;
  VOID                    *QueryPriorityResId;
  VOID                    *QueryVersion;
  VOID                    *QueryLen;
  VOID                    *QueryAuxData;
  VOID                    *QuerySlvId;
};

#endif /* _EFI_CMD_DB_H_ */
