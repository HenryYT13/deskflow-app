#!/usr/bin/env python3
"""Generate a DeskFlow OTA manifest using a protected AWS KMS signing key."""

from __future__ import annotations

import argparse
import base64
import hashlib
import re
import subprocess
import tempfile
import time
from pathlib import Path

TARGETS = {"esp32-classic": (0, 0x1E0000), "esp32-s3": (9, 0x640000)}
P256_SPKI_PREFIX = bytes.fromhex("3059301306072a8648ce3d020106082a8648ce3d03010703420004")
KEY_ARN = re.compile(r"arn:aws(?:-[a-z]+)?:kms:[a-z0-9-]+:[0-9]{12}:key/[a-zA-Z0-9-]+")


def payload(image: Path, target: str, version: str, security: int, key_id: str, issued: int,
            expires: int) -> bytes:
    components = version.split(".")
    if len(components) != 3 or any(
        not re.fullmatch(r"(0|[1-9][0-9]{0,4})", item) or int(item) > 65535 for item in components
    ):
        raise ValueError("version must be canonical X.Y.Z")
    if not 0 < security <= 0xFFFFFFFF or not re.fullmatch(r"[0-9a-f]{64}", key_id):
        raise ValueError("invalid security version or key fingerprint")
    if not 1704067200 <= issued < expires <= 0xFFFFFFFF or expires - issued > 604800:
        raise ValueError("invalid manifest validity window")

    chip, limit = TARGETS[target]
    with image.open("rb") as stream:
        header = stream.read(36)
        if (len(header) != 36 or header[0] != 0xE9 or not 1 <= header[1] <= 16
                or int.from_bytes(header[12:14], "little") != chip
                or header[32:36] != bytes.fromhex("3254cdab")):
            raise ValueError("wrong target or invalid ESP application image")
        digest = hashlib.sha256(header)
        size = len(header)
        while chunk := stream.read(65536):
            size += len(chunk)
            if size > limit:
                raise ValueError("image exceeds target OTA slot")
            digest.update(chunk)
    if size < 288:
        raise ValueError("incomplete ESP application image")
    return (
        f"DeskFlow OTA 1\ntarget={target}\nversion={version}\nsecurity_version={security}\n"
        f"size_bytes={size}\nsha256={digest.hexdigest()}\nkey_id={key_id}\n"
        f"issued_at={issued}\nexpires_at={expires}\n"
    ).encode("ascii")


def kms(query: str, operation: str, arn: str, *args: str) -> bytes:
    output = subprocess.check_output([
        "aws", "kms", operation, "--key-id", arn, *args, "--query", query,
        "--output", "text", "--no-cli-pager",
    ])
    return base64.b64decode(output.strip(), validate=True)


def sign(content: bytes, arn: str, key_id: str) -> bytes:
    public_key = kms("PublicKey", "get-public-key", arn)
    if (len(public_key) != 91 or not public_key.startswith(P256_SPKI_PREFIX)
            or hashlib.sha256(public_key).hexdigest() != key_id):
        raise ValueError("KMS public key differs from the approved P-256 fingerprint")

    with tempfile.TemporaryDirectory(prefix="deskflow-sign-") as directory:
        files = Path(directory)
        message = files / "manifest"
        digest = files / "digest"
        signature = files / "signature"
        public = files / "public.der"
        message.write_bytes(content)
        digest.write_bytes(hashlib.sha256(content).digest())
        public.write_bytes(public_key)
        signed = kms("Signature", "sign", arn, "--message", f"fileb://{digest}",
                     "--message-type", "DIGEST", "--signing-algorithm", "ECDSA_SHA_256")
        if not 8 <= len(signed) <= 72:
            raise ValueError("invalid ECDSA signature length")
        signature.write_bytes(signed)
        subprocess.run(["openssl", "dgst", "-sha256", "-verify", str(public), "-keyform", "DER",
                        "-signature", str(signature), str(message)], check=True)
    return content + b"signature=" + signed.hex().encode("ascii") + b"\n"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", type=Path, required=True)
    parser.add_argument("--target", choices=TARGETS, required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--security-version", type=int, required=True)
    parser.add_argument("--key-arn", required=True)
    parser.add_argument("--key-id", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if not KEY_ARN.fullmatch(args.key_arn):
        parser.error("a KMS key ARN is required")
    try:
        now = int(time.time())
        content = payload(args.image, args.target, args.version, args.security_version, args.key_id,
                          now, now + 604800)
        manifest = sign(content, args.key_arn, args.key_id)
        with args.output.open("xb") as output:
            output.write(manifest)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Firmware signing failed: {error}\n")


if __name__ == "__main__":
    main()
