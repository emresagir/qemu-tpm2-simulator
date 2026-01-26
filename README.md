# Group 5 - TPM

## 📄Description
This is our implementation of a generic TPM simulation in QEMU. The implamentation is based on the TCG TPM 2.0 Library Specification ([Part 3 Version 1.84](https://trustedcomputinggroup.org/wp-content/uploads/Trusted-Platform-Module-2.0-Library-Part-3-Version-184_pub.pdf)).

The development was done in order to complete [Lab2](https://baltig.polito.it/teaching-material/ces25/practice_activities/lab2) of the course, implementing the functions tpm2_getrandom, tpm2_createprimary, tpm2_create, tpm2_load and tpm2_encryptdecrypt initially and some additional commands.

At the moment this is the full list of implemented commands: 
- [x] tpm2_getrandom
- [ ] tpm2_createprimary
- [x] tpm2_getcapability
- [ ] tpm2_create
- [ ] tpm2_load

## 🪢 Project Structure
``` 
📦group5-TPM
 ┣ 📜README.md - Explanation of the project
 ┣ 📂qemu
 ┃ ┗ 📂hw
 ┃    ┗ 📂tpm
 ┃       ┗ 📂tpm - Our implementation of the TPM Module
 ┃ ┗📜README.md - Explanation of the connection of the TPM to QEMU
 ┣ 📂test - Bash files for auto-testing of the module
 ┗ 📜.gitignore
```
## 📋 Installation
To install and run qemu first need to download the tested VM and resize it.
```bash
wget https://cloud-images.ubuntu.com/jammy/current/jammy-server-cloudimg-amd64.img
qemu-img resize jammy-server-cloudimg-amd64.img 10G
```

When the VM is ready, we need to configure it to boot directly from the image without installing it. For this we run:
```bash
cat > user-data << EOF
#cloud-config
password: ubuntu
chpasswd: { expire: False }
ssh_pwauth: True
EOF
cloud-localds seed.img user-data
```

For the final step to start the VMwe need to build the custom QEMU project to use as the HW of the device, for this we go inside the QEMU folder, we create a build folder and run build from souce:
```bash
cd qemu
mkdir build
cd build
make -j$(nproc)
```

Now that have our custom QEMU in place, we can normally start it with the image or just run the following initiation command inside the QEMU folder.
```bash
~/your path to the project/group5-TPM/qemu/build/qemu-system-x86_64 \
  -m 2048 \
  -drive file=jammy-server-cloudimg-amd64.img,if=virtio \
  -drive file=seed.img,if=virtio,format=raw \
  -nographic \
  -tpmdev type=inproc,id=mytpm,path=/tmp/tpm-state \
  -device tpm-tis,tpmdev=mytpm
```
This will start the VM with the TPM installed into the system. To login we use the previous set user and password -> username=ubuntu, password=ubuntu

## Lab 2 Testing
As a real world test we decided to consider the Lab 2 as a valid way to test the Trusted Platform Module (TPM) 2.0 and how to perform encryption and decryption using TPM tools. You'll set up a TPM environment, generate AES keys, and perform basic cryptographic operations.

### Step 1: Create Primary Key

Generate a primary key in the TPM:

```bash
tpm2_createprimary -C o -g sha256 -G rsa -c primary.ctx
```

### Step 2: Generate AES Key

Create an AES key within the TPM:

```bash
tpm2_create -C primary.ctx -G aes -u aes.pub -r aes.priv
```

### Step 3: Load the AES Key

Load the generated AES key into the TPM:

```bash
tpm2_load -C primary.ctx -u aes.pub -r aes.priv -c aes.ctx
```

### Step 4: Create a Plaintext File

Create a file with some secret text:

```bash
echo "Your secret message here" > plaintext.txt
```

### Step 5: Encrypt the File

Use the TPM to encrypt your plaintext:

```bash
tpm2_encryptdecrypt -c aes.ctx plaintext.txt -o encrypted_data.bin
```

### Step 6: Decrypt the File

Verify encryption by decrypting the file:

```bash
tpm2_encryptdecrypt -d -c aes.ctx encrypted_data.bin -o decrypted_data.txt
```

## Authors and acknowledgment
These project was developed by @emresagir @igorpedrosa @selenkarakas @danielleon

## License
MIT License

Copyright (c) [2026] 
