"""Validate Local Link's TLS runtime for the ABI packaged by Android CI."""
import sys
from zipfile import ZipFile

apk, abi = sys.argv[1:]
with ZipFile(apk) as package:
    for library in ("libcrypto_3.so", "libssl_3.so", f"libplugins_tls_qopensslbackend_{abi}.so"):
        path = f"lib/{abi}/{library}"
        if path not in package.namelist():
            raise SystemExit(f"Missing APK runtime library {path}")
        with package.open(path) as stream:
            if stream.read(4) != b"\x7fELF":
                raise SystemExit(f"Invalid native library {path}")
