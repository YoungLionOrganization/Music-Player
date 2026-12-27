package xyz.younglion.musicplayer;

import android.content.Context;
import android.net.wifi.WifiManager;

/** One lock per open Wi-Fi discovery socket. Manual TCP needs no multicast. */
public final class LinkMulticast {
    private LinkMulticast() {}

    public static WifiManager.MulticastLock acquire(Context context) {
        try {
            WifiManager wifi = (WifiManager) context.getApplicationContext()
                    .getSystemService(Context.WIFI_SERVICE);
            if (wifi == null) return null;
            WifiManager.MulticastLock lock = wifi.createMulticastLock("YoungLion.LocalLink");
            lock.setReferenceCounted(false);
            lock.acquire();
            return lock;
        } catch (SecurityException | IllegalStateException denied) {
            return null;
        }
    }
}
