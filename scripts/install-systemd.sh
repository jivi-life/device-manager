#!/usr/bin/env bash
# Install or remove the device-manager systemd unit.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

SERVICE_NAME="device-manager.service"
UNIT_TEMPLATE="$ROOT_DIR/systemd/device-manager.service.in"
SYSTEMD_DIR="/etc/systemd/system"
INSTALLED_UNIT="$SYSTEMD_DIR/$SERVICE_NAME"

need_root() {
  if [[ "${EUID:-$(id -u)}" -ne 0 ]]; then
    echo "Run with sudo: sudo $0 ${1:-install}"
    exit 1
  fi
}

service_user() {
  if [[ -n "${SERVICE_USER:-}" ]]; then
    echo "$SERVICE_USER"
  elif [[ -n "${SUDO_USER:-}" && "$SUDO_USER" != "root" ]]; then
    echo "$SUDO_USER"
  else
    echo "root"
  fi
}

render_unit() {
  local user
  user="$(service_user)"
  sed \
    -e "s|@ROOT_DIR@|$ROOT_DIR|g" \
    -e "s|@SERVICE_USER@|$user|g" \
    "$UNIT_TEMPLATE"
}

install_unit() {
  if [[ ! -f "$UNIT_TEMPLATE" ]]; then
    echo "Unit template not found: $UNIT_TEMPLATE"
    exit 1
  fi

  if [[ ! -x "$ROOT_DIR/scripts/run.sh" ]]; then
    echo "run.sh not found or not executable: $ROOT_DIR/scripts/run.sh"
    exit 1
  fi

  if [[ ! -f "$ROOT_DIR/build/devicemanager" ]]; then
    echo "Binary not found. Build first: $ROOT_DIR/scripts/build.sh"
    exit 1
  fi

  echo "Installing $SERVICE_NAME (root=$ROOT_DIR, user=$(service_user))..."
  render_unit > "$INSTALLED_UNIT"
  chmod 644 "$INSTALLED_UNIT"

  systemctl daemon-reload
  systemctl enable "$SERVICE_NAME"
  systemctl restart "$SERVICE_NAME"

  echo "Installed and started $SERVICE_NAME"
  systemctl status "$SERVICE_NAME" --no-pager || true
}

uninstall_unit() {
  if systemctl is-active --quiet "$SERVICE_NAME" 2>/dev/null; then
    systemctl stop "$SERVICE_NAME"
  fi
  systemctl disable "$SERVICE_NAME" 2>/dev/null || true
  rm -f "$INSTALLED_UNIT"
  systemctl daemon-reload
  echo "Removed $SERVICE_NAME"
}

usage() {
  cat <<EOF
Usage: sudo $0 [install|uninstall]

  install    Install unit to $SYSTEMD_DIR and enable/start the service (default)
  uninstall  Stop, disable, and remove the unit file

Environment:
  SERVICE_USER   Run the service as this user (default: sudo caller or root)
EOF
}

case "${1:-install}" in
  install)
    need_root install
    install_unit
    ;;
  uninstall)
    need_root uninstall
    uninstall_unit
    ;;
  -h|--help|help)
    usage
    ;;
  *)
    echo "Unknown command: $1"
    usage
    exit 1
    ;;
esac
