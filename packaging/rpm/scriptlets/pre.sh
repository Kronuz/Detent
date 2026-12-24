# The detent system account the units run as.
getent group detent >/dev/null || groupadd -r detent
getent passwd detent >/dev/null ||
	useradd -r -g detent -d /var/lib/detent -s /sbin/nologin -c "Detent service account" detent
exit 0
