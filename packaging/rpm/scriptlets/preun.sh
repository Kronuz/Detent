# Removal (not an upgrade) stops and disables the units.
if [ "$1" -eq 0 ] && command -v systemctl >/dev/null 2>&1; then
	systemctl --no-reload disable --now detent-agent.service detent-authority.service detent-relay.service \
		>/dev/null 2>&1 || :
fi
exit 0
