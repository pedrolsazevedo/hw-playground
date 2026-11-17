# webs emulator

Runs the router's **actual** `webs` binary (the original vendor web UI's
server, pulled straight from the device) under QEMU MIPS user-mode
emulation in a container -- a genuinely functional, safe-to-poke-at copy
of the old `.asp` interface, for comparing side-by-side with
`router_admin` when writing docs. No real router involved, so none of
the live-device fragility this project has run into applies here.

## How it works

- `webs_emu/bin/webs` -- the real MIPS binary, pulled from `/bin/webs`.
- `webs_emu/lib/*.so*` -- its uClibc runtime dependencies, pulled from
  `/lib/`.
- `webs_emu/web/` -- the full `/web` directory (all `.asp`/`.js`/`.css`
  pages), pulled from the router.
- `flash_dump.bin` -- a full 4MB flash dump. `webs` reads `hsconf`/
  `dsconf`/`csconf` directly from `/dev/mtd` at startup (confirmed via
  `qemu-mips-static -strace`, at the exact offsets documented in
  `router_admin/src/mib.h`) -- `entrypoint.sh` copies this file to
  `/dev/mtd` at container start (has to happen at *runtime*, not image
  build time, since the container runtime provides a fresh `/dev`).

`qemu-mips-static -L /emu ...` tells QEMU to resolve the dynamic linker
and shared libraries from `/emu` (where the `lib/` directory was copied),
while all other file paths (`/web`, `/dev/mtd`, `/var/run`, etc.) resolve
normally against the container's real filesystem.

## Building and running

```
docker build -t zinwell-webs-emu .
docker run --rm -d -p 8888:80 zinwell-webs-emu
```

Then browse `http://localhost:8888/` -- login is whatever `SUPER_NAME`/
`SUPER_PASSWORD` were in the flash dump used (`root`/`root` as of the
dump currently checked in).

## Refreshing the flash dump

The emulated UI is only as fresh as `flash_dump.bin`. To update it from
a live router:

```
ssh root@<router-ip> 'cat /dev/mtd' > flash_dump.bin
docker build -t zinwell-webs-emu .
```

A stale dump can cause confusing failures that look like emulation bugs
but are actually just stale data -- e.g. the first flash dump this
project captured (from session start) had different admin credentials
than the router had later on, and produced an "Access Denied / Wrong
Password" from `webs` until the config region was refreshed from a more
recent dump.
