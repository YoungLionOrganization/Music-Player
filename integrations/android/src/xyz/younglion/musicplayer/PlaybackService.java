package xyz.younglion.musicplayer;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.BroadcastReceiver;
import android.content.IntentFilter;
import android.os.PowerManager;
import android.content.Intent;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.media.MediaMetadata;
import android.media.session.MediaSession;
import android.media.session.PlaybackState;
import android.os.Build;
import android.os.Handler;
import android.os.IBinder;
import android.graphics.Bitmap;
import android.os.Looper;
import android.os.SystemClock;
import android.util.Log;

public final class PlaybackService extends Service {
    private static final int PLAY = 1;
    private static final int PAUSE = 2;
    private static final int PREVIOUS = 3;
    private static final int NEXT = 4;
    private static final int SEEK = 5;
    private static final int STOP = 6;
    private static final int FOCUS_GRANTED = 7;
    private static final int FOCUS_DENIED = 8;
    private static final int FOCUS_INTERRUPTED = 9;

    private static final int NOTIFICATION = 1;
    private static final String CHANNEL = "playback";
    private static final String COMMAND = "transport";
    private static final Handler MAIN = new Handler(Looper.getMainLooper());

    // All session and service lifecycle operations run on the main Android looper.
    private static Controller controller;
    private static PlaybackService instance;
    private boolean foreground;
    private boolean stopping;

    private static native void nativeCommand(int command, long value, int generation);

    public static void install(Context context) {
        Context application = context.getApplicationContext();
        MAIN.post(() -> {
            if (controller == null)
                controller = new Controller(application);
        });
    }

    public static void update(String title, int state, long position, long duration, boolean hasTrack,
                              boolean seekable, boolean previous, boolean next, long request, int generation) {
        MAIN.post(() -> {
            if (controller != null)
                controller.update(title, state, position, duration, hasTrack, seekable, previous, next, request, generation);
        });
    }

    public static void updateDetails(int generation, String artist, String album, int[] pixels,
                                     int width, int height) {
        MAIN.post(() -> {
            Controller target = controller;
            if (target == null || !target.present || target.entryGeneration != generation) return;
            target.artist = artist;
            target.album = album;
            target.cover = pixels == null ? null :
                Bitmap.createBitmap(pixels, width, height, Bitmap.Config.ARGB_8888);
            target.publishMetadata();
            if (!target.startPending) target.updateNotification();
        });
    }

    public static void activityResumed() {
        MAIN.post(() -> {
            if (controller != null && instance == null && !controller.startPending) {
                controller.startAttempted = false;
                if (controller.present && controller.request != 0)
                    controller.startPlaybackService();
            }
        });
    }

    public static void close() {
        MAIN.post(() -> {
            if (controller != null) {
                controller.release();
                controller = null;
            }
        });
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        instance = this;
        Controller owner = controller;
        if (owner == null) {
            stopSelf(startId);
            return START_NOT_STICKY;
        }

        int command = intent == null ? 0 : intent.getIntExtra(COMMAND, 0);
        if (command != 0) {
            nativeCommand(command, 0, 0);
        } else {
            owner.startPending = false;
            // Satisfy startForegroundService even when pause arrived before onStartCommand.
            try {
                startForeground(NOTIFICATION, owner.notification());
                foreground = true;
            } catch (RuntimeException error) {
                Log.w("YoungLion", "Foreground playback promotion failed", error);
                nativeCommand(FOCUS_DENIED, owner.request, 0);
                stopSelf(startId);
                return START_NOT_STICKY;
            }
            if (owner.present) {
                owner.updateNotification();
                owner.updateAudioFocus();
                owner.updatePlaybackResources();
            } else {
                owner.removeNotification();
            }
        }
        return START_NOT_STICKY;
    }

    @Override
    public void onDestroy() {
        if (instance == this) {
            instance = null;
            if (controller != null) controller.updatePlaybackResources();
            if (stopping && controller != null && controller.present
                && controller.request != 0) {
                controller.startPlaybackService();
            }
        }
        super.onDestroy();
    }

    private void leaveForeground(boolean remove) {
        if (Build.VERSION.SDK_INT >= 24)
            stopForeground(remove ? STOP_FOREGROUND_REMOVE : STOP_FOREGROUND_DETACH);
        else
            stopForeground(remove);
        foreground = false;
    }

