#!/usr/bin/env python3
"""Generate a DeskFlow OTA 1 signed manifest (ECDSA P-256 + SHA-256).

Supports both protected AWS KMS keys (--key-arn) and PEM private keys provided
via environment variable (--private-key-env) or local file (--private-key-file).
Every generated signature is verified against the 91-byte DER P-256 SPKI
public key before writing output.
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import os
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


def _verify_and_format(content: bytes, public_key: bytes, signed: bytes, key_id: str) -> bytes:
    if (len(public_key) != 91 or not public_key.startswith(P256_SPKI_PREFIX)
            or hashlib.sha256(public_key).hexdigest() != key_id):
        raise ValueError("public key differs from the approved 91-byte P-256 fingerprint")
    if not 8 <= len(signed) <= 72:
        raise ValueError("invalid ECDSA signature length")
    with tempfile.TemporaryDirectory(prefix="deskflow-verify-") as directory:
        files = Path(directory)
        message = files / "manifest"
        signature = files / "signature"
        public = files / "public.der"
        message.write_bytes(content)
        signature.write_bytes(signed)
        public.write_bytes(public_key)
        subprocess.run(["openssl", "dgst", "-sha256", "-verify", str(public), "-keyform", "DER",
                        "-signature", str(signature), str(message)], check=True)
    return content + b"signature=" + signed.hex().encode("ascii") + b"\n"


def sign(content: bytes, arn: str, key_id: str) -> bytes:
    public_key = kms("PublicKey", "get-public-key", arn)
    if (len(public_key) != 91 or not public_key.startswith(P256_SPKI_PREFIX)
            or hashlib.sha256(public_key).hexdigest() != key_id):
        raise ValueError("KMS public key differs from the approved P-256 fingerprint")

    with tempfile.TemporaryDirectory(prefix="deskflow-sign-") as directory:
        files = Path(directory)
        digest = files / "digest"
        digest.write_bytes(hashlib.sha256(content).digest())
        signed = kms("Signature", "sign", arn, "--message", f"fileb://{digest}",
                     "--message-type", "DIGEST", "--signing-algorithm", "ECDSA_SHA_256")
    return _verify_and_format(content, public_key, signed, key_id)


def sign_pem(content: bytes, pem_bytes: bytes, key_id: str) -> bytes:
    with tempfile.TemporaryDirectory(prefix="deskflow-sign-pem-") as directory:
        files = Path(directory)
        key_file = files / "signing.pem"
        message_file = files / "manifest"
        pub_file = files / "public.der"
        key_file.write_bytes(pem_bytes)
        os.chmod(key_file, 0o600)
        message_file.write_bytes(content)
        subprocess.run(
            ["openssl", "ec", "-in", str(key_file), "-pubout", "-outform", "DER", "-out", str(pub_file)],
            check=True,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        public_key = pub_file.read_bytes()
        signed = subprocess.check_output([
            "openssl", "dgst", "-sha256", "-sign", str(key_file), str(message_file),
        ])
    return _verify_and_format(content, public_key, signed, key_id)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", type=Path, required=True)
    parser.add_argument("--target", choices=TARGETS, required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--security-version", type=int, required=True)
    key_group = parser.add_mutually_exclusive_group(required=True)
    key_group.add_argument("--key-arn", help="AWS KMS asymmetric ECDSA P-256 key ARN")
    key_group.add_argument("--private-key-env", help="Env var holding ECDSA P-256 PEM private key")
    key_group.add_argument("--private-key-file", type=Path, help="Path to ECDSA P-256 PEM private key")
    parser.add_argument("--key-id", required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--export-pubkey-der", type=Path, default=None,
                        help="Optional path to also export the 91-byte DER SPKI public key")
    args = parser.parse_args()
    if args.key_arn and not KEY_ARN.fullmatch(args.key_arn):
        parser.error("a valid KMS key ARN is required")
    try:
        now = int(time.time())
        content = payload(args.image, args.target, args.version, args.security_version, args.key_id,
                          now, now + 604800)
        if args.key_arn:
            manifest = sign(content, args.key_arn, args.key_id)
        elif args.private_key_env:
            raw_pem = os.environ.get(args.private_key_env, "").strip()
            if not raw_pem:
                raise ValueError(f"environment variable {args.private_key_env} is empty")
            pem_bytes = (raw_pem + "\n").encode("ascii")
            manifest = sign_pem(content, pem_bytes, args.key_id)
            if args.export_pubkey_der:
                with tempfile.TemporaryDirectory(prefix="deskflow-pub-") as d:
                    kf = Path(d) / "k.pem"
                    kf.write_bytes(pem_bytes)
                    os.chmod(kf, 0o600)
                    subprocess.run(
                        ["openssl", "ec", "-in", str(kf), "-pubout", "-outform", "DER",
                         "-out", str(args.export_pubkey_der)],
                        check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                    )
        else:
            pem_bytes = args.private_key_file.read_bytes()
            manifest = sign_pem(content, pem_bytes, args.key_id)
            if args.export_pubkey_der:
                subprocess.run(
                    ["openssl", "ec", "-in", str(args.private_key_file), "-pubout", "-outform", "DER",
                     "-out", str(args.export_pubkey_der)],
                    check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                )
        with args.output.open("wb") as output:
            output.write(manifest)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Firmware signing failed: {error}\n")


if __name__ == "__main__":
    main()
