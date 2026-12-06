#include <efi.h>
#include <efilib.h>

EFI_STATUS
efi_main(
    EFI_HANDLE ImageHandle,
    EFI_SYSTEM_TABLE *SystemTable
)
{
    EFI_STATUS Status;
    EFI_LOADED_IMAGE *LoadedImage = NULL;
    EFI_DEVICE_PATH *ArmitoPath = NULL;
    EFI_HANDLE ArmitoHandle = NULL;

    InitializeLib(ImageHandle, SystemTable);

    Print(L"\r\n========== ARMITO BOOTSTRAP ==========\r\n");
    Print(L"EXECUTABLE=BOOTX64.EFI\r\n");
    Print(L"BOOTSTRAP_ENTRY=PASS\r\n");

    Status = uefi_call_wrapper(
        BS->HandleProtocol,
        3,
        ImageHandle,
        &LoadedImageProtocol,
        (VOID **)&LoadedImage
    );

    if (EFI_ERROR(Status) ||
        LoadedImage == NULL ||
        LoadedImage->DeviceHandle == NULL) {

        Print(L"BOOT_DEVICE_RESOLUTION=FAIL: %r\r\n", Status);

        return EFI_ERROR(Status)
            ? Status
            : EFI_NOT_FOUND;
    }

    Print(L"BOOT_DEVICE_RESOLUTION=PASS\r\n");

    ArmitoPath = FileDevicePath(
        LoadedImage->DeviceHandle,
        L"\\EFI\\Armito\\Armito.efi"
    );

    if (ArmitoPath == NULL) {
        Print(L"ARMITO_DEVICE_PATH=FAIL\r\n");
        return EFI_OUT_OF_RESOURCES;
    }

    Print(L"ARMITO_DEVICE_PATH=PASS\r\n");

    Status = uefi_call_wrapper(
        BS->LoadImage,
        6,
        FALSE,
        ImageHandle,
        ArmitoPath,
        NULL,
        0,
        &ArmitoHandle
    );

    FreePool(ArmitoPath);

    if (EFI_ERROR(Status)) {
        Print(L"ARMITO_LOAD_IMAGE=FAIL: %r\r\n", Status);
        return Status;
    }

    Print(L"ARMITO_LOAD_IMAGE=PASS\r\n");
    Print(L"ARMITO_HANDOFF=STARTING\r\n");

    Status = uefi_call_wrapper(
        BS->StartImage,
        3,
        ArmitoHandle,
        NULL,
        NULL
    );

    if (EFI_ERROR(Status)) {
        Print(L"ARMITO_HANDOFF=FAIL: %r\r\n", Status);
        return Status;
    }

    Print(L"ARMITO_HANDOFF=PASS\r\n");

    return EFI_SUCCESS;
}
