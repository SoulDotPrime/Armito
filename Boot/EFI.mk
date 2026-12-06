
EFI_REFERENCE_OBJS = \
    $(EFI_OBJECTS)/Armito/FirmwareRuntime.o \
    $(EFI_OBJECTS)/Decoder/Decoder.o \
    $(EFI_OBJECTS)/Decoder/DecoderSource.o \
    $(EFI_OBJECTS)/Decoder/DecoderRegister.o \
    $(EFI_OBJECTS)/Decoder/DecoderStats.o \
    $(EFI_OBJECTS)/Decoder/AARCH64/Catalog/AARCH64Catalog.o \
    $(EFI_OBJECTS)/Decoder/AARCH64/Operands/AARCH64Operands.o \
    $(EFI_OBJECTS)/Decoder/AARCH64/AARCH64.o \
    $(EFI_OBJECTS)/Architecture/AARCH64/AppleAMXDecode.o \
    $(EFI_OBJECTS)/Architecture/AARCH64/AppleProprietaryISA.o \
    $(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/DecoderBinding.o \
    $(EFI_OBJECTS)/Armito/GuestDecodedExecution.o \
    $(EFI_OBJECTS)/Armito/FreestandingStrings.o \
    $(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/X86Backend.o \
    $(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/UIRLowering.o \
    $(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/StateLowering.o \
    $(EFI_OBJECTS)/CPUToCPU/ReferenceExecution.o \
    $(EFI_OBJECTS)/CPUToCPU/ReferenceMemory.o \
    $(EFI_OBJECTS)/CPUToCPU/ReferenceDispatch.o \
    $(EFI_OBJECTS)/Armito/GuestReferenceExecution.o \
    $(EFI_OBJECTS)/Armito/GuestNativeExecution.o

EFI_CC := gcc
EFI_LD := ld
EFI_OBJCOPY := objcopy

EFI_ARCH := x86_64
EFI_INCLUDE := /usr/include/efi

EFI_CRT := $(firstword $(wildcard \
    /usr/lib/crt0-efi-x86_64.o \
    /usr/lib64/crt0-efi-x86_64.o \
    /usr/lib/x86_64-linux-gnu/crt0-efi-x86_64.o))

EFI_LDS := $(firstword $(wildcard \
    /usr/lib/elf_x86_64_efi.lds \
    /usr/lib64/elf_x86_64_efi.lds \
    /usr/lib/x86_64-linux-gnu/elf_x86_64_efi.lds))

EFI_LIBDIR := $(dir $(EFI_CRT))

EFI_OUTPUT := Build/EFI
EFI_OBJECTS := Build/EFIObjects

EFI_BOOT_OBJ := $(EFI_OBJECTS)/Bootstrap/Bootstrap.o
EFI_BOOT_ELF := $(EFI_OBJECTS)/Bootstrap/Bootstrap.so

EFI_TIMER_ARCH_OBJS := $(EFI_OBJECTS)/Architecture/AARCH64/AppleTimer.o $(EFI_OBJECTS)/Architecture/AARCH64/AppleTimerSMP.o
EFI_TIMER_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/GuestTimer.o

EFI_HOST_CLOCK_OBJ := $(EFI_OBJECTS)/Core/HostClock.o
EFI_HOST_CLOCK_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/HostClockEFI.o

EFI_UIR_OBJS := $(EFI_OBJECTS)/IR/IR.o $(EFI_OBJECTS)/IR/IRContext.o $(EFI_OBJECTS)/IR/IRTypeset.o $(EFI_OBJECTS)/IR/IRValue.o $(EFI_OBJECTS)/IR/IROperation.o $(EFI_OBJECTS)/IR/IRBlock.o $(EFI_OBJECTS)/IR/IRCPUState.o
EFI_UIR_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/GuestUIR.o

EFI_C2C_OBJ := $(EFI_OBJECTS)/CPUToCPU/CPUToCPU.o
EFI_C2C_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/GuestCPUToCPU.o

EFI_VERBOSE_OBJ := $(EFI_OBJECTS)/Armito/ArmitoVerbose.o
EFI_CORE_OBJ := $(EFI_OBJECTS)/Armito/ArmitoEntry.o $(EFI_VERBOSE_OBJ)

EFI_CORE_ELF := $(EFI_OBJECTS)/Armito/Armito.so
EFI_HSG_OBJ := $(EFI_OBJECTS)/Armito/HOSTSpecGUEST.o
EFI_GUEST_OBJ := $(EFI_OBJECTS)/Armito/GuestSpec.o
EFI_MATRIX_OBJ := $(EFI_OBJECTS)/Armito/CorrelationMatrix.o
EFI_PLAN_OBJ := $(EFI_OBJECTS)/Armito/ExecutionPlan.o
EFI_MEMORY_OBJ := $(EFI_OBJECTS)/Armito/GuestMemory.o
EFI_BUS_OBJ := $(EFI_OBJECTS)/Core/MemoryBus.o
EFI_BUS_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/GuestMemoryBus.o
EFI_CPU_ARCH_OBJS := $(EFI_OBJECTS)/Architecture/AARCH64/AARCH64SysReg.o $(EFI_OBJECTS)/Architecture/AARCH64/AppleSysReg.o $(EFI_OBJECTS)/Architecture/AARCH64/AppleM3SysRegCandidates.o $(EFI_OBJECTS)/Architecture/AARCH64/AppleM3SysRegAccess.o $(EFI_OBJECTS)/Architecture/AARCH64/AppleCPUState.o $(EFI_OBJECTS)/Architecture/AARCH64/AppleFastIPI.o $(EFI_OBJECTS)/Architecture/AARCH64/AppleSMP.o $(EFI_OBJECTS)/Architecture/AARCH64/AARCH64CPUState.o $(EFI_OBJECTS)/Architecture/AARCH64/AARCH64PointerAuth.o
EFI_CPU_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/GuestCPUState.o
EFI_MMU_ARCH_OBJ := $(EFI_OBJECTS)/Architecture/AARCH64/AppleMMU.o
EFI_MMU_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/GuestMMU.o

EFI_AIC_ADAPTER_OBJ := $(EFI_OBJECTS)/Armito/GuestAIC.o

EFI_AIC_ARCH_OBJS := \
    $(EFI_OBJECTS)/Architecture/AARCH64/AppleAIC.o \
    $(EFI_OBJECTS)/Architecture/AARCH64/AppleMemoryBus.o



EFI_CFLAGS := \
    -std=gnu11 \
    -O2 \
    -Wall \
    -Wextra \
    -Werror \
    -ffreestanding \
    -fpic \
    -fshort-wchar \
    -fno-stack-protector \
    -fno-stack-check \
    -mno-red-zone \
    -maccumulate-outgoing-args \
    -DEFI_FUNCTION_WRAPPER \
    -I$(EFI_INCLUDE) \
    -I$(EFI_INCLUDE)/$(EFI_ARCH) \
    -I$(EFI_INCLUDE)/protocol

EFI_LDFLAGS := \
    -nostdlib \
    -znocombreloc \
    -shared \
    -Bsymbolic \
    -T $(EFI_LDS) \
    -L$(EFI_LIBDIR)

EFI_SECTIONS := \
    -j .text \
    -j .sdata \
    -j .data \
    -j .dynamic \
    -j .dynsym \
    -j .rel \
    -j .rela \
    -j .reloc

.PHONY: efi bootx64 armito-efi efi-clean efi-check

efi: bootx64 armito-efi

bootx64: $(EFI_OUTPUT)/BOOTX64.EFI

armito-efi: $(EFI_OUTPUT)/Armito.efi

$(EFI_BOOT_OBJ): Boot/Bootstrap/Bootstrap.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_OBJECTS)/Armito/ArmitoEntry.o: Boot/Armito/ArmitoEntry.c Boot/Armito/HOSTSpecGUEST.h Boot/Armito/GuestSpec.h Boot/Armito/CorrelationMatrix.h Boot/Armito/ExecutionPlan.h Boot/EFI.mk Boot/Armito/GuestMemory.h Boot/Armito/GuestMemoryBus.h Core/Includes/MemoryBus.h Boot/Armito/GuestCPUState.h Boot/Armito/GuestMMU.h
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_BOOT_ELF): $(EFI_BOOT_OBJ)
	@test -f "$(EFI_CRT)"
	@test -f "$(EFI_LDS)"
	$(EFI_LD) $(EFI_LDFLAGS) $(EFI_CRT) $< -lefi -lgnuefi -o $@

$(EFI_HSG_OBJ): Boot/Armito/HOSTSpecGUEST.c Boot/Armito/HOSTSpecGUEST.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_GUEST_OBJ): Boot/Armito/GuestSpec.c Boot/Armito/GuestSpec.h Boot/Armito/GuestSpecGenerated.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_MATRIX_OBJ): Boot/Armito/CorrelationMatrix.c Boot/Armito/CorrelationMatrix.h Boot/Armito/HOSTSpecGUEST.h Boot/Armito/GuestSpec.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_PLAN_OBJ): Boot/Armito/ExecutionPlan.c Boot/Armito/ExecutionPlan.h Boot/Armito/CorrelationMatrix.h Boot/Armito/HOSTSpecGUEST.h Boot/Armito/GuestSpec.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_CORE_ELF): $(EFI_CORE_OBJ) $(EFI_HSG_OBJ) $(EFI_GUEST_OBJ) $(EFI_MATRIX_OBJ) $(EFI_PLAN_OBJ) $(EFI_MEMORY_OBJ) $(EFI_BUS_OBJ) $(EFI_BUS_ADAPTER_OBJ) $(EFI_CPU_ARCH_OBJS) $(EFI_CPU_ADAPTER_OBJ) $(EFI_MMU_ARCH_OBJ) $(EFI_MMU_ADAPTER_OBJ) $(EFI_AIC_ARCH_OBJS) $(EFI_AIC_ADAPTER_OBJ) $(EFI_HOST_CLOCK_OBJ) $(EFI_HOST_CLOCK_ADAPTER_OBJ) $(EFI_TIMER_ARCH_OBJS) $(EFI_TIMER_ADAPTER_OBJ) $(EFI_UIR_OBJS) $(EFI_UIR_ADAPTER_OBJ) $(EFI_C2C_OBJ) $(EFI_C2C_ADAPTER_OBJ) $(EFI_REFERENCE_OBJS)
	@test -f "$(EFI_CRT)"
	@test -f "$(EFI_LDS)"
	$(EFI_LD) $(EFI_LDFLAGS) $(EFI_CRT) $(EFI_CORE_OBJ) $(EFI_HSG_OBJ) $(EFI_GUEST_OBJ) $(EFI_MATRIX_OBJ) $(EFI_PLAN_OBJ) $(EFI_MEMORY_OBJ) $(EFI_BUS_OBJ) $(EFI_BUS_ADAPTER_OBJ) $(EFI_CPU_ARCH_OBJS) $(EFI_CPU_ADAPTER_OBJ) $(EFI_MMU_ARCH_OBJ) $(EFI_MMU_ADAPTER_OBJ) $(EFI_AIC_ARCH_OBJS) $(EFI_AIC_ADAPTER_OBJ) $(EFI_HOST_CLOCK_OBJ) $(EFI_HOST_CLOCK_ADAPTER_OBJ) $(EFI_TIMER_ARCH_OBJS) $(EFI_TIMER_ADAPTER_OBJ) $(EFI_UIR_OBJS) $(EFI_UIR_ADAPTER_OBJ) $(EFI_C2C_OBJ) $(EFI_C2C_ADAPTER_OBJ) $(EFI_REFERENCE_OBJS) -lefi -lgnuefi -o $@

