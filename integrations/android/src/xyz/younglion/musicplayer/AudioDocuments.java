package xyz.younglion.musicplayer;

import android.content.Context;
import android.content.ContentUris;
import android.os.Build;
import android.provider.MediaStore;
import android.content.Intent;
import android.database.ContentObserver;
import android.database.Cursor;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.util.Log;
import org.json.JSONArray;
import org.json.JSONObject;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/** Enumerate a user-selected SAF tree with one projected query per directory. */
public final class AudioDocuments {
    private AudioDocuments() {}

    private static GrantQueue grants;

    public static synchronized void queueRead(Context context, String address) {
        if (context == null) return;
        if (grants == null) {
            final Context app = context.getApplicationContext();
            grants = new GrantQueue(key -> persistRead(app, key));
        }
        try {
            Uri uri = Uri.parse(address);
            if (DocumentsContract.isTreeUri(uri))
                uri = DocumentsContract.buildTreeDocumentUri(uri.getAuthority(),
                    DocumentsContract.getTreeDocumentId(uri));
            if (!grants.submit(uri.toString()))
                Log.w("YoungLion", "Grant queue full. Access may be temporary.");
        } catch (IllegalArgumentException ignored) {
            // A malformed permission key must not prevent temporary playback.
        }
    }

    public static void persistRead(Context context, String address) {
        if (context == null) return;
        try {
            Uri uri = Uri.parse(address);
            if (DocumentsContract.isTreeUri(uri))
                uri = DocumentsContract.buildTreeDocumentUri(uri.getAuthority(),
                    DocumentsContract.getTreeDocumentId(uri));
            context.getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (RuntimeException ignored) {
            // Some providers grant only temporary access, or Qt has already persisted the grant.
        }
    }

    private static native boolean reportScanProgress(long handle, int found);

    // Android's provider mapping, not a filename/size heuristic. Do not
    // assume a matching title refers to the same recording.
    private static String mediaIdentity(Context context, Uri uri) {
        if (Build.VERSION.SDK_INT < 29) return "";
        try {
            Uri media = "media".equals(uri.getAuthority()) ? uri
                : MediaStore.getMediaUri(context, uri);
            if (media == null || !"media".equals(media.getAuthority())) return "";
            return media.toString();
        } catch (RuntimeException error) {
            return "";
        }
    }

    /** Read the OS music index; no broad filesystem traversal or audio decoding. */
    public static String scanMediaStore(Context context, long handle) {
        if (context == null) return null;
        try {
            JSONArray result = new JSONArray();
            Set<Uri> volumes = new HashSet<>();
            if (Build.VERSION.SDK_INT >= 29) {
                for (String volume : MediaStore.getExternalVolumeNames(context))
                    volumes.add(MediaStore.Audio.Media.getContentUri(volume));
            } else {
                volumes.add(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI);
            }
            final String[] projection = {MediaStore.Audio.Media._ID, MediaStore.Audio.Media.DISPLAY_NAME,
                MediaStore.Audio.Media.TITLE, MediaStore.Audio.Media.ARTIST, MediaStore.Audio.Media.ALBUM,
                MediaStore.Audio.Media.DURATION, MediaStore.Audio.Media.SIZE, MediaStore.Audio.Media.DATE_MODIFIED};
            for (Uri volume : volumes) {
                if (handle != 0 && !reportScanProgress(handle, result.length())) return null;
                try (Cursor cursor = context.getContentResolver().query(volume, projection, null, null, null)) {
                    if (cursor == null) return null;
                    int visited = 0;
                    while (cursor.moveToNext()) {
                        if (handle != 0 && (++visited % 64 == 0) && !reportScanProgress(handle, result.length())) return null;
                        long id = cursor.getLong(0);
                        String name = cursor.getString(1);
                        if (name == null || name.isEmpty()) name = cursor.getString(2);
                        if (name == null || name.isEmpty()) name = "Audio " + id;
                        JSONObject row = new JSONObject();
                        Uri uri = ContentUris.withAppendedId(volume, id);
                        row.put("url", uri.toString());
                        row.put("identity", mediaIdentity(context, uri));
                        row.put("title", name);
                        row.put("tagTitle", cursor.getString(2));
                        row.put("artist", cursor.getString(3));
                        row.put("album", cursor.getString(4));
                        row.put("duration", cursor.getLong(5));
                        row.put("size", cursor.getLong(6));
                        row.put("modified", cursor.getLong(7) * 1000L);
                        result.put(row);
                    }
                }
            }
            if (handle != 0 && !reportScanProgress(handle, result.length())) return null;
            return result.toString();
        } catch (Exception error) {
            Log.w("YoungLionMusicPlayer", "Unable to read MediaStore audio index", error);
            return null;
        }
    }

    public static String scan(Context context, String address, boolean recursive, long handle) {
        if (context == null) return null;
        try {
            Uri selected = Uri.parse(address);
            if (!DocumentsContract.isTreeUri(selected)) return null;
            String treeId = DocumentsContract.getTreeDocumentId(selected);
            Uri tree = DocumentsContract.buildTreeDocumentUri(selected.getAuthority(), treeId);
            persistRead(context, tree.toString());
            String root = treeId;
            if (DocumentsContract.isDocumentUri(context, selected))
                root = DocumentsContract.getDocumentId(selected);
            ArrayDeque<String> pending = new ArrayDeque<>();
            HashSet<String> visited = new HashSet<>();
            HashSet<String> files = new HashSet<>();
            JSONArray result = new JSONArray();
            pending.add(root);
            final String[] projection = {Document.COLUMN_DOCUMENT_ID,
                Document.COLUMN_DISPLAY_NAME, Document.COLUMN_MIME_TYPE};
            int visitedRows = 0;
            while (!pending.isEmpty()) {
                if (handle != 0 && !reportScanProgress(handle, result.length())) return null;
                String directory = pending.removeFirst();
                if (!visited.add(directory)) continue;
                Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, directory);
                try (Cursor cursor = context.getContentResolver().query(children, projection, null, null, null)) {
                    if (cursor == null) return null;
                    while (cursor.moveToNext()) {
                        if (handle != 0 && (++visitedRows % 64 == 0) && !reportScanProgress(handle, result.length())) return null;
                        String id = cursor.getString(0);
                        String name = cursor.getString(1);
                        String mime = cursor.getString(2);
                        if (id == null || name == null) continue;
                        if (Document.MIME_TYPE_DIR.equals(mime)) {
                            if (recursive && !visited.contains(id)) pending.addLast(id);
                        } else if (AudioType.accepts(null, mime, name) && files.add(id)) {
                            Uri uri = DocumentsContract.buildDocumentUriUsingTree(tree, id);
                            JSONObject row = new JSONObject();
                            row.put("url", uri.toString());
                            row.put("title", name);
                            // Only official document providers have a supported mapping.
                            if ("com.android.externalstorage.documents".equals(uri.getAuthority()) ||
                                "com.android.providers.media.documents".equals(uri.getAuthority()))
                                row.put("identity", mediaIdentity(context,uri));
                            result.put(row);
                        }
                    }
                }
            }
            if (handle != 0 && !reportScanProgress(handle, result.length())) return null;
            return result.toString();
        } catch (Exception error) {
            Log.w("YoungLionMusicPlayer", "Unable to enumerate selected audio folder", error);
            return null;
        }
    }