    private static final class Controller {
        final Context context;
        final NotificationManager notifications;
        final MediaSession session;
        final PendingIntent openPlayer;
        final AudioManager audioManager;
        AudioManager.OnAudioFocusChangeListener focusListener;
        AudioFocusRequest focusRequest;
        final PowerManager.WakeLock wakeLock;
        final BroadcastReceiver noisyReceiver;
        boolean noisyRegistered;
        boolean hasAudioFocus;
        boolean focusRequested;
        boolean interrupted;
        long request;
        int entryGeneration;
        boolean present;
        boolean startPending;
        boolean startAttempted;
        String title = "", artist = "", album = "";
        Bitmap cover;
        long duration;
        int state = PlaybackState.STATE_STOPPED;
        boolean previous;
        boolean next;

        Controller(Context context) {
            this.context = context;
            notifications = context.getSystemService(NotificationManager.class);
            audioManager = context.getSystemService(AudioManager.class);
            PowerManager power = context.getSystemService(PowerManager.class);
            wakeLock = power == null ? null : power.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "YoungLion:Playback");
            if (wakeLock != null) wakeLock.setReferenceCounted(false);
            noisyReceiver = new BroadcastReceiver() {
                @Override public void onReceive(Context ignored, Intent intent) {
                    if (AudioManager.ACTION_AUDIO_BECOMING_NOISY.equals(intent.getAction()) &&
                        request != 0) nativeCommand(FOCUS_DENIED, request, 0);
                }
            };
            if (Build.VERSION.SDK_INT >= 26) {
                notifications.createNotificationChannel(new NotificationChannel(
                    CHANNEL, context.getString(R.string.playback_channel), NotificationManager.IMPORTANCE_LOW));
            }
            Intent launch = context.getPackageManager().getLaunchIntentForPackage(context.getPackageName());
            openPlayer = launch == null ? null : PendingIntent.getActivity(context, 0, launch, PendingIntent.FLAG_IMMUTABLE);
            session = new MediaSession(context, "YoungLion");
            if (Build.VERSION.SDK_INT < 26) {
                session.setFlags(MediaSession.FLAG_HANDLES_MEDIA_BUTTONS
                    | MediaSession.FLAG_HANDLES_TRANSPORT_CONTROLS);
            }
            session.setSessionActivity(openPlayer);
            session.setPlaybackToLocal(new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
            session.setCallback(new MediaSession.Callback() {
                @Override public void onPlay() { nativeCommand(PLAY, 0, 0); }
                @Override public void onPause() { nativeCommand(PAUSE, 0, 0); }
                @Override public void onSkipToPrevious() { nativeCommand(PREVIOUS, 0, 0); }
                @Override public void onSkipToNext() { nativeCommand(NEXT, 0, 0); }
                @Override public void onSeekTo(long position) { nativeCommand(SEEK, position, entryGeneration); }
                @Override public void onStop() { nativeCommand(STOP, 0, 0); }
            }, MAIN);
        }

        void update(String title, int state, long position, long duration, boolean hasTrack,
                    boolean seekable, boolean previous, boolean next, long request, int generation) {
            if (this.request != request) abandonAudioFocus();
            this.request = request;
            boolean changedEntry = entryGeneration != generation;
            if (changedEntry) {
                artist = album = "";
                cover = null;
            }
            entryGeneration = generation;
            if (!hasTrack) {
                if (present)
                    removeNotification();
                return;
            }

            boolean playing = request != 0;
            if (!playing && !present)
                return;

            boolean metadataChanged = changedEntry || !present || !this.title.equals(title) || this.duration != duration;
            boolean notificationChanged = metadataChanged || this.state != state
                || this.previous != previous || this.next != next;
            this.title = title;
            this.duration = duration;
            this.state = state;
            this.previous = previous;
            this.next = next;
            present = true;

            if (metadataChanged) publishMetadata();

            long actions = PlaybackState.ACTION_PLAY | PlaybackState.ACTION_PAUSE
                | PlaybackState.ACTION_PLAY_PAUSE | PlaybackState.ACTION_STOP;
            if (seekable)
                actions |= PlaybackState.ACTION_SEEK_TO;
            if (previous)
                actions |= PlaybackState.ACTION_SKIP_TO_PREVIOUS;
            if (next)
                actions |= PlaybackState.ACTION_SKIP_TO_NEXT;
            session.setPlaybackState(new PlaybackState.Builder().setActions(actions)
                .setState(state, position, state == PlaybackState.STATE_PLAYING ? 1.0f : 0.0f, SystemClock.elapsedRealtime()).build());
            if (!session.isActive())
                session.setActive(true);

            if (playing && instance == null && !startPending && !startAttempted)
                startPlaybackService();
            if (!playing)
                startAttempted = false;
            if (notificationChanged && !startPending)
                updateNotification();
            updateAudioFocus();
            updatePlaybackResources();
        }

