#!/usr/bin/env bash
# Install or update the latest released server. Run as root on the Linux host.
# Optional argument: comma-separated browser origins. Omit to keep the current list.
set -euo pipefail

fail() { echo "greg2: $*" >&2; exit 1; }
[[ $EUID == 0 ]] || fail "Run as root."
[[ $(uname -s) == Linux ]] || fail "Linux required."
case $(uname -m) in
    x86_64) arch=amd64 ;;
    aarch64|arm64) arch=arm64 ;;
    *) fail "Unsupported CPU: $(uname -m)" ;;
esac
for cmd in curl jq sha256sum systemctl; do
    command -v "$cmd" >/dev/null || fail "Missing $cmd"
done

binary=/usr/local/bin/greg2-server
unit=/etc/systemd/system/greg2.service
config=/etc/greg2-origins
origins=${1-https://theking90000.github.io}
origin='https?://([a-zA-Z0-9.-]+|\[[0-9a-fA-F:]+\])(:[0-9]+)?'
[[ $# -le 1 && $origins =~ ^$origin(,$origin)*$ ]] ||
    fail "Usage: $0 [https://site.example,https://other.example]"

# Pin the download and its expected digest to the same release, even during an update.
asset=greg2-server-linux-$arch
release=$(curl -fsS --retry 3 https://api.github.com/repos/theking90000/Gregoire2Tours/releases/latest)
tag=$(jq -er '.tag_name' <<<"$release")
info=$(jq -ec --arg asset "$asset" '.assets[] | select(.name == $asset)' <<<"$release") ||
    fail "$asset is not available in $tag yet."
digest=$(jq -er '.digest' <<<"$info")
[[ $digest =~ ^sha256:[0-9a-f]{64}$ ]] || fail "Missing SHA-256 for $asset"
expected=${digest#sha256:}
echo "greg2: $tag ($arch)"

# Stage on the same filesystem so an incomplete download never replaces the server.
mkdir -p /usr/local/bin
tmp=$(mktemp -d /usr/local/bin/.greg2.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
changed=false
if [[ ! -x $binary ]] || [[ $(sha256sum "$binary") != "$expected  $binary" ]]; then
    url=$(jq -er '.browser_download_url' <<<"$info")
    curl -fsSL --proto '=https' --retry 3 -o "$tmp/server" "$url"
    echo "$expected  $tmp/server" | sha256sum --check --status || fail "SHA-256 mismatch"
    chmod 0755 "$tmp/server"
    mv -fT "$tmp/server" "$binary"
    changed=true
fi

if [[ $# == 1 || ! -e $config ]]; then
    printf 'GREG2_ORIGINS=%s\n' "$origins" > "$tmp/origins"
    if ! cmp -s "$tmp/origins" "$config"; then
        install -m 0644 "$tmp/origins" "$config"
        changed=true
    fi
fi

cat > "$tmp/greg2.service" <<'UNIT'
[Unit]
Description=Grégoire2Tours server
After=network.target

[Service]
Type=exec
DynamicUser=yes
StateDirectory=greg2
StateDirectoryMode=0700
UMask=0077
EnvironmentFile=/etc/greg2-origins
ExecStart=/usr/local/bin/greg2-server -listen 127.0.0.1:8080 -db /var/lib/greg2/game.db -origins ${GREG2_ORIGINS}
Restart=on-failure
RestartSec=5
NoNewPrivileges=yes
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes

[Install]
WantedBy=multi-user.target
UNIT
if ! cmp -s "$tmp/greg2.service" "$unit"; then
    install -m 0644 "$tmp/greg2.service" "$unit"
    systemctl daemon-reload
    changed=true
fi

systemctl is-enabled --quiet greg2.service || systemctl enable greg2.service
if ! systemctl is-active --quiet greg2.service; then
    systemctl start greg2.service
elif [[ $changed == true ]]; then
    systemctl restart greg2.service
else
    echo "greg2: already up to date"
fi
systemctl is-active greg2.service
