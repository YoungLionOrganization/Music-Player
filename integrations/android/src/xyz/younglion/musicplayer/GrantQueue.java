package xyz.younglion.musicplayer;

import java.util.HashSet;
import java.util.Set;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.function.Consumer;

/** Coalesces in-flight permission requests without changing playback order. */
final class GrantQueue implements AutoCloseable {
    private final ThreadPoolExecutor worker = new ThreadPoolExecutor(
        1, 1, 10, TimeUnit.SECONDS, new ArrayBlockingQueue<>(512));
    private final Set<String> pending = new HashSet<>();
    private final Consumer<String> grant;

    GrantQueue(Consumer<String> grant) {
        this.grant = grant;
        worker.allowCoreThreadTimeOut(true);
    }

    synchronized boolean submit(String key) {
        if (pending.contains(key)) return true;
        if (pending.size() >= 512 || worker.isShutdown()) return false;
        pending.add(key);
        worker.execute(() -> {
            try {
                grant.accept(key);
            } finally {
                synchronized (GrantQueue.this) { pending.remove(key); }
            }
        });
        return true;
    }

    @Override public synchronized void close() { worker.shutdown(); }
}
