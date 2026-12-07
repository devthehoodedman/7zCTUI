#!/usr/bin/env bash
set -euo pipefail

APP=7zctui
APP_ID="io.github.devthehoodedman.${APP}"
VERSION=1.0
ARCH="$(dpkg --print-architecture)"
SRC="7zCTUI.c"
ICON="7zctui.png"
METAINFO="${APP_ID}.metainfo.xml"
BUILD_DIR="build"
PKG_DIR="$BUILD_DIR/${APP}_${VERSION}_${ARCH}"
OUT_DIR="out"

if [ ! -f "$SRC" ]; then
  echo "Missing $SRC. Run this script from the folder that contains $SRC."
  exit 1
fi

if [ ! -f "$ICON" ]; then
  echo "Missing $ICON. Put your 512x512 PNG logo beside this script."
  exit 1
fi

command -v gcc >/dev/null || { echo "Missing gcc. Install: sudo apt install build-essential"; exit 1; }
command -v dpkg-deb >/dev/null || { echo "Missing dpkg-deb. Install: sudo apt install dpkg-dev"; exit 1; }

rm -rf "$BUILD_DIR" "$OUT_DIR"
mkdir -p \
  "$PKG_DIR/DEBIAN" \
  "$PKG_DIR/usr/bin" \
  "$PKG_DIR/usr/share/applications" \
  "$PKG_DIR/usr/share/icons/hicolor/512x512/apps" \
  "$PKG_DIR/usr/share/metainfo" \
  "$PKG_DIR/usr/share/doc/$APP" \
  "$OUT_DIR"

echo "Compiling $APP v$VERSION..."
if ! gcc -O2 -Wall -Wextra "$SRC" -o "$PKG_DIR/usr/bin/$APP" -lncursesw; then
  echo "Compile with -lncursesw failed, trying -lncurses..."
  gcc -O2 -Wall -Wextra "$SRC" -o "$PKG_DIR/usr/bin/$APP" -lncurses
fi

strip --strip-unneeded "$PKG_DIR/usr/bin/$APP" 2>/dev/null || true
chmod 0755 "$PKG_DIR/usr/bin/$APP"
install -m 0644 "$ICON" "$PKG_DIR/usr/share/icons/hicolor/512x512/apps/${APP}.png"

if [ -f "$METAINFO" ]; then
  install -m 0644 "$METAINFO" "$PKG_DIR/usr/share/metainfo/${METAINFO}"
fi

if [ -f "LICENSE" ]; then
  install -m 0644 "LICENSE" "$PKG_DIR/usr/share/doc/$APP/copyright"
fi

cat > "$PKG_DIR/DEBIAN/control" <<CONTROL
Package: $APP
Version: $VERSION
Section: utils
Priority: optional
Architecture: $ARCH
Depends: libc6 (>= 2.34), libncursesw6, libtinfo6, p7zip-full | 7zip
Maintainer: Dev.thehoodedman <dev.thehoodedman@users.noreply.github.com>
Homepage: https://github.com/devthehoodedman
Description: Lightweight ncurses 7-Zip terminal UI by Dev.thehoodedman
 A fast terminal file browser for listing, extracting, and creating
 archives with 7z, built in C with ncurses.
CONTROL

for hook in postinst postrm; do
  cat > "$PKG_DIR/DEBIAN/$hook" <<'HOOK'
#!/bin/sh
set -e
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f -t /usr/share/icons/hicolor || true
fi
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database /usr/share/applications || true
fi
if command -v appstreamcli >/dev/null 2>&1; then
    appstreamcli refresh-cache --force >/dev/null 2>&1 || true
fi
HOOK
  chmod 0755 "$PKG_DIR/DEBIAN/$hook"
done

cat > "$PKG_DIR/usr/share/applications/${APP}.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=7zCTUI
GenericName=Archive Manager (Terminal)
Comment=Terminal UI for 7-Zip archives by Dev.thehoodedman
Exec=$APP
Icon=$APP
Terminal=true
Categories=Utility;Archiving;FileTools;
Keywords=7z;zip;archive;extract;compress;terminal;
DESKTOP

find "$PKG_DIR" -type d -exec chmod 0755 {} \;
dpkg-deb --build --root-owner-group "$PKG_DIR" "$OUT_DIR/${APP}_${VERSION}_${ARCH}.deb"

echo
echo "Built: $OUT_DIR/${APP}_${VERSION}_${ARCH}.deb"
echo "Install with: sudo apt install ./$OUT_DIR/${APP}_${VERSION}_${ARCH}.deb"
echo "After install, run: $APP"
