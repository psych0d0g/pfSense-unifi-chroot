<?php
/* unifi_chroot.inc -- pfSense integration for /usr/local/sbin/unifi-chroot */

require_once('service-utils.inc');
require_once('util.inc');

define('UNIFI_CHROOT_CMD', '/usr/local/sbin/unifi-chroot');
define('UNIFI_CHROOT_ROOT', '/unifi');
define('UNIFI_CHROOT_LOG', '/var/log/unifi-chroot.log');
define('UNIFI_CHROOT_AVAILABLE', '/var/db/unifi-chroot.available');
define('UNIFI_CHROOT_BACKUPS', UNIFI_CHROOT_ROOT . '/usr/local/share/java/unifi/data/backup/autobackup');

function unifi_chroot_installed() {
	return is_dir(UNIFI_CHROOT_ROOT . '/usr/local/share/java/unifi');
}

function unifi_chroot_running() {
	return unifi_chroot_installed() &&
	    (mwexec(UNIFI_CHROOT_CMD . ' status >/dev/null 2>&1', true) == 0);
}

function unifi_chroot_version() {
	return unifi_chroot_installed() ?
	    trim((string)shell_exec(UNIFI_CHROOT_CMD . ' version 2>/dev/null')) : '';
}

function unifi_chroot_package_version() {
	return trim((string)shell_exec('/usr/local/sbin/pkg-static query %v unifi-chroot 2>/dev/null'));
}

/* Newer version of this package found by the last check, or '' */
function unifi_chroot_available() {
	$latest = is_file(UNIFI_CHROOT_AVAILABLE) ? trim((string)file_get_contents(UNIFI_CHROOT_AVAILABLE)) : '';
	return preg_match('/^[0-9A-Za-z.,_]+$/D', $latest) && ($latest !== unifi_chroot_package_version()) ? $latest : '';
}

/* Run long actions in the background. The script itself locks against parallel runs. */
function unifi_chroot_background($action) {
	if (!in_array($action, ['setup', 'start', 'stop', 'restart', 'update', 'self-check', 'self-update'], true)) {
		return;
	}
	/* mwexec_bg appends "> /dev/null", hence the extra shell for the log */
	mwexec_bg('/bin/sh -c ' . escapeshellarg(UNIFI_CHROOT_CMD . " {$action} > " . UNIFI_CHROOT_LOG . ' 2>&1'));
}

/* Only real .unf files directly in the backup directory, no symlinks to elsewhere */
function unifi_chroot_backup_path($name) {
	if (!preg_match('/^[A-Za-z0-9._-]+\.unf$/D', $name)) {
		return false;
	}
	$path = UNIFI_CHROOT_BACKUPS . '/' . $name;
	return (is_file($path) && !is_link($path) && (realpath($path) === $path)) ? $path : false;
}

function unifi_chroot_backups() {
	$files = array_filter(array_map('basename', glob(UNIFI_CHROOT_BACKUPS . '/*.unf') ?: []),
	    'unifi_chroot_backup_path');
	rsort($files);
	return $files;
}

function unifi_chroot_resync() {
	write_rcfile([
		'file' => 'unifi_chroot.sh',
		'start' => '[ -x ' . UNIFI_CHROOT_ROOT . '/bin/sh ] && ' . UNIFI_CHROOT_CMD . ' start',
		'stop' => UNIFI_CHROOT_CMD . ' stop'
	]);
}

/* Start right after installing or updating the package if the userland exists */
function unifi_chroot_install() {
	if (unifi_chroot_installed()) {
		unifi_chroot_background('start');
	}
}

/* Only stops UniFi. The dataset with the controller and its database always stays. */
function unifi_chroot_deinstall() {
	if (unifi_chroot_running()) {
		mwexec(UNIFI_CHROOT_CMD . ' stop');
	}
	mwexec(UNIFI_CHROOT_CMD . ' umount');
}
