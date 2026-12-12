#!/usr/bin/env bash
set -euo pipefail

# Use the runner's Ubuntu suite and keep the LLVM signing key scoped to this source.
source /etc/os-release
major=${LLVM_VERSION%%.*}
key="${RUNNER_TEMP:?}/llvm.asc"
sha256=8b2a587ffd672c4687e7581dad4b2f6c1bb2ad6b480cd9771ba2ff48e0b8c75d
curl -fsSL --retry 3 https://apt.llvm.org/llvm-snapshot.gpg.key -o "$key"
echo "$sha256  $key" | sha256sum --check
sudo install -m 0644 "$key" /etc/apt/keyrings/llvm.asc
echo "deb [signed-by=/etc/apt/keyrings/llvm.asc] https://apt.llvm.org/$VERSION_CODENAME/ llvm-toolchain-$VERSION_CODENAME-$major main" |
    sudo tee "/etc/apt/sources.list.d/llvm-$major.list"
sudo apt-get update
sudo apt-get install -y --no-install-recommends "clang-$major" "clang-tools-$major"
