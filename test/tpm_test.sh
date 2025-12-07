#!/bin/bash

# send the 12-byte command via printf, pipe into socat to connect to unix socket
printf '\x80\x03\x00\x00\x00\x0c\x00\x00\x01\x7b\x00\x10' | socat - UNIX-CONNECT:/tmp/tpm-sock | xxd -p -c 256

