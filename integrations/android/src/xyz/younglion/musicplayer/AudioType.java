package xyz.younglion.musicplayer;

import java.util.Arrays;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;

final class AudioType {
    private static final Set<String> EXTENSIONS = new HashSet<>(Arrays.asList(
        "mp3", "flac", "ogg", "oga", "opus", "wav", "wave", "m4a", "aac", "wma",
        "aiff", "aif", "alac", "mka", "ac3", "ape", "wv"));

    private static boolean audio(String type) {
        return type != null && (type.startsWith("audio/") || type.equals("application/ogg"));
    }

    static boolean accepts(String supplied, String resolved, String name) {
        if (audio(resolved)) return true;
        if ((resolved == null || resolved.isEmpty() || resolved.equals("application/octet-stream")
                || resolved.equals("*/*")) && audio(supplied)) return true;
        int dot = name == null ? -1 : name.lastIndexOf('.');
        return dot >= 0 && EXTENSIONS.contains(name.substring(dot + 1).toLowerCase(Locale.ROOT));
    }
}
