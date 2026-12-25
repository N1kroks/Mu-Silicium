#include <Focaltech.h>
#include <Library/BaseMemoryLib.h>

#include <Protocol/EFISpi.h>

#define FOCALTECH_DATA_CRC_ENABLE BIT5
#define FOCALTECH_READ_FLAG BIT7
#define FOCALTECH_READ_CMD (FOCALTECH_READ_FLAG | FOCALTECH_DATA_CRC_ENABLE)
#define FOCALTECH_WRITE_CMD 0

#define FOCALTECH_STATUS_OFFSET 3
#define FOCALTECH_ERROR_MASK 0xA0

#define FOCALTECH_CRC_LEN 2
#define FOCALTECH_PREFIX_LEN 7
#define FOCALTECH_READ_OVERHEAD_LEN	(FOCALTECH_PREFIX_LEN + FOCALTECH_CRC_LEN)

STATIC EFI_SPI_PROTOCOL   *mSpiProtocol;
STATIC VOID               *mSpiHandle;
STATIC EFI_SPI_DEVICE_INFO mDeviceInfo;

STATIC
UINT16
CalculateCrc16Ccitt (
  IN UINT8 *Data,
  IN UINTN  DataSize)
{
  UINT16 Crc;
  UINTN  Index;
  UINT8  Bit;

  Crc  = 0xFFFF;

  for (Index = 0; Index < DataSize; Index++) {
    Crc ^= Data[Index];
    for (Bit = 0; Bit < 8; Bit++) {
      if (Crc & 1) {
        Crc = (Crc >> 1) ^ 0x8408;
      } else {
        Crc >>= 1;
      }
    }
  }

  return Crc;
}

EFI_STATUS
FocaltechSpiRead (
  IN  UINT8  Cmd,
  OUT UINT8 *Data,
  IN  UINT16 DataSize)
{
  UINT32 Status;
  UINT32 BufSize = FOCALTECH_READ_OVERHEAD_LEN + DataSize;
  UINT8  Buf[BufSize];

  SetMem (Buf, BufSize, 0);

  Buf[0] = Cmd;
  Buf[1] = FOCALTECH_READ_CMD;
  Buf[2] = DataSize >> 8;
  Buf[3] = DataSize & 0xFF;

  Status = mSpiProtocol->Transfer (mSpiHandle, &mDeviceInfo, Buf, BufSize, Buf, BufSize);
  if (Status != 0) {
    return EFI_DEVICE_ERROR;
  }

  if (Buf[FOCALTECH_STATUS_OFFSET] & FOCALTECH_ERROR_MASK) {
    return EFI_PROTOCOL_ERROR;
  }

  UINT16 CalculatedCrc = CalculateCrc16Ccitt (Buf + FOCALTECH_PREFIX_LEN, DataSize);
  UINT16 ReceivedCrc = Buf[FOCALTECH_PREFIX_LEN + DataSize] | (Buf[FOCALTECH_PREFIX_LEN + DataSize + 1] << 8);
  if (CalculatedCrc != ReceivedCrc) {
    return EFI_CRC_ERROR;
  }

  CopyMem (Data, Buf + FOCALTECH_PREFIX_LEN, DataSize);
  return EFI_SUCCESS;
}

EFI_STATUS
FocaltechSpiWrite (
  IN UINT8 *Cmd,
  IN UINT16 ValueSize)
{
  UINT32 Status;
  UINT32 BufSize = FOCALTECH_PREFIX_LEN + ValueSize;
  UINT8  Buf[BufSize];

  SetMem (Buf, BufSize, 0);

  Buf[0] = *Cmd;
  Buf[1] = FOCALTECH_WRITE_CMD;
  Buf[2] = ValueSize >> 8;
  Buf[3] = ValueSize & 0xFF;
  CopyMem (Buf + FOCALTECH_PREFIX_LEN, Cmd + 1, ValueSize);

  Status = mSpiProtocol->Transfer (mSpiHandle, &mDeviceInfo, Buf, BufSize, Buf, BufSize);
  if (Status != 0) {
    return EFI_DEVICE_ERROR;
  }

  if (Buf[FOCALTECH_STATUS_OFFSET] & FOCALTECH_ERROR_MASK) {
    return EFI_PROTOCOL_ERROR;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
FocaltechSpiInit (
    VOID)
{
  EFI_STATUS Status;
  UINT32     SpiStatus;
  UINT8      ReadBuffer[2];
  UINT16     ChipId;

  Status = gBS->LocateProtocol (&gQcomSPIProtocolGuid, NULL, (VOID *)&mSpiProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Locate SPI Protocol! Status = %r\n", Status));
    return Status;
  }

  SpiStatus = mSpiProtocol->Open (5, &mSpiHandle);
  if (SpiStatus != 0) {
    DEBUG ((EFI_D_ERROR, "Failed to Open SPI! Status = %d\n", SpiStatus));
    return EFI_DEVICE_ERROR;
  }

  mDeviceInfo.BusInfo.DeassertionTime = 50;
  mDeviceInfo.BusInfo.MinBusClockHz = 0;
  mDeviceInfo.BusInfo.MaxBusClockHz = 8000000;
  mDeviceInfo.TransferInfo.WordLengthBits = 8;

  FocaltechSpiRead(0xA3, &ReadBuffer[0], 1);
  FocaltechSpiRead(0x9F, &ReadBuffer[1], 1);

  ChipId = (ReadBuffer[0] << 8) | ReadBuffer[1];
  if (ChipId != 0x5652) {
    DEBUG ((EFI_D_ERROR, "Chip Id mismatch expected: 0x5652, got: 0x%x\n", ChipId));
  }

  return EFI_SUCCESS;
}