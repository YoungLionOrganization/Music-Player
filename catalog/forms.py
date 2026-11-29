import hashlib
import json
import stat
import zipfile
from pathlib import PurePosixPath

from django import forms
from django.core.exceptions import ValidationError

from .models import Release


class ReleaseForm(forms.ModelForm):
    class Meta:
        model = Release
        fields = ["plugin_id", "name", "description", "release", "platform", "architecture", "package"]

    def clean(self):
        fields = super().clean()
        package = fields.get("package")
        if not package:
            return fields
        if package.size > 32 * 1024 * 1024:
            raise ValidationError("Package must fit within 32 MiB.")
        try:
            with zipfile.ZipFile(package) as archive:
                entries = archive.infolist()
                names = set()
                if len(entries) > 512 or sum(entry.file_size for entry in entries) > 96 * 1024 * 1024:
                    raise ValidationError("Package expands beyond the file or size limit.")
                for entry in entries:
                    name = entry.filename
                    path = PurePosixPath(name)
                    if (name in names or path.is_absolute() or ".." in path.parts or
                            "\\" in name or ":" in name or stat.S_ISLNK(entry.external_attr >> 16)
                            or entry.flag_bits & 1):
                        raise ValidationError("Package contains an invalid archive entry.")
                    names.add(name)
                info = archive.getinfo("manifest.json")
                if info.file_size > 65536:
                    raise ValidationError("Manifest exceeds 64 KiB.")
                manifest = json.loads(archive.read(info))
                if not isinstance(manifest, dict) or manifest.get("id") != fields.get("plugin_id"):
                    raise ValidationError("Manifest ID must match the submitted plugin ID.")
                entry = manifest.get("entry")
                if not isinstance(entry, str) or entry not in names or entry.endswith("/"):
                    raise ValidationError("Manifest entry must name a file in the archive.")
                if archive.testzip() is not None:
                    raise ValidationError("Package contains a damaged file.")
        except (ValueError, KeyError, OSError, zipfile.BadZipFile, NotImplementedError) as error:
            raise ValidationError("Upload a readable ZIP with a manifest.json.") from error
        package.seek(0)
        digest = hashlib.sha256()
        for chunk in package.chunks():
            digest.update(chunk)
        self.instance.digest = digest.hexdigest()
        package.seek(0)
        return fields
