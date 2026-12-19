#include "Settings.h"

STATIC
EFI_STATUS
GetFileInfo (
  IN  EFI_FILE_PROTOCOL *File,
  OUT EFI_FILE_INFO     **FileInfo
  )
{
  EFI_STATUS     Status;
  UINTN          InfoSize = 0;
  EFI_FILE_INFO *TempInfo = NULL;

  if (File == NULL || FileInfo == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  // Get File Info Size
  Status = File->GetInfo (File, &gEfiFileInfoGuid, &InfoSize, NULL);
  if (Status != EFI_BUFFER_TOO_SMALL) {
    return Status;
  }

  // Allocate File Info
  TempInfo = AllocatePool (InfoSize);
  if (TempInfo == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  // Get File Info
  Status = File->GetInfo (File, &gEfiFileInfoGuid, &InfoSize, TempInfo);
  if (EFI_ERROR (Status)) {
    FreePool (TempInfo);
    return Status;
  }

  *FileInfo = TempInfo;
  return EFI_SUCCESS;
}

EFI_STATUS
ReadFile (
  IN  EFI_FILE_PROTOCOL *File,
  OUT UINTN             *BufferSize,
  OUT CHAR8            **Buffer
  )
{
  EFI_STATUS     Status;
  UINTN          FileSize;
  UINTN          ReadSize;
  EFI_FILE_INFO *FileInfo = NULL;
  CHAR8         *FileData = NULL;

  if (File == NULL || Buffer == NULL || BufferSize == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *Buffer     = NULL;
  *BufferSize = 0;

  // Get File Info
  Status = GetFileInfo (File, &FileInfo);
  if (EFI_ERROR (Status)) {
    goto Cleanup;
  }

  // Verify File Size
  if (FileInfo->FileSize == 0) {
    Status = EFI_BAD_BUFFER_SIZE;
    goto Cleanup;
  }

  FileSize = (UINTN)FileInfo->FileSize;

  // Allocate Memory for File Data
  FileData = AllocateZeroPool (FileSize + 1);
  if (FileData == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Cleanup;
  }

  // Set File Position
  Status = File->SetPosition (File, 0);
  if (EFI_ERROR (Status)) {
    goto Cleanup;
  }

  // Read File
  ReadSize = FileSize;
  Status = File->Read (File, &ReadSize, FileData);
  if (EFI_ERROR (Status)) {
    goto Cleanup;
  } else if (ReadSize != FileSize) {
    Status = EFI_DEVICE_ERROR;
    goto Cleanup;
  }

  // Null Terminate
  FileData[FileSize] = '\0';

  // Pass File Data
  *Buffer     = FileData;
  *BufferSize = FileSize;
  FileData    = NULL;

Cleanup:
  if (FileData != NULL) {
    FreePool (FileData);
  }

  if (FileInfo != NULL) {
    FreePool (FileInfo);
  }

  return Status;
}

EFI_STATUS
WriteFile (
  IN EFI_FILE_PROTOCOL *File,
  IN UINTN              BufferSize,
  IN CHAR8             *Buffer
  )
{
  EFI_STATUS     Status;
  UINTN          WriteSize;
  EFI_FILE_INFO *FileInfo = NULL;

  if (File == NULL || Buffer == NULL || BufferSize == 0) {
    return EFI_INVALID_PARAMETER;
  }

  // Set File Position
  Status = File->SetPosition (File, 0);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Write File
  WriteSize = BufferSize;
  Status = File->Write (File, &WriteSize, Buffer);
  if (EFI_ERROR (Status)) {
    return Status;
  } else if (WriteSize != BufferSize) {
    return EFI_DEVICE_ERROR;
  }

  // Get File Info
  Status = GetFileInfo (File, &FileInfo);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Set File Size
  FileInfo->FileSize = BufferSize;
  Status = File->SetInfo (File, &gEfiFileInfoGuid, (UINTN)FileInfo->Size, FileInfo);

  // Free File Info
  FreePool (FileInfo);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Flush File
  return File->Flush (File);
}

EFI_STATUS
OpenConfigFile (
  IN  EFI_HANDLE         *PartitionHandles,
  IN  UINTN               PartitionCount,
  IN  BOOLEAN             Create,
  OUT EFI_FILE_PROTOCOL **ConfigFile
  )
{
  EFI_STATUS                       Status;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *SimpleFilesystemProtocol;
  EFI_FILE_PROTOCOL               *FileProtocol;
  UINT64                           OpenMode;

  if (PartitionHandles == NULL || ConfigFile == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  *ConfigFile = NULL;
  Status      = EFI_NOT_FOUND;

  // Set File Open Mode
  OpenMode = EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE;
  if (Create) {
    OpenMode |= EFI_FILE_MODE_CREATE;
  }

  // Go thru Each Partition
  for (UINTN Index = 0; Index < PartitionCount; Index++) {
    // Connect Partition Controller
    gBS->ConnectController (PartitionHandles[Index], NULL, NULL, TRUE);

    // Get File System Protocol
    Status = gBS->HandleProtocol (
                    PartitionHandles[Index],
                    &gEfiSimpleFileSystemProtocolGuid,
                    (VOID **)&SimpleFilesystemProtocol
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }

    // Open Root Directory
    Status = SimpleFilesystemProtocol->OpenVolume (SimpleFilesystemProtocol, &FileProtocol);
    if (EFI_ERROR (Status)) {
      continue;
    }

    // Open Config File
    Status = FileProtocol->Open (FileProtocol, ConfigFile, L"Silicium.json", OpenMode, 0);
    FileProtocol->Close (FileProtocol);
    if (EFI_ERROR (Status)) {
      continue;
    }

    return EFI_SUCCESS;
  }

  return Status;
}
