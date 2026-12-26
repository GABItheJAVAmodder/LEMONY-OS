# Lemony OS milestone 1
| Part | Where |
|---|---|
| ISO building | iso/build.sh, .github/workflows/build.yml |
| Boot configuration | archiso releng (UEFI + BIOS), switched to linux-lts |
| Kernel configuration | stock Arch linux-lts |
| Root filesystem | overlay/ |
| Package list | packages/lemony.txt |
| Terminal configuration | overlay/etc/lemony, overlay/etc/profile.d |
| Lemony utilities | overlay/usr/local/bin |
| Testing | tests/run-iso.bat, docs/TESTING.md |

Keyboards: USB HID and PS/2 drivers come with linux-lts; the keyboard hook loads them early.
Accounts: gabi (sudo) and root, password "lemony" (test only). Changes are lost on reboot.
