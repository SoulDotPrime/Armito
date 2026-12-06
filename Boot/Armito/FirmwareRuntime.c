#include <efi.h>
#include <efilib.h>

#include "FirmwareRuntime.h"
#include "RuntimeManifest.h"

#define FIRMWARE_STAGING_BASE 0x840000000ULL
#define READ_CHUNK (1024U * 1024U)

EFI_STATUS ArmitoFirmwareRuntimeRelease(
    ARMITO_FIRMWARE_RUNTIME *Runtime)
{
    if (!Runtime)
        return EFI_INVALID_PARAMETER;

    EFI_STATUS Status = EFI_SUCCESS;

    if (Runtime->Staging.Allocated)
        Status = ArmitoGuestMemoryRelease(
            &Runtime->Staging);

    if (!EFI_ERROR(Status))
        SetMem(Runtime, sizeof(*Runtime), 0);

    return Status;
}

EFI_STATUS ArmitoFirmwareRuntimeLoad(
    EFI_HANDLE ImageHandle,
    ARMITO_FIRMWARE_RUNTIME *Runtime)
{
    EFI_STATUS Status;
    EFI_LOADED_IMAGE *Image = NULL;
    EFI_FILE_IO_INTERFACE *FS = NULL;
    EFI_FILE_HANDLE Root = NULL;
    EFI_FILE_HANDLE File = NULL;

    if (!Runtime || !ImageHandle)
        return EFI_INVALID_PARAMETER;

    if (Runtime->Staging.Allocated)
        return EFI_ALREADY_STARTED;

    SetMem(Runtime, sizeof(*Runtime), 0);

    Status = uefi_call_wrapper(
        BS->HandleProtocol, 3,
        ImageHandle,
        &LoadedImageProtocol,
        (VOID **)&Image);

    if (EFI_ERROR(Status))
        goto Cleanup;

    Status = uefi_call_wrapper(
        BS->HandleProtocol, 3,
        Image->DeviceHandle,
        &FileSystemProtocol,
        (VOID **)&FS);

    if (EFI_ERROR(Status))
        goto Cleanup;

    Status = uefi_call_wrapper(
        FS->OpenVolume, 2, FS, &Root);

    if (EFI_ERROR(Status))
        goto Cleanup;

    Status = ArmitoGuestMemoryAllocate(
        &Runtime->Staging,
        FIRMWARE_STAGING_BASE,
        ARMITO_RUNTIME_STAGING_BYTES);

    if (EFI_ERROR(Status))
        goto Cleanup;

    for (UINTN i = 0;
         i < ARMITO_RUNTIME_FIRMWARE_COUNT;
         ++i) {

        const ARMITO_RUNTIME_FIRMWARE *Entry =
            &RuntimeFirmware[i];

        if (Entry->StagingOffset >
                Runtime->Staging.Size ||
            Entry->Bytes >
                Runtime->Staging.Size -
                Entry->StagingOffset) {

            Status = EFI_COMPROMISED_DATA;
            goto Cleanup;
        }

        Status = uefi_call_wrapper(
            Root->Open, 5,
            Root, &File,
            (CHAR16 *)Entry->Path,
            EFI_FILE_MODE_READ, 0);

        if (EFI_ERROR(Status)) {
            Print(L"C4_FILE_OPEN_FAILED=%s STATUS=%r\n",
                Entry->Path, Status);
            goto Cleanup;
        }

        UINT64 Remaining = Entry->Bytes;
        UINT64 Offset = Entry->StagingOffset;

        while (Remaining) {

            UINTN Requested =
                Remaining > READ_CHUNK
                ? READ_CHUNK : (UINTN)Remaining;

            UINTN Bytes = Requested;

            VOID *Destination = (VOID *)(UINTN)(
                Runtime->Staging.HostBase + Offset);

            Status = uefi_call_wrapper(
                File->Read, 3,
                File, &Bytes, Destination);

            if (EFI_ERROR(Status))
                goto Cleanup;

            if (!Bytes || Bytes > Requested) {
                Status = EFI_COMPROMISED_DATA;
                goto Cleanup;
            }

            Remaining -= Bytes;
            Offset += Bytes;
        }

        UINT8 Extra;
        UINTN ExtraBytes = 1;

        Status = uefi_call_wrapper(
            File->Read, 3,
            File, &ExtraBytes, &Extra);

        if (EFI_ERROR(Status))
            goto Cleanup;

        if (ExtraBytes != 0) {
            Status = EFI_COMPROMISED_DATA;
            goto Cleanup;
        }

        Status = uefi_call_wrapper(
            File->Close, 1, File);

        File = NULL;

        if (EFI_ERROR(Status))
            goto Cleanup;

        Runtime->LoadedFiles++;
        Runtime->LoadedBytes += Entry->Bytes;

        Print(L"C4_FIRMWARE_LOADED=%s BYTES=%lu\n",
            Entry->Path, Entry->Bytes);
    }

    Runtime->Ready = TRUE;

    Print(L"C4_FIRMWARE_FILES_LOADED=%u\n",
        Runtime->LoadedFiles);

    Print(L"C4_FIRMWARE_BYTES_LOADED=%lu\n",
        Runtime->LoadedBytes);

    Print(L"C4_FIRMWARE_STAGING_BASE=0x%lx\n",
        Runtime->Staging.GuestBase);

    Print(L"C4_FIRMWARE_STAGING_SIZE=%lu\n",
        Runtime->Staging.Size);

    Print(L"C4_FIRMWARE_RUNTIME_LOADER=PASS\n");
    Print(L"C4_EFI_SHA256_VERIFICATION=PENDING\n");
    Print(L"C4_FIRMWARE_EXECUTION_MAPPING=PENDING\n");
    Print(L"C4_FIRMWARE_EXECUTION_AUTHORIZED=NO\n");

    Status = EFI_SUCCESS;

Cleanup:

    if (File)
        uefi_call_wrapper(File->Close, 1, File);

    if (Root)
        uefi_call_wrapper(Root->Close, 1, Root);

    if (EFI_ERROR(Status)) {
        Print(L"C4_FIRMWARE_RUNTIME_FAILURE=%r\n",
            Status);

        ArmitoFirmwareRuntimeRelease(Runtime);
    }

    return Status;
}
