# DeskFlow signed station firmware

Signed ECDSA P-256 OTA verification is provisioned on both ESP32 Classic and ESP32-S3 targets starting in DeskFlow v4.0.2. Neither target accepts unsigned MQTT URLs or bypasses verification. When a signed manifest is missing, expired, mismatched, or fails cryptographic verification, the station reports a deterministic `failed:<reason>` status and does not activate or reboot.

## Provisioned Trust Store (v4.0.2)

- Header: `firmware-esp32/libraries/DeskFlowOta/src/DeskFlowOtaTrustStore.h`
- Algorithm: ECDSA NIST P-256 (`prime256v1`) with SHA-256 over `DeskFlow OTA 1` ASCII manifests
- Root Key ID (SHA-256 of 91-byte DER SPKI): `ead333f444e465a87beb43dc930d4e0c24354e77459a91216078605849726f7d`
- Baseline security counter (`v4.0.2`): `2`
- Private signing key: Never committed to Git. Stored exclusively in GitHub Actions Secrets (`DESKFLOW_OTA_SIGNING_KEY_PEM`) and offline backup; `sign_ota.py` also supports AWS KMS (`--key-arn`).
- Fixed HTTPS origin: `https://df.api.thetechdude.io.vn/api/app/control/ota/manifest` and `/firmware.bin` using `WiFiClientSecure::useBuiltinCACertBundle()`, `HTTPC_DISABLE_FOLLOW_REDIRECTS`, and NTP wall-clock validation.

## Manifest v1

The wire format is at most 512 bytes of ASCII encoded as UTF-8. Each line ends in a single LF, including the last line. Whitespace, BOM, CRLF, extra or duplicate fields and reordered fields are rejected. This example shows the format, with symbolic values in angle brackets.

```text
DeskFlow OTA 1
target=<esp32-classic or esp32-s3>
version=<major.minor.patch>
security_version=<monotonically increasing counter>
size_bytes=<application image bytes>
sha256=<64 lowercase hexadecimal characters>
key_id=<64 lowercase hexadecimal characters>
issued_at=<UTC Unix seconds>
expires_at=<UTC Unix seconds>
signature=<lowercase hexadecimal DER ECDSA signature>
```

The signature uses ECDSA on NIST P-256 with SHA-256. Sign the original bytes from the first character through the LF after `expires_at`. The signature line is excluded. The signature is an ASN.1 DER sequence of the ECDSA integers, represented by 16–144 lowercase hex characters on the wire. The key ID is SHA-256 over the 91-byte DER SubjectPublicKeyInfo using the uncompressed P-256 point. The verifier checks the public key encoding and fingerprint and gives revoked entries precedence. Target builds use mbedTLS from Arduino-ESP32 3.3.12 / ESP-IDF 5.5.5. Host tests use OpenSSL against the same parser, bounds and policy.

Decimal values use ASCII digits without a sign, whitespace or leading zeros. Version components fit in unsigned 16 bits. The security counter and Unix seconds fit in unsigned 32 bits. The counter is positive. The issue time must be on or after 2024-01-01 UTC. An authenticated time source must show that the manifest has already been issued and is strictly before expiry. The maximum window is seven days. An image is at least 288 bytes and must fit the target cap and actual inactive slot.

| Target | Flash | Recognized chip ID | OTA slots |
| --- | --- | --- | --- |
| ESP32-WROOM-32 | 4 MB | 0 | Two 0x1E0000-byte slots with `min_spiffs` |
| ESP32-S3-WROOM-1-N16R8 | 16 MB, 8 MB octal PSRAM | 9 | Two 0x640000-byte slots via sketch-local `partitions.csv` |

The S3 layout preserves Espressif's `default_16MB.csv`. Arduino 3.3.12 exposes that layout file but lacks a `PartitionScheme=default_16MB` selector for the generic S3 board, so the build uses `PartitionScheme=custom`.

## Authorization and TLS

The adjacent backend checkout has the legacy `/api/app/control/ota/status`, `/check-update`, `/flash`, `/firmware.bin`, and `/api/app/station/ota-trigger` routes. The legacy firmware download serves a single cached binary and the trigger publishes URL and version fields to `deskflow/display`. The signed manifest format in this document is a release format. No station HTTP URL or API capability contract has been assigned to it.

Before connecting OTA, provision unique station identities and confirm backend authorization for the intended device, target and release. The worker must fetch the manifest and app independently of MQTT from a verified fixed HTTPS origin, enforce hostname and full chain validity, reject redirects and ambiguous or non-identity HTTP framing, provide bounded reads and timeouts, and serialize installs. Authorization responses must bind to the requesting device and its verified update. Use authenticated server metadata with replay enforcement for remote requests and the committed device floor for installation replay. The shared MQTT channel only produces the existing unavailable response. A future hint channel needs verified broker TLS, unique credentials, device-scoped ACLs and rate limits. The checked-in default broker connection uses plaintext MQTT and its deployment configuration was unavailable.

