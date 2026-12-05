package xyz.younglion.musicplayer;

import android.Manifest;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Build;
import android.net.Uri;
import android.os.Bundle;
import java.util.ArrayDeque;
import org.qtproject.qt.android.bindings.QtActivity;

public class MusicPlayerActivity extends QtActivity {
    private static final ArrayDeque<String> pendingAudio = new ArrayDeque<>();
    private static boolean audioOpeningEnabled;
    private static final int MUSIC_PERMISSION_REQUEST = 0x594c;
    private boolean musicPermissionPending;

    private static String musicPermission() {
        return Build.VERSION.SDK_INT >= 33 ? Manifest.permission.READ_MEDIA_AUDIO
            : Manifest.permission.READ_EXTERNAL_STORAGE;
    }

    public static void requestMusicAccess(Context context) {
        if (!(context instanceof MusicPlayerActivity)) {
            musicAccessResult(false);
            return;
        }
        MusicPlayerActivity activity = (MusicPlayerActivity) context;
        activity.runOnUiThread(() -> {
            String permission = musicPermission();
            if (Build.VERSION.SDK_INT < 23 || activity.checkSelfPermission(permission) == PackageManager.PERMISSION_GRANTED) {
                musicAccessResult(true);
            } else if (!activity.musicPermissionPending) {
                activity.musicPermissionPending = true;
                try {
                    activity.requestPermissions(new String[] {permission}, MUSIC_PERMISSION_REQUEST);
                } catch (RuntimeException error) {
                    activity.musicPermissionPending = false;
                    musicAccessResult(false);
                }
            }
        });
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(requestCode, permissions, results);
        if (requestCode == MUSIC_PERMISSION_REQUEST) {
            musicPermissionPending = false;
            musicAccessResult(results.length > 0 && results[0] == PackageManager.PERMISSION_GRANTED);
        }
    }

    private static native void musicAccessResult(boolean granted);

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        if (savedInstanceState == null)
            receiveAudio(getIntent());
    }

    @Override
    public void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        receiveAudio(intent);
    }

    private void receiveAudio(Intent intent) {
        if (intent == null || !Intent.ACTION_VIEW.equals(intent.getAction()))
            return;
        Uri uri = intent.getData();
        if (uri == null || !"content".equals(uri.getScheme()) || uri.getAuthority() == null)
            return;

        String type = intent.getType();
        try {
            if (type == null)
                type = getContentResolver().getType(uri);
        } catch (SecurityException ignored) {
            return;
        }
        if (type == null || !type.startsWith("audio/"))
            return;

        int readGrant = Intent.FLAG_GRANT_READ_URI_PERMISSION;
        int persistableGrant = Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION;
        if ((intent.getFlags() & (readGrant | persistableGrant)) == (readGrant | persistableGrant)) {
            try {
                getContentResolver().takePersistableUriPermission(uri, readGrant);
            } catch (SecurityException ignored) {
                // The provider may still grant enough access for this playback session.
            }
        }
        enqueueAudio(uri.toString());
    }

    private static synchronized void enqueueAudio(String uri) {
        if (audioOpeningEnabled)
            openAudio(uri);
        else
            pendingAudio.addLast(uri);
    }

    static synchronized void enableAudioOpening() {
        audioOpeningEnabled = true;
        while (!pendingAudio.isEmpty())
            openAudio(pendingAudio.removeFirst());
    }

    private static native void openAudio(String uri);
}
