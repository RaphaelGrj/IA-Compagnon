// L'écran : mêmes coordonnées que la carte ronde (466 x 466), mises à l'échelle de la montre.
package fr.rbot.porthole;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.os.SystemClock;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;

final class Screen extends View {
    private static final int PET = 0, ROOT = 1, FOOD = 2, DRINK = 3, PLAY = 4, GAUGES = 5;
    private static final int GUESS = 1, CATCH = 2;

    private final Main main;
    private final Art art;
    private final SharedPreferences prefs;
    final Pet pet = new Pet();
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Random random = new Random();

    private int page = PET, game, score, rounds, secret;
    private String anim = "neutre", bubble = "";
    private long animFrom, animUntil, bubbleUntil, nextBlink, nextGlance, nextChat, gameUntil;
    private float catchX = 233, catchY = 233;
    private boolean running, longDone, moved;
    private float downX, downY;
    private long lastTap;

    private static final class Spot {
        final float x, y; final String id, label, icon;
        Spot(float x, float y, String id, String label, String icon) { this.x = x; this.y = y; this.id = id; this.label = label; this.icon = icon; }
    }

    Screen(Main main, Art art) {
        super(main);
        this.main = main;
        this.art = art;
        prefs = main.getSharedPreferences("pal", Context.MODE_PRIVATE);
        pet.faim = prefs.getFloat("faim", pet.faim);
        pet.soif = prefs.getFloat("soif", pet.soif);
        pet.bonheur = prefs.getFloat("bonheur", pet.bonheur);
        pet.seen = prefs.getLong("seen", 0);
        pet.asleep = prefs.getBoolean("asleep", false);
    }

    private final Runnable loop = new Runnable() {
        @Override public void run() {
            if (!running) return;
            step(SystemClock.uptimeMillis());
            invalidate();
            postDelayed(this, pet.asleep && page == PET ? 150 : 50);
        }
    };

    void start() {
        running = true;
        pet.tick(System.currentTimeMillis());
        long now = SystemClock.uptimeMillis();
        nextBlink = now + 2500; nextGlance = now + 7000; nextChat = now + 20000;
        page = PET; game = 0;
        String need = pet.need();
        if (pet.asleep) { play("endormi", 0); }
        else if (need != null) { say(need, "tristes", 6000); }
        else { play("salut", 2000); }
        removeCallbacks(loop);
        post(loop);
    }

    void stop() {
        running = false;
        removeCallbacks(loop);
        save();
    }

    private void save() {
        pet.tick(System.currentTimeMillis());
        prefs.edit().putFloat("faim", pet.faim).putFloat("soif", pet.soif).putFloat("bonheur", pet.bonheur)
                .putLong("seen", pet.seen).putBoolean("asleep", pet.asleep).apply();
    }

    private void play(String name, long duration) {
        String n = art.has(name) ? name : "neutre";
        anim = n;
        animFrom = SystemClock.uptimeMillis();
        animUntil = duration > 0 ? animFrom + duration : 0;
    }

    void say(String text, String expression, long duration) {
        bubble = text;
        bubbleUntil = SystemClock.uptimeMillis() + duration;
        play(expression, duration);
    }

    private String rest() { return pet.asleep ? "endormi" : "neutre"; }

    private void step(long now) {
        if (bubbleUntil != 0 && now > bubbleUntil) { bubble = ""; bubbleUntil = 0; }
        if (animUntil != 0 && now > animUntil) { anim = rest(); animFrom = now; animUntil = 0; }
        if (game == CATCH && now > gameUntil) endGame("Raté ! " + score + " attrapé" + (score > 1 ? "s" : ""));
        if (pet.asleep || game != 0 || page != PET || !anim.equals("neutre")) return;
        pet.tick(System.currentTimeMillis());
        if (now > nextBlink) { play("clignement", 3L * art.ms("clignement")); nextBlink = now + 2500 + random.nextInt(4000); }
        else if (now > nextGlance) { play(random.nextBoolean() ? "regard_gauche" : "regard_droite", 1500); nextGlance = now + 8000 + random.nextInt(10000); }
        else if (now > nextChat) {
            String need = pet.need();
            String line = need != null ? need : chatter();
            if (line != null) say(line, need != null ? "tristes" : "parle", 4500);
            nextChat = now + 30000 + random.nextInt(30000);
        }
    }

