# scripts

Small standalone helper scripts used during the investigation, not tied to
either the ESP32 sketches or the `router_admin` C tool.

- **`original.sh`** -- the router's own vendor-shipped `/etc/script.sh`
  template (pulled from the device as a reference). This is the file
  `init.sh` executes on every boot as a "personal script" hook, with
  commented-out Portuguese examples for static routing, IP aliasing, and
  MAC-based access control.
- **`personal_script.sh`** -- a read-only recon payload we deployed to that
  same `/etc/script.sh` hook early in the investigation, before SSH access
  was found, to confirm the hook actually executes and to gather basic
  system info (kernel version, filesystem layout, network config).
- **`try_ssh_creds.sh`** -- tries a short list of common default credentials
  against the router's Dropbear SSH server. Meant to be run manually in a
  terminal, not via an automated tool -- credential-trial loops like this
  get blocked by Claude Code's safety classifier even with explicit
  approval. See the script's own header comment for usage.
