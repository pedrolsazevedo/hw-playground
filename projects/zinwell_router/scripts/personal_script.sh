#!/bin/sh
# Read-only recon script for the router's web UI "personal script" feature.
# Gathers basic system info only -- no state changes, nothing destructive.
# Goal: confirm the feature actually executes, and gather enough info to
# find real SSH credentials and the flash partition layout (for a later
# firmware dump), without needing anything beyond what's already exposed.

echo "=== id ==="
id 2>&1

echo "=== uname -a ==="
uname -a 2>&1

echo "=== /proc/version ==="
cat /proc/version 2>&1

echo "=== users (/etc/passwd) ==="
cat /etc/passwd 2>&1

echo "=== shadow (if readable) ==="
cat /etc/shadow 2>&1

echo "=== root filesystem listing ==="
ls -la / 2>&1

echo "=== running processes ==="
ps 2>&1

echo "=== mounted filesystems ==="
mount 2>&1

echo "=== flash/MTD partitions ==="
cat /proc/mtd 2>&1

echo "=== network interfaces ==="
ifconfig -a 2>&1

echo "=== listening services ==="
netstat -lntup 2>&1

echo "=== done ==="