    private String chatter() {
        JSONArray a = art.data().optJSONArray("chatter");
        if (a == null) return null;
        int hour = java.util.Calendar.getInstance().get(java.util.Calendar.HOUR_OF_DAY);
        String when = hour >= 5 && hour < 12 ? "matin" : hour < 18 && hour >= 12 ? "apresmidi" : hour >= 18 && hour < 23 ? "soir" : "nuit";
        List<String> ok = new ArrayList<String>();
        for (int i = 0; i < a.length(); i++) {
            JSONObject o = a.optJSONObject(i);
            if (o != null && o.optInt("level") == 0 && (o.optString("when").equals("any") || o.optString("when").equals(when))) ok.add(o.optString("text"));
        }
        return ok.isEmpty() ? null : ok.get(random.nextInt(ok.size()));
    }

    /** La réaction prévue par la fiche du personnage, sinon celle-ci. */
    private void react(String event, String text, String expression, long duration) {
        JSONObject all = art.data().optJSONObject("events");
        JSONObject e = all == null ? null : all.optJSONObject(event);
        JSONArray a = e == null ? null : e.optJSONArray("phrases");
        List<String> ok = new ArrayList<String>();
        for (int i = 0; a != null && i < a.length(); i++) {
            JSONObject o = a.optJSONObject(i);
            if (o != null && o.optInt("level") == 0) ok.add(o.optString("text"));
        }
        if (ok.isEmpty()) say(text, expression, duration);
        else say(ok.get(random.nextInt(ok.size())), e.optString("expression", expression), duration);
    }

    // ---------- dessin ----------
    private List<Spot> spots() {
        List<Spot> out = new ArrayList<Spot>();
        List<String[]> items = new ArrayList<String[]>();
        if (page == ROOT) {
            items.add(new String[] {"manger", "Manger", "m_manger"});
            items.add(new String[] {"boire", "Boire", "m_boire"});
            items.add(new String[] {"jouer", "Jouer", "m_activites"});
            items.add(new String[] {"jauges", "Jauges", "m_jauges"});
            items.add(new String[] {"dormir", pet.asleep ? "Réveil" : "Dormir", "m_dormir"});
            items.add(new String[] {"blague", "Blague", "m_blague"});
        } else if (page == FOOD || page == DRINK) {
            JSONObject care = art.data().optJSONObject("care");
            JSONArray a = care == null ? null : care.optJSONArray("items");
            for (int i = 0; a != null && i < a.length() && items.size() < 7; i++) {
                JSONObject o = a.optJSONObject(i);
                if (o != null && o.optString("cat").equals(page == FOOD ? "manger" : "boire"))
                    items.add(new String[] {o.optString("id"), o.optString("name"), "i_" + o.optString("id")});
            }
        } else if (page == PLAY) {
            items.add(new String[] {"devine", "Gauche ou droite", "i_devine"});
            items.add(new String[] {"attrape", "Attrape-moi", "i_attrape"});
        } else return out;
        int n = items.size();
        for (int i = 0; i < n; i++) {
            double a = -Math.PI / 2 + i * 2 * Math.PI / n;
            String[] it = items.get(i);
            out.add(new Spot(233 + (float) Math.cos(a) * 158, 233 + (float) Math.sin(a) * 158, it[0], it[1], it[2]));
        }
        return out;
    }

    @Override protected void onDraw(Canvas c) {
        long now = SystemClock.uptimeMillis();
        float k = Math.min(getWidth(), getHeight()) / 466f;
        c.drawColor(0xFF000000);
        c.translate((getWidth() - 466 * k) / 2, (getHeight() - 466 * k) / 2);
        c.scale(k, k);
        if (page == PET) drawPet(c, now);
        else if (page == GAUGES) drawGauges(c);
        else drawMenu(c);
    }

    private void drawPet(Canvas c, long now) {
        int ms = art.ms(anim);
        boolean loops = !anim.equals("couche") && !anim.equals("assis") && !anim.equals("tombe");
        Bitmap b = art.get(anim, Pet.frame(now - animFrom, ms, art.count(anim), loops));
        if (b != null) {
            float breath = (float) Math.sin(now / 700.0) * 3;
            float side = game == CATCH ? 150 : 400;
            float cx = game == CATCH ? catchX : 233, cy = game == CATCH ? catchY : 245;
            float s = side / Math.max(b.getWidth(), b.getHeight());
            float w = b.getWidth() * s, h = b.getHeight() * s;
            c.drawBitmap(b, null, new RectF(cx - w / 2, cy - h / 2 + breath, cx + w / 2, cy + h / 2 + breath), paint);
        }
        if (game == GUESS) {
            text(c, "Gauche ou droite ?", 233, 60, 26, 0xFFFFFFFF);
            text(c, "◀", 50, 250, 48, 0xFF40E0FF);
            text(c, "▶", 416, 250, 48, 0xFF40E0FF);
            text(c, score + " / " + rounds, 233, 440, 24, 0xFF40E0FF);
        } else if (game == CATCH) {
            text(c, "Touches : " + score, 233, 50, 24, 0xFF40E0FF);
        }
        if (!bubble.isEmpty()) drawBubble(c, bubble);
    }

