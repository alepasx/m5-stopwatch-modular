# Contributing

Keep stable module IDs and protocol compatibility. Add pages using `docs/MODULES.md`; keep background services independent of navigation. Avoid blocking the main loop, duplicate hardware initialization and automatic retries of commands with uncertain effects.

Before a patch:

```sh
python3 -m pip install -r firmware/requirements-dev.txt
python3 tools/verify.py --firmware
cd android
./gradlew testDebugUnitTest lintDebug assembleDebug
```

Use synthetic data and leave `.env`, photos, exports, credentials, signing files and flash dumps out of commits and issue reports. Run `python3 tools/check_privacy.py` after staging. Preserve upstream notices and report test results accurately: host/emulated checks are separate from physical hardware and real Home Assistant/Spotify checks.

Include the problem, resulting behavior and relevant validation in a pull request. Never describe a function as hardware validated solely because it builds.