The pinned Arduino SDK implements `setCACert()` and a built-in CA bundle. Its installed SDK disables mbedTLS certificate date checks. The existing station HTTPS pair-code and screenshot clients enforce a date-enabled SDK, synchronized time, a fixed HTTPS origin and disabled redirects. On the pinned stock build, direct HTTPS pairing and screenshot uploads are unavailable. The legacy MQTT pairing path remains present. For OTA, review and provision the actual trusted CA chain after enabling certificate date checks in a rebuilt SDK. Rotate by provisioning overlapping approved roots in advance. Plain SNTP is a bootstrap signal for the existing HTTPS feature. The production OTA transport still needs a trusted time strategy.

## Installation, rollback and recovery

The installer parses and authenticates the manifest and requires both version and security counter to increase. It compares the version against the running firmware and the persisted floor. It checks the declared size and ESP application header before opening an inactive OTA slot. It hashes while writing using a 1 KiB buffer, rejects truncation, overrun and digest mismatch, and calls `esp_ota_end` for ESP image validation. Read, hash and write failures abort an open transaction. Only after validation and an NVS commit can the installer call `esp_ota_set_boot_partition`. A caller must reboot only after a successful result.

The NVS record occupies namespace `deskflow-ota`, key `floor`. The 18-byte record contains ASCII `DFO1`, three little-endian 16-bit version components, a little-endian 32-bit counter, and the little-endian ESP ROM CRC32 of the first 14 bytes with initial value 0. Missing, malformed or unreadable state blocks installation. Production provisioning must seed the floor through the physical installation process with the confirmed baseline version and security counter. This repo has no production NVS provisioning utility. A cutoff after floor commit and before boot-slot selection can consume that version without activating it. A later signed release with a higher floor or authorized USB recovery is then required.

The installed target SDK configurations enable ESP-IDF boot rollback. Arduino normally confirms a pending image before station initialization. DeskFlow defers confirmation until the first complete station loop and checks that the TFT was initialized. This is a basic startup check. Verify the bootloader actually flashed to each board and bench-test rollback and the health criterion before rollout. The NVS floor applies to future OTA attempts even after boot rollback. It is application-level state and provides no eFuse or physical flash tamper resistance.

For USB/UART recovery, select a known-good commit and the matching target build and partition table. Connect Classic using its USB-to-UART bridge and S3 using its CDC download port or UART bridge. If required, hold BOOT, pulse RESET and release BOOT. Use the pinned Arduino CLI upload with the matching FQBN and whole output directory from the corresponding build script. Substitute the actual serial port.

```bash
./firmware-esp32/scripts/build_classic.sh /tmp/deskflow-classic
arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
  --input-dir /tmp/deskflow-classic firmware-esp32/khkt

./firmware-esp32/scripts/build_s3.sh /tmp/deskflow-s3
arduino-cli upload -p /dev/ttyACM0 \
  --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=custom,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc \
  --input-dir /tmp/deskflow-s3 firmware-esp32/deskflow_s3
```

Upload the bootloader, partition table, boot application data and app from the same build. Check the station starts and reports the expected version. Physical recovery that requires NVS reset or restoration needs a validated per-device procedure. A flash erase destroys station configuration. Re-establish the reviewed baseline before enrolling the device again.

## Signing environment

1. Create the GitHub environment `firmware-production` with required maintainer review and restrict it to trusted protected release tags. Keep artifact publishing gated on that environment.
2. Provision an AWS KMS asymmetric `ECC_NIST_P256` key with `SIGN_VERIFY` usage. Set up AWS IAM GitHub OIDC federation with audience `sts.amazonaws.com` and subject `repo:HenryYT13/deskflow-app:environment:firmware-production` for this repository. Limit the role to `kms:GetPublicKey` and `kms:Sign` on the dedicated key. Restrict signing to `ECDSA_SHA_256` where the KMS policy supports it.
3. Set environment variables `OTA_KMS_KEY_ARN`, `OTA_SIGNING_ROLE_ARN`, and `OTA_AWS_REGION`. Independently verify the KMS public key and set `OTA_KEY_ID` to the lowercase SHA-256 digest of its DER SPKI. Set `OTA_SECURITY_VERSION` to the next approved positive counter before approving the release. Track the counter across releases and increment it for each firmware update.
4. Provision the matching DER public key in the future device trust registry. For rotation, provision the next public key through a trusted firmware or physical rollout before signing with it. For revocation, deny the old ID in the registry and disable KMS signing with that key. Devices without the revocation entry require a trusted update or USB recovery. A server-side denial alone cannot revoke an embedded key.
5. Firmware CI compiles both targets and saves clearly labeled unsigned build inputs. The protected job signs and independently verifies both manifests with OpenSSL, writes hashes, and uploads a single ZIP after both signatures pass. The legacy backend searches for raw release `.bin` files, so the ZIP is not consumed by that updater. Missing signing settings or signature failures stop firmware publication. Live signing and deployment require the approved infrastructure.

## Required bench checks

Exercise both boards with known-good and bad signatures, mismatched chip and version, truncation, flash error and power cuts during erase, write, NVS commit and boot selection. Verify first-boot success and recovery after an unhealthy boot. Measure heap and flash use with TLS, MQTT and display activity. On the authenticated transport, test expired, self-signed, untrusted and wrong-host certificates, redirects, HTTP downgrade, missing trusted time, forged device identities, unauthorized requests, and replay. Verify USB/UART recovery on both boards before release.