    private void drawBubble(Canvas c, String s) {
        paint.setTextSize(24);
        List<String> lines = new ArrayList<String>();
        String line = "";
        for (String word : s.split(" ")) {
            String test = line.isEmpty() ? word : line + " " + word;
            if (!line.isEmpty() && paint.measureText(test) > 300) { lines.add(line); line = word; } else line = test;
        }
        if (!line.isEmpty()) lines.add(line);
        int n = Math.min(lines.size(), 4);
        float top = 384 - n * 28;
        paint.setColor(0xE8181820);
        c.drawRoundRect(new RectF(68, top - 10, 398, top + n * 28 + 12), 20, 20, paint);
        for (int i = 0; i < n; i++) text(c, lines.get(i), 233, top + 22 + i * 28, 24, 0xFFFFFFFF);
    }

    private void drawMenu(Canvas c) {
        for (Spot s : spots()) {
            paint.setColor(0xFF1E1E28);
            c.drawCircle(s.x, s.y, 52, paint);
            paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(3); paint.setColor(0xFF40E0FF);
            c.drawCircle(s.x, s.y, 52, paint);
            paint.setStyle(Paint.Style.FILL);
            Bitmap icon = art.icon(s.icon);
            if (icon != null) c.drawBitmap(icon, null, new RectF(s.x - 34, s.y - 34, s.x + 34, s.y + 34), paint);
            else text(c, s.label, s.x, s.y + 7, 18, 0xFFFFFFFF);
        }
        String title = page == ROOT ? "Fermer" : "Retour";
        paint.setColor(0xFF1E1E28);
        c.drawRoundRect(new RectF(168, 210, 298, 256), 23, 23, paint);
        text(c, title, 233, 241, 24, 0xFFFFFFFF);
    }

    private void drawGauges(Canvas c) {
        String[] names = {"Repas", "Boisson", "Bonheur"};
        float[] values = {100 - pet.faim, 100 - pet.soif, pet.bonheur};
        int[] colors = {0xFFFFA040, 0xFF40A0FF, 0xFFFF60A0};
        for (int i = 0; i < 3; i++) {
            float y = 130 + i * 90;
            text(c, names[i] + "  " + Math.round(values[i]) + " %", 233, y, 28, 0xFFFFFFFF);
            paint.setColor(0xFF303038);
            c.drawRoundRect(new RectF(93, y + 14, 373, y + 32), 9, 9, paint);
            paint.setColor(colors[i]);
            c.drawRoundRect(new RectF(93, y + 14, 93 + Math.max(18, 2.8f * values[i]), y + 32), 9, 9, paint);
        }
        text(c, "Touche pour revenir", 233, 420, 20, 0xFF8080A0);
    }

    private void text(Canvas c, String s, float x, float y, float size, int color) {
        paint.setTextSize(size);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setColor(color);
        c.drawText(s, x, y, paint);
        paint.setTextAlign(Paint.Align.LEFT);
    }

    // ---------- doigt ----------
    private final Runnable longPress = new Runnable() {
        @Override public void run() {
            longDone = true;
            performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
            if (game != 0) { endGame("On arrête là."); return; }
            page = page == PET ? ROOT : PET;
            invalidate();
        }
    };

