# Studio Compagnon

Créer un compagnon interactif à écran rond (Waveshare ESP32-S3-Touch-AMOLED-1.75) : sa personnalité, ses images, ses réactions, puis l'envoyer sur la carte.

## Lancer

- **Windows** : double-clic sur `Lancer-Studio.bat`
- **macOS** : double-clic sur `lancer-studio.command`
- **Linux** : `./lancer-studio.sh`

Il faut Python 3. Le Studio s'ouvre dans le navigateur et reste sur ton ordinateur.

## Créer un compagnon

1. **Compagnons** : créer (page blanche ou copie), ouvrir, exporter, importer. Créer n'efface rien.
2. **Personnalité** : caractère, tempérament, évolution, couleurs.
3. **Images** : une case nommée par image (Au repos, Heureux, Triste…), à remplir une par une (ou par lot, ou en découpant une planche), avec le rendu animé de l'écran à côté. Fond uni retiré automatiquement.
Trois modes d'affichage au choix (onglet Images) : **visage** (yeux), **portrait** (tête et épaules) ou **corps entier**. En portrait et corps entier, le compagnon se déplace et change de position ; chaque réaction a son mouvement (onglet Réactions). En corps entier, dessine « Marche » vers la droite : la gauche est obtenue en miroir.

4. **Expressions** : jusqu'à 4 images qui défilent, plus un effet.
5. **Réactions** : expression, son et répliques pour chaque événement.
6. **Essayer** : écran rond simulé.
7. **Carte** : envoyer.

Cliquer sur **Enregistrer** (ou Ctrl+S) après des changements.

## Envoyer sur la carte

1. Onglet Carte : installer PlatformIO si demandé, puis relancer le Studio.
2. Brancher la carte en USB-C et « Chercher les ports ».
3. Première fois : **Test matériel** (conseillé), puis **Envoyer programme + compagnon**.
4. Poser la carte à plat et cliquer **Calibrer**.

L'envoi remplace ce qu'il y a sur la carte.

## Ce que fait le compagnon sur la carte

Il n'est jamais immobile : il respire, cligne, regarde sur les côtés et sautille, même avec une seule image. Il affiche ses expressions et ses répliques, joue des sons, réagit au toucher, au mouvement, à la batterie et à l'heure (GPS : détection de la marche et, avec le Wi-Fi, météo locale). Appui long : menu caché en bulles rondes, à la manière d'une montre (place, nom et logo modifiables dans « Menu et soins » ; activités, manger, boire, fumer (compagnons privés), chacun avec son image PNG modifiable dans « Menu et soins », jauges de bonheur, humeur, faim et soif, dormir, réglages).

