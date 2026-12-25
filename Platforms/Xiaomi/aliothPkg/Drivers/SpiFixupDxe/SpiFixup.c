#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseLib.h>

#include <Protocol/EFIDalsys.h>

#define SPI_HANDLE_POINTER 'SPI5'

typedef struct {
  UINT32 SeFrequency;
  UINT32 BusSpeed;
  UINT8  ClockDivider;
} SPI_CLOCK_CONFIG;

typedef struct {
  UINT64  CoreAddress;
  UINT64  CommonAddress;
  UINT32  CoreOffset;
  UINT8   Unknown1;
  UINT8   CoreIndex;
  UINT16  Unknown2;
  BOOLEAN PolledMode;
  UINT8   Unknown3[8];

  UINT32 MisoEncoding;
  UINT32 MosiEncoding;
  UINT32 CsEncoding;
  UINT32 ClkEncoding;

  UINT32 SleepMisoEncoding;
  UINT32 SleepMosiEncoding;
  UINT32 SleepCsEncoding;
  UINT32 SleepClkEncoding;

  UINT8 Unknown4[16];

  CONST CHAR8 **CommonClocks;
  CONST CHAR8 **SeClock;

  CONST SPI_CLOCK_CONFIG *ClockConfig;
} SPI_CONFIG;

STATIC EFI_GET_PROPERTY_HANDLE_BY_STRING OriginalGetPropertyHandleByString;
STATIC EFI_GET_PROPERTY_VALUE OriginalGetPropertyValue;

STATIC CONST SPI_CLOCK_CONFIG ClockConfig[] = {
	{ 19200000, 0, 0} ,
	{ 32000000, 0, 0} ,
	{ 38400000, 0, 0} ,
	{ 48000000, 0, 0} ,
	{ 64000000, 0, 0} ,
	{ 96000000, 0, 0} ,
	{100000000, 0, 0} ,
};

STATIC CONST CHAR8 *CommonClocksQUP0[] = {
  "gcc_qupv3_wrap0_core_2x_clk",
  "gcc_qupv3_wrap0_core_clk",
  "gcc_qupv3_wrap_0_s_ahb_clk",
  "gcc_qupv3_wrap_0_m_ahb_clk",
  NULL,
};

STATIC CONST CHAR8 *SeClock[] = {
  "gcc_qupv3_wrap0_s4_clk"
};

STATIC CONST SPI_CONFIG Spi5Config = {
  .CoreAddress   = 0x900000,
  .CommonAddress = 0x9C0000,
  .CoreOffset    = 0x90000,
  .CoreIndex     = 4,
  .PolledMode    = TRUE,

  .MisoEncoding = 0x48081,
  .MosiEncoding = 0x4C091,
  .CsEncoding   = 0x4C0B1,
  .ClkEncoding  = 0x440a1,

  .SleepMisoEncoding = 0x8080,
  .SleepMosiEncoding = 0x8090,
  .SleepCsEncoding   = 0x80b0,
  .SleepClkEncoding  = 0x80a0,

  .CommonClocks = CommonClocksQUP0,
  .SeClock      = SeClock,
  .ClockConfig  = ClockConfig,
};

INT32
GetPropertyHandleByString (
  IN  CONST CHAR8  *DeviceName,
  OUT EFI_DALSYS_PROPERTY_HANDLE Handle)
{
  if (DeviceName != NULL && AsciiStrCmp (DeviceName, "/dev/SPI5") == 0) {
    Handle[0] = SPI_HANDLE_POINTER;
    Handle[1] = SPI_HANDLE_POINTER;

    return 0;
  }

  return OriginalGetPropertyHandleByString (DeviceName, Handle);
}

INT32
GetPropertyValue (
  IN  EFI_DALSYS_PROPERTY_HANDLE  Handle,
  IN  CONST CHAR8                *PropName,
  IN  UINT32                      Id,
  OUT EFI_DALSYS_PROPERTY_VALUE  *PropertyValue)
{
  if (PropertyValue != NULL && PropName != NULL && AsciiStrCmp (PropName, "config") == 0 && Handle[0] == SPI_HANDLE_POINTER && Handle[1] == SPI_HANDLE_POINTER) {
    PropertyValue->Value.Struct = &Spi5Config;
    return 0;
  }

  return OriginalGetPropertyValue (Handle, PropName, Id, PropertyValue);
}

EFI_STATUS
EFIAPI
FixSpi (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable)
{
  EFI_STATUS             Status;
  EFI_DALSYS_PROTOCOL   *DalsysProtocol;
  EFI_DALSYS_FUNC_TABLE *DalsysFuncTable;

  // Locate DALSYS Protocol
  Status = gBS->LocateProtocol (&gEfiDalSysProtocolGuid, NULL, (VOID *)&DalsysProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Locate DALSYS Protocol! Status = %r\n", Status));
    return Status;
  }

  // Init Dalsys to get function table
  DalsysProtocol->Init (NULL, NULL, &DalsysFuncTable);

  // Save original pointer to functions
  OriginalGetPropertyHandleByString = DalsysFuncTable->GetPropertyHandleByString;
  OriginalGetPropertyValue = DalsysFuncTable->GetPropertyValue;

  // Hook functions
  DalsysFuncTable->GetPropertyHandleByString = GetPropertyHandleByString;
  DalsysFuncTable->GetPropertyValue = GetPropertyValue;

  return EFI_SUCCESS;
}
