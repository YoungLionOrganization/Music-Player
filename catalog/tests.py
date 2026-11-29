import base64
import hashlib
import io
import json
import os
import subprocess
import tempfile
import zipfile
from pathlib import Path
from unittest.mock import patch

from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from django.contrib.auth import get_user_model
from django.core.files.uploadedfile import SimpleUploadedFile
from django.test import TestCase, LiveServerTestCase, override_settings

from .models import Release


def sample_package(plugin_id):
    output = io.BytesIO()
    with zipfile.ZipFile(output, "w") as package:
        package.writestr("manifest.json", json.dumps({
            "id": plugin_id, "kind": "shell", "name": "Compact", "entry": "Compact.qml",
        }))
        package.writestr("Compact.qml", "import QtQuick\nItem {}\n")
    return output.getvalue()


class PublishingTest(TestCase):
    def test_review_and_signed_distribution(self):
        with tempfile.TemporaryDirectory() as directory, override_settings(MEDIA_ROOT=directory):
            key = Ed25519PrivateKey.generate()
            key_file = Path(directory) / "signing.pem"
            key_file.write_bytes(key.private_bytes(
                serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()
            ))
            id = "dev.example.compact"
            artifact = sample_package(id)

            response = self.client.post("/accounts/signup/", {
                "username": "developer", "password1": "A-long-test-password", "password2": "A-long-test-password",
            })
            self.assertEqual(response.status_code, 302)
            self.assertTrue(self.client.login(username="developer", password="A-long-test-password"))
            response = self.client.post("/", {
                "plugin_id": id, "name": "Compact", "description": "Small controls",
                "release": ".".join(("1", "0", "0")), "platform": "any", "architecture": "any",
                "package": SimpleUploadedFile("plugin.zip", artifact),
            })
            self.assertEqual(response.status_code, 302)
            release = Release.objects.get()
            download = f"/api/packages/{release.pk}/"
            self.assertEqual(self.client.get(download).status_code, 404)
            moderator = get_user_model().objects.create_superuser("moderator", password="other-password")
            self.client.force_login(moderator)
            self.assertEqual(self.client.get(download).status_code, 200)
            response = self.client.post(f"/admin/catalog/release/{release.pk}/change/", {
                "state": "published", "review_note": "", "_save": "Save",
            })
            self.assertEqual(response.status_code, 302)
            self.client.logout()

            with patch.dict(os.environ, {"CATALOG_SIGNING_KEY": str(key_file)}):
                envelope = self.client.get("/api/catalog/").json()
                payload = base64.b64decode(envelope["payload"])
                key.public_key().verify(base64.b64decode(envelope["signature"]), payload)
                self.assertEqual(json.loads(payload)["releases"][0]["sha256"], hashlib.sha256(artifact).hexdigest())
                self.assertEqual(b"".join(self.client.get(download).streaming_content), artifact)
                Release.objects.filter(pk=release.pk).update(state=Release.State.WITHDRAWN)
                self.assertEqual(self.client.get(download).status_code, 404)
                envelope = self.client.get("/api/catalog/").json()
                withdrawn = json.loads(base64.b64decode(envelope["payload"]))["releases"][0]
                self.assertEqual(withdrawn["state"], "withdrawn")
                self.assertIsNone(withdrawn["download"])


class DesktopCatalogTest(LiveServerTestCase):
    def test_install_and_restore_signed_plugin(self):
        binary = os.environ.get("MUSICPLAYER_BINARY")
        if not binary:
            self.skipTest("Set MUSICPLAYER_BINARY to run the desktop integration test.")
        with tempfile.TemporaryDirectory() as directory, override_settings(MEDIA_ROOT=directory):
            root = Path(directory)
            key = Ed25519PrivateKey.generate()
            private = root / "signing.pem"
            private.write_bytes(key.private_bytes(
                serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()
            ))
            public = root / "public.pem"
            public.write_bytes(key.public_key().public_bytes(
                serialization.Encoding.PEM, serialization.PublicFormat.SubjectPublicKeyInfo
            ))
            plugin_id = "dev.example.compact"
            artifact = sample_package(plugin_id)
            release = Release.objects.create(
                developer=get_user_model().objects.create_user("uploader"), plugin_id=plugin_id,
                name="Compact", description="Small controls", release=".".join(("1", "0", "0")),
                platform="any", architecture="any", state=Release.State.PUBLISHED,
                digest=hashlib.sha256(artifact).hexdigest(),
                package=SimpleUploadedFile("plugin.zip", artifact),
            )
            environment = dict(os.environ, QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
                               XDG_CONFIG_HOME=str(root / "config"), XDG_DATA_HOME=str(root / "data"))
            address = self.live_server_url + "/api/catalog/"
            with patch.dict(os.environ, {"CATALOG_SIGNING_KEY": str(private)}):
                subprocess.run([binary, "--verify-catalog", address, str(public)],
                               env=environment, check=True, timeout=25)
                subprocess.run([binary, "--verify-restored-plugin"], env=environment, check=True, timeout=10)
                release.digest = "0" * 64
                release.save(update_fields=["digest"])
                failed = subprocess.run([binary, "--verify-catalog", address, str(public)],
                                        env=environment, timeout=25)
                self.assertNotEqual(failed.returncode, 0)
                subprocess.run([binary, "--verify-restored-plugin"], env=environment, check=True, timeout=10)
