// Les dessins : ceux de Lumo, dans l'appli, ou ceux d'un zip du Studio déposé dans le dossier de l'appli.
package fr.rbot.porthole;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.util.LruCache;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Set;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

final class Art {
    private static final int SEQ_MS = 50;              // les séquences du Studio : 20 images par seconde
    private final Context ctx;
    private final Map<String, String[]> frames = new HashMap<String, String[]>();
    private final Map<String, Integer> ms = new HashMap<String, Integer>();
    private final LruCache<String, Bitmap> cache = new LruCache<String, Bitmap>(40 * 1024 * 1024) {
        @Override protected int sizeOf(String key, Bitmap b) { return b.getByteCount(); }
    };

    Art(Context ctx) { this.ctx = ctx; load(); }

    static String text(InputStream in) throws IOException {
        try {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buf = new byte[8192];
            for (int n; (n = in.read(buf)) > 0; ) out.write(buf, 0, n);
            return out.toString("UTF-8");
        } finally { in.close(); }
    }

    private JSONObject data = new JSONObject();        // la fiche : nom, répliques, repas, blagues

    synchronized JSONObject data() { return data; }

    synchronized void load() {
        frames.clear(); ms.clear(); cache.evictAll();
        File who = new File(ctx.getFilesDir(), "fiche"), seq = new File(ctx.getFilesDir(), "perso");
        File sheet = new File(who, "companion.json");
        boolean own = sheet.isFile();
        try {
            data = new JSONObject(text(own ? new FileInputStream(sheet) : ctx.getAssets().open("lumo.json")));
            JSONObject x = data.getJSONObject("expressions");
            if (own) {                                   // les images rangées comme le Studio les nomme
                String view = data.optString("view", "corps");
                String[] order = view.equals("portrait") ? new String[] {"p_", "c_", ""}
                        : view.equals("corps") ? new String[] {"c_", "p_", ""} : new String[] {"", "p_", "c_"};
                for (Iterator<String> it = x.keys(); it.hasNext(); ) {
                    String name = it.next();
                    JSONObject e = x.getJSONObject(name);
                    JSONArray list = e.getJSONArray("frames");
                    for (String prefix : order) {
                        List<String> found = new ArrayList<String>();
                        for (int i = 0; i < list.length(); i++) {
                            File f = new File(who, "sprites/" + prefix + list.getString(i) + ".png");
                            if (f.isFile()) found.add(f.getPath());
                        }
                        if (found.isEmpty()) continue;
                        frames.put(name, found.toArray(new String[0]));
                        ms.put(name, e.optInt("ms", 120));
                        break;
                    }
                }
            } else {
                for (String n : ctx.getAssets().list("lumo")) {
                    String[] names = ctx.getAssets().list("lumo/" + n);
                    Arrays.sort(names);
                    for (int i = 0; i < names.length; i++) names[i] = "lumo/" + n + "/" + names[i];
                    frames.put(n, names);
                    ms.put(n, x.getJSONObject(n).getInt("ms"));
                }
            }
        } catch (Exception e) { android.util.Log.e("porthole", "personnage", e); }
        File[] dirs = seq.listFiles();                   // les animations 3D passent devant les images
        if (dirs != null) for (File d : dirs) {
            String[] names = d.list();
            if (names == null || names.length == 0) continue;
            Arrays.sort(names);
            for (int i = 0; i < names.length; i++) names[i] = new File(d, names[i]).getPath();
            frames.put(d.getName(), names);
            ms.put(d.getName(), SEQ_MS);
        }
    }

    synchronized boolean has(String n) { return frames.containsKey(n); }
    synchronized int count(String n) { return has(n) ? frames.get(n).length : 0; }
    synchronized int ms(String n) { return has(n) ? ms.get(n) : SEQ_MS; }

    synchronized Bitmap get(String anim, int i) {
        String[] f = frames.get(anim);
        if (f == null || f.length == 0) return null;
        String path = f[i % f.length];
        Bitmap b = cache.get(path);
        if (b != null) return b;
        try {
            InputStream in = path.startsWith("/") ? new FileInputStream(path) : ctx.getAssets().open(path);
            try { b = BitmapFactory.decodeStream(in); } finally { in.close(); }
        } catch (IOException e) { return null; }
        if (b != null) cache.put(path, b);
        return b;
    }

