=================================
QEMU IMPLEMENTATION DOCUMENTATION
=================================

First we wneed to understand what QEMU is and what it does. For that we
can read the following documentation from the QEMU project:
https://www.qemu.org/README/

QEMU is a generic and open source machine & userspace emulator and
virtualizer.

QEMU is capable of emulating a complete machine in software without any
need for hardware virtualization support. By using dynamic translation,
it achieves very good performance. QEMU can also integrate with the Xen
and KVM hypervisors to provide emulated hardware while allowing the
hypervisor to manage the CPU. With hypervisor support, QEMU can achieve
near native performance for CPUs. When QEMU emulates CPUs directly it is
capable of running operating systems made for one machine (e.g. an ARMv7
board) on a different machine (e.g. an x86_64 PC board).

QEMU as a whole is released under the GNU General Public License,
version 2. For full licensing details, consult the LICENSE file.

OUR IMPLEMENTATION
=====================

Now that we understand what QEMU is, we can explain our implementation
of a TPM 2.0 device in QEMU and how it connects with the rest of the system.

First, we have here a diagram that shows the architecture followed by our
implementation:

QEMU Architecture Diagram::

    +-----------------------+          +-------------------+
    |   QEMU TPM Device     |<---------|  Host-side Driver |
    |   (Simulated HW)      |          |    VM OS Driver   |
    |  • RX/TX FIFO         |          +-------------------+
    |  • IRQ Signaling      |
    +-----------------------+
        A
        |
        |
    +------------------------------+
    |  TPM Simulator Core (C/C++)  |
    |                              |
    |  1. Command Parser           |
    |  2. State Manager            |
    |  3. Crypto Module            |
    |  4. Response Builder         |
    +------------------------------+

This diagram illustrates the main components of our QEMU TPM 2.0 device 
implementation. The QEMU TPM Device simulates the hardware interface, including 
RX/TX for communication and IRQ signaling to notify the host OS of events. 
While the Simulator Core (main focus of our work) handles the TPM protocol 
implementation, command calls and responses to the user.

```
📦group5-TPM
 ┣ 📂qemu
 ┃ ┣📜README.rst - **Documentation of the connection of the TPM simulator to QEMU**
 ┃ ┗ 📂hw
 ┃    ┗ 📂tpm - **Implementation of custom TPM device**
 ┃       ┗ 📂sim-core -
 ┃          ┗ 📂test - Testing scripts for the TPM simulator
 ┃          ┗ 📄tpm_sim_core.c - Initial handler and route the request to the proper function.
 ┃          ┗ 📄tpm_commands.c - Logic and implementation of the command
 ┃          ┗ 📄tpm_commands.h - Definitions and routing of the TPM Commands
 ┃          ┗ 📄tpm_definitions.h - Static definitions of the TPM commands and location in memory
```

Funtionality
=================

When we receive a command, the header will be read, and the cc (command code) 
and size will be determined. Using a switch-case structure, the QEMU_TPM_Command_struct 
will be filled. The response will then be created with a predefined structure and sent 
to TX for output.

The path of the command processing can be seen as follows:

Command flow diagram::

    guest OS(A) → kernel driver(B) → QEMU device(C)→ simulator core(D)→ crypto/persistence

Where:
    - (A) Guest OS sends command form the user to the kernel driver.
    - (B) Kernel driver forwards command to QEMU simulated TPM device.
    - (C) QEMU TPM device processes command and forwards it to the simulator core.
    - (D) Our simulator core executes command, possibly interacting with crypto/persistence modules.

The main focus of our implementation is on the simulator core (D), where we handle
the TPM 2.0 command processing, state management, and cryptographic operations.

Implemented Commands
=================
At the moment this is the list of implemented `tpm2-tools` commands:

- [x] tpm2_getcapability
- [x] tpm2_getrandom
- [x] tpm2_createprimary
- [x] tpm2_create
- [x] tpm2_load
- [x] tpm2_encryptdecrypt

And additional back-end functions that are required for the above commands to work:

- [x] tpm2_startauthsession
- [x] tpm2_startup
- [x] tpm2_shutdown
- [x] tpm2_flushcontext
- [x] tpm2_pcr_read
- [x] tpm2_PolicyRestart
- [x] tmp2_ContextLoad
- [x] tpm2_ContextSave

References
=================

We used the following references to guide our implementation:
    1. TPM 2.0 Specification: (Part 3 Version 1.84) https://trustedcomputinggroup.org/wp-content/uploads/Trusted-Platform-Module-2.0-Library-Part-3-Version-184_pub.pdf
    2. QEMU Documentation: https://www.qemu.org/docs/master/
    3. TPM Open Source Implementation: https://github.com/stefanberger/swtpm