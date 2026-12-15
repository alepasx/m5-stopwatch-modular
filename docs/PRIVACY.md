# Private configuration

- `.env` and `.env.*` are ignored, with only `.env.example` explicitly allowed. Templates contain synthetic values. Optional local GitHub credentials stay in mode-0600 `.env`; `tools/publish.py` passes the token in the process environment and never embeds it in a remote URL or Git config.
- Private photos, recordings, exports, backups, logs, signing keys and SDK machine paths stay outside Git. Set paths in `.env`; do not encode binary files into it.
- Android stores personal content in its private directory. Home Assistant credentials and local badge presets are encrypted with AES-GCM using a key generated in Android Keystore. Android cloud backup is disabled.
- Public APKs/firmware, screenshots, CI fixtures and documentation contain no personal configuration. CI uses synthetic examples. Development `.env` is not embedded in builds.
- An explicit preferences export contains editable badge name, text and portfolio URL. It is a private user export even though it excludes credentials and network/account identifiers. Store and share it accordingly. Photo originals and notes are separate.
- Flash backups can contain credentials. The backup helper keeps them outside the repository, in a directory restricted to the current user.
- `python3 tools/check_privacy.py` rejects tracked private paths and high-confidence token/private-key patterns. Review staged files, history and release artifacts too: `.gitignore` does not remove previously tracked data and pattern checks cannot identify every personal value.
- If a credential was committed, remove it from tracked content/history as appropriate and rotate it. Keeping the repository private does not replace this step.

BLE uses bonded authenticated encryption. Local HTTPS file transfers validate the exact device certificate negotiated over that link and use temporary tickets. The Home Assistant bridge uses platform certificate validation and does not follow redirects with credentials.

The inherited firmware does not provide flash-extraction protection. Android native speech recognition uses Vosk locally after a user imports a model; this does not add a cloud transcription service.
