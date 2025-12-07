#!/bin/bash

echo "Test Begin"

PATH=/home/emre/AllProjects/group5-TPM/qemu/build
SOCK=/tmp/tpm-sock
STATE=/tmp/tpm-state
rm -f "$SOCK"
rm -rf "$STATE"   # optional: reset persistent storage


$PATH/qemu-system-x86_64 \
  -tpmdev type=inproc,id=mytpm,path="$STATE"\
  -device tpm-tis,tpmdev=mytpm



## Need to uncomment tpm_inproc.c line 152-158 for chardev support, 
## which doesnt look like its working
## This needs to be enabled for to be able to use the tpm_test.sh.
## Which sends a command over a socket connection. 

#$PATH/qemu-system-x86_64 \
#  -chardev socket,id=chrtpm,path="$SOCK",server \
#  -tpmdev type=inproc,id=mytpm,path="$STATE",chardev=chrtpm \
#  -device tpm-tis,tpmdev=mytpm
 

