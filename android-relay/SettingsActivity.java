package lan.relay;

import android.app.*;
import android.os.Bundle;
import android.content.Intent;
import android.provider.Settings;
import android.text.InputType;
import android.widget.*;

public class SettingsActivity extends Activity {
    private EditText host, key;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        ScrollView scroll = new ScrollView(this);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(24, 60, 24, 24);
        scroll.addView(layout);
        setContentView(scroll);
        host = field(layout, "Windows LAN IPv4", "host");
        key = field(layout, "Receiver key (128 hex characters)", "key");
        key.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
        TextView filterHelp = new TextView(this);
        filterHelp.setText("Manage package exclusions in WindowProperty on your PC.");
        layout.addView(filterHelp);
        Button save = new Button(this);
        save.setText("Save");
        layout.addView(save);
        save.setOnClickListener(v -> {
            String address = host.getText().toString().trim();
            String secret = key.getText().toString().trim();
            if (!address.matches("(?:[0-9]{1,3}\\.){3}[0-9]{1,3}")
                || !secret.matches("[0-9a-fA-F]{128}")) {
                toast("Enter an IPv4 address and the receiver key.");
                return;
            }
            for (String part : address.split("\\.")) {
                if (Integer.parseInt(part) > 255) {
                    toast("Invalid IPv4 address.");
                    return;
                }
            }
            getSharedPreferences("relay", MODE_PRIVATE).edit().putString("host", address)
                .putString("key", secret).apply();
            toast("Connection settings saved.");
        });
        Button access = new Button(this);
        access.setText("Open notification access settings");
        layout.addView(access);
        access.setOnClickListener(v -> startActivity(new Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS)));
        Button test = new Button(this);
        test.setText("Send test");
        layout.addView(test);
        test.setOnClickListener(v -> {
            Relay.enqueue(this, "lan.relay", "Test", "Hello from Android");
            toast("Test queued with saved settings.");
        });
    }

    private EditText field(LinearLayout layout, String label, String name) {
        TextView title = new TextView(this);
        title.setText(label);
        layout.addView(title);
        EditText field = new EditText(this);
        field.setSingleLine(true);
        field.setText(getSharedPreferences("relay", MODE_PRIVATE).getString(name, ""));
        layout.addView(field);
        return field;
    }

    private void toast(String text) {
        Toast.makeText(this, text, Toast.LENGTH_LONG).show();
    }
}
