#!/bin/sh
# Builds and tests wfc-remote, the client of remote debugging (ADR-0017), for
# old Linux systems too: in an image with glibc 2.28, and with the C++ library
# linked in. The result runs on Debian 10, Ubuntu 20.04, RHEL 8 and newer.
#
# Usage: scripts/build-wfc-remote.sh <folder>
# Needs Docker. The folder gets wfc-remote and wfc_remote_tests.
set -eu
folder=${1:?usage: $0 <folder>}
machine=$(uname -m)
# The images of 2026-12-31, by digest: what they build is released.
case $machine in
  x86_64)
    digest=25a0492751807be11cf3023bb14f61d2
    digest=${digest}a92c02f517ef386af7dc3939ae416d98
    ;;
  aarch64)
    digest=6d8820c6ccd319ce76c5159937d908c4
    digest=${digest}b6b1520be61f7510fab5aa7c5babdb21
    ;;
  *) echo "no build image for $machine" >&2; exit 1 ;;
esac
image=quay.io/pypa/manylinux_2_28_$machine@sha256:$digest
cd "$(dirname "$0")/.."

docker run --rm --user "$(id -u):$(id -g)" --volume "$PWD:$PWD" \
  --workdir "$PWD" "$image" sh -euc '
    cmake -S src/remote -B "$1" -DCMAKE_BUILD_TYPE=Release \
      "-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc"
    cmake --build "$1" --parallel 4
    ctest --test-dir "$1" --output-on-failure --no-tests=error
  ' build "$folder"

# What it needs of the system: nothing newer than glibc 2.28, no libstdc++.
needed=$(objdump -p "$folder/wfc-remote")
if echo "$needed" | grep -E 'NEEDED.*(libstdc|libgcc)'; then
  echo "wfc-remote needs the C++ library of the system" >&2
  exit 1
fi
newest=$(echo "$needed" | grep -oE 'GLIBC_[0-9.]+' | sort -Vu | tail -1)
echo "wfc-remote needs $newest"
last=$(printf '%s\nGLIBC_2.28\n' "$newest" | sort -V | tail -1)
test "$last" = GLIBC_2.28