        void publishMetadata() {
            MediaMetadata.Builder metadata = new MediaMetadata.Builder()
                .putString(MediaMetadata.METADATA_KEY_TITLE, title)
                .putString(MediaMetadata.METADATA_KEY_DISPLAY_TITLE, title)
                .putString(MediaMetadata.METADATA_KEY_ARTIST, artist)
                .putString(MediaMetadata.METADATA_KEY_ALBUM, album);
            if (duration > 0) metadata.putLong(MediaMetadata.METADATA_KEY_DURATION, duration);
            if (cover != null) metadata.putBitmap(MediaMetadata.METADATA_KEY_ALBUM_ART, cover);
            session.setMetadata(metadata.build());
        }

        private void updatePlaybackResources() {
            boolean playing = present && request != 0;
            boolean foregroundPlaying = playing && !interrupted && instance != null && instance.foreground;
            if (wakeLock != null) {
                if (foregroundPlaying && !wakeLock.isHeld()) wakeLock.acquire();
                else if (!foregroundPlaying && wakeLock.isHeld()) wakeLock.release();
            }
            if (playing && !noisyRegistered) {
                IntentFilter filter = new IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY);
                if (Build.VERSION.SDK_INT >= 33)
                    context.registerReceiver(noisyReceiver,filter,Context.RECEIVER_NOT_EXPORTED);
                else context.registerReceiver(noisyReceiver,filter);
                noisyRegistered = true;
            } else if (!playing && noisyRegistered) {
                context.unregisterReceiver(noisyReceiver);
                noisyRegistered = false;
            }
        }

        private void onAudioFocusChanged(int change) {
            // Android 8 and newer can duck and restore volume itself.
            boolean duckOnLegacyAndroid = Build.VERSION.SDK_INT < 26
                && change == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK;
            if (change == AudioManager.AUDIOFOCUS_GAIN && interrupted) {
                interrupted = false;
                hasAudioFocus = true;
                nativeCommand(FOCUS_GRANTED, request, 0);
            } else if (change == AudioManager.AUDIOFOCUS_LOSS && (hasAudioFocus || interrupted)) {
                interrupted = false;
                hasAudioFocus = false;
                nativeCommand(FOCUS_DENIED, request, 0);
            } else if (hasAudioFocus && (duckOnLegacyAndroid ||
                       change == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT)) {
                interrupted = true;
                hasAudioFocus = false;
                nativeCommand(FOCUS_INTERRUPTED, request, 0);
            }
        }

        private void ensureNormalMediaRouting() {
            if (audioManager == null)
                return;
            try {
                if (AudioRouting.shouldResetToNormalMode(audioManager.getMode()))
                    audioManager.setMode(AudioRouting.preferredMediaMode());
                if (Build.VERSION.SDK_INT < 31) {
                    if (audioManager.isBluetoothScoOn() && !AudioRouting.shouldEnableBluetoothSco()) {
                        audioManager.stopBluetoothSco();
                        audioManager.setBluetoothScoOn(false);
                    }
                    if (audioManager.isSpeakerphoneOn() && !AudioRouting.shouldEnableSpeakerphone()) {
                        audioManager.setSpeakerphoneOn(false);
                    }
                } else {
                    audioManager.clearCommunicationDevice();
                }
            } catch (RuntimeException error) {
                Log.w("YoungLion", "Could not reset audio routing to normal media mode", error);
            }
        }

