CC      ?= gcc
CFLAGS  ?= -std=gnu11 -Wall -Wextra -O2
CPPFLAGS ?= -ICore -IIR -IDecoder -IArchitecture -IFormats/MachO -ITests -I.

CORE_SRC := \
    Core/Core.c \
    Core/CoreConfig.c \
    Core/CoreConfigValidation.c \
    Core/CoreRegistry.c \
    Core/CoreDependency.c \
    Core/CoreInit.c \
    Core/CoreDiagnostics.c \
    Core/CoreDispatch.c \
    Core/CoreMonitor.c \
    Core/CoreTopology.c \
    Core/CoreScheduler.c \
    Core/CoreIPC.c \
    Core/CoreMemory.c \
    Core/CoreShutdown.c

IR_SRC := \
    IR/IR.c \
    IR/IRContext.c IR/IRTypeset.c \
    IR/IRValue.c \
    IR/IROperation.c \
    IR/IRBlock.c \
    IR/IRCPUState.c

DECODER_SRC := \
    Decoder/Decoder.c \
    Decoder/DecoderSource.c \
    Decoder/DecoderRegister.c \
    Decoder/DecoderStats.c \
    Decoder/AARCH64/Catalog/AARCH64Catalog.c \
    Decoder/AARCH64/Operands/AARCH64Operands.c \
    Decoder/AARCH64/AARCH64.c Architecture/AARCH64/AppleAMXDecode.c Architecture/AARCH64/AppleProprietaryISA.c

AARCH64_CPU_STATE_SRC := Architecture/AARCH64/AARCH64CPUState.c
AARCH64_ARM64E_SRC := \
    Architecture/AARCH64/AARCH64PointerAuth.c \
    Architecture/AARCH64/AARCH64SysReg.c \
    Formats/MachO/AARCH64MachO.c

HOST_BUILD_DIR := Build/Host

CORE_OBJ := $(patsubst %.c,$(HOST_BUILD_DIR)/%.o,$(CORE_SRC))
IR_OBJ   := $(patsubst %.c,$(HOST_BUILD_DIR)/%.o,$(IR_SRC))
DECODER_OBJ := $(patsubst %.c,$(HOST_BUILD_DIR)/%.o,$(DECODER_SRC))
AARCH64_CPU_STATE_OBJ := $(patsubst %.c,$(HOST_BUILD_DIR)/%.o,$(AARCH64_CPU_STATE_SRC))
AARCH64_ARM64E_OBJ := $(patsubst %.c,$(HOST_BUILD_DIR)/%.o,$(AARCH64_ARM64E_SRC))
AARCH64_SYSREG_OBJ := $(HOST_BUILD_DIR)/Architecture/AARCH64/AARCH64SysReg.o

