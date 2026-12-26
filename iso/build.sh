#!/usr/bin/env bash
# Build the Lemony OS ISO (run as root on Arch; GitHub Actions does this for you).
# Base: Arch's maintained "releng" archiso profile (UEFI + BIOS boot).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK=/var/tmp/lemony
P="$WORK/profile"
rm -rf "$WORK"; mkdir -p "$WORK" "$ROOT/out"
cp -r /usr/share/archiso/configs/releng "$P"

# Kernel: linux -> linux-lts
sed -i -e 's/^linux$/linux-lts/' -e '/^broadcom-wl$/d' "$P/packages.x86_64"
for d in efiboot syslinux grub airootfs/etc/mkinitcpio.d; do
  [[ -d "$P/$d" ]] || continue
  find "$P/$d" -type f -exec sed -i -E \
    's/(vmlinuz-linux|initramfs-linux)\b($|[^-]|-lts)/\1-lts\2/g; s/-lts-lts/-lts/g' {} +
done
preset="$P/airootfs/etc/mkinitcpio.d/linux.preset"
[[ -f $preset ]] && mv "$preset" "${preset%linux.preset}linux-lts.preset"

# Keyboard: put USB HID and PS/2 drivers in early boot
conf="$P/airootfs/etc/mkinitcpio.conf.d/archiso.conf"
grep -qE '^HOOKS=.*\bkeyboard\b' "$conf" || sed -i -E '/^HOOKS=/s/\budev\b/udev keyboard keymap/' "$conf"
grep -E '^HOOKS=.*\bkeyboard\b' "$conf"

# Packages
cat "$ROOT/packages/lemony.txt" >> "$P/packages.x86_64"
sed -i 's/\r$//; /^\s*#/d; /^\s*$/d' "$P/packages.x86_64"
sort -u -o "$P/packages.x86_64" "$P/packages.x86_64"

# No root autologin, no SSH server
rm -f "$P/airootfs/etc/systemd/system/getty@tty1.service.d/autologin.conf"
rm -f "$P/airootfs/etc/systemd/system/multi-user.target.wants/sshd.service"

# Lemony root filesystem
cp -r "$ROOT/overlay/." "$P/airootfs/"
mkdir -p "$P/airootfs/etc/systemd/system/multi-user.target.wants"
ln -sf /etc/systemd/system/lemony-setup.service \
  "$P/airootfs/etc/systemd/system/multi-user.target.wants/lemony-setup.service"

# Lemony desktop (our own code)
mkdir -p "$P/airootfs/usr/local/bin"
gcc -O2 -Wall "$ROOT/desktop/lemonydesk.c" -o "$P/airootfs/usr/local/bin/lemonydesk" $(pkg-config --cflags --libs x11 xft)

sed -i -e 's/^iso_name=.*/iso_name="lemonyos"/' \
       -e 's/^iso_publisher=.*/iso_publisher="Lemony OS"/' \
       -e 's/^iso_application=.*/iso_application="Lemony OS Live"/' "$P/profiledef.sh"
cat >> "$P/profiledef.sh" <<'END'
file_permissions+=(
  ["/usr/local/bin/lemony"]="0:0:755"
  ["/usr/local/bin/lemony-setup"]="0:0:755"
  ["/usr/local/bin/lemonydesk"]="0:0:755"
  ["/etc/sudoers.d/wheel"]="0:0:440"
)
END
mkarchiso -v -w "$WORK/work" -o "$ROOT/out" "$P"