$(EFI_OUTPUT)/BOOTX64.EFI: $(EFI_BOOT_ELF)
	@mkdir -p $(@D)
	$(EFI_OBJCOPY) $(EFI_SECTIONS) --target=efi-app-x86_64 $< $@

$(EFI_OUTPUT)/Armito.efi: $(EFI_CORE_ELF)
	@mkdir -p $(@D)
	$(EFI_OBJCOPY) $(EFI_SECTIONS) --target=efi-app-x86_64 $< $@

efi-check: efi
	file $(EFI_OUTPUT)/BOOTX64.EFI $(EFI_OUTPUT)/Armito.efi
	$(EFI_OBJCOPY) --info >/dev/null
	objdump -p $(EFI_OUTPUT)/BOOTX64.EFI | grep -E 'Magic|Subsystem|AddressOfEntryPoint'
	objdump -p $(EFI_OUTPUT)/Armito.efi | grep -E 'Magic|Subsystem|AddressOfEntryPoint'

efi-clean:
	rm -rf $(EFI_OBJECTS)
	rm -f $(EFI_OUTPUT)/BOOTX64.EFI
	rm -f $(EFI_OUTPUT)/Armito.efi

$(EFI_MEMORY_OBJ): Boot/Armito/GuestMemory.c Boot/Armito/GuestMemory.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_BUS_OBJ): Core/MemoryBus.c Core/Includes/MemoryBus.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_BUS_ADAPTER_OBJ): Boot/Armito/GuestMemoryBus.c Boot/Armito/GuestMemoryBus.h Boot/Armito/GuestMemory.h Core/Includes/MemoryBus.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -c $< -o $@

