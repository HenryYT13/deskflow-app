# Physical iPhone validation checklist

This checklist separates CI/build evidence from tests that require a real iPhone. Record the iPhone model, iOS version, build commit, signing method, and date for every run.

## Build and installation

- [ ] Download `DeskFlow-iOS.ipa` from the GitHub Actions artifact.
- [ ] Confirm the IPA came from the `iphoneos` unsigned ARM64 job, not the simulator job.
- [ ] Install through Sideloadly with a personal Apple ID.
- [ ] Trust the developer profile in iOS Settings if prompted.
- [ ] Launch and relaunch the app.
- [ ] Confirm the app survives backgrounding and a normal force-close/reopen.

## Backend and pairing

- [ ] Confirm the phone has internet access.
- [ ] Pair with a valid production DeskFlow pairing code.
- [ ] Confirm the pairing request uses platform `ios`.
- [ ] Confirm the paired device appears in the DeskFlow device list.
- [ ] Kill and reopen the app; confirm the Keychain token restores the paired state.
- [ ] Unpair; confirm the local paired state is cleared.
- [ ] Use an invalid or expired pairing code; confirm a readable error appears.

## Focus

- [ ] Refresh Focus status while inactive.
- [ ] Start a 25-minute Focus session.
- [ ] Confirm the active state and remaining time are shown.
- [ ] Request a math challenge.
- [ ] Submit an incorrect answer; confirm the app remains locked and presents the server response/new challenge.
- [ ] Submit the correct answer; confirm the app reports unlock.
- [ ] Confirm no local UI action bypasses `/api/focus/challenge` and `/api/focus/verify`.

## Notes and Countdowns

- [ ] Load notes when the server has multiple notes.
- [ ] Create a note and confirm the server response updates the list.
- [ ] Delete a note and confirm the server response updates the list.
- [ ] Delete the final note and confirm the list becomes empty.
- [ ] Load countdowns when the server has multiple countdowns.
- [ ] Create and delete a countdown.
- [ ] Delete the final countdown and confirm the list becomes empty.
- [ ] Disable network access during a refresh; confirm existing local state is not silently cleared.

## Security and lifecycle

- [ ] Confirm the app never displays or logs the device token.
- [ ] Return HTTP 401 from a test backend or expired session; confirm the app clears pairing.
- [ ] Return HTTP 403 with `insufficient_scope`; confirm the app shows a read-only/re-pair message.
- [ ] Confirm no unsupported background, notification, Bluetooth, camera, microphone, or local-network permission is requested.

## Evidence to record

- iPhone model and iOS version.
- Sideloadly version and signing Apple ID type (free or paid).
- Git commit and GitHub Actions run URL.
- Screenshots or screen recordings for pairing, Focus challenge, empty Notes, and empty Countdowns.
- Backend response status for any failed case.

Physical-device behavior is not verified by repository CI. Do not mark this checklist complete from a simulator build or Swift package test alone.
