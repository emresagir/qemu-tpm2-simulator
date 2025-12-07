# Testing is only possible with VM. The provided explanation is for Ubuntu20.04

# Create a folder for VM.

#! Be careful with the paths of the commands given.

---------------------------------------------

# Download Ubuntu cloud image (already installed, ~700MB)
wget https://cloud-images.ubuntu.com/jammy/current/jammy-server-cloudimg-amd64.img

# Resize it
qemu-img resize jammy-server-cloudimg-amd64.img 10G

# Create cloud-init config for login
cat > user-data << EOF
#cloud-config
password: ubuntu
chpasswd: { expire: False }
ssh_pwauth: True
EOF

cloud-localds seed.img user-data


# Boot directly (no installation!)
~/group5-TPM/qemu/build/qemu-system-x86_64 \
  -m 2048 \
  -drive file=jammy-server-cloudimg-amd64.img,if=virtio \
  -drive file=seed.img,if=virtio,format=raw \
  -nographic \
  -tpmdev type=inproc,id=mytpm,path=/tmp/tpm-state \
  -device tpm-crb,tpmdev=mytpm
  
# Login: username=ubuntu, password=ubuntu

------------------------------------------------

# Our Qemu version doesn't have network so not possible to install tpm tools.

-------------------------------------------------

# Use system QEMU (has networking) but won't have your TPM backend
~/group5-TPM/qemu/build/qemu-system-x86_64 \
  -m 2048 \
  -drive file=jammy-server-cloudimg-amd64.img,if=virtio \
  -drive file=seed.img,if=virtio,format=raw \
  -nographic \
  -netdev user,id=net0 \
  -device virtio-net-pci,netdev=net0

# Inside VM, install tpm2-tools:
sudo apt update
sudo apt install tpm2-tools

# Then shutdown
sudo poweroff

----------------------------------------------------

~/group5-TPM/qemu/build/qemu-system-x86_64 \
  -m 2048 \
  -drive file=jammy-server-cloudimg-amd64.img,if=virtio \
  -nographic \
  -tpmdev type=inproc,id=mytpm,path=/tmp/tpm-state \
  -device tpm-crb,tpmdev=mytpm
 
 
# Login and test
ls -l /dev/tpm0
dmesg | grep -i tpm
tpm2_getrandom 8 --hex

# May need to use sudo with the tpm2_getrandom commands.
-------------------------------------------------------

# In this current commit, the dev/tpm0 should be seen.
# But when command is being sent with tpm2 tools,
# it throws an error:



ubuntu@ubuntu:~$ ls /dev/tp*
/dev/tpm0
ubuntu@ubuntu:~$ sudo tpm2_getrandom 8 --hex
ERROR:tcti:src/tss2-tcti/tcti-device.c:452:Tss2_Tcti_Device_Init() Failed to open specified TCTI device file /dev/tpmrm0: No such file or directory 
ERROR:tcti:src/tss2-tcti/tctildr-dl.c:154:tcti_from_file() Could not initialize TCTI file: libtss2-tcti-device.so.0 
Debug, handle_request
Debug, calling tpm_sim_execute

 tpm_inproc: incoming cmd tag=0x8001 size=12 code=0x0000017b
Debug, execute beginning
Debug, execute returned
Debug, handle_request
Debug, calling tpm_sim_execute

 tpm_inproc: incoming cmd tag=0x8001 size=22 code=0x0000017a
Debug, execute beginning
Debug, execute returned
ERROR:sys:src/tss2-sys/api/Tss2_Sys_Execute.c:116:Tss2_Sys_ExecuteFinish() Malformed reponse: Invalid tag in response header: 180 
ERROR:esys:src/tss2-esys/api/Esys_GetCapability.c:307:Esys_GetCapability_Finish() Received a non-TPM Error 
ERROR:esys:src/tss2-esys/api/Esys_GetCapability.c:107:Esys_GetCapability() Esys Finish ErrorCode (0x00080011) 
ERROR: Esys_GetCapability(0x80011) - sys:Response is malformed
ERROR: Unable to run tpm2_getrandom



------------------------------------------------------------


