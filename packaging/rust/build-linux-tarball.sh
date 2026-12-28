#!/bin/sh
# Builds the Rust/GPUI XP Notepad and packs a Linux tarball next to the
# existing packaging assets. Usage: packaging/rust/build-linux-tarball.sh
set -eu
cd "$(dirname "$0")/../.."
cargo build --release -p notepad-app
VERSION="$(grep -m1 '^version = ' Cargo.toml | sed 's/.*"\(.*\)".*/\1/')"
[ -n "$VERSION" ] || VERSION="0.2.0"
ARCH="$(uname -m)"
STAGE="$(mktemp -d)/xp-notepad-$VERSION-linux-$ARCH"
mkdir -p "$STAGE"
install -m755 target/release/xp-notepad "$STAGE/xp-notepad"
strip "$STAGE/xp-notepad" || true
cp LICENSE "$STAGE/"
cp packaging/icons/com.goshapps.Notepad.svg "$STAGE/" || cp icon.svg "$STAGE/"
sed "s|Exec=xp_notepad|Exec=xp-notepad|" packaging/flatpak/com.goshapps.Notepad.desktop > "$STAGE/com.goshapps.Notepad.desktop" || true
mkdir -p build
tar -czf "build/xp-notepad-$VERSION-linux-$ARCH.tar.gz" -C "$(dirname "$STAGE")" "$(basename "$STAGE")"
echo "build/xp-notepad-$VERSION-linux-$ARCH.tar.gz"
