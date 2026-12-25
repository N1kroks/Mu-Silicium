#include <Focaltech.h>

#include <Protocol/EFICmdDb.h>
#include <Protocol/EFIRpmh.h>

#define RPMH_REGULATOR_REG_VRM_VOLTAGE 0x0
#define RPMH_REGULATOR_REG_ENABLE      0x4

STATIC EFI_CMD_DB_PROTOCOL *mCmdDbProtocol;
STATIC EFI_RPMH_PROTOCOL   *mRpmhProtocol;
STATIC VOID                *mRpmhClient;

STATIC
EFI_STATUS
RpmhWriteCommand (
  IN UINT32 Address,
  IN UINT32 Data)
{
  EFI_STATUS Status;
  UINT32     RequestId;

  Status = mRpmhProtocol->RpmhIssueCommand (mRpmhClient, RPMH_SET_ACTIVE, TRUE, Address, Data, &RequestId);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to issue RPMH command (addr 0x%x, data 0x%x)! Status = %r\n", Address, Data, Status));
    return Status;
  }

  Status = mRpmhProtocol->RpmhChurnAll (mRpmhClient, RequestId);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to wait for RPMH command! Status = %r\n", Status));
    return Status;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EnableLdo (
  IN CONST CHAR8 *ResourceName,
  IN UINT32       VoltageMv)
{
  EFI_STATUS Status;
  UINT32     Address;

  Address = 0;
  Status = mCmdDbProtocol->QueryAddress (mCmdDbProtocol, ResourceName, &Address);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to query %a address! Status = %r\n", ResourceName, Status));
    return Status;
  }

  Status = RpmhWriteCommand (Address + RPMH_REGULATOR_REG_VRM_VOLTAGE, VoltageMv);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = RpmhWriteCommand (Address + RPMH_REGULATOR_REG_ENABLE, TRUE);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
FocaltechRpmhInit(
    VOID)
{
  EFI_STATUS Status;

  Status = gBS->LocateProtocol (&gEfiCmdDbProtocolGuid, NULL, (VOID *)&mCmdDbProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Locate Cmd-DB Protocol! Status = %r\n", Status));
    return Status;
  }

  Status = gBS->LocateProtocol (&gEfiRpmhProtocolGuid, NULL, (VOID *)&mRpmhProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Locate RPMH Protocol! Status = %r\n", Status));
    return Status;
  }

  Status = mRpmhProtocol->RpmhCreateHandle (RPMH_DRV_ID_HLOS, "Focaltech", &mRpmhClient);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Create RPMH Client! Status = %r\n", Status));
    return Status;
  }

  Status  = EnableLdo ("ldoc10", 3000);
  Status |= EnableLdo ("ldoc1", 1800);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Enable LDO! Status = %r\n", Status));
    return Status;
  }

  return Status;
}