CORE_TEST := $(HOST_BUILD_DIR)/coretest
IR_TEST   := $(HOST_BUILD_DIR)/irtest
DECODER_TEST := $(HOST_BUILD_DIR)/decodertest
AARCH64_CPU_STATE_TEST := $(HOST_BUILD_DIR)/aarch64cpustatetest
ARM64E_TEST := $(HOST_BUILD_DIR)/arm64etest
AARCH64_CATALOG_TEST := $(HOST_BUILD_DIR)/aarch64catalogtest
AARCH64_CATALOG_INDEX_TEST := $(HOST_BUILD_DIR)/aarch64catalogindextest
AARCH64_CATALOG_REFERENCE_TEST := $(HOST_BUILD_DIR)/aarch64catalogreferencetest
AARCH64_OPERANDS_TEST := $(HOST_BUILD_DIR)/aarch64operandstest
INTEGER_OPERANDS_REFERENCE := $(HOST_BUILD_DIR)/aarch64integerreference
INTEGER_OPERANDS_REFERENCE_OBJ := $(HOST_BUILD_DIR)/Tests/Decoder/AARCH64/Unit/IntegerOperandReferenceTest.o
INTEGER_FORM_PROBE := $(HOST_BUILD_DIR)/aarch64integerformprobe
INTEGER_FORM_PROBE_OBJ := $(HOST_BUILD_DIR)/Tests/Decoder/AARCH64/Probes/IntegerFormProbe.o
CONTROL_FLOW_PROBE := $(HOST_BUILD_DIR)/aarch64controlflowprobe
CONTROL_FLOW_PROBE_OBJ := $(HOST_BUILD_DIR)/Tests/Decoder/AARCH64/Probes/ControlFlowProbe.o
MEMORY_PROBE := $(HOST_BUILD_DIR)/aarch64memoryprobe
MEMORY_PROBE_OBJ := $(HOST_BUILD_DIR)/Tests/Decoder/AARCH64/Probes/MemoryProbe.o
INTEGRATION_PROBE := $(HOST_BUILD_DIR)/aarch64integrationprobe
INTEGRATION_PROBE_OBJ := $(HOST_BUILD_DIR)/Tests/Decoder/AARCH64/Probes/IntegrationProbe.o
SYSTEM_PROBE := $(HOST_BUILD_DIR)/aarch64systemprobe
SYSTEM_PROBE_OBJ := $(HOST_BUILD_DIR)/Tests/Decoder/AARCH64/Probes/SystemProbe.o
SECURITY_PROBE := $(HOST_BUILD_DIR)/aarch64securityprobe
SECURITY_PROBE_OBJ := $(HOST_BUILD_DIR)/Tests/Decoder/AARCH64/Probes/SecurityProbe.o
AARCH64_CATALOG_DIR := Decoder/AARCH64/Catalog
TOOLS_CATALOG_DIR := Tools/Catalog
AARCH64_TEST_DIR := Tests/Decoder/AARCH64
AARCH64_FIXTURE_DIR := Tests/Fixtures/AARCH64
CORE_TEST_SRC := Tests/Core/CoreTest.c
IR_TEST_SRC := Tests/IR/IRTest.c
DECODER_TEST_SRC := Tests/Decoder/DecoderTest.c
AARCH64_CPU_STATE_TEST_SRC := Tests/Architecture/AARCH64/CPUStateHostTest.c
ARM64E_TEST_SRC := Tests/Architecture/AARCH64/ARM64EHostTest.c
AARCH64_CATALOG_TEST_SRC := $(AARCH64_TEST_DIR)/Unit/CatalogCoverageTest.c
AARCH64_CATALOG_INDEX_TEST_SRC := $(AARCH64_TEST_DIR)/Unit/CatalogIndexTest.c
AARCH64_CATALOG_REFERENCE_TEST_SRC := $(AARCH64_TEST_DIR)/Unit/CatalogReferenceTest.c
AARCH64_OPERANDS_TEST_SRC := $(AARCH64_TEST_DIR)/Unit/OperandExtractionTest.c

HOST_TEST_SRC := \
    $(CORE_TEST_SRC) \
    $(IR_TEST_SRC) \
    $(DECODER_TEST_SRC) \
    $(AARCH64_CPU_STATE_TEST_SRC) \
    $(ARM64E_TEST_SRC) \
    $(AARCH64_CATALOG_TEST_SRC) \
    $(AARCH64_CATALOG_INDEX_TEST_SRC) \
    $(AARCH64_CATALOG_REFERENCE_TEST_SRC) \
    $(AARCH64_OPERANDS_TEST_SRC)
HOST_TEST_OBJ := $(patsubst %.c,$(HOST_BUILD_DIR)/%.o,$(HOST_TEST_SRC))
CORE_TEST_OBJ := $(HOST_BUILD_DIR)/$(CORE_TEST_SRC:.c=.o)
IR_TEST_OBJ := $(HOST_BUILD_DIR)/$(IR_TEST_SRC:.c=.o)
DECODER_TEST_OBJ := $(HOST_BUILD_DIR)/$(DECODER_TEST_SRC:.c=.o)
AARCH64_CPU_STATE_TEST_OBJ := $(HOST_BUILD_DIR)/$(AARCH64_CPU_STATE_TEST_SRC:.c=.o)
ARM64E_TEST_OBJ := $(HOST_BUILD_DIR)/$(ARM64E_TEST_SRC:.c=.o)
AARCH64_CATALOG_TEST_OBJ := $(HOST_BUILD_DIR)/$(AARCH64_CATALOG_TEST_SRC:.c=.o)
AARCH64_CATALOG_INDEX_TEST_OBJ := $(HOST_BUILD_DIR)/$(AARCH64_CATALOG_INDEX_TEST_SRC:.c=.o)
AARCH64_CATALOG_REFERENCE_TEST_OBJ := $(HOST_BUILD_DIR)/$(AARCH64_CATALOG_REFERENCE_TEST_SRC:.c=.o)
AARCH64_OPERANDS_TEST_OBJ := $(HOST_BUILD_DIR)/$(AARCH64_OPERANDS_TEST_SRC:.c=.o)
HOST_OBJECTS := $(CORE_OBJ) $(IR_OBJ) $(DECODER_OBJ) \
    $(AARCH64_CPU_STATE_OBJ) $(AARCH64_ARM64E_OBJ) $(HOST_TEST_OBJ)
