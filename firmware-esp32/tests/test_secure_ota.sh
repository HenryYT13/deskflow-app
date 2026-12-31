#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
scratch="$(mktemp -d)"
trap 'rm -rf "$scratch"' EXIT
lib="$root/libraries/DeskFlowOta/src"

# Ephemeral host-only named-curve P-256 key.
openssl ecparam -name prime256v1 -genkey -noout -out "$scratch/test-only.pem"
openssl ec -in "$scratch/test-only.pem" -pubout -outform DER -out "$scratch/test-only.der" 2>/dev/null
python3 - "$root" "$scratch" <<'PY'
import hashlib
import subprocess
import sys
from pathlib import Path

root, scratch = map(Path, sys.argv[1:])
sys.dont_write_bytecode = True
sys.path.insert(0, str(root / "scripts"))
import sign_ota
from sign_ota import payload

public_key = (scratch / "test-only.der").read_bytes()
key = hashlib.sha256(public_key).hexdigest()


def test_only_kms(query, operation, arn, *args):
    if operation == "get-public-key":
        return public_key
    assert query == "Signature" and args[2:] == (
        "--message-type", "DIGEST", "--signing-algorithm", "ECDSA_SHA_256"
    )
    digest = args[1].removeprefix("fileb://")
    return subprocess.check_output([
        "openssl", "pkeyutl", "-sign", "-inkey", str(scratch / "test-only.pem"),
        "-pkeyopt", "digest:sha256", "-in", digest,
    ])


sign_ota.kms = test_only_kms
for target, chip in (("esp32-classic", 0), ("esp32-s3", 9)):
    image = bytearray(2400)
    image[:2] = bytes((0xE9, 1))
    image[12] = chip
    image[32:36] = bytes.fromhex("3254cdab")
    fixture = scratch / (target + ".bin")
    fixture.write_bytes(image)
    for name, version, counter, issued, expires in (
        (target, "2.5.0", 3, 1760000000, 1760000600),
        (target + "-downgrade", "2.4.9", 4, 1760000000, 1760000600),
        (target + "-low-counter", "2.5.0", 1, 1760000000, 1760000600),
    ):
        message = payload(fixture, target, version, counter, key, issued, expires)
        manifest = sign_ota.sign(message, "test-only", key)
        (scratch / (name + ".manifest")).write_bytes(manifest)
try:
    sign_ota.sign(message, "test-only", "0" * 64)
except ValueError:
    pass
else:
    raise AssertionError("signer accepted a mismatched public key fingerprint")

wrong_target_rejected = False
try:
    payload(scratch / "esp32-classic.bin", "esp32-s3", "2.5.0", 3, key, 1760000000, 1760000600)
except ValueError:
    wrong_target_rejected = True
assert wrong_target_rejected, "signer accepted the wrong image target"
PY

if [[ -n "${OPENSSL_PREFIX:-}" ]]; then
  openssl_flags=(-I"$OPENSSL_PREFIX/include" -L"$OPENSSL_PREFIX/lib" -lcrypto)
else
  openssl_flags=(-lcrypto)
fi
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic \
  -I"$lib" "$root/tests/test_secure_ota.cpp" "$lib/DeskFlowOta.cpp" \
  "${openssl_flags[@]}" -o "$scratch/test-secure-ota"
"$scratch/test-secure-ota" "$scratch"

# Source checks for the deployment boundary and provisioned P-256 trust store.
python3 - "$root" <<'PY'
import hashlib
import re
import sys
from pathlib import Path

root = Path(sys.argv[1])
tls = (root / "libraries/DeskFlowOta/src/DeskFlowStationTls.cpp").read_text()
ota_esp32 = (root / "libraries/DeskFlowOta/src/DeskFlowOtaEsp32.cpp").read_text()
trust_store = (root / "libraries/DeskFlowOta/src/DeskFlowOtaTrustStore.h").read_text()

# Verify embedded 91-byte DER SPKI matches declared kDeskFlowOtaRootKeyIdV1
hex_bytes = re.findall(r"0x([0-9a-fA-F]{2})", trust_store.split("kDeskFlowOtaRootPubKeyV1")[1].split("};")[0])
pub_der = bytes(int(h, 16) for h in hex_bytes)
assert len(pub_der) == 91, f"Expected 91-byte P-256 SPKI, got {len(pub_der)}"
assert pub_der.startswith(bytes.fromhex("3059301306072a8648ce3d020106082a8648ce3d03010703420004"))
key_id_match = re.search(r'kDeskFlowOtaRootKeyIdV1\s*=\s*"([0-9a-f]{64})"', trust_store)
assert key_id_match, "Missing kDeskFlowOtaRootKeyIdV1"
assert hashlib.sha256(pub_der).hexdigest() == key_id_match.group(1), "Trust store key_id mismatch!"

assert "#if CONFIG_MBEDTLS_HAVE_TIME_DATE && CONFIG_MBEDTLS_CERTIFICATE_BUNDLE" in tls
assert "!clockSynchronized.load()" in tls
assert "HTTPC_DISABLE_FOLLOW_REDIRECTS" in tls
assert "useBuiltinCACertBundle()" in tls
assert set(re.findall(r'https?://([^/"]+)', tls)) == {"df.api.thetechdude.io.vn"}
assert set(re.findall(r'https?://([^/"]+)', ota_esp32)) == {"df.api.thetechdude.io.vn"}
assert "http://" not in tls
assert "http://" not in ota_esp32
assert "setInsecure" not in ota_esp32

for target in ("khkt", "deskflow_s3"):
    sketch = (root / target / (target + ".ino")).read_text()
    extra = (root / target / "extra_views.h").read_text()
    assert "setInsecure" not in sketch + extra + tls
    body = re.search(r'else if \(topicStr == "deskflow/display" && action == "ota_update"\) \{(.*?)\n    }',
                     sketch, re.S)[1]
    assert body.strip().rstrip(";") == "pendingOtaRequest = true"
    assert "deskflow::ota::executeSignedHttpsOta(" in sketch
print("Station TLS, P-256 trust store, and signed OTA enforcement checks passed")
PY