        void updateAudioFocus() {
            if (request == 0) {
                abandonAudioFocus();
                return;
            }
            if (startPending || focusRequested) return;
            if (instance == null || !instance.foreground || instance.stopping) {
                nativeCommand(FOCUS_DENIED, request, 0);
                return;
            }
            ensureNormalMediaRouting();
            final long token = request;
            focusListener = change -> {
                if (token == request) onAudioFocusChanged(change);
            };
            focusRequest = Build.VERSION.SDK_INT >= 26
                ? new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
                    .setAudioAttributes(new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_MEDIA)
                        .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
                    .setOnAudioFocusChangeListener(focusListener, MAIN)
                    .build()
                : null;
            focusRequested = true;
            try {
                int result = Build.VERSION.SDK_INT >= 26
                    ? audioManager.requestAudioFocus(focusRequest)
                    : audioManager.requestAudioFocus(focusListener, AudioManager.STREAM_MUSIC,
                                                     AudioManager.AUDIOFOCUS_GAIN);
                hasAudioFocus = result == AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
            } catch (RuntimeException error) {
                Log.w("YoungLion", "Audio focus request failed", error);
                hasAudioFocus = false;
            }
            nativeCommand(hasAudioFocus ? FOCUS_GRANTED : FOCUS_DENIED, token, 0);
        }

        private void abandonAudioFocus() {
            if (!focusRequested)
                return;
            focusRequested = false;
            interrupted = false;
            hasAudioFocus = false;
            if (Build.VERSION.SDK_INT >= 26)
                audioManager.abandonAudioFocusRequest(focusRequest);
            else
                audioManager.abandonAudioFocus(focusListener);
        }

        void startPlaybackService() {
            startAttempted = true;
            try {
                Intent service = new Intent(context, PlaybackService.class);
                if (Build.VERSION.SDK_INT >= 26)
                    context.startForegroundService(service);
                else
                    context.startService(service);
                startPending = true;
            } catch (RuntimeException exception) {
                // The app may have moved to the background before it could promote the service.
                Log.w("YoungLion", "Could not start the playback foreground service", exception);
            }
        }

        void updateNotification() {
            Notification notification = notification();
            if (instance != null && !instance.stopping) {
                if (request != 0 && !instance.foreground) {
                    try {
                        instance.startForeground(NOTIFICATION, notification);
                        instance.foreground = true;
                    } catch (RuntimeException error) {
                        Log.w("YoungLion", "Unable to resume foreground playback", error);
                        nativeCommand(FOCUS_DENIED, request, 0);
                    }
                    return;
                }
                if (request == 0 && instance.foreground)
                    instance.leaveForeground(false);
            }
            notifications.notify(NOTIFICATION, notification);
        }

        Notification notification() {
            Notification.Builder builder = Build.VERSION.SDK_INT >= 26
                ? new Notification.Builder(context, CHANNEL) : new Notification.Builder(context);
            boolean playing = request != 0;
            builder.setSmallIcon(R.drawable.ic_music_player)
                .setContentTitle(title)
                .setContentText(artist)
                .setLargeIcon(cover)
                .setContentIntent(openPlayer)
                .setCategory(Notification.CATEGORY_TRANSPORT)
                .setOngoing(playing)
                .setOnlyAlertOnce(true)
                .setShowWhen(false)
                .setVisibility(Notification.VISIBILITY_PUBLIC);

            int[] compactActions = new int[1 + (previous ? 1 : 0) + (next ? 1 : 0)];
            for (int index = 0; index < compactActions.length; ++index)
                compactActions[index] = index;
            if (previous)
                addAction(builder, PREVIOUS, android.R.drawable.ic_media_previous, R.string.playback_previous);
            if (playing)
                addAction(builder, PAUSE, android.R.drawable.ic_media_pause, R.string.playback_pause);
            else
                addAction(builder, PLAY, android.R.drawable.ic_media_play, R.string.playback_play);
            if (next)
                addAction(builder, NEXT, android.R.drawable.ic_media_next, R.string.playback_next);
            return builder.setStyle(new Notification.MediaStyle().setMediaSession(session.getSessionToken())
                .setShowActionsInCompactView(compactActions)).build();
        }

        void addAction(Notification.Builder builder, int command, int icon, int label) {
            Intent intent = new Intent(context, PlaybackService.class).putExtra(COMMAND, command);
            PendingIntent pending = PendingIntent.getService(context, command, intent, PendingIntent.FLAG_IMMUTABLE);
            builder.addAction(new Notification.Action.Builder(icon, context.getString(label), pending).build());
        }

        void removeNotification() {
            present = false;
            startAttempted = false;
            abandonAudioFocus();
            session.setActive(false);
            session.setMetadata(null);
            cover = null;
            artist = album = "";
            if (instance != null) {
                if (instance.foreground)
                    instance.leaveForeground(true);
                instance.stopping = true;
                instance.stopSelf();
            }
            updatePlaybackResources();
            notifications.cancel(NOTIFICATION);
        }

        void release() {
            removeNotification();
            session.release();
        }
    }
}