- **Réglages sur la carte** : luminosité, son (muet à très fort), mise en veille après x minutes sans le toucher (ou jamais), bavardage.
- **Dormir** : « ne pas déranger ». Plus de répliques, de sons ni de réactions, écran très faible, jusqu'à « Réveiller » (l'état est gardé après extinction).
- **Heure et météo** : il salue le matin, à midi et le soir, somnole la nuit, et réagit au soleil, à la pluie, à l'orage, à la neige, au froid et au chaud. La météo vient d'[Open-Meteo](https://open-meteo.com) : il faut le Wi-Fi, et une ville saisie sur la page Wi-Fi de la carte (ou une position GPS). La ville, ou la position arrondie à environ 1 km, est envoyée à ce service.

- **Vivant** : bercé doucement, il s'endort (une secousse le réveille, ronchon) ; il danse quand il entend un rythme ; il glisse quand on penche la carte ; il a de petites occupations selon l'heure ; au réveil, il raconte un rêve fait de la veille ; oublié six heures en journée, il boude jusqu'à une caresse.
- **Rappels** (onglet Personnalité, 8 au plus) : à heure fixe ou toutes les x minutes, jusqu'à deux tapes ; il insiste trois fois, toutes les 5 minutes.
- **Concentration** : 4 fois 25 minutes avec 5 minutes de pause (pastille en haut de la page Outils → Minuteur, ou « on travaille »). Il se tait pendant le travail.
- **Outils** (bulle du menu, à la place de « Minuteur ») : minuteur, réveil, veilleuse, blague, devinette, dé, pile ou face, pas, dates, niveau à bulle, respiration, compteur, message vocal.
- **Réveil** : heure réglable sur la carte, dans le Studio ou à la voix (« réveille-moi à 7 h 30 »), tous les jours ou en semaine. La lumière et le son montent ; on le touche ou on le secoue pour l'arrêter. Il sonne même si le son est coupé. La carte doit rester allumée et à l'heure.
- **Veilleuse** : lumière chaude qui s'éteint toute seule après 30 minutes, ou d'une tape.
- **Téléphone (Android)** : messages, WhatsApp, Snapchat et appels s'affichent comme sur une montre connectée, via l'appli libre [Gadgetbridge](https://gadgetbridge.org). Sur la carte : appui long → Outils → Téléphone → Activé ; dans Gadgetbridge, ajouter l'appareil « Espruino Compagnon » (type Bangle.js), saisir le code affiché, puis autoriser l'accès aux notifications. Le texte des messages reste caché tant que tu ne l'actives pas.
- **Toucher** : une tape seule ne l'interrompt pas. Deux tapes rapides le font réagir, la caresse (glisser) marche comme avant. Menus, jeux, compteur et sonneries réagissent à la première tape.
- **Simon** : quatre zones de couleur et quatre sons, la suite s'allonge (12 au maximum).
- **Boule magique** : pose ta question, secoue-le.
- **Perroquet** : parle, il répète avec une petite voix. **Message vocal** (Outils, ou « enregistre un message ») : il le rejoue au prochain double appui. Les deux utilisent le micro de la carte.
- **Chaud-froid** : va à la cachette, lance l'activité, éloigne-toi et passe-le à quelqu'un qui cherche (GPS, en extérieur).
- **Niveau à bulle** : il roule comme la bulle ; une tape fait le zéro.
- **Respiration** : deux minutes, un cercle qui gonfle et dégonfle.
- **Compteur** : une tape ajoute 1, un glissé enlève 1.
- **Où es-tu ?** : bouton dans l'appli (onglet Carte), page `http://adresse-de-la-carte/ou?cle=…`, ou la phrase. Il sonne 30 secondes, même en sourdine ; la carte doit être sur le Wi-Fi.
- **Pierre-feuille-ciseaux** (activités « Chifumi »), **dé** et **pile ou face** : on touche ou on secoue.
- **Blagues et devinettes** : sur demande, et parfois de lui-même. Modifiables dans Personnalité.
- **Humeur du jour** : grognon le lundi, en forme le vendredi, avec le compte à rebours de la prochaine date (moins de 30 jours).
- **Podomètre** : il compte les pas quand la carte est sur toi, et félicite à 1 000, 5 000 et 10 000. Estimation à régler sur la vraie carte.
- **Voiture garée** (GPS, sans Wi-Fi) : Réglages → Lieux → « Garer ici ». Il donne la distance, et le côté quand on marche (sinon le point cardinal : la carte n'a pas de boussole).
- **Chez moi** (GPS) : Réglages → Lieux → « Chez moi », ou « ici c'est chez moi ». Il t'accueille au retour (à moins de 80 m après en avoir été à plus de 200). Sans GPS, le retour sur le Wi-Fi après 30 minutes d'absence, ou ta présence dans Home Assistant, font de même. La position reste dans la carte.
- **Petits mots** (5 au plus) : « laisse un mot : pense au pain », ou la page `/mot` de la carte depuis un téléphone de la maison (lien Home Assistant activé). Une enveloppe s'affiche, il les donne un par tape.
- **Dates** (onglet Personnalité) : compte à rebours dès une semaine avant, fête le jour venu.
- **Journal** : à la première tape après 21 h, ou « raconte ta journée ».
- **Fêtes de saison** : neige et guirlande en décembre, chauves-souris fin octobre. Avec les images « Noël » et « Halloween », il se déguise : jamais, pendant la saison ou toute l'année (Personnalité → Déguisement, ou Réglages → Costume sur la carte).
- **Labyrinthe** (activités) : on penche la carte, ou on glisse le doigt.
- **Capteurs** (Réglages) : micro, penchement, GPS et batterie en direct, pour vérifier la carte.
- **Comportements** (onglet Personnalité) : bercement, danse, glissade, bouderie, occupations, rêves, journal et saisons se coupent ou se règlent.
- **Rencontre** : deux compagnons sur le même Wi-Fi se saluent (case « Rencontres », onglet Personnalité).

Avec Home Assistant, un panneau « Maison » en bulles affiche et commande tes entités, et un anneau montre la progression d'une impression 3D. Il peut aussi rejoindre le Wi-Fi de la maison (Home Assistant : `docs/HOME-ASSISTANT.md`), être mis à jour depuis le téléphone et discuter avec l'IA de ton choix (`docs/IA.md`).

> Le firmware compile, mais n'a pas encore été essayé sur une vraie carte.

## Partager

**Partager → version publique** : une archive du Studio avec les seuls compagnons non privés. Un compagnon inspiré d'un personnage connu reste privé : ne le publie pas et ne le vends pas.

## Vérifier

`bash tests/run_all.sh`

## Animations et IA
- L'onglet **IA (prompts)** donne les prompts (style animation 3D ou pixel art) : fiche de référence, une planche par animation, image par image, ou tout d'un coup.
- **Importer une planche** découpe la grille, retire le fond uni et recale les pieds pour éviter les tremblements.
- La liste des poses est dans `studio/anims.py` (modifiable).

## Appli téléphone (Android)
- `python mobile/build.py` construit `mobile/dist/` : des fichiers statiques à héberger en HTTPS, puis « Installer l'application » dans Chrome. Elle marche ensuite hors ligne.
- Elle reprend la page du Studio PC ; le moteur est dans `mobile/backend.js` (mêmes règles que le Python : toute évolution se fait des deux côtés).
- Elle ne contient que le compagnon public. Les compagnons privés s'importent en .zip.
- Envoi : sur la carte, menu > Recevoir (Wi-Fi) ; l'appli crée un fichier `.cpk` à envoyer depuis http://192.168.4.1.

## Propriété
**© 2026 RaphaelGrj - R-Bot. Tous droits réservés.** Usage personnel et non commercial permis ; redistribution et vente interdites sans accord. Détails dans [LICENSE.md](LICENSE.md).
