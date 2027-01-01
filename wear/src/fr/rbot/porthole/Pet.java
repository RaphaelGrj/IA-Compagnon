// Porthole Pal pour Wear OS — © 2027 RaphaelGrj - R-Bot. Tous droits réservés.
// L'état du compagnon, sans rien d'Android : les jauges vivent avec l'heure qu'il est.
package fr.rbot.porthole;

public final class Pet {
    public float faim = 20, soif = 20, bonheur = 70;   // faim et soif : 0 = rassasié
    public long seen;                                  // dernière mise à jour, en millisecondes
    public boolean asleep;

    /** Fait passer le temps. En dormant, tout monte deux fois moins vite. Une absence compte 3 jours au plus. */
    public void tick(long now) {
        if (seen <= 0 || now < seen) { seen = now; return; }
        float h = Math.min(now - seen, 72L * 3600000) / 3600000f * (asleep ? 0.5f : 1f);
        seen = now;
        faim = clamp(faim + 8 * h);
        soif = clamp(soif + 11 * h);
        bonheur = clamp(bonheur - 5 * h);
    }

    public void give(int dFaim, int dSoif, int dBonheur) {
        faim = clamp(faim + dFaim);
        soif = clamp(soif + dSoif);
        bonheur = clamp(bonheur + dBonheur);
    }

    /** Ce qu'il réclame, ou null. */
    public String need() {
        if (faim >= 75) return "J'ai faim... tu me donnes à manger ?";
        if (soif >= 75) return "J'ai soif. Tu m'offres à boire ?";
        if (bonheur <= 30) return "Je m'ennuie. Tu joues avec moi ?";
        return null;
    }

    static float clamp(float v) { return v < 0 ? 0 : v > 100 ? 100 : v; }

    /** L'image à montrer : temps écoulé, durée d'une image, nombre d'images, en boucle ou non. */
    public static int frame(long since, int ms, int count, boolean loop) {
        if (count <= 1) return 0;
        long i = Math.max(0, since) / Math.max(1, ms);
        return (int) (loop ? i % count : Math.min(i, count - 1));
    }

    /** Une image d'une animation 3D : « animation/0001.png », rien d'autre (pas de chemin qui sort du dossier). */
    public static boolean seqEntryOk(String name) {
        return name != null && name.matches("[a-z][a-z_]{1,19}/[0-9]{4}\\.png");
    }

    /** Dans l'archive d'un personnage exportée par le Studio : sa fiche et ses images, le reste est ignoré. */
    public static boolean charEntryOk(String name) {
        return name != null && (name.equals("companion.json") || name.matches("sprites/[a-z][a-z0-9_]{0,30}\\.png"));
    }
}
