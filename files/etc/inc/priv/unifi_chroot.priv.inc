<?php
global $priv_list;
$priv_list['page-services-unifi-chroot'] = [
	'name' => 'WebCfg - Services: UniFi (chroot)',
	'descr' => 'Allow access to the UniFi chroot page.',
	'warn' => 'standard-warning-root',
	'match' => ['unifi_chroot.php*']
];
