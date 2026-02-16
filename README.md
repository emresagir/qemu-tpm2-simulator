# Group 5 - TPM

## 📄 Project description

This project implements a minimal generic Trusted Platform Module 2.0 simulator on top of QEMU. The implementation is based on the TCG TPM 2.0 Library Specification Version 1.84 (available [here](https://trustedcomputinggroup.org/resource/tpm-library-specification/)).

The main objective of the project was to implement the necessary commands to execute [Lab 2](https://baltig.polito.it/teaching-material/ces25/practice_activities/lab2) of the course. This lab runs many CLI commands from the `tpm2-tools` package, namely: `tpm2_getcapability`, `tpm2_getrandom`, `tpm2_createprimary`, `tpm2_create`, `tpm2_load`, and `tpm2_encryptdecrypt`. These `tpm2-tools` commands, however, don't map one-to-one to TPM 2.0 commands and instead require that our simulator also handles additional TPM 2.0 commands.

At the moment this is the list of implemented `tpm2-tools` commands:

- [x] tpm2_getcapability
- [x] tpm2_getrandom
- [x] tpm2_createprimary
- [x] tpm2_create
- [x] tpm2_load
- [x] tpm2_encryptdecrypt

## 🪢 Project structure

The project is structured as follows:

```
📦group5-TPM
 ┣ 📜README.md - Documentation of the project
 ┣ 📂qemu
 ┃ ┣📜README.rst - Documentation of the connection of the TPM simulator to QEMU
 ┃ ┗ 📂hw
 ┃    ┗ 📂tpm
 ┃       ┗ 📂sim-core - Implementation of the TPM 2.0 simulator
 ┃          ┗ 📂test - Testing units for the TPM 2.0 simulator
 ┣ 📂test - Testing scripts for the QEMU integration with the simulator
 ┗ 📜.gitignore
```
## 📋 Installation

To install and run QEMU with the TPM 2.0 simulator it is first necessary to download a tested virtual machine and resize its image:

```bash
mkdir VM
cd VM
wget https://cloud-images.ubuntu.com/jammy/current/jammy-server-cloudimg-amd64.img
sudo apt-get install qemu-utils
qemu-img resize jammy-server-cloudimg-amd64.img 10G
```

After the VM has been downloaded, we need to configure it to boot directly from the image without installing it. For this we run:

```bash
sudo apt-get install cloud-image-utils
cat > user-data << EOF
#cloud-config
password: ubuntu
chpasswd: { expire: False }
ssh_pwauth: True
EOF
cloud-localds seed.img user-data
```

Now that the VM is ready, it is necessary to build the custom QEMU project to use the TPM 2.0 simulator as the backend device of the VM. To build the custom QEMU, we run:

```bash
cd qemu
mkdir build
cd build
../configure --target-list=x86_64-softmmu --enable-slirp
make -j$(nproc)
```

With the custom QEMU in place, we can start it normally with the image or just run the following initiation command inside the QEMU folder:

```bash
sudo ~/path-to-the-project/group5-TPM/qemu/build/qemu-system-x86_64 \
  -m 2048 \
  -drive file=jammy-server-cloudimg-amd64.img,if=virtio \
  -drive file=seed.img,if=virtio,format=raw \
  -nographic \
  -tpmdev type=inproc,id=mytpm,path=/tmp/tpm-state \
  -device tpm-tis,tpmdev=mytpm
  -netdev user,id=net0 \
  -device virtio-net-pci,netdev=net0
```

This will start the VM using this project's software implementation of TPM 2.0. The previously set user and password can be used to login into the VM:

```bash
username: ubuntu
password: ubuntu
```

## Testing

### Lab 2

As a realistic test we decided to consider Lab 2 as a valid scenario where the simulator's capabilities are assessed. This lab briefly explores the TPM, generating keys and performing basic cryptographic operations using `tpm2-tools` as a high-level interface.

For this first we need to install tpm2-tools, inside the VM:
```bash
sudo apt update
sudo apt install tpm2-tools
```

#### Step 1: Create Primary Key

Generate a primary key in the TPM:

```bash
sudo tpm2_createprimary -C o -g sha256 -G aes -c primary.ctx
```

#### Step 2: Generate AES Key

Create an AES key within the TPM:

```bash
sudo tpm2_create -C primary.ctx -G aes -u aes.pub -r aes.priv
```

#### Step 3: Load the AES Key

Load the generated AES key into the TPM:

```bash
sudo tpm2_load -C primary.ctx -u aes.pub -r aes.priv -c aes.ctx
```

#### Step 4: Create a Plaintext File

Create a file with some secret text:

```bash
echo "Your secret message here" > plaintext.txt
```

#### Step 5: Encrypt the File

Use the TPM to encrypt your plaintext:

```bash
sudo tpm2_encryptdecrypt -c aes.ctx plaintext.txt -o encrypted_data.bin
```

#### Step 6: Decrypt the File

Verify encryption by decrypting the file:

```bash
sudo tpm2_encryptdecrypt -d -c aes.ctx encrypted_data.bin -o decrypted_data.txt
```

### Test modules

Minimal unit and integration test modules were also implemented for most of the simulator's functions in the directory `qemu/hw/tpm/sim-core/test/`. One things to note is that these tests are currently not automatic and can be checked manually by compiling (using `make`), running and observing its output.

## Authors and acknowledgment

This project was developed by Emre Sagir (@s339049), Igor Pedrosa (@s339359), Selen Karakas (@s329110), and Daniel Leon (@DanielLeon).

## License

MIT License

Copyright (c) [2026]
