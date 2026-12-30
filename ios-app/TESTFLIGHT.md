# TestFlight setup

The repository now contains a native iOS Xcode project at `ios-app/DeskFlowIOS/DeskFlowIOS.xcodeproj` and a GitHub Actions workflow at `.github/workflows/ios-testflight.yml`.

## One-time Apple setup

1. Enroll in the Apple Developer Program.
2. In Certificates, Identifiers & Profiles, create the App ID `io.vn.thetechdude.deskflow.ios`.
3. Create an Apple Distribution certificate and an App Store provisioning profile for that App ID.
4. In App Store Connect, create the DeskFlow iOS app using the same bundle ID.
5. Create an App Store Connect API key with permission to upload builds.
6. Add these GitHub repository secrets:

| Secret | Value |
|---|---|
| `IOS_TEAM_ID` | Apple Developer Team ID |
| `IOS_DISTRIBUTION_CERTIFICATE_BASE64` | Base64 of the `.p12` distribution certificate |
| `IOS_DISTRIBUTION_CERTIFICATE_PASSWORD` | Password for that `.p12` file |
| `IOS_PROVISIONING_PROFILE_BASE64` | Base64 of the App Store provisioning profile |
| `IOS_PROVISIONING_PROFILE_NAME` | Exact provisioning profile name shown in Apple Developer portal |
| `IOS_KEYCHAIN_PASSWORD` | Random temporary keychain password used by CI |
| `APP_STORE_CONNECT_KEY_ID` | App Store Connect API key ID |
| `APP_STORE_CONNECT_ISSUER_ID` | App Store Connect issuer ID |
| `APP_STORE_CONNECT_API_KEY_BASE64` | Base64 of the API key `.p8` file |

Keep all certificate, profile, and API key files outside the repository. Do not put them in source control.

## Build and upload

From GitHub Actions, run **iOS TestFlight** with `upload_to_testflight` enabled. The workflow will:

1. Check out the source on a macOS runner.
2. Resolve and build the Xcode project.
3. Import the distribution certificate and provisioning profile into an ephemeral keychain.
4. Archive and export `DeskFlow.ipa`.
5. Upload it to App Store Connect with `xcrun altool`.
6. Remove temporary signing materials.

A tag named `ios-v*` also performs the signed archive/upload path.

## Install on the phone

After Apple finishes processing the build:

1. Open App Store Connect and add the Apple ID used on the phone under **Testers**, or create a public link.
2. Open the invitation/public link on the iPhone.
3. Accept it in TestFlight.
4. Tap **Install** for DeskFlow.

The first build still needs Apple’s signing and App Store Connect configuration. This repository cannot create those credentials or upload externally without the owner’s Apple account access and GitHub secrets.
