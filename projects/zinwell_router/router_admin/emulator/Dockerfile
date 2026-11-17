FROM debian:12

RUN apt-get update && apt-get install -y qemu-user-static && rm -rf /var/lib/apt/lists/*

WORKDIR /emu
COPY webs_emu/bin/webs /emu/bin/webs
COPY webs_emu/lib /emu/lib
COPY webs_emu/web /web
COPY flash_dump.bin /flash_dump.bin
COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh /emu/bin/webs

WORKDIR /
EXPOSE 80
ENTRYPOINT ["/entrypoint.sh"]