$(EFI_CPU_ARCH_OBJS): $(EFI_OBJECTS)/Architecture/AARCH64/%.o: Architecture/AARCH64/%.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

$(EFI_CPU_ADAPTER_OBJ): Boot/Armito/GuestCPUState.c Boot/Armito/GuestCPUState.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

-include $(EFI_CPU_ARCH_OBJS:.o=.d)
-include $(EFI_CPU_ADAPTER_OBJ:.o=.d)

$(EFI_MMU_ARCH_OBJ): Architecture/AARCH64/AppleMMU.c Architecture/AARCH64/Includes/AppleMMU.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

$(EFI_MMU_ADAPTER_OBJ): Boot/Armito/GuestMMU.c Boot/Armito/GuestMMU.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

-include $(EFI_MMU_ARCH_OBJ:.o=.d)
-include $(EFI_MMU_ADAPTER_OBJ:.o=.d)


$(EFI_AIC_ARCH_OBJS): $(EFI_OBJECTS)/Architecture/AARCH64/%.o: Architecture/AARCH64/%.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

-include $(EFI_AIC_ARCH_OBJS:.o=.d)


$(EFI_AIC_ADAPTER_OBJ): Boot/Armito/GuestAIC.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

-include $(EFI_AIC_ADAPTER_OBJ:.o=.d)