    Bitmap icon(String name) {
        Bitmap b = cache.get("icone/" + name);
        if (b != null) return b;
        try {
            InputStream in = ctx.getAssets().open("icons/" + name + ".png");
            try { b = BitmapFactory.decodeStream(in); } finally { in.close(); }
        } catch (IOException e) { return null; }
        if (b != null) cache.put("icone/" + name, b);
        return b;
    }

    /** Les zips posés par « adb push » : à appeler hors du fil d'affichage. Renvoie un message, ou null. */
    String importZips(SharedPreferences prefs) {
        File dir = ctx.getExternalFilesDir(null);
        File[] all = dir == null ? null : dir.listFiles();
        if (all == null) return null;
        Arrays.sort(all, new java.util.Comparator<File>() {
            @Override public int compare(File a, File b) { return Long.valueOf(a.lastModified()).compareTo(b.lastModified()); }
        });
        Set<String> seen = new HashSet<String>(prefs.getStringSet("zips", new HashSet<String>()));
        String message = null;
        for (int pass = 0; pass < 2; pass++) {           // les personnages d'abord, leurs animations ensuite
            for (File zip : all) {
                String mark = zip.getName() + ":" + zip.length() + ":" + zip.lastModified();
                if (!zip.getName().endsWith(".zip") || !zip.exists() || seen.contains(mark)) continue;
                try {
                    ZipFile z = new ZipFile(zip);
                    String result;
                    try {
                        boolean character = z.getEntry("companion.json") != null;
                        if (character != (pass == 0)) continue;
                        result = install(z, character);
                    } finally { z.close(); }
                    message = result;
                } catch (IOException e) { message = "Zip illisible"; }
                catch (org.json.JSONException e) { message = "Fiche illisible"; }
                if (!zip.delete()) seen.add(mark);       // traité une seule fois
            }
        }
        prefs.edit().putStringSet("zips", seen).commit();
        return message;
    }

    private String install(ZipFile z, boolean character) throws IOException, org.json.JSONException {
        File files = ctx.getFilesDir(), tmp = new File(files, "nouveau");
        wipe(tmp);
        try {
            long total = 0;
            byte[] buf = new byte[16384];
            for (Enumeration<? extends ZipEntry> e = z.entries(); e.hasMoreElements(); ) {
                ZipEntry entry = e.nextElement();
                if (!(character ? Pet.charEntryOk(entry.getName()) : Pet.seqEntryOk(entry.getName()))) continue;
                File out = new File(tmp, entry.getName());
                out.getParentFile().mkdirs();
                InputStream in = z.getInputStream(entry);
                FileOutputStream os = new FileOutputStream(out);
                try {
                    for (int n; (n = in.read(buf)) > 0; ) {
                        total += n;
                        if (total > 400L * 1024 * 1024) throw new IOException("zip trop gros");
                        os.write(buf, 0, n);
                    }
                } finally { os.close(); in.close(); }
            }
            String name = "";
            if (character) {                             // la fiche doit être lisible avant de remplacer l'ancienne
                JSONObject d = new JSONObject(text(new FileInputStream(new File(tmp, "companion.json"))));
                d.getJSONObject("expressions");
                name = d.optString("name");
            } else if (!tmp.isDirectory()) {
                return "Zip sans animation";
            }
            synchronized (this) {
                File done = new File(files, character ? "fiche" : "perso");
                wipe(done);
                if (!tmp.renameTo(done)) return "Import impossible";
                if (character) wipe(new File(files, "perso"));   // les animations de l'ancien personnage partent avec lui
                load();
            }
            return character ? (name.isEmpty() ? "Nouveau personnage !" : "Salut, moi c'est " + name + " !") : "Nouvelles animations !";
        } finally { wipe(tmp); }
    }

    private static void wipe(File f) {
        File[] c = f.listFiles();
        if (c != null) for (File x : c) wipe(x);
        f.delete();
    }
}
