#!/bin/sh
# Builds unifi-chroot-<version>.pkg. Needs pkg(8), runs on FreeBSD or pfSense.
set -e
VERSION=${1:-0.2.0}
cd "$(dirname "$0")"
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
mkdir "$W/meta"; cp -R files "$W/stage"
sed "s/@VERSION@/$VERSION/" files/usr/local/share/pfSense-pkg-unifi-chroot/info.xml \
    > "$W/stage/usr/local/share/pfSense-pkg-unifi-chroot/info.xml"
chmod 755 "$W/stage/usr/local/sbin/unifi-chroot"
(cd "$W/stage" && find . -type f | sed 's/^\.//' | sort) > "$W/files"
{ echo "@owner root"; echo "@group wheel"; cat "$W/files"; } > "$W/plist"
# Deliberately without the "pfSense-pkg-" prefix: pfSense-upgrade removes such
# packages when they are not in the Netgate repository.
cat > "$W/meta/+MANIFEST" <<M
name: unifi-chroot
version: "$VERSION"
origin: net-mgmt/unifi-chroot
comment: "UniFi Network in a FreeBSD chroot for pfSense"
licenses: ["APACHE20"]
licenselogic: single
desc: "Runs UniFi Network in its own FreeBSD userland on a separate ZFS dataset."
maintainer: "psych0d0g@users.noreply.github.com"
www: "https://github.com/psych0d0g/pfSense-unifi-chroot"
abi: "FreeBSD:*"
arch: "freebsd:*"
prefix: /
scripts: {
  post-install: "/usr/local/bin/php -f /etc/rc.packages unifi-chroot POST-INSTALL",
  pre-deinstall: "/usr/local/bin/php -f /etc/rc.packages unifi-chroot DEINSTALL",
  post-deinstall: "/usr/local/bin/php -f /etc/rc.packages unifi-chroot POST-DEINSTALL"
}
M
mkdir -p dist
pkg create -m "$W/meta" -p "$W/plist" -r "$W/stage" -o dist
ls -l dist
