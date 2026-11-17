#!/bin/sh
# /dev is provided fresh by the container runtime, so the fake mtd file
# has to be created at container start, not baked into the image build
# (a file placed at /dev/mtd during `docker build` would be invisible at
# runtime once the real /dev is mounted).
cp /flash_dump.bin /dev/mtd || echo "warning: could not create /dev/mtd"
mkdir -p /var/run /etc/udhcpc
exec qemu-mips-static -L /emu /emu/bin/webs 80
