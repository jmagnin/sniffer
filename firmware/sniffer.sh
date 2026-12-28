#!/usr/bin/env bash
# One-stop helper for the YotasaweSniffer firmware: set up ESP-IDF, build, flash, monitor.
# It only wraps the standard ESP-IDF tools (idf.py); there is no second codebase. Everything it does
# can be done by hand with the commands it prints. Written for Linux (Debian/Ubuntu/Fedora/Arch);
# also works on macOS.
#
#   ./sniffer.sh setup            check prerequisites, install ESP-IDF v5.5.7 and the ESP32-C6 toolchain (once)
#   ./sniffer.sh build            build firmware/esp32c6-bringup
#   ./sniffer.sh flash [PORT]     flash the board (auto-detects the USB port)
#   ./sniffer.sh monitor [PORT]   show the board's serial log (Ctrl-] to quit)
#   ./sniffer.sh run [PORT]       build, flash and monitor
#   ./sniffer.sh clean            delete the build directory
#   ./sniffer.sh doctor           check the environment and the USB port, change nothing
#
# Environment: IDF_PATH (default $HOME/esp/esp-idf), IDF_TOOLS_PATH (default $HOME/.espressif),
# IDF_VERSION (default v5.5.7), SNIFFER_PORT (serial port override).
set -euo pipefail
shopt -s inherit_errexit 2>/dev/null || true  # errors inside $(...) must stop the script

