# Bridge firmware changes

Read before changing the bridge firmware.

- **Plan:** the firmware follows the approved plan in the roadmap, one step at a time. Ask the owner before removing any upstream feature.
- **Version:** add a row on top of the [resource table](../../firmware/bridge/README.md#build) for every new version and release.
- **Web pages:** after any change to the status, settings or monitor page, run `python tools/status_screenshot.py <bridge address>` against the bridge running that firmware and commit the new `docs/images/status-start.png`, `status-page.png`, `settings-page.png` and `monitor-page.png` with the change.
