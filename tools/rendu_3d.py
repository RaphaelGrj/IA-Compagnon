# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Rend les animations d'un personnage 3D (Blender 5.1 ou plus récent) pour le Studio.

Dans Blender : ouvre ton personnage, onglet « Scripting », ouvre ce fichier, puis « Exécuter le script ».
Chaque Action dont le nom est celui d'une animation (neutre, marche, parle...) est rendue à 20 images par
seconde, fond transparent. Résultat : animations3d.zip à côté de ton fichier .blend.
Dans le Studio : onglet Images > Modèle 3D > « Importer les séquences ».

Cadrage : la caméra de ta scène si elle en a une ; sinon une caméra de face est placée pour toi.
"""
import math, re, shutil, sys, tempfile, unicodedata, zipfile
from pathlib import Path

import bpy
from mathutils import Vector

FPS, MAXI, SIDE = 20, 60, 320          # images par seconde, images au plus par animation, taille du rendu
NAMES = ("neutre clignement content grands_ouverts fermes fronces tristes spirales mi_clos fermes_souriants alertes parle "
         "regard_gauche regard_droite glissent concentres cherchent endormi mange boit biere ivre fume plane rire marche "
         "saute assis couche salut toque tombe noel halloween").split()
ALIAS = {"idle": "neutre", "repos": "neutre", "au_repos": "neutre", "blink": "clignement", "happy": "content", "heureux": "content",
         "surprised": "grands_ouverts", "angry": "fronces", "sad": "tristes", "triste": "tristes", "talk": "parle", "talking": "parle",
         "walk": "marche", "walking": "marche", "jump": "saute", "sit": "assis", "lie": "couche", "wave": "salut", "salue": "salut",
         "sleep": "endormi", "eat": "mange", "drink": "boit", "fall": "tombe", "knock": "toque", "laugh": "rire"}
LOOP_NO = {"clignement", "regard_gauche", "regard_droite", "assis", "couche", "tombe"}   # jouées une seule fois


def anim_name(action):
    """« Armature|Walk » -> marche ; "" si le nom ne correspond à aucune animation."""
    n = action.split("|")[-1]
    n = unicodedata.normalize("NFD", n.lower()).encode("ascii", "ignore").decode()
    n = re.sub(r"[^a-z0-9]+", "_", n).strip("_")
    return n if n in NAMES else ALIAS.get(n, "")


def animated_object():
    arm = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"]
    if arm:
        return arm[0]
    obj = bpy.context.view_layer.objects.active
    if obj and obj.animation_data:
        return obj
    raise SystemExit("Aucune armature (ni objet animé sélectionné) dans la scène.")


def assign(obj, action):
    ad = obj.animation_data or obj.animation_data_create()
    ad.action = action
    if getattr(ad, "action_slot", None) is None and len(getattr(ad, "action_suitable_slots", [])):
        ad.action_slot = ad.action_suitable_slots[0]


def frames_of(action, name, scene):
    """Les instants à rendre (numéros d'image de la scène, éventuellement à virgule)."""
    start, end = action.frame_range
    scene_fps = scene.render.fps / scene.render.fps_base
    n = max(1, round((end - start) / scene_fps * FPS))       # la dernière pose d'une boucle répète la première
    if name in LOOP_NO:
        n += 1
    n = min(n, MAXI)
    span = end - start
    div = max(1, n - 1) if name in LOOP_NO else n
    return [start + span * k / div for k in range(n)]


def set_time(scene, t):
    scene.frame_set(int(math.floor(t)), subframe=t - math.floor(t))


def auto_camera(scene, obj, plan):
    """Caméra de face (vue -Y), orthographique, qui englobe le personnage pendant toutes les animations."""
    meshes = [o for o in scene.objects if o.type == "MESH" and not o.hide_render]
    if not meshes:
        raise SystemExit("Aucun maillage à rendre.")
    lo, hi = Vector((1e9,) * 3), Vector((-1e9,) * 3)
    deps = bpy.context.evaluated_depsgraph_get()
    for _, action, times in plan:
        assign(obj, action)
        for t in times[::max(1, len(times) // 8)]:
            set_time(scene, t)
            deps.update()
            for o in meshes:
                e = o.evaluated_get(deps)
                for c in e.bound_box:
                    p = e.matrix_world @ Vector(c)
                    lo = Vector(map(min, lo, p))
                    hi = Vector(map(max, hi, p))
    size = max(hi.x - lo.x, hi.z - lo.z) * 1.04
    cam = bpy.data.cameras.new("cam_studio")
    cam.type, cam.ortho_scale = "ORTHO", size
    o = bpy.data.objects.new("cam_studio", cam)
    scene.collection.objects.link(o)
    o.location = ((lo.x + hi.x) / 2, lo.y - size * 2, lo.z + size / 2)    # les pieds au bord du bas
    o.rotation_euler = (math.radians(90), 0, 0)
    cam.clip_end = size * 10
    scene.camera = o
    return o


def main(out=None):
    scene = bpy.context.scene
    obj = animated_object()
    plan, unknown, seen = [], [], set()
    for a in bpy.data.actions:
        n = anim_name(a.name)
        if n and n not in seen:
            seen.add(n)
            plan.append((n, a, frames_of(a, n, scene)))
        else:
            unknown.append(a.name)
    if not plan:
        raise SystemExit("Aucune Action reconnue. Nomme-les par exemple : neutre, marche, parle. Trouvées : " + ", ".join(unknown))
    if out is None:
        args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
        out = args[0] if args else (bpy.path.abspath("//animations3d.zip") if bpy.data.filepath else str(Path.home() / "animations3d.zip"))
    added = []
    if not scene.camera:
        added.append(auto_camera(scene, obj, plan))
    if not any(o.type == "LIGHT" for o in scene.objects):
        light = bpy.data.lights.new("lumiere_studio", "SUN")
        light.energy = 3
        o = bpy.data.objects.new("lumiere_studio", light)
        o.rotation_euler = (math.radians(50), 0, math.radians(25))
        scene.collection.objects.link(o)
        added.append(o)
        fill = bpy.data.lights.new("lumiere_studio_face", "SUN")     # débouche les ombres, sinon noires sur le fond noir
        fill.energy = 1.2
        o = bpy.data.objects.new("lumiere_studio_face", fill)
        o.rotation_euler = (math.radians(100), 0, math.radians(-30))
        scene.collection.objects.link(o)
        added.append(o)
    r = scene.render
    r.resolution_x = r.resolution_y = SIDE
    r.resolution_percentage = 100
    r.film_transparent = True
    r.image_settings.file_format = "PNG"
    r.image_settings.color_mode = "RGBA"
    tmp = Path(tempfile.mkdtemp())
    total = sum(len(t) for _, _, t in plan)
    done = 0
    try:
        with zipfile.ZipFile(out, "w", zipfile.ZIP_STORED) as z:
            for name, action, times in plan:
                assign(obj, action)
                for k, t in enumerate(times):
                    set_time(scene, t)
                    r.filepath = str(tmp / ("%s_%04d.png" % (name, k)))
                    bpy.ops.render.render(write_still=True)
                    z.write(r.filepath, "%s/%04d.png" % (name, k))
                    done += 1
                    print("%d/%d %s" % (done, total, name), flush=True)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
        for o in added:
            bpy.data.objects.remove(o, do_unlink=True)
    print("Terminé : %d animation(s), %d images -> %s" % (len(plan), total, out))
    if unknown:
        print("Actions ignorées (nom inconnu) : " + ", ".join(unknown))
    return out


if __name__ == "__main__":
    main()
