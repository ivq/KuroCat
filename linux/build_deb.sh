#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
VERSION="${1:-1.1.0}"
ARCH="$(dpkg --print-architecture)"
PKG_DIR="$(mktemp -d)"
trap 'rm -rf "$PKG_DIR"' EXIT

if [ ! -x "$ROOT/kurocat" ] || [ ! -x "$ROOT/kurocat-input-helper" ]; then
    "$ROOT/build.sh"
fi

mkdir -p \
    "$PKG_DIR/DEBIAN" \
    "$PKG_DIR/usr/bin" \
    "$PKG_DIR/usr/share/applications" \
    "$PKG_DIR/usr/share/icons/hicolor/scalable/apps" \
    "$PKG_DIR/usr/lib/kurocat" \
    "$PKG_DIR/usr/lib/systemd/system" \
    "$PKG_DIR/usr/lib/sysusers.d" \
    "$PKG_DIR/usr/share/dbus-1/system.d" \
    "$PKG_DIR/usr/share/dbus-1/system-services" \
    "$PKG_DIR/usr/share/polkit-1/actions"

cp "$ROOT/kurocat" "$PKG_DIR/usr/bin/kurocat"
chmod 755 "$PKG_DIR/usr/bin/kurocat"
cp "$ROOT/kurocat-input-helper" "$PKG_DIR/usr/lib/kurocat/kurocat-input-helper"
chmod 755 "$PKG_DIR/usr/lib/kurocat/kurocat-input-helper"
cp "$ROOT/kurocat.desktop" "$PKG_DIR/usr/share/applications/kurocat.desktop"
cp "$ROOT/kurocat.svg" "$PKG_DIR/usr/share/icons/hicolor/scalable/apps/kurocat.svg"
cp "$ROOT/packaging/systemd/kurocat-input-helper.service" "$PKG_DIR/usr/lib/systemd/system/kurocat-input-helper.service"
cp "$ROOT/packaging/sysusers.d/kurocat-input.conf" "$PKG_DIR/usr/lib/sysusers.d/kurocat-input.conf"
cp "$ROOT/packaging/dbus/org.kurocat.Input1.conf" "$PKG_DIR/usr/share/dbus-1/system.d/org.kurocat.Input1.conf"
cp "$ROOT/packaging/dbus/org.kurocat.Input1.service" "$PKG_DIR/usr/share/dbus-1/system-services/org.kurocat.Input1.service"
cp "$ROOT/packaging/polkit/org.kurocat.input.policy" "$PKG_DIR/usr/share/polkit-1/actions/org.kurocat.input.policy"

cat > "$PKG_DIR/DEBIAN/postinst" <<'EOF'
#!/bin/sh
set -e
if [ "$1" = configure ]; then
    systemd-sysusers /usr/lib/sysusers.d/kurocat-input.conf
    systemctl daemon-reload
    busctl call org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus ReloadConfig >/dev/null 2>&1 || true
fi
exit 0
EOF
chmod 755 "$PKG_DIR/DEBIAN/postinst"

cat > "$PKG_DIR/DEBIAN/prerm" <<'EOF'
#!/bin/sh
if [ "$1" = remove ]; then
    systemctl stop kurocat-input-helper.service >/dev/null 2>&1 || true
fi
exit 0
EOF
chmod 755 "$PKG_DIR/DEBIAN/prerm"

cat > "$PKG_DIR/DEBIAN/postrm" <<'EOF'
#!/bin/sh
if [ "$1" = remove ] || [ "$1" = purge ]; then
    systemctl daemon-reload
    busctl call org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus ReloadConfig >/dev/null 2>&1 || true
fi
exit 0
EOF
chmod 755 "$PKG_DIR/DEBIAN/postrm"

INSTALLED_KB="$(du -sk "$PKG_DIR/usr" | cut -f1)"

# Kylin's / UOS's package installers are stricter than dpkg: use a real e-mail in Maintainer,
# accept the Ubuntu 24.04+/Debian 13 "t64" GTK package name, and state the glibc floor so an
# incompatible system gets a clear dependency message instead of a silently broken install.
cat > "$PKG_DIR/DEBIAN/control" <<EOF
Package: kurocat
Version: ${VERSION}
Section: utils
Priority: optional
Architecture: ${ARCH}
Installed-Size: ${INSTALLED_KB}
Depends: libc6 (>= 2.28), libgtk-3-0 (>= 3.22) | libgtk-3-0t64, libcairo2, libx11-6, libxi6, libudev1, libsqlite3-0, policykit-1, dbus, systemd
Maintainer: chanke17 <chanke17@users.noreply.github.com>
Homepage: https://github.com/chanke17/KuroCat
Description: KuroCat native desktop keyboard & mouse cat pet
 Lightweight 60fps transparent desktop pet supporting full-state keyboard and
 mouse capture for typing and gaming (XInput2 + evdev), 2.5D head tracking,
 hunting dilated eyes, petting interactions, and Black/Siamese skins.
 Compatible with Ubuntu, Debian, Deepin, UnionTech UOS, and Kylin OS.
EOF

# mktemp -d creates a 0700 directory; dpkg-deb rejects that under a strict umask.
chmod -R u=rwX,go=rX "$PKG_DIR"
chmod 755 "$PKG_DIR/usr/bin/kurocat"

OUT_DEB="$ROOT/KuroCat-Linux-${ARCH}.deb"
dpkg-deb --build --root-owner-group "$PKG_DIR" "$OUT_DEB"
echo "==> Packaged Debian/UOS installer: $OUT_DEB ($(du -h "$OUT_DEB" | cut -f1))"
