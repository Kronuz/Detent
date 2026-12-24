# A first install applies the distribution's presets; no unit starts before it is configured.
if command -v systemctl >/dev/null 2>&1; then
	systemctl daemon-reload >/dev/null 2>&1 || :
	if [ "$1" -eq 1 ]; then
		systemctl preset detent-agent.service detent-authority.service detent-relay.service >/dev/null 2>&1 || :
	fi
fi
exit 0