HOST_DEPFLAGS := -MMD -MP

.PHONY: all test core-test ir-test decoder-test cpu-state-test arm64e-test \
	catalog-structure-test catalog-coverage-test catalog-index-test \
	catalog-differential-test catalog-test operand-extraction-test \
	apple-m2-coverage-test apple-m2-coverage-reconciliation-test phase-35-integration-test clean

all: $(CORE_TEST) $(IR_TEST) $(DECODER_TEST) $(AARCH64_CPU_STATE_TEST) $(ARM64E_TEST)

$(CORE_TEST): $(CORE_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) $(CORE_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CORE_TEST_OBJ) $(CORE_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) -o $@

$(IR_TEST): $(IR_OBJ) $(IR_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(IR_TEST_OBJ) $(IR_OBJ) -o $@

$(DECODER_TEST): $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) $(DECODER_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(DECODER_TEST_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) -o $@

$(AARCH64_CPU_STATE_TEST): $(AARCH64_CPU_STATE_OBJ) $(AARCH64_CPU_STATE_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(AARCH64_CPU_STATE_TEST_OBJ) $(AARCH64_CPU_STATE_OBJ) -o $@

$(ARM64E_TEST): $(AARCH64_CPU_STATE_OBJ) $(AARCH64_ARM64E_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(ARM64E_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(ARM64E_TEST_OBJ) $(AARCH64_CPU_STATE_OBJ) $(AARCH64_ARM64E_OBJ) $(DECODER_OBJ) $(IR_OBJ) -o $@

$(AARCH64_CATALOG_TEST): $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) $(AARCH64_CATALOG_TEST_OBJ) $(AARCH64_FIXTURE_DIR)/AARCH64CatalogPatterns.inc
	$(CC) $(CFLAGS) $(CPPFLAGS) $(AARCH64_CATALOG_TEST_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) -o $@

$(AARCH64_CATALOG_INDEX_TEST): $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(AARCH64_CATALOG_INDEX_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(AARCH64_CATALOG_INDEX_TEST_OBJ) $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o -o $@

$(AARCH64_CATALOG_REFERENCE_TEST): $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(AARCH64_CATALOG_REFERENCE_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(AARCH64_CATALOG_REFERENCE_TEST_OBJ) $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o -o $@

$(AARCH64_OPERANDS_TEST): $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) $(AARCH64_OPERANDS_TEST_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(AARCH64_OPERANDS_TEST_OBJ) $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) -o $@

$(INTEGER_OPERANDS_REFERENCE): $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) $(INTEGER_OPERANDS_REFERENCE_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(INTEGER_OPERANDS_REFERENCE_OBJ) $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) -o $@

$(INTEGER_FORM_PROBE): $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) $(INTEGER_FORM_PROBE_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(INTEGER_FORM_PROBE_OBJ) $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) -o $@

$(CONTROL_FLOW_PROBE): $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) $(CONTROL_FLOW_PROBE_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(CONTROL_FLOW_PROBE_OBJ) $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) -o $@

$(MEMORY_PROBE): $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) $(MEMORY_PROBE_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(MEMORY_PROBE_OBJ) $(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o $(HOST_BUILD_DIR)/Decoder/AARCH64/Operands/AARCH64Operands.o $(AARCH64_SYSREG_OBJ) -o $@

$(INTEGRATION_PROBE): $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) $(INTEGRATION_PROBE_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(INTEGRATION_PROBE_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) -o $@

$(SYSTEM_PROBE): $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) $(SYSTEM_PROBE_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SYSTEM_PROBE_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) -o $@

$(SECURITY_PROBE): $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) $(SECURITY_PROBE_OBJ)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SECURITY_PROBE_OBJ) $(DECODER_OBJ) $(IR_OBJ) $(AARCH64_SYSREG_OBJ) -o $@

$(HOST_BUILD_DIR)/Decoder/AARCH64/Catalog/AARCH64Catalog.o: Decoder/AARCH64/Catalog/AARCH64Catalog.h Decoder/AARCH64/Catalog/AARCH64CatalogData.inc
$(HOST_BUILD_DIR)/Decoder/AARCH64/AARCH64.o: Decoder/AARCH64/Catalog/AARCH64Catalog.h

