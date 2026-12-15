#!/usr/bin/env bash
# Install the optional system input helper for portable Linux releases.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [[ $EUID -ne 0 ]]; then
    if ! command -v sudo >/dev/null 2>&1; then
        echo "This optional helper needs administrator access (sudo was not found)." >&2
        exit 1
    fi
    exec sudo -- bash "$HERE/install-input-helper.sh"
fi

if [[ ! -x "$HERE/kurocat-input-helper" ]]; then
    echo "Cannot find executable kurocat-input-helper beside this script." >&2
    exit 1
fi

install -D -m 0755 "$HERE/kurocat-input-helper" \
    /usr/lib/kurocat/kurocat-input-helper
install -D -m 0644 "$HERE/packaging/systemd/kurocat-input-helper.service" \
    /usr/lib/systemd/system/kurocat-input-helper.service
install -D -m 0644 "$HERE/packaging/sysusers.d/kurocat-input.conf" \
    /usr/lib/sysusers.d/kurocat-input.conf
install -D -m 0644 "$HERE/packaging/dbus/org.kurocat.Input1.conf" \
    /usr/share/dbus-1/system.d/org.kurocat.Input1.conf
install -D -m 0644 "$HERE/packaging/dbus/org.kurocat.Input1.service" \
    /usr/share/dbus-1/system-services/org.kurocat.Input1.service
install -D -m 0644 "$HERE/packaging/polkit/org.kurocat.input.policy" \
    /usr/share/polkit-1/actions/org.kurocat.input.policy

systemd-sysusers /usr/lib/sysusers.d/kurocat-input.conf
systemctl daemon-reload
busctl call org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus ReloadConfig >/dev/null 2>&1 || true

echo "KuroCat input helper installed. Launch KuroCat in a Wayland session and approve its Polkit prompt."
