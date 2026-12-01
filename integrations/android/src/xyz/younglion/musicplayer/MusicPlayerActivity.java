package xyz.younglion.musicplayer;

import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import java.util.ArrayDeque;
import org.qtproject.qt.android.bindings.QtActivity;

public class MusicPlayerActivity extends QtActivity {
    private static final ArrayDeque<String> pendingAudio = new ArrayDeque<>();
    private static boolean audioOpeningEnabled;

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
