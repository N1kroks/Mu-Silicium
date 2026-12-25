#ifndef _EFI_RPMH_H_
#define _EFI_RPMH_H_

typedef enum {
  RPMH_DRV_ID_HLOS = 2,
} EFI_RPMH_DRV_ID;

typedef enum {
  RPMH_SET_ACTIVE,
  RPMH_SET_SLEEP,
  RPMH_SET_WAKE
} EFI_RPMH_SET;

typedef
EFI_STATUS
(EFIAPI *EFI_RPMH_CREATE_HANDLE) (
  IN  EFI_RPMH_DRV_ID DrvId,
  IN  CONST CHAR8    *ClientName,
  OUT VOID          **Handle
  );

typedef
EFI_STATUS
(EFIAPI *EFI_RPMH_ISSUE_COMMAND) (
  IN  VOID        *Handle,
  IN  EFI_RPMH_SET Set,
  IN  BOOLEAN      Completion,
  IN  UINT32       Address,
  IN  UINT32       Data,
  OUT UINT32      *RequestId
  );

typedef
EFI_STATUS
(EFIAPI *EFI_RPMH_CHURN_ALL) (
  IN VOID  *Handle,
  IN UINT32 RequestId
  );

//
// Define Protocol Functions
//
typedef struct {
  UINT64                 Revision;
  VOID                  *RpmhInit;
  VOID                  *RpmhIsDrvIdValid;
  VOID                  *RpmhTcsNumCmds;
  VOID                  *RpmhCreateHandleInternal;
  VOID                  *RpmhCreateHandleExplicit;
  EFI_RPMH_CREATE_HANDLE RpmhCreateHandle;
  VOID                  *RpmhInvalidateExplicitCmds;
  VOID                  *RpmhClientRegisterCompletionCallback;
  VOID                  *RpmhDeleteHandle;
  VOID                  *RpmhFindResourceCommand;
  EFI_RPMH_CHURN_ALL     RpmhChurnAll;
  VOID                  *RpmhChurnSignle;
  VOID                  *RpmhFinishAmc;
  VOID                  *RpmhFinishSleepWakeAmc;
  VOID                  *RpmhIssueCommandSet;
  VOID                  *RpmhInvalidateSleepCommand;
  VOID                  *RpmhInvalidateWakeCommand;
  VOID                  *RpmhIssueReadCommand;
  EFI_RPMH_ISSUE_COMMAND RpmhIssueCommand;
  VOID                  *RpmhEnterSleep;
  VOID                  *RpmhExitSleep;
  VOID                  *RpmhDeInit;
  VOID                  *RpmhBarrierAll;
  VOID                  *RpmhBarrierSignle;
} EFI_RPMH_PROTOCOL;

#endif /* _EFI_RPMH_H_ */
