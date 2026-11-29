from django.contrib import admin
from django.urls import reverse
from django.utils.html import format_html

from .models import Release


@admin.register(Release)
class ReleaseAdmin(admin.ModelAdmin):
    list_display = ("plugin_id", "release", "developer", "platform", "architecture", "state")
    list_filter = ("state", "platform")
    search_fields = ("plugin_id", "developer__username")
    readonly_fields = ("developer", "plugin_id", "name", "description", "release",
                       "platform", "architecture", "review_package", "digest")
    exclude = ("package",)

    def review_package(self, obj):
        return format_html('<a href="{}">Download for review</a>', reverse("download", args=[obj.pk]))

    def has_add_permission(self, request):
        return False

    def has_delete_permission(self, request, obj=None):
        return False