    @Override public boolean onTouchEvent(MotionEvent e) {
        float k = Math.min(getWidth(), getHeight()) / 466f;
        float x = (e.getX() - (getWidth() - 466 * k) / 2) / k, y = (e.getY() - (getHeight() - 466 * k) / 2) / k;
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                downX = x; downY = y; longDone = moved = false;
                postDelayed(longPress, 900);
                break;
            case MotionEvent.ACTION_MOVE:
                if (!moved && Math.hypot(x - downX, y - downY) > 50) { moved = true; removeCallbacks(longPress); }
                break;
            case MotionEvent.ACTION_UP:
                removeCallbacks(longPress);
                if (!longDone) { if (moved) stroke(); else tap(x, y); }
                invalidate();
                break;
            case MotionEvent.ACTION_CANCEL:
                removeCallbacks(longPress);
                break;
            default:
                break;
        }
        return true;
    }

    private void stroke() {
        if (page != PET || game != 0) return;
        if (pet.asleep) { say("Chut... je dors.", "endormi", 3000); return; }
        pet.give(0, 0, 4);
        react("caresse", "Ronron...", "fermes_souriants", 3000);
    }

    private void tap(float x, float y) {
        if (page == GAUGES) { page = PET; return; }
        if (page != PET) { menuTap(x, y); return; }
        if (game == GUESS) { guess(x < 233 ? 0 : 1); return; }
        if (game == CATCH) { catchTap(x, y); return; }
        long now = SystemClock.uptimeMillis();
        if (now - lastTap > 500) { lastTap = now; return; }     // une tape seule ne le dérange pas
        lastTap = 0;
        if (pet.asleep) { say("Chut... je dors. Appui long pour le menu.", "endormi", 3500); return; }
        pet.give(0, 0, 2);
        react("tape_douce", "Coucou !", random.nextBoolean() ? "content" : "grands_ouverts", 3000);
    }

    private void menuTap(float x, float y) {
        if (x > 158 && x < 308 && y > 200 && y < 266) { page = page == ROOT ? PET : ROOT; return; }
        for (Spot s : spots()) {
            if (Math.hypot(x - s.x, y - s.y) > 62) continue;
            performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            if (page == ROOT) root(s.id);
            else if (page == PLAY) startGame(s.id);
            else give(s.id);
            return;
        }
    }

    private void root(String id) {
        if (id.equals("manger")) page = FOOD;
        else if (id.equals("boire")) page = DRINK;
        else if (id.equals("jouer")) page = PLAY;
        else if (id.equals("jauges")) { pet.tick(System.currentTimeMillis()); page = GAUGES; }
        else if (id.equals("dormir")) {
            page = PET;
            pet.tick(System.currentTimeMillis());
            pet.asleep = !pet.asleep;
            if (pet.asleep) react("bonne_nuit", "Bonne nuit...", "fermes", 3000); else react("reveil", "Bien dormi !", "content", 3000);
            save();
        } else if (id.equals("blague")) {
            page = PET;
            JSONArray a = art.data().optJSONArray("jokes");
            if (pet.asleep) say("Zzz...", "endormi", 2000);
            else if (a != null && a.length() > 0) say(a.optString(random.nextInt(a.length())), "rire", 8000);
        }
    }

    private void give(String id) {
        page = PET;
        if (pet.asleep) { say("Chut... je dors.", "endormi", 3000); return; }
        JSONObject care = art.data().optJSONObject("care");
        JSONArray a = care == null ? null : care.optJSONArray("items");
        for (int i = 0; a != null && i < a.length(); i++) {
            JSONObject o = a.optJSONObject(i);
            if (o == null || !o.optString("id").equals(id)) continue;
            pet.tick(System.currentTimeMillis());
            pet.give(o.optInt("faim"), o.optInt("soif"), o.optInt("bonheur"));
            say(o.optString("text"), o.optString("expression", "content"), 5000);
            save();
        }
    }

    private void startGame(String id) {
        page = PET;
        if (pet.asleep) { say("Chut... je dors.", "endormi", 3000); return; }
        bubble = ""; bubbleUntil = 0; score = 0; rounds = 0;
        if (id.equals("devine")) { game = GUESS; secret = random.nextInt(2); play("concentres", 0); }
        else { game = CATCH; play("content", 0); moveCatch(); }
    }

    private void guess(int side) {
        rounds++;
        boolean won = side == secret;
        if (won) score++;
        secret = random.nextInt(2);
        if (rounds >= 5) { endGame(score + " sur 5 ! " + (score >= 3 ? "Tu lis dans mes pixels." : "Encore une ?")); return; }
        say(won ? "Oui !" : "Raté !", side == 0 ? "regard_gauche" : "regard_droite", 900);
    }

    private void moveCatch() {
        catchX = 140 + random.nextInt(186);
        catchY = 150 + random.nextInt(166);
        gameUntil = SystemClock.uptimeMillis() + Math.max(900, 2200 - 130 * score);
    }

    private void catchTap(float x, float y) {
        if (Math.hypot(x - catchX, y - catchY) > 95) return;
        score++;
        performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
        if (score >= 10) endGame("Dix sur dix ! Quel réflexe."); else moveCatch();
    }

    private void endGame(String text) {
        game = 0;
        pet.give(2, 3, 12);
        say(text, "content", 5000);
        save();
    }
}
