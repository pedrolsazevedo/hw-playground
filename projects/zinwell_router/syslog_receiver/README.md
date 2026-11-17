# syslog_receiver

Minimal UDP syslog receiver (Docker), for capturing the router's remote
log output if its web UI has a "Remote Log Server" option under System
Log — an alternative to the UART console that doesn't need any wiring.

## Run it

```
docker build -t zinwell-syslog-receiver projects/zinwell_router/syslog_receiver
docker run -d --name zinwell-syslog -p 514:514/udp \
  -v "$(pwd)/projects/zinwell_router/syslog_receiver/logs:/logs" \
  zinwell-syslog-receiver
```

Logs stream to `docker logs -f zinwell-syslog` and are also written to
`logs/<date>_router_syslog.log` on the host (screen + file, same
convention as the rest of this repo).

## Point the router at it

In the router's web UI, find the remote syslog setting (usually under
"System Log" or "Log Settings") and set:
- **Server IP**: the PC's IP on the router's network (`192.168.2.100`
  when connected to the `RL8186-GW` setup AP, per the router project's
  notes — check `ipconfig` if it's changed).
- **Port**: `514` (standard syslog UDP port).

## Stop it

```
docker stop zinwell-syslog && docker rm zinwell-syslog
```
