# Install DeskFlow with Sideloadly

The GitHub Actions workflow can produce an **unsigned ARM64 IPA** named `DeskFlow-iOS.ipa`. This is not directly installable by iOS. Sideloadly signs it with the Apple ID supplied during sideloading and installs the signed result on the connected iPhone.

## Requirements

- iPhone running iOS 16 or later.
- macOS or Windows computer with Sideloadly installed from [sideloadly.io](https://sideloadly.io/).
- Apple USB cable or trusted Wi-Fi pairing.
- Apple ID. A paid Apple Developer membership is not required for personal sideloading, but free provisioning has Apple limits, including short-lived signing and app-count restrictions.
- The downloaded `DeskFlow-iOS.ipa` artifact from the **iOS TestFlight** GitHub Actions run.

## Steps

1. Open the completed GitHub Actions run and download the `deskflow-ios-build` artifact.
2. Extract the artifact and locate `DeskFlow-iOS.ipa`.
3. Connect the iPhone, unlock it, and tap **Trust** if iOS asks.
4. Open Sideloadly and select the connected iPhone.
5. Drag `DeskFlow-iOS.ipa` into Sideloadly.
6. Enter the Apple ID used on the iPhone when Sideloadly requests it.
7. Start the sideload and complete any Apple authentication prompt.
8. On the iPhone, open **Settings → General → VPN & Device Management** and trust the developer profile if prompted.
9. Launch DeskFlow.

If Sideloadly reports that the bundle is not signed, that is expected for the workflow artifact: Sideloadly must sign it. If it reports an architecture error, use the IPA from the physical-device job, not a simulator build.

## Free provisioning limitations

- The app is not App Store/TestFlight signed by this path.
- Apple may require the app to be re-signed and reinstalled after the free provisioning period expires.
- Free Apple IDs may limit how many apps can be active and how many identifiers can be created.
- Push notifications, App Groups, background modes, associated domains, and other capabilities requiring paid entitlements are not used by this initial iOS target.
- The current app does not request notification, Bluetooth, camera, microphone, or local-network permissions.

## Backend connection

The app uses the production DeskFlow API base URL `https://df.api.thetechdude.io.vn`. Pairing requires a valid DeskFlow pairing code. The device token is stored in the iOS Keychain after pairing.
