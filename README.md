# pfSense-unifi-chroot

[![build](https://github.com/psych0d0g/pfSense-unifi-chroot/actions/workflows/build.yml/badge.svg)](https://github.com/psych0d0g/pfSense-unifi-chroot/actions/workflows/build.yml)

Run the UniFi Network controller on pfSense CE without installing a single FreeBSD package into pfSense itself.

UniFi, Java and MongoDB live in their own FreeBSD userland (a chroot) on a separate ZFS dataset, `<pool>/unifi`. The pfSense package only contains the glue: a shell script, a service and a page in the WebGUI.

## Why

The usual way is to install UniFi, OpenJDK and MongoDB from the FreeBSD repositories straight into pfSense and to lock the packages so that pfSense does not remove them again. That mixes two package sets, replaces libraries pfSense depends on, and gets in the way of every pfSense upgrade.

With this package:

- pfSense keeps only its own packages, and upgrades run like on a stock installation.
- The dataset is outside the boot environments. Neither a pfSense upgrade nor a rollback touches the controller or its database.
- FreeBSD 14 binaries run on newer pfSense kernels through the kernel's `COMPAT_FREEBSD14` option.
- IP address and ports stay the same, so access points keep finding their controller.

## Features

- **WebGUI page** under *Services > UniFi*: status, version, start, stop, restart, update, and download of the controller's automatic backups
- **Supervision:** UniFi is started again when it exits, for example after restoring a backup
- **Safe updates:** a ZFS snapshot before every UniFi update, the last three are kept
- **Updates itself:** new versions of this package are installed from the same page, from a signed repository
- **Uninstalling keeps your data:** it only stops the controller

## Requirements

- pfSense CE on amd64, installed on ZFS
- About 2 GB of disk space plus your database, and roughly 1 GB of free RAM

## Installation

Download the package and its checksum from the [latest release](https://github.com/psych0d0g/pfSense-unifi-chroot/releases/latest), then on pfSense as root:

```sh
fetch https://github.com/psych0d0g/pfSense-unifi-chroot/releases/download/v0.3.0/unifi-chroot-0.3.0.pkg
sha256 -q unifi-chroot-0.3.0.pkg      # compare with the .sha256 file of the release
pkg add unifi-chroot-0.3.0.pkg
```

To build it yourself, run `./build.sh` on pfSense or any FreeBSD machine. The releases are built by [GitHub Actions](.github/workflows/build.yml).

Then open *Services > UniFi* and click **Set up**, or run `unifi-chroot setup`. This downloads the FreeBSD 14.5 base system, checks its SHA-256 checksum, and installs the `unifi9` package from the FreeBSD repository. Click **Start** afterwards. The controller is available at `https://<pfSense>:8443`.

### Moving from UniFi installed directly on pfSense

1. Download a backup in the old controller.
2. Set up the chroot while the old controller is still running.
3. Stop the old controller and remove it from autostart. Both use the same ports, so only one can run.
4. Start the new one and choose **Restore from backup** in the setup wizard. Do not copy the old database, the MongoDB versions may differ.

## Updating this package

Click **Check for package updates** on *Services > UniFi*, then **Update this package**, or run `unifi-chroot self-update`. The controller restarts and is unavailable for about a minute, Wi-Fi keeps working. Versions before 0.3.0 do not have this yet: download the new package and run `pkg add -f` once.

The updates come from a [signed package repository](https://psych0d0g.github.io/pfSense-unifi-chroot/) on GitHub Pages. `pkg` refuses it if the signature does not match the public key in the installed package.

The package does not show up in pfSense's own Package Manager. That page only lists packages from the Netgate repository. The repository is also not registered system-wide, so pfSense never contacts it and a problem there cannot affect pfSense updates.

## Command line

```
unifi-chroot setup|start|stop|restart|status|version|update|self-check|self-update|shell|umount
```

To go back to the state before an update:

```sh
unifi-chroot stop
zfs list -t snapshot <pool>/unifi
zfs rollback <pool>/unifi@before-update-<date>
unifi-chroot start
```

The rollback discards everything that changed after the snapshot, including the UniFi database. If newer snapshots exist, `zfs rollback` needs `-r` and deletes them.

## Good to know

- **The package name has no `pfSense-pkg-` prefix on purpose.** `pfSense-upgrade` removes packages with that prefix when they are not in the Netgate repository.
- **Restoring a pfSense `config.xml`** can drop the package registration. Install the package again afterwards, the controller data is not affected.
- **WAN address changes:** pfSense restarts all package services when a WAN address changes, including UniFi. Wi-Fi keeps working while the controller restarts.
- **Do not run `service unifi stop` inside the chroot.** `pwait -r` from FreeBSD 14.5 never returns on the kernel of pfSense 2.8.1. `unifi-chroot stop` avoids it.
- **The log repeats an error about `127.0.0.1:9080`** ("ULP manifest"). UniFi looks for UniFi OS there. It is harmless.

## Status

Used on one production firewall so far. Tested there:

| | pfSense CE 2.8.1 | pfSense CE 2.9.2 |
|---|---|---|
| Install, uninstall, start, stop | yes | yes |
| Update from the WebGUI page | yes | not repeated |
| Start after a reboot | yes | yes |
| Restart after the process exits | yes | yes |
| Update of this package | | yes |
| Survives the upgrade from 2.8.1 to 2.9.2 | | yes |

Not tested: the **Set up** button on a fresh system, pfSense Plus, UFS installations (not supported) and the `unifi10` package.

## License

[Apache License 2.0](LICENSE). UniFi Network itself is not part of this repository. It is installed from the FreeBSD package repository and is subject to Ubiquiti's license terms.

This project is not affiliated with Ubiquiti or Netgate.
