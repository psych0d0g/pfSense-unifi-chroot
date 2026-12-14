<?php
##|+PRIV
##|*IDENT=page-services-unifi-chroot
##|*NAME=Services: UniFi (chroot)
##|*DESCR=Allow access to the UniFi chroot page.
##|*WARN=standard-warning-root
##|*MATCH=unifi_chroot.php*
##|-PRIV

require_once('guiconfig.inc');
require_once('/usr/local/pkg/unifi_chroot.inc');

$input_errors = [];
if (isset($_POST['download'])) {
	$path = unifi_chroot_backup_path((string)$_POST['download']);
	if ($path) {
		send_user_download('file', $path);
		exit;
	}
	$input_errors[] = 'Backup not found.';
} elseif (isset($_POST['action'])) {
	unifi_chroot_background((string)$_POST['action']);
	header('Location: /unifi_chroot.php');
	exit;
}

$installed = unifi_chroot_installed();
$available = unifi_chroot_available();
$running = unifi_chroot_running();
$pgtitle = ['Services', 'UniFi'];
include('head.inc');

if ($input_errors) {
	print_input_errors($input_errors);
}
$log = is_file(UNIFI_CHROOT_LOG) ? implode("\n", array_slice(file(UNIFI_CHROOT_LOG, FILE_IGNORE_NEW_LINES), -40)) : '';
?>
<form method="post" action="/unifi_chroot.php">
<div class="panel panel-default">
	<div class="panel-heading"><h2 class="panel-title">UniFi Network</h2></div>
	<div class="panel-body">
		<table class="table">
			<tr><th>Status</th><td><?=$installed ? ($running ? 'running' : 'stopped') : 'not set up'?></td></tr>
			<tr><th>Version</th><td><?=htmlspecialchars(unifi_chroot_version())?></td></tr>
			<tr><th>This package</th><td>unifi-chroot <?=htmlspecialchars(unifi_chroot_package_version())?>
<?php if ($available): ?>
				<span class="text-warning">(<?=htmlspecialchars($available)?> is available)</span>
<?php endif; ?>
			</td></tr>
		</table>
	</div>
</div>
<?php if (!$installed): ?>
<button class="btn btn-primary" name="action" value="setup">Set up</button>
<?php else: ?>
<button class="btn btn-success" name="action" value="start">Start</button>
<button class="btn btn-warning" name="action" value="stop">Stop</button>
<button class="btn btn-warning" name="action" value="restart">Restart</button>
<button class="btn btn-info" name="action" value="update">Update UniFi</button>
<?php endif; ?>
<?php if ($available): ?>
<button class="btn btn-primary" name="action" value="self-update" title="Restarts the controller">Update this package to <?=htmlspecialchars($available)?></button>
<?php else: ?>
<button class="btn btn-default" name="action" value="self-check">Check for package updates</button>
<?php endif; ?>
<?php if ($backups = unifi_chroot_backups()): ?>
<div class="panel panel-default">
	<div class="panel-heading"><h2 class="panel-title">Autobackups</h2></div>
	<div class="panel-body">
<?php foreach ($backups as $b): ?>
		<button class="btn btn-xs btn-default" name="download" value="<?=htmlspecialchars($b)?>"><?=htmlspecialchars($b)?></button>
<?php endforeach; ?>
	</div>
</div>
<?php endif; ?>
<?php if ($log !== ''): ?>
<pre><?=htmlspecialchars($log)?></pre>
<?php endif; ?>
</form>
<?php include('foot.inc');