$(EFI_HOST_CLOCK_OBJ): Core/HostClock.c Core/Includes/HostClock.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

$(EFI_HOST_CLOCK_ADAPTER_OBJ): Boot/Armito/HostClockEFI.c Boot/Armito/HostClockEFI.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

-include $(EFI_HOST_CLOCK_OBJ:.o=.d)
-include $(EFI_HOST_CLOCK_ADAPTER_OBJ:.o=.d)

$(EFI_TIMER_ARCH_OBJS): $(EFI_OBJECTS)/Architecture/AARCH64/%.o: Architecture/AARCH64/%.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

$(EFI_TIMER_ADAPTER_OBJ): Boot/Armito/GuestTimer.c Boot/Armito/GuestTimer.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

-include $(EFI_TIMER_ARCH_OBJS:.o=.d)
-include $(EFI_TIMER_ADAPTER_OBJ:.o=.d)

$(EFI_CORE_OBJ): Boot/Armito/GuestTimer.h Boot/Armito/HostClockEFI.h

$(EFI_UIR_OBJS): $(EFI_OBJECTS)/IR/%.o: IR/%.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

$(EFI_UIR_ADAPTER_OBJ): Boot/Armito/GuestUIR.c Boot/Armito/GuestUIR.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

$(EFI_CORE_OBJ): Boot/Armito/GuestUIR.h

