package org.qtproject.qt.android.multimedia;

import android.content.Context;
import android.media.AudioDeviceCallback;
import android.media.AudioDeviceInfo;
import android.media.AudioManager;
import android.media.MediaRecorder;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import java.util.ArrayList;
import java.util.Arrays;
import xyz.younglion.musicplayer.AudioRouting;

/**
 * Media-safe replacement for Qt 6.8.3's QtAudioDeviceManager.
 *
 * Qt's stock implementation switches AudioManager into MODE_IN_COMMUNICATION,
 * calls startBluetoothSco() for Bluetooth A2DP outputs on API < 31, and pins
 * setSpeakerphoneOn(true) when the built-in speaker was active. That breaks
 * stereo Bluetooth A2DP routing on devices such as Samsung Galaxy A10 (API 30).
 *
 * Keep every package/class/method signature identical to Qt6AndroidMultimedia.jar
 * so libQt6Multimedia JNI lookups remain intact while letting Android's
 * AudioPolicyManager route USAGE_MEDIA / STREAM_MUSIC naturally.
 */
class QtAudioDeviceManager {
    private static AudioManager m_audioManager = null;
    private static final AudioDevicesReceiver m_audioDevicesReceiver = new AudioDevicesReceiver();
    private static final Handler handler = new Handler(Looper.getMainLooper());

    static native void onAudioInputDevicesUpdated();

    static native void onAudioOutputDevicesUpdated();

    static void setContext(Context context) {
        if (context == null) {
            m_audioManager = null;
            return;
        }
        m_audioManager = (AudioManager) context.getSystemService(Context.AUDIO_SERVICE);
        ensureMediaPlaybackRouting();
    }

    static void registerAudioHeadsetStateReceiver() {
        if (m_audioManager != null)
            m_audioManager.registerAudioDeviceCallback(m_audioDevicesReceiver, handler);
    }

    static void unregisterAudioHeadsetStateReceiver() {
        if (m_audioManager != null)
            m_audioManager.unregisterAudioDeviceCallback(m_audioDevicesReceiver);
    }

    public static void ensureMediaPlaybackRouting() {
        AudioManager manager = m_audioManager;
        if (manager == null)
            return;
        try {
            if (AudioRouting.shouldResetToNormalMode(manager.getMode()))
                manager.setMode(AudioRouting.preferredMediaMode());
            if (Build.VERSION.SDK_INT < 31) {
                if (manager.isBluetoothScoOn() && !AudioRouting.shouldEnableBluetoothSco()) {
                    manager.stopBluetoothSco();
                    manager.setBluetoothScoOn(false);
                }
                if (manager.isSpeakerphoneOn() && !AudioRouting.shouldEnableSpeakerphone()) {
                    manager.setSpeakerphoneOn(false);
                }
            } else {
                manager.clearCommunicationDevice();
            }
        } catch (RuntimeException ignored) {
            // Never block media playback if a vendor AudioManager rejects a reset.
        }
    }

    private static void updateDeviceList() {
        ensureMediaPlaybackRouting();
        onAudioInputDevicesUpdated();
        onAudioOutputDevicesUpdated();
    }

    private static String[] getAudioOutputDevices() {
        return getAudioDevices(AudioManager.GET_DEVICES_OUTPUTS);
    }

    private static String[] getAudioInputDevices() {
        return getAudioDevices(AudioManager.GET_DEVICES_INPUTS);
    }

    private static String[] getAudioDevices(int type) {
        ArrayList<String> list = new ArrayList<>();
        AudioManager manager = m_audioManager;
        if (manager == null || Build.VERSION.SDK_INT < 23)
            return list.toArray(new String[0]);

        AudioDeviceInfo[] devices = manager.getDevices(type);
        if (devices == null)
            return list.toArray(new String[0]);

        if (type == AudioManager.GET_DEVICES_OUTPUTS) {
            Arrays.sort(devices, (a, b) -> AudioRouting.compareOutputTypes(a.getType(), b.getType()));
        }

        boolean builtInMicAdded = false;
        boolean bluetoothMediaAdded = false;
        String unknown = AudioRouting.deviceTypeLabel(0);
        for (AudioDeviceInfo device : devices) {
            int deviceType = device.getType();
            String label = AudioRouting.deviceTypeLabel(deviceType);
            if (unknown.equals(label))
                continue;
            if (deviceType == AudioRouting.TYPE_BUILTIN_MIC) {
                if (builtInMicAdded)
                    continue;
                builtInMicAdded = true;
            } else if (type == AudioManager.GET_DEVICES_OUTPUTS && AudioRouting.isBluetoothMediaDevice(deviceType)) {
                // Keep A2DP/BLE distinct from SCO and expose at most one active media BT route.
                if (bluetoothMediaAdded)
                    continue;
                bluetoothMediaAdded = true;
            }
            CharSequence product = device.getProductName();
            list.add(device.getId() + ":" + label + " (" + (product == null ? "" : product.toString()) + ")");
        }
        return list.toArray(new String[0]);
    }

    private static boolean setAudioOutput(int id) {
        AudioManager manager = m_audioManager;
        if (manager == null)
            return false;
        ensureMediaPlaybackRouting();
        if (Build.VERSION.SDK_INT < 23)
            return false;
        AudioDeviceInfo[] devices = manager.getDevices(AudioManager.GET_DEVICES_OUTPUTS);
        if (devices == null)
            return false;
        for (AudioDeviceInfo device : devices) {
            if (device.getId() == id) {
                return AudioRouting.isSupportedOutputType(device.getType());
            }
        }
        return false;
    }

    private static boolean setAudioInput(MediaRecorder recorder, int id) {
        return false;
    }

    private static void setInputMuted(boolean muted) {
        // Music player never captures microphone input.
    }

    private static boolean isMicrophoneMute() {
        return m_audioManager != null && m_audioManager.isMicrophoneMute();
    }

    private static void startSoundStreaming(int inputId, int outputId) {
        // Unused by music playback; intentionally no-op to avoid AudioRecord / SCO activation.
    }

    private static void stopSoundStreaming() {
        // Unused by music playback.
    }

    private static final class AudioDevicesReceiver extends AudioDeviceCallback {
        @Override
        public void onAudioDevicesAdded(AudioDeviceInfo[] addedDevices) {
            updateDeviceList();
        }

        @Override
        public void onAudioDevicesRemoved(AudioDeviceInfo[] removedDevices) {
            updateDeviceList();
        }
    }
}
