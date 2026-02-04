#!/usr/bin/env bash

# Script to install the WASI SDK libclang_rt static library on Fedora
# This script requires root privileges to install packages and copy files.
# The target file default can be overridden via the TARGET_FILE environment variable.

set -e

if [ "$EUID" -ne 0 ]; then
    echo "Please run as root or use sudo."
    exit 1
fi

# Define color codes
RED="\033[0;31m"
GREEN="\033[0;32m"
YELLOW="\033[1;33m"
BOLD="\033[1m"
RESET="\033[0m"

echo -e "${BOLD}${YELLOW}Step 1/5: Installing necessary dependencies...${RESET}"
dnf install clang jq curl wasi-libc-devel

echo -e "${BOLD}${YELLOW}Step 2/5: Fetching the latest WASI SDK release tarball URL...${RESET}"
LATEST_RELEASE_TARBALL=$(curl -sSL \
    -H "Accept: application/vnd.github+json" \
    -H "X-GitHub-Api-Version: 2022-11-28" \
    https://api.github.com/repos/WebAssembly/wasi-sdk/releases/latest |
    jq -r '.assets[] | select(.name | match("libclang_rt.+\\.tar\\.gz")) | .browser_download_url')

if [ -z "$LATEST_RELEASE_TARBALL" ]; then
    echo "Error: Could not find the latest release tarball URL."
    exit 1
fi

echo -e "${BOLD}${YELLOW}Step 3/5: Downloading and extracting the WASI SDK release tarball...${RESET}"
TMP_DIR="$(mktemp -d)"
curl -sSL "$LATEST_RELEASE_TARBALL" | tar -xz -C "$TMP_DIR"

echo -e "${BOLD}${YELLOW}Step 4/5: Copying the builtins library to the appropriate location...${RESET}"
TARGET_DIR="$(realpath $(clang -print-resource-dir))/lib"
mkdir -p "$TARGET_DIR"
cp -a "$TMP_DIR"/libclang_rt-*/wasm32-unknown-wasi "$TARGET_DIR"
chown -R root:root "$TARGET_DIR/wasm32-unknown-wasi"

echo -e "${BOLD}${YELLOW}Step 5/5: Cleaning up temporary files...${RESET}"
rm -rf "$TMP_DIR"

echo -e "${BOLD}${GREEN}Done! WASI libc installed successfully.${RESET}"
echo "Installation path: $(ls $TARGET_DIR/wasm32-unknown-wasi/*.a)"
