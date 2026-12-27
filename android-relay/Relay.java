package lan.relay;

import android.app.Notification;
import android.content.Context;
import android.content.pm.PackageManager;
import android.os.Bundle;
import android.service.notification.NotificationListenerService;
import android.service.notification.StatusBarNotification;
import android.util.Log;
import java.net.*;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.*;
import javax.crypto.*;
import javax.crypto.spec.*;
import org.json.JSONObject;

public class Relay extends NotificationListenerService {
    private final Map<String, String> notificationInstances = new HashMap<>();
    private static final SecureRandom RANDOM = new SecureRandom();
    private static final Executor WORKER = new ThreadPoolExecutor(1, 1, 0, TimeUnit.SECONDS,
        new ArrayBlockingQueue<>(64), new ThreadPoolExecutor.DiscardOldestPolicy());

    @Override public void onNotificationPosted(StatusBarNotification posted) {
        Notification notification = posted.getNotification();
        if ((notification.flags & Notification.FLAG_GROUP_SUMMARY) != 0) return;
        String pkg = posted.getPackageName();

        Bundle extras = notification.extras;
        CharSequence body = extras.getCharSequence(Notification.EXTRA_BIG_TEXT);
        if (body == null) body = extras.getCharSequence(Notification.EXTRA_TEXT);
        String notificationKey = notificationInstances.computeIfAbsent(
            posted.getKey(), ignored -> UUID.randomUUID().toString());
        enqueue(this, pkg, clip(extras.getCharSequence(Notification.EXTRA_TITLE), 120),
            clip(body, 400), notificationKey);
    }

    @Override public void onNotificationRemoved(StatusBarNotification removed) {
        notificationInstances.remove(removed.getKey());
    }

    private static String clip(CharSequence text, int limit) {
        if (text == null) return "";
        String value = text.toString().replace("\u2068", "").replace("\u2069", "");
        return value.substring(0, value.offsetByCodePoints(0,
            Math.min(limit, value.codePointCount(0, value.length()))));
    }

    static void enqueue(Context context, String pkg, String title, String body) {
        enqueue(context, pkg, title, body, "");
    }

    private static void enqueue(Context context, String pkg, String title, String body,
                                String notificationKey) {
        var settings = context.getSharedPreferences("relay", MODE_PRIVATE);
        String address = settings.getString("host", "");
        String secret = settings.getString("key", "");
        if (address.isEmpty() || secret.length() != 128) return;
        WORKER.execute(() -> {
            try {
                String appName = pkg;
                try {
                    PackageManager manager = context.getPackageManager();
                    String label = clip(manager.getApplicationLabel(
                        manager.getApplicationInfo(pkg, 0)), 120);
                    if (!label.isEmpty()) appName = label;
                } catch (PackageManager.NameNotFoundException | SecurityException ignored) {
                    // Keep the package name when the label is unavailable.
                }
                byte[] keys = new byte[64];
                for (int i = 0; i < keys.length; i++) {
                    keys[i] = (byte) Integer.parseInt(secret.substring(i * 2, i * 2 + 2), 16);
                }
                byte[] iv = new byte[16];
                RANDOM.nextBytes(iv);
                byte[] json = new JSONObject().put("app", pkg).put("title", title)
                    .put("appName", appName)
                    .put("body", body).put("notificationKey", notificationKey)
                    .toString().getBytes(StandardCharsets.UTF_8);
                Cipher cipher = Cipher.getInstance("AES/CBC/PKCS5Padding");
                cipher.init(Cipher.ENCRYPT_MODE, new SecretKeySpec(keys, 0, 32, "AES"),
                    new IvParameterSpec(iv));
                byte[] ciphertext = cipher.doFinal(json);
                ByteBuffer packet = ByteBuffer.allocate(1 + 8 + 16 + ciphertext.length + 32);
                packet.put((byte) 1).putLong(System.currentTimeMillis()).put(iv).put(ciphertext);
                Mac mac = Mac.getInstance("HmacSHA256");
                mac.init(new SecretKeySpec(keys, 32, 32, "HmacSHA256"));
                packet.put(mac.doFinal(Arrays.copyOf(packet.array(), packet.position())));
                try (DatagramSocket socket = new DatagramSocket()) {
                    socket.send(new DatagramPacket(packet.array(), packet.capacity(),
                        InetAddress.getByName(address), 39245));
                }
            } catch (Exception e) {
                Log.w("LANRelay", "Notification transmission failed", e);
            }
        });
    }
}
