# Security and privacy

Do not post credentials, raw console dumps, usage logs, history files, keys/certificates, local account paths or identifiable screenshots in public issues. Prefer a minimal synthetic reproduction and redacted error/status. Intentional author credits, public project identities, copyright notices and repository ownership must be preserved.

WiiUNX2's custom diagnostics are disabled by default. Opt in with an empty SD file `wiiu/WiiUNX2/debug.enabled`, then restart. Logs append locally at `wiiu/WiiUNX2/debug.log` up to the configured 1 MiB cap; remove the flag and restart to disable. Launch diagnostics use `wiiu/WiiUNX2/launch-log.enable` and `wiiu/WiiUNX2/launch.log`. Existing files in the prior `wiiu/` layout are migrated on startup. Old logs are not automatically deleted. WiiUNX2 does not initialize the upstream UDP or external logging-module fallback. System services, plugins and third-party modules may have their own logging behavior.

## Network and updater privacy

The in-app updater makes no request until the user selects **Check updates**.
It sends HTTPS GET requests to the fixed WiiUNX2 GitHub release endpoint and
GitHub release-asset hosts; installing requires a separate confirmation. It
does not send credentials, cookies, title lists, homebrew names or paths,
recent history, diagnostic logs, account information, device identifiers or
settings. There is no telemetry, crash reporting, analytics or upload feature
in WiiUNX2.

GitHub necessarily receives standard web-request metadata, including the
console's network IP address, request time, requested URL and the updater
User-Agent, which contains the WiiUNX2 version. The updater uses no GitHub
authentication token, verifies TLS peer and hostname, restricts destinations
to GitHub hosts, validates release metadata, size, RPX format and SHA-256
checksums, and stages a verified backup before replacing the RPX. GitHub
releases are not independently signed, so TLS and hashes do not prove
publisher identity against a compromised GitHub account or release.

Recent sorting saves per-slot title IDs and launch dates on SD in `wiiu/WiiUNX2/recent-SLOT.txt`, with `.tmp`/`.bak` files during replacement/recovery. This is private usage data even without account names. Installed-title names are also cached locally in `wiiu/WiiUNX2/names.cache` (title ID, version, path, and name; no icons). The launcher still enumerates installed titles each startup; this file only avoids rereading unchanged display names. The launch-presentation choice is stored locally in `wiiu/WiiUNX2/launch-presentation.txt` and is not included in updater requests. An additional process-memory map is discarded when the process exits. There is no project cloud upload. Native play records are read, not edited. The project does not modify console system files.

An earlier experimental homebrew discovery cache was removed after console testing showed that adding an app did not reliably change directory stamps; a stale local path list could hide newly added software. Older builds that use this cache must have `wiiu/WiiUNX2/homebrew-path-cache.enable` removed to force a full scan. Current builds always rescan the SD app directory.

Before publication, run the source and history checks in HOST-VALIDATION.md. Review assets, commit messages/identities, configuration, releases and archives manually too. Automated patterns cannot detect every secret, image metadata issue or licensing concern. Keep personal test fixtures outside tracked trees.

If a real leak is found, first revoke affected credentials where applicable. Identify affected commits, branches, tags and release artifacts privately; remove the data with a verified history rewrite and coordinated force-with-lease push, then re-audit. Existing clones, server caches and forks may require additional cleanup; rewriting Git does not erase every copy. Keep a private incident record without reproducing secret values. Preserve legitimate attribution.

This project does not currently offer a dedicated private vulnerability-report inbox. Do not open a public issue containing sensitive details; contact a repository maintainer through an available private channel first. No hardware safety, legal clearance or immunity from third-party claims is guaranteed.
