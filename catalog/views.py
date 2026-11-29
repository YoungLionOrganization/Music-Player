import base64
import json
import os
from pathlib import Path

from cryptography.hazmat.primitives.serialization import load_pem_private_key
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from django.contrib.auth.decorators import login_required
from django.contrib.auth.forms import UserCreationForm
from django.db import IntegrityError, transaction
from django.http import FileResponse, HttpResponse, JsonResponse
from django.shortcuts import get_object_or_404, redirect, render
from django.urls import reverse
from django.views.decorators.http import require_safe

from .forms import ReleaseForm
from .models import PluginOwner, Release


def signup(request):
    form = UserCreationForm(request.POST or None)
    if request.method == "POST" and form.is_valid():
        form.save()
        return redirect("login")
    return render(request, "form.html", {"heading": "Create an account", "form": form})


@login_required
def developer_portal(request):
    form = ReleaseForm(request.POST or None, request.FILES or None)
    if request.method == "POST" and form.is_valid():
        try:
            with transaction.atomic():
                owner, _ = PluginOwner.objects.get_or_create(
                    plugin_id=form.cleaned_data["plugin_id"], defaults={"developer": request.user}
                )
                if owner.developer_id != request.user.pk:
                    form.add_error("plugin_id", "This plugin ID belongs to another developer.")
                else:
                    release = form.save(commit=False)
                    release.developer = request.user
                    release.save()
                    return redirect("portal")
        except IntegrityError:
            form.add_error(None, "This release and target already exist.")
    releases = Release.objects.filter(developer=request.user).order_by("-pk")
    return render(request, "portal.html", {"heading": "Submit a package", "form": form, "releases": releases})


@require_safe
def index(request):
    published = (Release.State.PUBLISHED, Release.State.WITHDRAWN)
    releases = []
    for item in Release.objects.filter(state__in=published).order_by("plugin_id", "pk"):
        releases.append({
            "id": item.plugin_id, "name": item.name, "description": item.description,
            "release": item.release, "platform": item.platform, "architecture": item.architecture,
            "state": item.state, "sha256": item.digest,
            "download": reverse("download", args=[item.pk]) if item.state == Release.State.PUBLISHED else None,
        })
    payload = json.dumps({"releases": releases}, ensure_ascii=False, separators=(",", ":")).encode()
    try:
        key = load_pem_private_key(Path(os.environ["CATALOG_SIGNING_KEY"]).read_bytes(), password=None)
    except (KeyError, OSError, ValueError):
        return HttpResponse("Catalog signing key unavailable.", status=503)
    if not isinstance(key, Ed25519PrivateKey):
        return HttpResponse("Catalog requires an Ed25519 signing key.", status=503)
    return JsonResponse({
        "payload": base64.b64encode(payload).decode(),
        "signature": base64.b64encode(key.sign(payload)).decode(),
    })


@require_safe
def download(request, pk):
    releases = Release.objects.all()
    if not request.user.has_perm("catalog.change_release"):
        releases = releases.filter(state=Release.State.PUBLISHED)
    release = get_object_or_404(releases, pk=pk)
    return FileResponse(release.package.open("rb"), as_attachment=True, filename=f"{release.plugin_id}.zip")