$(HOST_BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(HOST_DEPFLAGS) -c $< -o $@

-include $(HOST_OBJECTS:.o=.d)

core-test: $(CORE_TEST)
	./$(CORE_TEST)

ir-test: $(IR_TEST)
	./$(IR_TEST)

decoder-test: $(DECODER_TEST)
	./$(DECODER_TEST)

cpu-state-test: $(AARCH64_CPU_STATE_TEST)
	./$(AARCH64_CPU_STATE_TEST)

arm64e-test: $(ARM64E_TEST)
	./$(ARM64E_TEST)

catalog-structure-test:
	python3 $(TOOLS_CATALOG_DIR)/catalog_tool.py validate

catalog-index-test: $(AARCH64_CATALOG_INDEX_TEST)
	./$(AARCH64_CATALOG_INDEX_TEST)

catalog-differential-test: $(AARCH64_CATALOG_REFERENCE_TEST)
	python3 $(AARCH64_TEST_DIR)/Validation/catalog_llvm_differential.py ./$(AARCH64_CATALOG_REFERENCE_TEST)

catalog-coverage-test: $(AARCH64_CATALOG_TEST)
	./$(AARCH64_CATALOG_TEST)

catalog-test: catalog-structure-test catalog-coverage-test catalog-index-test \
	catalog-differential-test

apple-m2-coverage-test: $(SECURITY_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/apple_m2_coverage_validation.py \
		./$(SECURITY_PROBE) \
		$${LLVM_MC:-$$(command -v llvm-mc-21 || command -v llvm-mc)}
	python3 $(AARCH64_TEST_DIR)/Validation/apple_m2_coverage_check.py \
		$(AARCH64_TEST_DIR)/Results

apple-m2-coverage-reconciliation-test: $(SECURITY_PROBE) apple-m2-coverage-test
	python3 $(AARCH64_TEST_DIR)/Validation/apple_m2_coverage_reconciliation.py \
		./$(SECURITY_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/apple_m2_coverage_reconciliation_check.py \
		$(AARCH64_TEST_DIR)/Results

phase-35-integration-test: $(SECURITY_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/system_security_integration_validation.py \
		./$(SECURITY_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/phase_35_integration_check.py \
		$(AARCH64_TEST_DIR)/Results

operand-extraction-test: $(AARCH64_OPERANDS_TEST) $(INTEGER_OPERANDS_REFERENCE) $(INTEGER_FORM_PROBE) $(CONTROL_FLOW_PROBE) $(MEMORY_PROBE) $(INTEGRATION_PROBE) $(SYSTEM_PROBE) $(SECURITY_PROBE)
	./$(AARCH64_OPERANDS_TEST)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_operand_llvm_differential.py ./$(INTEGER_OPERANDS_REFERENCE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_form_differential.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_immediate_differential.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_immediate_rejection_audit.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/bitmask_exhaustive.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_condition_audit.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_alias_predicates.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_alias_coverage.py
	python3 $(AARCH64_TEST_DIR)/Validation/integer_implicit_operands.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_invalid_encodings.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integer_comprehensive_validation.py ./$(INTEGER_FORM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/control_flow_validation.py ./$(CONTROL_FLOW_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/authenticated_control_flow_validation.py ./$(CONTROL_FLOW_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/control_flow_comprehensive_validation.py ./$(CONTROL_FLOW_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/memory_operand_validation.py ./$(MEMORY_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/specialized_memory_validation.py ./$(MEMORY_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/integration_validation.py ./$(INTEGRATION_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/system_validation.py ./$(SYSTEM_PROBE)
	python3 $(AARCH64_TEST_DIR)/Validation/security_validation.py ./$(SECURITY_PROBE)

test: $(CORE_TEST) $(IR_TEST) $(DECODER_TEST) $(AARCH64_CPU_STATE_TEST) $(ARM64E_TEST) catalog-test operand-extraction-test apple-m2-coverage-test apple-m2-coverage-reconciliation-test phase-35-integration-test
	./$(CORE_TEST)
	./$(IR_TEST)
	./$(DECODER_TEST)
	./$(AARCH64_CPU_STATE_TEST)
	./$(ARM64E_TEST)

clean:
	rm -rf $(HOST_BUILD_DIR)


# Apple implementation-defined system register tests
.PHONY: apple-sysreg-test
apple-sysreg-test:
	@mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) \
	    Architecture/AARCH64/AARCH64SysReg.c \
	    Architecture/AARCH64/AppleSysReg.c \
	    Tests/Architecture/AARCH64/AppleSysRegHostTest.c \
	    -o $(HOST_BUILD_DIR)/apple-sysreg-test
	$(HOST_BUILD_DIR)/apple-sysreg-test

.PHONY: apple-cpu-state-test
apple-cpu-state-test:
	@mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) \
	    Architecture/AARCH64/AARCH64SysReg.c \
	    Architecture/AARCH64/AppleSysReg.c \
	    Architecture/AARCH64/AppleCPUState.c \
	    Architecture/AARCH64/AppleFastIPI.c \
	    Tests/Architecture/AARCH64/AppleCPUStateHostTest.c \
	    -o $(HOST_BUILD_DIR)/apple-cpu-state-test
	$(HOST_BUILD_DIR)/apple-cpu-state-test

.PHONY: apple-fast-ipi-test
apple-fast-ipi-test:
	@mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) \
	    Architecture/AARCH64/AppleFastIPI.c \
	    Tests/Architecture/AARCH64/AppleFastIPIHostTest.c \
	    -o $(HOST_BUILD_DIR)/apple-fast-ipi-test
	$(HOST_BUILD_DIR)/apple-fast-ipi-test

.PHONY: apple-smp-test
apple-smp-test:
	@mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) \
	    Architecture/AARCH64/AARCH64CPUState.c \
	    Architecture/AARCH64/AARCH64SysReg.c \
	    Architecture/AARCH64/AppleSysReg.c \
	    Architecture/AARCH64/AppleCPUState.c \
	    Architecture/AARCH64/AppleFastIPI.c \
	    Architecture/AARCH64/AppleSMP.c \
	    Tests/Architecture/AARCH64/AppleSMPHostTest.c \
	    -o $(HOST_BUILD_DIR)/apple-smp-test
	$(HOST_BUILD_DIR)/apple-smp-test

.PHONY: apple-aic-test
apple-aic-test:
	@mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) \
	    Architecture/AARCH64/AARCH64CPUState.c \
	    Architecture/AARCH64/AARCH64SysReg.c \
	    Architecture/AARCH64/AppleSysReg.c \
	    Architecture/AARCH64/AppleCPUState.c \
	    Architecture/AARCH64/AppleFastIPI.c \
	    Architecture/AARCH64/AppleSMP.c \
	    Architecture/AARCH64/AppleAIC.c \
	    Tests/Architecture/AARCH64/AppleAICHostTest.c \
	    -o $(HOST_BUILD_DIR)/apple-aic-test
	$(HOST_BUILD_DIR)/apple-aic-test

.PHONY: apple-mmu-test
apple-mmu-test:
	@mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) \
	    Architecture/AARCH64/AppleMMU.c \
	    Tests/Architecture/AARCH64/AppleMMUHostTest.c \
	    -o $(HOST_BUILD_DIR)/apple-mmu-test
	$(HOST_BUILD_DIR)/apple-mmu-test

.PHONY: apple-memory-bus-test
apple-memory-bus-test:
	@mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Architecture/AARCH64/AppleAIC.c Architecture/AARCH64/AppleMMU.c Architecture/AARCH64/AppleMemoryBus.c Tests/Architecture/AARCH64/AppleMemoryBusHostTest.c -o $(HOST_BUILD_DIR)/apple-memory-bus-test
	$(HOST_BUILD_DIR)/apple-memory-bus-test

.PHONY: apple-m3-comparison-test
apple-m3-comparison-test:
	python3 Tests/Decoder/AARCH64/Validation/apple_m3_comparison.py

.PHONY: apple-m3-reconciliation-test
apple-m3-reconciliation-test:
	python3 Tests/Decoder/AARCH64/Validation/apple_m3_reconciliation.py


.PHONY: apple-atomic-test
apple-atomic-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleAtomicHostTest.c -o $(HOST_BUILD_DIR)/apple-atomic-test
	$(HOST_BUILD_DIR)/apple-atomic-test

.PHONY: apple-atomic-decode-test
apple-atomic-decode-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleAtomicDecodeHostTest.c -o $(HOST_BUILD_DIR)/apple-atomic-decode-test
	$(HOST_BUILD_DIR)/apple-atomic-decode-test

.PHONY: apple-atomic-catalog-test
apple-atomic-catalog-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Architecture/AARCH64/AppleAtomicCatalog.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Tests/Architecture/AARCH64/AppleAtomicCatalogHostTest.c -o $(HOST_BUILD_DIR)/apple-atomic-catalog-test
	$(HOST_BUILD_DIR)/apple-atomic-catalog-test

.PHONY: apple-atomic-operands-test
apple-atomic-operands-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Architecture/AARCH64/AppleAtomicCatalog.c Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleAtomicOperandsHostTest.c -o $(HOST_BUILD_DIR)/apple-atomic-operands-test
	$(HOST_BUILD_DIR)/apple-atomic-operands-test

.PHONY: apple-atomic-memory-test
apple-atomic-memory-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -pthread Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleAtomicMemoryHostTest.c -o $(HOST_BUILD_DIR)/apple-atomic-memory-test
	$(HOST_BUILD_DIR)/apple-atomic-memory-test

.PHONY: apple-casp-test
apple-casp-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -pthread Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleCASPHostTest.c -o $(HOST_BUILD_DIR)/apple-casp-test
	$(HOST_BUILD_DIR)/apple-casp-test

.PHONY: apple-casp-decode-test
apple-casp-decode-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleCASPDecodeHostTest.c -o $(HOST_BUILD_DIR)/apple-casp-decode-test
	$(HOST_BUILD_DIR)/apple-casp-decode-test

.PHONY: apple-casp-catalog-test
apple-casp-catalog-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Architecture/AARCH64/AppleAtomicCatalog.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Tests/Architecture/AARCH64/AppleCASPCatalogHostTest.c -o $(HOST_BUILD_DIR)/apple-casp-catalog-test
	$(HOST_BUILD_DIR)/apple-casp-catalog-test

.PHONY: apple-casp-operands-test
apple-casp-operands-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Architecture/AARCH64/AppleAtomicCatalog.c Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleCASPOperandsHostTest.c -o $(HOST_BUILD_DIR)/apple-casp-operands-test
	$(HOST_BUILD_DIR)/apple-casp-operands-test

.PHONY: apple-exclusive-generation-test
apple-exclusive-generation-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleExclusiveGenerationHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-generation-test
	$(HOST_BUILD_DIR)/apple-exclusive-generation-test

.PHONY: apple-exclusive-load-test
apple-exclusive-load-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Tests/Architecture/AARCH64/AppleExclusiveLoadHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-load-test
	$(HOST_BUILD_DIR)/apple-exclusive-load-test

.PHONY: apple-exclusive-store-test
apple-exclusive-store-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -pthread Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleExclusiveStoreHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-store-test
	$(HOST_BUILD_DIR)/apple-exclusive-store-test

.PHONY: apple-exclusive-pair-test
apple-exclusive-pair-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -pthread Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleExclusivePairHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-pair-test
	$(HOST_BUILD_DIR)/apple-exclusive-pair-test

.PHONY: apple-exclusive-cpu-test
apple-exclusive-cpu-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Tests/Architecture/AARCH64/AppleExclusiveCPUHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-cpu-test
	$(HOST_BUILD_DIR)/apple-exclusive-cpu-test

.PHONY: apple-exclusive-lifecycle-test
apple-exclusive-lifecycle-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Tests/Architecture/AARCH64/AppleExclusiveLifecycleHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-lifecycle-test
	$(HOST_BUILD_DIR)/apple-exclusive-lifecycle-test

.PHONY: apple-exclusive-decode-test
apple-exclusive-decode-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AppleExclusive.c Tests/Architecture/AARCH64/AppleExclusiveDecodeHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-decode-test
	$(HOST_BUILD_DIR)/apple-exclusive-decode-test

.PHONY: apple-exclusive-catalog-test
apple-exclusive-catalog-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AppleExclusive.c Architecture/AARCH64/AppleExclusiveCatalog.c Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Tests/Architecture/AARCH64/AppleExclusiveCatalogHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-catalog-test
	$(HOST_BUILD_DIR)/apple-exclusive-catalog-test

.PHONY: apple-exclusive-operands-test
apple-exclusive-operands-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AppleExclusive.c Architecture/AARCH64/AppleExclusiveCatalog.c Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleExclusiveOperandsHostTest.c -o $(HOST_BUILD_DIR)/apple-exclusive-operands-test
	$(HOST_BUILD_DIR)/apple-exclusive-operands-test

.PHONY: apple-ordered-operands-test
apple-ordered-operands-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleOrderedOperandsHostTest.c -o $(HOST_BUILD_DIR)/apple-ordered-operands-test
	$(HOST_BUILD_DIR)/apple-ordered-operands-test

.PHONY: apple-lor-operands-test
apple-lor-operands-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleLOROperandsHostTest.c -o $(HOST_BUILD_DIR)/apple-lor-operands-test
	$(HOST_BUILD_DIR)/apple-lor-operands-test

.PHONY: apple-lrcpc-operands-test
apple-lrcpc-operands-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleLRCPCOperandsHostTest.c -o $(HOST_BUILD_DIR)/apple-lrcpc-operands-test
	$(HOST_BUILD_DIR)/apple-lrcpc-operands-test

.PHONY: apple-lrcpc2-operands-test
apple-lrcpc2-operands-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleLRCPC2OperandsHostTest.c -o $(HOST_BUILD_DIR)/apple-lrcpc2-operands-test
	$(HOST_BUILD_DIR)/apple-lrcpc2-operands-test

.PHONY: apple-memory-ordering-test
apple-memory-ordering-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Tests/Architecture/AARCH64/AppleMemoryOrderingHostTest.c -o $(HOST_BUILD_DIR)/apple-memory-ordering-test
	$(HOST_BUILD_DIR)/apple-memory-ordering-test

.PHONY: apple-memory-ordering-integration-test
apple-memory-ordering-integration-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleMemoryOrderingIntegrationHostTest.c -o $(HOST_BUILD_DIR)/apple-memory-ordering-integration-test
	$(HOST_BUILD_DIR)/apple-memory-ordering-integration-test

.PHONY: apple-memory-barrier-test
apple-memory-barrier-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Tests/Architecture/AARCH64/AppleMemoryBarrierHostTest.c -o $(HOST_BUILD_DIR)/apple-memory-barrier-test
	$(HOST_BUILD_DIR)/apple-memory-barrier-test

.PHONY: apple-memory-barrier-integration-test
apple-memory-barrier-integration-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Architecture/AARCH64/AARCH64SysReg.c Decoder/AARCH64/Catalog/AARCH64Catalog.c Decoder/AARCH64/Operands/AARCH64Operands.c Tests/Architecture/AARCH64/AppleMemoryBarrierIntegrationHostTest.c -o $(HOST_BUILD_DIR)/apple-memory-barrier-integration-test
	$(HOST_BUILD_DIR)/apple-memory-barrier-integration-test

.PHONY: apple-memory-ordering-execution-test
apple-memory-ordering-execution-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Tests/Architecture/AARCH64/AppleMemoryOrderingExecutionHostTest.c -o $(HOST_BUILD_DIR)/apple-memory-ordering-execution-test
	$(HOST_BUILD_DIR)/apple-memory-ordering-execution-test

.PHONY: apple-ordered-memory-test
apple-ordered-memory-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Tests/Architecture/AARCH64/AppleOrderedMemoryHostTest.c -o $(HOST_BUILD_DIR)/apple-ordered-memory-test
	$(HOST_BUILD_DIR)/apple-ordered-memory-test

.PHONY: apple-ordered-atomic-test
apple-ordered-atomic-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Architecture/AARCH64/AppleAtomic.c Tests/Architecture/AARCH64/AppleOrderedAtomicHostTest.c -o $(HOST_BUILD_DIR)/apple-ordered-atomic-test
	$(HOST_BUILD_DIR)/apple-ordered-atomic-test

.PHONY: apple-ordered-exclusive-test
apple-ordered-exclusive-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Tests/Architecture/AARCH64/AppleOrderedExclusiveHostTest.c -o $(HOST_BUILD_DIR)/apple-ordered-exclusive-test
	$(HOST_BUILD_DIR)/apple-ordered-exclusive-test

.PHONY: apple-cpu-ordered-exclusive-test
apple-cpu-ordered-exclusive-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Tests/Architecture/AARCH64/AppleCPUOrderedExclusiveHostTest.c -o $(HOST_BUILD_DIR)/apple-cpu-ordered-exclusive-test
	$(HOST_BUILD_DIR)/apple-cpu-ordered-exclusive-test

.PHONY: apple-dmb-execution-test
apple-dmb-execution-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Tests/Architecture/AARCH64/AppleDMBExecutionHostTest.c -o $(HOST_BUILD_DIR)/apple-dmb-execution-test
	$(HOST_BUILD_DIR)/apple-dmb-execution-test

.PHONY: apple-dmb-memory-bus-test
apple-dmb-memory-bus-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Tests/Architecture/AARCH64/AppleDMBMemoryBusHostTest.c -o $(HOST_BUILD_DIR)/apple-dmb-memory-bus-test
	$(HOST_BUILD_DIR)/apple-dmb-memory-bus-test

.PHONY: apple-aic-concurrent-test
apple-aic-concurrent-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -pthread Core/MemoryBus.c Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Architecture/AARCH64/AppleAIC.c Architecture/AARCH64/AppleMMU.c Architecture/AARCH64/AppleMemoryBus.c Tests/Architecture/AARCH64/AppleAICConcurrentHostTest.c -o $(HOST_BUILD_DIR)/apple-aic-concurrent-test
	$(HOST_BUILD_DIR)/apple-aic-concurrent-test

.PHONY: apple-dsb-execution-test
apple-dsb-execution-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Tests/Architecture/AARCH64/AppleDSBExecutionHostTest.c -o $(HOST_BUILD_DIR)/apple-dsb-execution-test
	$(HOST_BUILD_DIR)/apple-dsb-execution-test

.PHONY: apple-dsb-memory-bus-test
apple-dsb-memory-bus-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Core/MemoryBus.c Tests/Architecture/AARCH64/AppleDSBMemoryBusHostTest.c -o $(HOST_BUILD_DIR)/apple-dsb-memory-bus-test
	$(HOST_BUILD_DIR)/apple-dsb-memory-bus-test

.PHONY: apple-isb-execution-test
apple-isb-execution-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) Tests/Architecture/AARCH64/AppleISBExecutionHostTest.c -o $(HOST_BUILD_DIR)/apple-isb-execution-test
	$(HOST_BUILD_DIR)/apple-isb-execution-test

.PHONY: apple-memory-litmus-test
apple-memory-litmus-test:
	mkdir -p $(HOST_BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -pthread Core/MemoryBus.c Tests/Architecture/AARCH64/AppleMemoryLitmusHostTest.c -o $(HOST_BUILD_DIR)/apple-memory-litmus-test
	$(HOST_BUILD_DIR)/apple-memory-litmus-test


# Apple M3 SysReg metadata/access classification.
.PHONY: apple-m3-sysreg-access-test

apple-m3-sysreg-access-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. -ICore -IIR -IDecoder -IArchitecture Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleM3SysRegCandidates.c Architecture/AARCH64/AppleM3SysRegAccess.c Tests/Architecture/AARCH64/AppleM3SysRegAccessHostTest.c -o Build/Host/apple-m3-sysreg-access-test
	./Build/Host/apple-m3-sysreg-access-test


# Apple proprietary ISA recognition and regression.
.PHONY: apple-proprietary-isa-test

apple-proprietary-isa-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. Architecture/AARCH64/AppleAMXDecode.c Architecture/AARCH64/AppleProprietaryISA.c Tests/Architecture/AARCH64/AppleProprietaryISAHostTest.c -o Build/Host/apple-proprietary-isa-test
	./Build/Host/apple-proprietary-isa-test

# Armito B0 - Independent EFI applications
include Boot/EFI.mk

.PHONY: apple-timer-clock-test
apple-timer-clock-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. Architecture/AARCH64/AppleTimer.c Tests/Architecture/AARCH64/AppleTimerClockHostTest.c -o Build/Host/apple-timer-clock-test
	Build/Host/apple-timer-clock-test

.PHONY: apple-timer-test
apple-timer-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. Architecture/AARCH64/AppleTimer.c Tests/Architecture/AARCH64/AppleTimerHostTest.c -o Build/Host/apple-timer-test
	Build/Host/apple-timer-test

.PHONY: apple-irq-source-test
apple-irq-source-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Tests/Architecture/AARCH64/AppleIRQSourceHostTest.c -o Build/Host/apple-irq-source-test
	Build/Host/apple-irq-source-test

.PHONY: apple-timer-smp-test
apple-timer-smp-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Architecture/AARCH64/AppleTimer.c Architecture/AARCH64/AppleTimerSMP.c Tests/Architecture/AARCH64/AppleTimerSMPHostTest.c -o Build/Host/apple-timer-smp-test
	Build/Host/apple-timer-smp-test

.PHONY: apple-timer-boundary-test
apple-timer-boundary-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Architecture/AARCH64/AppleTimer.c Architecture/AARCH64/AppleTimerSMP.c Tests/Architecture/AARCH64/AppleTimerBoundaryHostTest.c -o Build/Host/apple-timer-boundary-test
	Build/Host/apple-timer-boundary-test

.PHONY: apple-irq-concurrent-test
apple-irq-concurrent-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -pthread -I. Architecture/AARCH64/AARCH64CPUState.c Architecture/AARCH64/AARCH64SysReg.c Architecture/AARCH64/AppleSysReg.c Architecture/AARCH64/AppleCPUState.c Architecture/AARCH64/AppleFastIPI.c Architecture/AARCH64/AppleSMP.c Tests/Architecture/AARCH64/AppleIRQConcurrentHostTest.c -o Build/Host/apple-irq-concurrent-test
	Build/Host/apple-irq-concurrent-test

.PHONY: host-clock-test
host-clock-test:
	mkdir -p Build/Host
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -I. Core/HostClock.c Tests/Architecture/AARCH64/HostClockHostTest.c -o Build/Host/host-clock-test
	Build/Host/host-clock-test
