package xyz.younglion.musicplayer;

public final class AudioRoutingTest {
    public static void main(String[] args) {
        // Wired and USB headsets beat Bluetooth A2DP, which beats speaker, which beats SCO.
        check(AudioRouting.compareOutputTypes(AudioRouting.TYPE_WIRED_HEADPHONES, AudioRouting.TYPE_BLUETOOTH_A2DP) < 0,
            "wired headphones should beat A2DP");
        check(AudioRouting.compareOutputTypes(AudioRouting.TYPE_USB_HEADSET, AudioRouting.TYPE_BLUETOOTH_A2DP) < 0,
            "USB headset should beat A2DP");
        check(AudioRouting.compareOutputTypes(AudioRouting.TYPE_BLUETOOTH_A2DP, AudioRouting.TYPE_BUILTIN_SPEAKER) < 0,
            "A2DP should beat built-in speaker");
        check(AudioRouting.compareOutputTypes(AudioRouting.TYPE_BLE_HEADSET, AudioRouting.TYPE_BUILTIN_SPEAKER) < 0,
            "BLE headset should beat built-in speaker");
        check(AudioRouting.compareOutputTypes(AudioRouting.TYPE_BLE_SPEAKER, AudioRouting.TYPE_BUILTIN_SPEAKER) < 0,
            "BLE speaker should beat built-in speaker");
        check(AudioRouting.compareOutputTypes(AudioRouting.TYPE_BUILTIN_SPEAKER, AudioRouting.TYPE_BLUETOOTH_SCO) < 0,
            "built-in speaker should beat mono call SCO");
        check(AudioRouting.compareOutputTypes(AudioRouting.TYPE_BLUETOOTH_A2DP, AudioRouting.TYPE_BLUETOOTH_SCO) < 0,
            "A2DP should beat mono call SCO");

        // Bluetooth media device detection excludes SCO so SCO cannot hide A2DP.
        check(AudioRouting.isBluetoothMediaDevice(AudioRouting.TYPE_BLUETOOTH_A2DP), "A2DP is media BT");
        check(AudioRouting.isBluetoothMediaDevice(AudioRouting.TYPE_BLE_HEADSET), "BLE headset is media BT");
        check(AudioRouting.isBluetoothMediaDevice(AudioRouting.TYPE_BLE_SPEAKER), "BLE speaker is media BT");
        check(!AudioRouting.isBluetoothMediaDevice(AudioRouting.TYPE_BLUETOOTH_SCO), "SCO must not hide A2DP");

        // Supported output types include USB headset and BLE audio.
        check(AudioRouting.isSupportedOutputType(AudioRouting.TYPE_BLUETOOTH_A2DP), "A2DP supported");
        check(AudioRouting.isSupportedOutputType(AudioRouting.TYPE_USB_HEADSET), "USB headset supported");
        check(AudioRouting.isSupportedOutputType(AudioRouting.TYPE_BLE_HEADSET), "BLE headset supported");
        check(AudioRouting.isSupportedOutputType(AudioRouting.TYPE_BLE_SPEAKER), "BLE speaker supported");
        check(AudioRouting.isSupportedOutputType(AudioRouting.TYPE_BUILTIN_SPEAKER), "speaker supported");
        check(!AudioRouting.isSupportedOutputType(AudioRouting.TYPE_BUILTIN_MIC), "mic is not an output");

        // Music playback policy must stay in MODE_NORMAL with no SCO / speakerphone lock.
        check(AudioRouting.preferredMediaMode() == AudioRouting.MODE_NORMAL, "media mode must be NORMAL");
        check(!AudioRouting.shouldEnableBluetoothSco(), "SCO must stay disabled");
        check(!AudioRouting.shouldEnableSpeakerphone(), "speakerphone lock must stay disabled");
        check(AudioRouting.shouldResetToNormalMode(AudioRouting.MODE_IN_COMMUNICATION),
            "reset MODE_IN_COMMUNICATION to NORMAL");
        check(!AudioRouting.shouldResetToNormalMode(2), "do not interrupt active phone call MODE_IN_CALL");
        check(!AudioRouting.shouldResetToNormalMode(1), "do not interrupt ringtone MODE_RINGTONE");
        check(!AudioRouting.shouldResetToNormalMode(AudioRouting.MODE_NORMAL), "already NORMAL");
    }

    private static void check(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
}
