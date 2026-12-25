package xyz.younglion.musicplayer;

import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

public final class GrantQueueTest {
    public static void main(String[] args) throws Exception {
        CountDownLatch started = new CountDownLatch(1);
        CountDownLatch release = new CountDownLatch(1);
        CountDownLatch complete = new CountDownLatch(400);
        List<String> observed = new ArrayList<>();
        GrantQueue queue = new GrantQueue(key -> {
            started.countDown();
            try {
                if (!release.await(3, TimeUnit.SECONDS)) throw new AssertionError("Blocked submitter");
            } catch (InterruptedException e) {
                throw new AssertionError(e);
            }
            observed.add(key);
            complete.countDown();
        });
        try {
            queue.submit("0");
            if (!started.await(2, TimeUnit.SECONDS)) throw new AssertionError("Worker missing");
            for (int i = 0; i < 400; ++i) {
                if (!queue.submit(Integer.toString(i)) || !queue.submit(Integer.toString(i)))
                    throw new AssertionError("Dropped document");
            }
            release.countDown();
            if (!complete.await(3, TimeUnit.SECONDS)) throw new AssertionError("Missing requests");
        } finally {
            queue.close();
        }
        if (observed.size() != 400) throw new AssertionError("Duplicate grants");
        for (int i = 0; i < 400; ++i)
            if (!Integer.toString(i).equals(observed.get(i))) throw new AssertionError("Wrong order");
    }
}
