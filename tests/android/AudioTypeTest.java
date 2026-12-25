package xyz.younglion.musicplayer;

public final class AudioTypeTest {
    public static void main(String[] args) {
        check(true, "application/octet-stream", "audio/mpeg", null);
        check(true, null, "application/ogg", "123");
        check(true, "application/ogg", null, null);
        check(true, null, null, "Song.MP3");
        check(true, "text/plain", "audio/flac", null);
        check(false, "audio/mpeg", "image/png", "cover.png");
        check(false, "application/octet-stream", null, "bad.mp3.zip");
        check(false, null, null, null);
    }

    private static void check(boolean expected, String supplied, String resolved, String name) {
        if (AudioType.accepts(supplied, resolved, name) != expected)
            throw new AssertionError(supplied + " / " + resolved + " / " + name);
    }
}
