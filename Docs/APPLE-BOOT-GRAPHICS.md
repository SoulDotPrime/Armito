# Apple Native Boot Graphics

Status: REQUIRED / IMPLEMENTATION_PENDING
Target: Apple M3 T8122 / j615ap
Initial firmware: macOS 26.5.1 / 25F80

## Architectural contract

Armito must provide the hardware interfaces required by
the original Apple firmware and macOS boot graphics.

The original Apple components must retain ownership of:

- Boot logo assets.
- Boot logo rendering.
- Display initialization.
- Progress indication.
- Boot graphics transitions.
- Firmware-to-kernel graphics handoff.
- Kernel-to-userspace graphics handoff.

Armito may translate or emulate the required hardware
interfaces without replacing the original rendering logic.

## Forbidden substitutions

- Synthetic Apple logo.
- Static logo overlay.
- Artificial progress bar.
- Host-controlled Apple boot animation.
- Fabricated firmware display events.
- Modification of macOS software binaries.

## Infrastructure

- FIRMFixIMP firmware and resource loading.
- CPUToCPU architectural communication.
- TRANSMacHOST instruction translation.
- Apple Display Coprocessor interfaces.
- Apple display-related MMIO.
- MemoryBus and MMU framebuffer mappings.
- DeviceTree display configuration.
- Host GOP framebuffer presentation.
- Framebuffer ownership and handoff tracking.

The actual component responsibilities must be established
from the target firmware rather than assumed.

## Acceptance criteria

The original Apple firmware must initiate graphics operations
and use its original graphical resources.

The original Apple boot progress logic must remain active.

Framebuffer ownership transitions must preserve the expected
Apple boot graphics behavior.

A synthetic logo is not evidence of successful implementation.

Missing native boot graphics blocks final macOS boot closure.

## Development policy

Firmware originals remain read-only.
Experimental execution is restricted to controlled environments.
No automatic commit or push.
