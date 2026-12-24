# The build environment, for every system: tools/docker/run.sh runs commands in it with Podman or Docker.
# docs/build/containers.md tells how to use, change and publish it.
#
#   podman build --platform linux/386 -t localhost/rac1-build:latest -f tools/docker/Dockerfile .
#
# The compilers are 32-bit Windows and Linux programs. So this is 32-bit Debian (linux/386) with 32-bit Wine. On Apple
# Silicon it runs under QEMU. Rosetta cannot run 32-bit code, so an amd64 image with Wine's WoW64 mode does not work there.
#
# Everything has a fixed version, so that a build in some years gives the same tools: the base image by its digest, the
# Debian packages from snapshot.debian.org at one date, the Python packages by constraints.txt. The base must not be newer
# than the snapshot. .crow/build.yaml and .crow/scripts/lib.sh use the same two.
FROM docker.io/i386/debian:bookworm@sha256:303807e6694ad262ce39d2ab431b6f26ebb0e4b36690deb11839620c59799d28 AS base
ARG SNAPSHOT=20261221T000000Z
# Plain http: the base image has no certificates yet. apt checks every file against Debian's signed lists.
RUN rm -f /etc/apt/sources.list.d/* \
 && printf 'deb http://snapshot.debian.org/archive/%s main\n' \
      "debian/$SNAPSHOT bookworm" \
      "debian/$SNAPSHOT bookworm-updates" \
      "debian-security/$SNAPSHOT bookworm-security" > /etc/apt/sources.list \
 && printf 'Acquire::Check-Valid-Until "false";\nAcquire::Retries "5";\nAPT::Install-Recommends "false";\n' \
      > /etc/apt/apt.conf.d/90snapshot

# The Python packages. Some have no 32-bit wheel and compile here, with tools that the image itself does not need.
FROM base AS python
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      ca-certificates \
      cmake \
      g++ \
      make \
      python3-dev \
      python3-venv
COPY requirements.txt tools/docker/constraints.txt /tmp/
# The second line is for asm-differ (tools/diff.sh) and m2c (tools/m2c.py).
RUN python3 -m venv /opt/venv \
 && /opt/venv/bin/pip install --no-cache-dir -c /tmp/constraints.txt -r /tmp/requirements.txt \
      colorama cxxfilt graphviz levenshtein pycparser watchdog
COPY tools/docker/stat32.c /tmp/
RUN gcc -O2 -Wall -Werror -shared -fPIC -fno-stack-protector -nostdlib -Wl,--hash-style=both \
      -o /opt/venv/lib/stat32.so /tmp/stat32.c

FROM base
LABEL org.opencontainers.image.title="rac1-build" \
      org.opencontainers.image.description="Build environment of the Ratchet & Clank PS2 decompilation: 32-bit Wine and Python. No compilers, no game data." \
      org.opencontainers.image.source="https://git.openrac.dev/OpenRAC/rac1-decomp" \
      org.opencontainers.image.documentation="https://git.openrac.dev/OpenRAC/rac1-decomp/src/branch/main/docs/build/containers.md"
# curl, gcc, patch and xz-utils are for tools/setup.sh, which downloads the compilers and builds the GCC 3.2.3 frontend.
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y \
      ca-certificates \
      curl \
      gcc \
      git \
      libc6-dev \
      libstdc++6 \
      make \
      patch \
      python3 \
      python3-venv \
      wine \
      xz-utils \
 && rm -rf /var/lib/apt/lists/*
COPY --from=python /opt/venv /opt/venv
ENV PATH=/opt/venv/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin \
    PYTHONDONTWRITEBYTECODE=1 \
    WINEDEBUG=-all \
    WINEPREFIX=/opt/wineprefix
# Wine fills a new prefix with a copy of each of its own DLLs, 500 MB. Links to them do the same.
RUN wineboot -i >/dev/null 2>&1; wineserver -w \
 && cd /usr/lib/i386-linux-gnu/wine/i386-windows \
 && for dll in *; do \
      copy=$WINEPREFIX/drive_c/windows/system32/$dll; \
      if cmp -s "$dll" "$copy"; then ln -sf "$PWD/$dll" "$copy"; fi; \
    done \
 && chmod -R a+rwX "$WINEPREFIX"
COPY --chmod=755 tools/docker/entrypoint.sh /usr/local/bin/entrypoint.sh
# Git refuses a mounted repository that belongs to another user.
RUN ln -s /opt/venv/bin/python /usr/local/bin/python && git config --system --add safe.directory '*'
# For the old Linux compilers on folders of Windows and macOS: see stat32.c.
ENV LD_PRELOAD=/opt/venv/lib/stat32.so
ENTRYPOINT ["entrypoint.sh"]
CMD ["bash"]
