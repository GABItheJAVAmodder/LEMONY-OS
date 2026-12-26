if [[ $- == *i* ]]; then
  [ "$TERM" = linux ] && { printf '\e]P0000000\e]P82b2f2b\e]P239d353\e]PAaaff00'; clear; }
  printf '\e[1;92m'
  cat <<'END'
 _     _____ __  __  ___  _   ___   __
| |   | ____|  \/  |/ _ \| \ | \ \ / /
| |   |  _| | |\/| | | | |  \| |\ V /
| |___| |___| |  | | |_| | |\  | | |
|_____|_____|_|  |_|\___/|_| \_| |_|   OS
END
  printf '\e[0;32mSTILL HERE.\e[0m\n\n'
  printf '  OS        Lemony OS 0.1 (Arch base)\n  Kernel    %s\n  Arch      %s\n' "$(uname -r)" "$(uname -m)"
  printf '  Memory    %s available\n  Hostname  %s\n\n' "$(free -h | awk '/^Mem:/{print $7}')" "$(cat /etc/hostname)"
fi

# Start the desktop when gabi logs in on the first console
if [[ $- == *i* && $USER == gabi && -z $DISPLAY && $(tty) == /dev/tty1 ]]; then
  startx /usr/local/bin/lemonydesk
fi
