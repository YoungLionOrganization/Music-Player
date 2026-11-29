from uuid import uuid4

from django.conf import settings
from django.core.validators import RegexValidator
from django.db import models


def artifact_path(instance, filename):
    return f"artifacts/{uuid4().hex}.zip"


class PluginOwner(models.Model):
    plugin_id = models.CharField(max_length=120, primary_key=True)
    developer = models.ForeignKey(settings.AUTH_USER_MODEL, on_delete=models.PROTECT)


class Release(models.Model):
    class State(models.TextChoices):
        PENDING = "pending", "Pending review"
        PUBLISHED = "published", "Published"
        REJECTED = "rejected", "Rejected"
        WITHDRAWN = "withdrawn", "Withdrawn"

    developer = models.ForeignKey(settings.AUTH_USER_MODEL, on_delete=models.PROTECT)
    plugin_id = models.CharField(max_length=120, validators=[RegexValidator(r"^[a-z][a-z0-9-]*(?:\.[a-z0-9-]+)+\Z")])
    name = models.CharField(max_length=100)
    description = models.TextField(max_length=2000)
    release = models.CharField(max_length=60, validators=[RegexValidator(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\Z")])
    platform = models.CharField(max_length=12, choices=[
        ("any", "Any"), ("linux", "Linux"), ("windows", "Windows"), ("android", "Android"),
    ])
    architecture = models.CharField(max_length=12, choices=[
        ("any", "Any"), ("x86_64", "x86-64"), ("arm64", "ARM64"),
    ])
    package = models.FileField(upload_to=artifact_path)
    digest = models.CharField(max_length=64, editable=False)
    state = models.CharField(max_length=12, choices=State.choices, default=State.PENDING)
    review_note = models.TextField(blank=True)

    class Meta:
        constraints = [models.UniqueConstraint(
            fields=["plugin_id", "release", "platform", "architecture"], name="unique_release_target"
        )]

    def __str__(self):
        return f"{self.plugin_id} {self.release} ({self.platform}/{self.architecture})"
