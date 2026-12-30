#!/bin/bash
set -e

REPO="ibra-cium/kagu"
INSTALL_DIR="${KAGU_INSTALL_DIR:-$HOME/.local/bin}"

OS="$(uname -s)"
case "$OS" in
    Linux*)  ASSET="kagu-linux-x86_64.tar.gz" ;;
    Darwin*) ASSET="kagu-macos-arm64.tar.gz" ;;
    *)
        echo "Unsupported OS for install.sh: $OS"
        echo "On Windows, download kagu-windows-x86_64.zip from https://github.com/$REPO/releases"
        exit 1
        ;;
esac

URL="https://github.com/$REPO/releases/latest/download/$ASSET"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "Downloading $URL ..."
curl -fsSL "$URL" -o "$TMP_DIR/$ASSET"
tar -xzf "$TMP_DIR/$ASSET" -C "$TMP_DIR"

mkdir -p "$INSTALL_DIR"
install -m 755 "$TMP_DIR/kagu" "$INSTALL_DIR/kagu"

echo "Installed kagu to $INSTALL_DIR/kagu"
if ! command -v kagu >/dev/null 2>&1; then
    echo "Add $INSTALL_DIR to your PATH, e.g.:"
    echo "  export PATH=\"$INSTALL_DIR:\$PATH\""
fi
"$INSTALL_DIR/kagu" version || true