IDF_VERSION="${IDF_VERSION:-v5.5.7}"
IDF_PATH="${IDF_PATH:-$HOME/esp/esp-idf}"
export IDF_TOOLS_PATH="${IDF_TOOLS_PATH:-$HOME/.espressif}"
case "$IDF_PATH" in /*) ;; *) IDF_PATH="$PWD/$IDF_PATH" ;; esac           # install.sh runs from another directory:
case "$IDF_TOOLS_PATH" in /*) ;; *) IDF_TOOLS_PATH="$PWD/$IDF_TOOLS_PATH" ;; esac  # keep both paths absolute
export IDF_TOOLS_PATH
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT="$HERE/esp32c6-bringup"
TARGET=esp32c6

say() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31merror:\033[0m %s\n' "$*" >&2; exit 1; }

missing_tools() {
  local m=()
  for t in git python3 cmake ninja; do command -v "$t" >/dev/null 2>&1 || m+=("$t"); done
  python3 -c 'import sys; sys.exit(sys.version_info < (3, 9))' >/dev/null 2>&1 || m+=("python3>=3.9")
  python3 -c 'import venv, ensurepip' >/dev/null 2>&1 || m+=("python3-venv")
  printf '%s ' "${m[@]:-}"
}

install_hint() {
  if [ -r /etc/os-release ]; then . /etc/os-release; fi
  case "${ID:-}${ID_LIKE:-}" in
    *debian*|*ubuntu*) echo "sudo apt install git wget flex bison gperf python3 python3-pip python3-venv cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0" ;;
    *fedora*|*rhel*)   echo "sudo dnf install git wget flex bison gperf python3 python3-pip cmake ninja-build ccache libffi-devel openssl-devel dfu-util libusb1" ;;
    *arch*)            echo "sudo pacman -S --needed git wget flex bison gperf python cmake ninja ccache dfu-util libusb" ;;
    *)                 echo "brew install cmake ninja git python3   (macOS), or see the ESP-IDF 'Get Started' guide for your system" ;;
  esac
}

detect_port() {
  if [ -n "${1:-}" ]; then echo "$1"; return; fi
  if [ -n "${SNIFFER_PORT:-}" ]; then echo "$SNIFFER_PORT"; return; fi
  local p found=()
  # The ESP32-C6's built-in USB appears as ttyACM* on Linux and cu.usbmodem* on macOS.
  for p in /dev/ttyACM* /dev/cu.usbmodem* /dev/ttyUSB* /dev/cu.usbserial*; do
    [ -e "$p" ] && found+=("$p")
  done
  [ "${#found[@]}" -gt 0 ] || die "no serial port found. Plug the board in with a data USB-C cable (not charge-only). If it still does not appear, hold BOOT, tap RST, release BOOT."
  [ "${#found[@]}" -eq 1 ] || die "several serial ports found (${found[*]}): pass one, e.g. ./sniffer.sh flash ${found[0]}"
  echo "${found[0]}"
}

check_port_access() {
  local port="$1"
  if [ -e "$port" ] && [ ! -r "$port" -o ! -w "$port" ]; then
    local grp
    grp="$(stat -L -c %G "$port" 2>/dev/null || stat -L -f %Sg "$port")"  # -L: the device behind a /dev/serial/by-id link
    case "$grp" in
      dialout|uucp|tty|plugdev) die "no permission on $port. Add yourself to the '$grp' group, then log out and in again:  sudo usermod -aG $grp \$USER" ;;
      *) die "no permission on $port (group '$grp'). Check the device permissions or udev rules; do not join an unrelated group such as root." ;;
    esac
  fi
}

activate() {
  [ -f "$IDF_PATH/export.sh" ] || die "ESP-IDF not found at $IDF_PATH. Run ./sniffer.sh setup first (or set IDF_PATH)."
  # export.sh prints a lot; keep failures visible.
  # shellcheck disable=SC1091
  . "$IDF_PATH/export.sh" >/dev/null || die "ESP-IDF's export.sh failed. Run ./sniffer.sh setup again."
  # export.sh returns success even when its Python environment is missing, so check that the idf.py
  # now on PATH belongs to the requested checkout and not to some other ESP-IDF.
  local found; found="$(command -v idf.py || true)"
  [ -n "$found" ] && [ "$found" -ef "$IDF_PATH/tools/idf.py" ] || die "activation did not select $IDF_PATH (idf.py is '${found:-missing}'). Run ./sniffer.sh setup."
}

cmd_setup() {
  local m; m="$(missing_tools)"
  if [ -n "${m// /}" ]; then
    say "Missing tools: $m"
    echo "Install them with:  $(install_hint)"
    exit 1
  fi
  if [ ! -e "$IDF_PATH/.git" ]; then
    say "Cloning ESP-IDF $IDF_VERSION into $IDF_PATH (about 1 GB, a few minutes)"
    mkdir -p "$(dirname "$IDF_PATH")"
    git clone -b "$IDF_VERSION" --depth 1 --recursive --shallow-submodules https://github.com/espressif/esp-idf.git "$IDF_PATH"
  else
    say "ESP-IDF already at $IDF_PATH ($(git -C "$IDF_PATH" describe --tags 2>/dev/null || echo unknown version))"
    local have; have="$(git -C "$IDF_PATH" describe --tags 2>/dev/null || true)"
    [ "$have" = "$IDF_VERSION" ] || echo "note: the project is tested with $IDF_VERSION; this is $have"
  fi
  say "Installing the $TARGET toolchain into $IDF_TOOLS_PATH"
  (cd "$IDF_PATH" && ./install.sh "$TARGET")
  say "Setup done. Next: ./sniffer.sh run"
  if [ "$(uname)" = Linux ] && ! id -nG | tr ' ' '\n' | grep -qxE 'dialout|uucp'; then
    echo "note: on Linux you must be in the serial-port group to flash: sudo usermod -aG dialout \$USER (uucp on Arch), then log out and in again."
  fi
}

cmd_build() {
  activate
  say "Building $PROJECT"
  cd "$PROJECT"
  if [ -f sdkconfig ]; then
    grep -q "^CONFIG_IDF_TARGET=\"$TARGET\"" sdkconfig || die "$PROJECT/sdkconfig is not configured for $TARGET. Delete it (rm sdkconfig) or run: idf.py set-target $TARGET"
  else
    idf.py set-target "$TARGET"   # first build only: sdkconfig does not exist yet
  fi
  idf.py build
}

# Port for a flash: an explicit argument or SNIFFER_PORT is trusted; an auto-detected one must be
# confirmed, because the only serial device present may be a different board.
flash_port() {
  local port; port="$(detect_port "${1:-}")" || exit 1
  if [ -z "${1:-}" ] && [ -z "${SNIFFER_PORT:-}" ]; then
    [ -t 0 ] || die "refusing to flash an auto-detected port without a terminal: pass the port explicitly (./sniffer.sh flash $port)"
    local ans
    read -r -p "Flash the board on $port? This overwrites its firmware. [y/N] " ans
    case "$ans" in y|Y|yes|YES) ;; *) die "cancelled" ;; esac
  fi
  echo "$port"
}

cmd_flash() {
  activate
  local port; port="$(flash_port "${1:-}")" || exit 1
  check_port_access "$port"
  say "Flashing $port (this overwrites the board's firmware)"
  cd "$PROJECT"
  idf.py -p "$port" flash
}

cmd_monitor() {
  activate
  local port; port="$(detect_port "${1:-}")"
  check_port_access "$port"
  say "Serial log from $port (Ctrl-] quits)"
  cd "$PROJECT"
  idf.py -p "$port" monitor
}

cmd_doctor() {
  say "Doctor (changes nothing)"
  local m; m="$(missing_tools)"
  [ -z "${m// /}" ] && echo "tools: ok (git python3 cmake ninja)" || echo "tools MISSING: $m   ->  $(install_hint)"
  if [ -f "$IDF_PATH/export.sh" ]; then echo "ESP-IDF: $IDF_PATH ($(git -C "$IDF_PATH" describe --tags 2>/dev/null || echo unknown))"; else echo "ESP-IDF: not found at $IDF_PATH  ->  ./sniffer.sh setup"; fi
  [ -d "$IDF_TOOLS_PATH" ] && echo "toolchain dir: $IDF_TOOLS_PATH" || echo "toolchain dir: $IDF_TOOLS_PATH not present  ->  ./sniffer.sh setup"
  local ports; ports="$(ls /dev/ttyACM* /dev/cu.usbmodem* /dev/ttyUSB* /dev/cu.usbserial* 2>/dev/null || true)"
  if [ -n "$ports" ]; then echo "serial ports: $(echo $ports)"; else echo "serial ports: none (cable plugged in? data cable? try BOOT held + tap RST)"; fi
  local p bad=0
  for p in $ports; do
    if [ -r "$p" ] && [ -w "$p" ]; then echo "access to $p: ok"; else echo "access to $p: DENIED (group '$(stat -L -c %G "$p" 2>/dev/null || stat -L -f %Sg "$p")'; see ./sniffer.sh flash for the fix)"; bad=1; fi
  done
  [ -n "$ports" ] || echo "port access: not checked (no port connected)"
}

case "${1:-help}" in
  setup)   cmd_setup ;;
  build)   cmd_build ;;
  flash)   cmd_flash "${2:-}" ;;
  monitor) cmd_monitor "${2:-}" ;;
  run)     cmd_build; port="$(flash_port "${2:-}")" || exit 1; cmd_flash "$port"; cmd_monitor "$port" ;;
  clean)   rm -rf "$PROJECT/build"; say "build directory removed" ;;
  doctor)  cmd_doctor ;;
  help|-h|--help) sed -n '2,17p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//' ;;
  *)       echo "unknown command: $1" >&2; sed -n '2,17p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//' >&2; exit 2 ;;
esac
