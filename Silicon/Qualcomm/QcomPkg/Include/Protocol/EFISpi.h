#ifndef _EFI_SPI_H_
#define _EFI_SPI_H_

typedef struct {
  UINT32 ClockAlwaysOn;
  UINT32 ClockIdleHigh;
  UINT32 TransmitOnLeadingEdge;
  UINT32 DeassertionTime;
  UINT32 MinBusClockHz;
  UINT32 MaxBusClockHz;
  UINT32 ChipSelectActiveHigh;
  UINT32 HoldChipSelect;
  UINT32 EnableHighSpeed;
} EFI_SPI_BUS_INFO;

typedef struct {
  UINT32 ChipSelect;
  UINT32 IsSlave;
} EFI_SPI_BOARD_INFO;

typedef struct {
  UINT32 WordLengthBits;
  UINT32 EnableLoopback;
} EFI_SPI_TRANSFER_INFO;

typedef struct {
  EFI_SPI_BUS_INFO      BusInfo;
  EFI_SPI_BOARD_INFO    BoardInfo;
  EFI_SPI_TRANSFER_INFO TransferInfo;
} EFI_SPI_DEVICE_INFO;

typedef
UINT32
(EFIAPI *EFI_SPI_OPEN) (
  IN  UINT8   Instance,
  OUT VOID  **Handle
  );

typedef
UINT32
(EFIAPI *EFI_SPI_TRANSFER) (
  IN  VOID                *Handle,
  IN  EFI_SPI_DEVICE_INFO *DeviceInfo,
  IN  CONST UINT8         *WriteBuffer,
  IN  UINT32               WriteLen,
  OUT UINT8               *ReadBuffer,
  IN  UINT32               ReadLen
  );

typedef
UINT32
(EFIAPI *EFI_SPI_CLOSE) (
  IN VOID *Handle
  );

//
// Define Protocol Functions
//
typedef struct {
  UINT64           Revision;
  EFI_SPI_OPEN     Open;
  EFI_SPI_TRANSFER Transfer;
  EFI_SPI_CLOSE    Close;
} EFI_SPI_PROTOCOL;

#endif /* _EFI_SPI_H_ */
