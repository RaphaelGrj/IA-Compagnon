package fr.rbot.porthole;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;

public final class Main extends Activity {
    private Art art;
    private Screen screen;
    private boolean front;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        art = new Art(this);
        screen = new Screen(this, art);
        setContentView(screen);
    }

    @Override protected void onResume() {
        super.onResume();
        front = true;
        screen.start();
        new Thread() {                                   // un zip déposé : importé sans figer l'écran
            @Override public void run() {
                final String message = art.importZips(getSharedPreferences("pal", Context.MODE_PRIVATE));
                if (message != null) screen.post(new Runnable() {
                    @Override public void run() { if (front) screen.say(message, "content", 5000); }
                });
            }
        }.start();
    }

    @Override protected void onPause() {
        front = false;
        screen.stop();
        super.onPause();
    }
}