    private static native void folderContentsChanged();
    private static final List<ContentObserver> folderObservers = new ArrayList<>();

    public static synchronized void clearFolderWatchers(Context context) {
        if (context == null) {
            folderObservers.clear();
            return;
        }
        for (ContentObserver observer : folderObservers) {
            try {
                context.getContentResolver().unregisterContentObserver(observer);
            } catch (RuntimeException ignored) {
            }
        }
        folderObservers.clear();
    }

    public static synchronized void watchFolders(Context context, String jsonUrls) {
        clearFolderWatchers(context);
        if (context == null || jsonUrls == null || jsonUrls.isEmpty()) return;
        try {
            JSONArray urls = new JSONArray(jsonUrls);
            if (urls.length() == 0) return;
            final Handler handler = new Handler(Looper.getMainLooper());
            final ContentObserver observer = new ContentObserver(handler) {
                @Override
                public void onChange(boolean selfChange) {
                    folderContentsChanged();
                }
                @Override
                public void onChange(boolean selfChange, Uri uri) {
                    folderContentsChanged();
                }
            };
            boolean registered = false;
            try {
                context.getContentResolver().registerContentObserver(
                    MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, true, observer);
                registered = true;
            } catch (RuntimeException ignored) {
            }
            for (int i = 0; i < urls.length(); ++i) {
                try {
                    Uri selected = Uri.parse(urls.getString(i));
                    if (!DocumentsContract.isTreeUri(selected)) continue;
                    String treeId = DocumentsContract.getTreeDocumentId(selected);
                    Uri tree = DocumentsContract.buildTreeDocumentUri(selected.getAuthority(), treeId);
                    String root = DocumentsContract.isDocumentUri(context, selected)
                        ? DocumentsContract.getDocumentId(selected) : treeId;
                    Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, root);
                    context.getContentResolver().registerContentObserver(children, true, observer);
                    registered = true;
                } catch (RuntimeException ignored) {
                }
            }
            if (registered) folderObservers.add(observer);
        } catch (Exception error) {
            Log.w("YoungLionMusicPlayer", "Unable to register folder observers", error);
        }
    }
}
