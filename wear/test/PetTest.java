import fr.rbot.porthole.Pet;

public final class PetTest {
    static void check(boolean ok, String what) { if (!ok) throw new AssertionError(what); }
    public static void main(String[] args) {
        Pet p = new Pet();
        p.tick(1000); check(p.faim == 20, "premier passage");
        p.tick(1000 + 3600000L); check(Math.abs(p.faim - 28) < 0.01 && Math.abs(p.soif - 31) < 0.01 && Math.abs(p.bonheur - 65) < 0.01, "une heure");
        p.tick(1000 + 1000L * 3600000); check(p.faim == 100 && p.soif == 100 && p.bonheur == 0, "longue absence");
        check(p.need() != null, "il reclame");
        p.give(-45, -45, 40); check(p.faim == 55 && p.soif == 55 && p.bonheur == 40 && p.need() == null, "repas");
        p.tick(5); check(p.faim == 55, "horloge reculee");
        check(Pet.frame(0, 50, 60, true) == 0 && Pet.frame(3000, 50, 60, true) == 0 && Pet.frame(9999, 50, 4, false) == 3 && Pet.frame(10, 50, 0, true) == 0, "images");
        check(Pet.seqEntryOk("neutre/0001.png") && Pet.seqEntryOk("regard_gauche/0060.png"), "animations");
        check(!Pet.seqEntryOk("../x/0001.png") && !Pet.seqEntryOk("neutre/../0001.png") && !Pet.seqEntryOk("/neutre/0001.png"), "animations piegees");
        check(Pet.charEntryOk("companion.json") && Pet.charEntryOk("sprites/c_content_2.png"), "personnage");
        check(!Pet.charEntryOk("sprites/../x.png") && !Pet.charEntryOk("../companion.json") && !Pet.charEntryOk("marionnette/marionnette.json"), "personnage piege");
        System.out.println("montre : OK");
    }
}
