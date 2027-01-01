package xyz.younglion.musicplayer;

/**
 * Pure media-playback routing policy shared by Android audio components.
 * Keeps music on USAGE_MEDIA / STREAM_MUSIC instead of forcing Bluetooth SCO
 * or MODE_IN_COMMUNICATION.
 */
public final class AudioRouting {
    public static final int MODE_NORMAL = 0;
    public static final int MODE_IN_COMMUNICATION = 3;

    // android.media.AudioDeviceInfo type constants.
    public static final int TYPE_BUILTIN_EARPIECE = 1;
    public static final int TYPE_BUILTIN_SPEAKER = 2;
    public static final int TYPE_WIRED_HEADSET = 3;
    public static final int TYPE_WIRED_HEADPHONES = 4;
    public static final int TYPE_LINE_ANALOG = 5;
    public static final int TYPE_LINE_DIGITAL = 6;
    public static final int TYPE_BLUETOOTH_SCO = 7;
    public static final int TYPE_BLUETOOTH_A2DP = 8;
    public static final int TYPE_HDMI = 9;
    public static final int TYPE_HDMI_ARC = 10;
    public static final int TYPE_USB_DEVICE = 11;
    public static final int TYPE_USB_ACCESSORY = 12;
    public static final int TYPE_DOCK = 13;
    public static final int TYPE_FM = 14;
    public static final int TYPE_BUILTIN_MIC = 15;
    public static final int TYPE_FM_TUNER = 16;
    public static final int TYPE_TV_TUNER = 17;
    public static final int TYPE_AUX_LINE = 19;
    public static final int TYPE_IP = 20;
    public static final int TYPE_BUS = 21;
    public static final int TYPE_USB_HEADSET = 22;
    public static final int TYPE_HEARING_AID = 23;
    public static final int TYPE_BLE_HEADSET = 26;
    public static final int TYPE_BLE_SPEAKER = 27;
    public static final int TYPE_HDMI_EARC = 29;

    private AudioRouting() {}

    public static int outputPriority(int type) {
        switch (type) {
            case TYPE_WIRED_HEADSET:
            case TYPE_WIRED_HEADPHONES:
            case TYPE_USB_HEADSET:
                return 1;
            case TYPE_BLUETOOTH_A2DP:
            case TYPE_BLE_HEADSET:
            case TYPE_BLE_SPEAKER:
                return 2;
            case TYPE_USB_DEVICE:
            case TYPE_USB_ACCESSORY:
            case TYPE_HEARING_AID:
            case TYPE_HDMI:
            case TYPE_HDMI_ARC:
            case TYPE_HDMI_EARC:
                return 3;
            case TYPE_BUILTIN_SPEAKER:
                return 4;
            case TYPE_BLUETOOTH_SCO:
                // Never prefer mono 8 kHz call SCO over A2DP/wired/speaker for music.
                return 5;
            default:
                return 6;
        }
    }

    public static int compareOutputTypes(int leftType, int rightType) {
        return Integer.compare(outputPriority(leftType), outputPriority(rightType));
    }

    public static boolean isBluetoothMediaDevice(int type) {
        return type == TYPE_BLUETOOTH_A2DP
            || type == TYPE_BLE_HEADSET
            || type == TYPE_BLE_SPEAKER;
    }

    public static boolean isSupportedOutputType(int type) {
        switch (type) {
            case TYPE_BUILTIN_EARPIECE:
            case TYPE_BUILTIN_SPEAKER:
            case TYPE_WIRED_HEADSET:
            case TYPE_WIRED_HEADPHONES:
            case TYPE_BLUETOOTH_SCO:
            case TYPE_BLUETOOTH_A2DP:
            case TYPE_HDMI:
            case TYPE_HDMI_ARC:
            case TYPE_USB_DEVICE:
            case TYPE_USB_ACCESSORY:
            case TYPE_USB_HEADSET:
            case TYPE_HEARING_AID:
            case TYPE_BLE_HEADSET:
            case TYPE_BLE_SPEAKER:
            case TYPE_HDMI_EARC:
                return true;
            default:
                return false;
        }
    }

    public static boolean shouldResetToNormalMode(int currentMode) {
        return currentMode == MODE_IN_COMMUNICATION;
    }

    public static boolean shouldEnableBluetoothSco() {
        return false;
    }

    public static boolean shouldEnableSpeakerphone() {
        return false;
    }

    public static int preferredMediaMode() {
        return MODE_NORMAL;
    }

    public static String deviceTypeLabel(int type) {
        switch (type) {
            case TYPE_BUILTIN_EARPIECE: return "Built in earpiece";
            case TYPE_BUILTIN_SPEAKER: return "Built in speaker";
            case TYPE_WIRED_HEADSET: return "Wired headset";
            case TYPE_WIRED_HEADPHONES: return "Wired headphones";
            case TYPE_LINE_ANALOG: return "Line analog";
            case TYPE_LINE_DIGITAL: return "Line digital";
            case TYPE_BLUETOOTH_SCO: return "Bluetooth SCO";
            case TYPE_BLUETOOTH_A2DP: return "Bluetooth";
            case TYPE_HDMI: return "HDMI";
            case TYPE_HDMI_ARC: return "HDMI ARC";
            case TYPE_HDMI_EARC: return "HDMI eARC";
            case TYPE_USB_DEVICE: return "USB audio";
            case TYPE_USB_ACCESSORY: return "USB accessory";
            case TYPE_USB_HEADSET: return "USB headset";
            case TYPE_DOCK: return "Dock";
            case TYPE_FM: return "FM";
            case TYPE_BUILTIN_MIC: return "Built in microphone";
            case TYPE_FM_TUNER: return "FM TUNER";
            case TYPE_TV_TUNER: return "TV tuner";
            case TYPE_AUX_LINE: return "AUX Line";
            case TYPE_IP: return "IP";
            case TYPE_BUS: return "Bus";
            case TYPE_HEARING_AID: return "Hearing aid";
            case TYPE_BLE_HEADSET: return "Bluetooth LE headset";
            case TYPE_BLE_SPEAKER: return "Bluetooth LE speaker";
            default: return "Unknown-Type";
        }
    }
}