-include $(EFI_UIR_OBJS:.o=.d)
-include $(EFI_UIR_ADAPTER_OBJ:.o=.d)

$(EFI_C2C_OBJ): CPUToCPU/CPUToCPU.c CPUToCPU/Includes/CPUToCPU.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

$(EFI_C2C_ADAPTER_OBJ): Boot/Armito/GuestCPUToCPU.c Boot/Armito/GuestCPUToCPU.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

$(EFI_CORE_OBJ): Boot/Armito/GuestCPUToCPU.h

-include $(EFI_C2C_OBJ:.o=.d)
-include $(EFI_C2C_ADAPTER_OBJ:.o=.d)

EFI_CFLAGS += -IIR -I.

$(EFI_OBJECTS)/CPUToCPU/ReferenceExecution.o: CPUToCPU/ReferenceExecution.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/CPUToCPU/ReferenceMemory.o: CPUToCPU/ReferenceMemory.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/CPUToCPU/ReferenceDispatch.o: CPUToCPU/ReferenceDispatch.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Armito/GuestReferenceExecution.o: Boot/Armito/GuestReferenceExecution.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -MMD -MP -c $< -o $@

-include $(EFI_REFERENCE_OBJS:.o=.d)

$(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/X86Backend.o: CPUToCPU/TRANSMacHOST/X86Backend.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

-include $(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/X86Backend.d

$(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/UIRLowering.o: CPUToCPU/TRANSMacHOST/UIRLowering.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -IIR -I. -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

-include $(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/UIRLowering.d

$(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/StateLowering.o: CPUToCPU/TRANSMacHOST/StateLowering.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Armito/GuestNativeExecution.o: Boot/Armito/GuestNativeExecution.c
	@mkdir -p $(dir $@)
	$(EFI_CC) $(EFI_CFLAGS) -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Armito/FreestandingStrings.o: Boot/Armito/FreestandingStrings.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -fno-builtin -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Decoder/Decoder.o: Decoder/Decoder.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Decoder/DecoderSource.o: Decoder/DecoderSource.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Decoder/DecoderRegister.o: Decoder/DecoderRegister.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Decoder/DecoderStats.o: Decoder/DecoderStats.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Decoder/AARCH64/Catalog/AARCH64Catalog.o: Decoder/AARCH64/Catalog/AARCH64Catalog.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Decoder/AARCH64/Operands/AARCH64Operands.o: Decoder/AARCH64/Operands/AARCH64Operands.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Decoder/AARCH64/AARCH64.o: Decoder/AARCH64/AARCH64.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Architecture/AARCH64/AppleAMXDecode.o: Architecture/AARCH64/AppleAMXDecode.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Architecture/AARCH64/AppleProprietaryISA.o: Architecture/AARCH64/AppleProprietaryISA.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/CPUToCPU/TRANSMacHOST/DecoderBinding.o: CPUToCPU/TRANSMacHOST/DecoderBinding.c Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -ICore -IDecoder -IArchitecture -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Armito/GuestDecodedExecution.o: Boot/Armito/GuestDecodedExecution.c Boot/Armito/GuestDecodedSamples.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_OBJECTS)/Armito/FirmwareRuntime.o: Boot/Armito/FirmwareRuntime.c Boot/Armito/FirmwareRuntime.h Boot/Armito/RuntimeManifest.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -march=x86-64 -mno-avx -mno-avx2 -MMD -MP -c $< -o $@

$(EFI_CORE_OBJ): Boot/Armito/FirmwareRuntime.h


$(EFI_VERBOSE_OBJ): Boot/Armito/ArmitoVerbose.c Boot/Armito/ArmitoVerbose.h Boot/EFI.mk
	@mkdir -p $(@D)
	$(EFI_CC) $(EFI_CFLAGS) -MMD -MP -c $< -o $@

-include $(EFI_VERBOSE_OBJ:.o=.d)


