# Porthole Pal

*Compagnon de bureau IA pour écran rond ESP32-S3, créé avec le Studio Compagnon.*

**[Site du projet](https://raphaelgrj.github.io/IA-Compagnon/)** · [Appli Android](https://raphaelgrj-studio-compagnon.static.hf.space/) · [M'offrir un café](https://buymeacoffee.com/raphaelgrj)

![Animation de démarrage : le hublot glisse et le nom Porthole Pal en sort](docs/images/demarrage.gif)

![Le boîtier : vue d'ensemble, éclaté, puis refermé](docs/images/boitier.gif)



**Ton personnage à toi, vivant dans un petit écran rond.** Tu choisis son apparence, son caractère et ses réactions dans le Studio, puis tu l'envoies sur une carte Waveshare ESP32-S3-Touch-AMOLED-1.75.

![Le compagnon sur l'écran rond : au repos, menu, notification, appel, maison, guidage, minuteur, téléphone](docs/images/ecrans.png)

*Les captures viennent de l'écran simulé du Studio, avec « Lumo », le compagnon d'origine.*

> Les premiers essais sur la vraie carte sont en cours : tout n'y a pas encore été vérifié, en particulier le lien avec le téléphone.

**Sommaire** : [Le matériel](#le-matériel) · [Personnage](#mets-le-personnage-que-tu-veux) · [Démarrage](#démarrage-rapide) · [Fonctionnalités](#toutes-les-fonctionnalités) · [Maison et IA](#la-maison-et-la-conversation) · [Appli](#appli-téléphone-android) · [Envoyer sur la carte](#envoyer-sur-la-carte) · [Copyright](#copyright)


**[Installer depuis le navigateur](https://raphaelgrj.github.io/IA-Compagnon/installer.html)** (version 0.9.2 bêta) · [Proposer un compagnon](https://raphaelgrj.github.io/IA-Compagnon/proposer.html) · [Notes de version](CHANGELOG.md) · [English](README.en.md)

## Le matériel

| Pièce | Précision |
|---|---|
| Waveshare ESP32-S3-Touch-AMOLED-1.75 | Version -G pour le GPS |
| Batterie LiPo 3,7 V 2000 mAh, connecteur MX1.25 | Format 103450, avec protection |
| Petit haut-parleur | Environ 30 × 20 × 6 mm |
| Antenne GPS plate (version -G) | Jusqu'à 27,15 × 27,15 mm |
| Vis à tête fraisée | 3 × M2 × 5 et 4 × M2 × 10 |
| Boîtier imprimé en 3D | Rond, 69,2 mm, anneau pour dragonne, sans vis visible de face |

Le [site du projet](https://raphaelgrj.github.io/IA-Compagnon/) donne la liste d'achat, le montage pas à pas et des compagnons à télécharger.

> Batterie LiPo : vérifie la polarité du connecteur avant de brancher, ne la perce pas, ne la coince pas, et fais contrôler le montage par quelqu'un qui s'y connaît avant de t'en servir.

## Mets le personnage que tu veux

**Tout est là pour donner à ton compagnon l'apparence de n'importe quel personnage** : héros, animal, mascotte, portrait dessiné, pixel art, rendu 3D. Aucune ligne de code à écrire : tu remplaces des images.

### Trois façons de l'afficher

![Visage, portrait, corps entier](docs/images/modes.png)

- **Visage** : de grands yeux expressifs.
- **Portrait** : tête et épaules.
- **Corps entier** : il marche, s'assoit, saute et tombe. Dessine « Marche » vers la droite, la gauche est obtenue en miroir.

### Une case pour chaque image

![Onglet Images du Studio](docs/images/studio-images.png)

- Chaque image a sa case nommée, avec la description de la pose attendue et le rendu animé à côté.
- Import image par image, par lot, ou en **découpant une planche** ; le fond uni est retiré automatiquement et les pieds sont recalés pour éviter les tremblements.
- **Une seule image suffit pour commencer** : il respire, cligne et bouge quand même. La série complète rend les animations fluides.

### Les images fabriquées avec une IA

![Onglet IA (prompts) du Studio](docs/images/studio-ia.png)

L'onglet **IA (prompts)** rédige les demandes à copier dans ton générateur d'images : fiche de référence du personnage, une planche par animation, ou image par image. Style au choix (film d'animation 3D ou pixel art), à partir d'une description ou d'une image de référence.

### Tout le reste se personnalise aussi

| Ce que tu changes | Où |
|---|---|
| Expressions : images, vitesse, effet ; création de nouvelles | Expressions |
| Réaction à chaque événement : expression, son, répliques | Réactions |
| Caractère, tempérament, évolution, couleurs, blagues, dates, rappels | Personnalité |
| Menu rond : place, nom et logo de chaque bulle | Menu et soins |
| Objets à manger et à boire, jauges : un PNG chacun, et leurs effets | Menu et soins |
| Costumes de Noël et d'Halloween | Images et Personnalité |

![Onglet Personnalité](docs/images/studio-perso.png)
![Onglet Réactions](docs/images/studio-react.png)
![Onglet Expressions](docs/images/studio-expr.png)
![Onglet Menu et soins](docs/images/studio-soins.png)

> Un personnage qui appartient à quelqu'un d'autre (film, série, jeu) reste à usage personnel : garde-le « privé », ne le publie pas et ne le vends pas.

### Avec ComfyUI, sur ton ordinateur

À partir d'une seule image de ton personnage, le [kit ComfyUI](site/sprites/porthole-pal-sprites-comfyui.zip) génère les 34 animations (184 images). La marche à suivre et les modèles à télécharger sont sur le [site du projet](https://raphaelgrj.github.io/IA-Compagnon/).

### Trois façons de l'animer

Dans l'onglet Images du Studio : **image par image**, **animation 2D (rig)** ou **animation 3D** (un personnage avec squelette rendu dans Blender avec `tools/rendu_3d.py`). En rig 2D (en cours de développement), une découpe assistée prépare les parties et des effets animés (joues rouges, fumée, larmes, Zzz…) accompagnent les expressions. Pour le rig, l'onglet IA donne les prompts des planches (6 vues, expressions, clignements de profil) ; dans l'atelier marionnette, **Importer des planches** retire le fond et range chaque case à sa place, tu vérifies les contours et il crée les animations. Les deux derniers modes demandent une microSD et ne sont pas encore essayés sur la carte.

**La différence, avec Lumo** (rendu de l'écran simulé du Studio) :

![Comparaison image par image et animation 2D : coucou, surprise, saut et tristesse](docs/images/comparaison-animation.gif)

| | Image par image | Animation 2D (rig) |
|---|---|---|
| Ce qu'il faut fournir | les images de chaque animation | quelques vues et les expressions |
| Images par animation ici | 4 à 8 | 24 à 60 (20 par seconde) |
| Effets (larmes, « ! »…) | dessinés dans les images | ajoutés par le Studio |

## Démarrage rapide

**[Télécharger le Studio (zip)](https://github.com/RaphaelGrj/IA-Compagnon/archive/refs/heads/main.zip)**, extrais tout, puis :

- **Windows** : double-clic sur `Lancer-Studio.bat`
- **macOS** : double-clic sur `lancer-studio.command`
- **Linux** : `./lancer-studio.sh`

Il faut Python 3 (sous Windows, le lanceur propose de l'installer). Le premier lancement prend quelques minutes et a besoin d'internet. Le Studio s'ouvre dans le navigateur et reste sur ton ordinateur.

## Créer un compagnon

1. **Compagnons** : créer (page blanche ou copie), ouvrir, exporter, importer. Créer n'efface rien.
2. **Personnalité** : caractère, tempérament, évolution, couleurs.
3. **Images** (ou **IA (prompts)**) : choisir le mode d'affichage et remplir les cases.
4. **Expressions** et **Réactions** : ce qu'il montre et dit, et quand.
5. **Essayer** : l'écran rond simulé, avec tous les événements.
6. **Carte Waveshare** : envoyer.

Cliquer sur **Enregistrer** (ou Ctrl+S) après des changements. **Historique** permet de revenir en arrière.

![Onglet Essayer](docs/images/studio-essai.png)

## Toutes les fonctionnalités

Au démarrage, le hublot apparaît, glisse à gauche et le nom « Porthole Pal » en sort. Dans le Studio : onglet Essayer, bouton « ▶ Démarrage ».

Il n'est jamais immobile : il respire, cligne, regarde sur les côtés et sautille, même avec une seule image. Il affiche ses expressions et ses répliques, joue des sons, et réagit au toucher, au mouvement, à la batterie, à l'heure et, avec le GPS et le Wi-Fi, à la marche et à la météo.

Un **appui long** ouvre le menu caché en bulles rondes, comme sur une montre : activités, manger, boire, fumer (compagnons privés seulement), jauges de bonheur, humeur, faim et soif, maison, outils, dormir, réglages. La place, le nom et le logo de chaque bulle se changent dans « Menu et soins ».

### Un personnage vivant
- **Vivant** : bercé doucement, il s'endort (une secousse le réveille, ronchon) ; il danse quand il entend un rythme ; il glisse quand on penche la carte ; il vit sa vie derrière son écran (il en fait le tour, toque à la vitre, cherche une sortie, lit, fait la sieste) ; au réveil, il raconte un rêve fait de la veille ; oublié six heures en journée, il boude jusqu'à une caresse.
- **Il te sollicite** : de temps en temps il propose un jeu, une blague ou une devinette, et demande à manger ou à boire quand il en a besoin. Deux tapes pour dire oui.
- **Mode zen** (Réglages → Zen) : il bouge et parle beaucoup moins, et ne propose plus de jeux.
- **Toucher** : une tape seule ne l'interrompt pas. Deux tapes rapides le font réagir, la caresse (glisser) marche comme avant. Menus, jeux, compteur et sonneries réagissent à la première tape.
- **Dormir** : « ne pas déranger ». Plus de répliques, de sons ni de réactions, écran très faible, jusqu'à « Réveiller » (l'état est gardé après extinction).
- **Heure et météo** : il salue le matin, à midi et le soir, somnole la nuit, et réagit au soleil, à la pluie, à l'orage, à la neige, au froid et au chaud. La météo vient d'[Open-Meteo](https://open-meteo.com) : il faut le Wi-Fi, et une ville saisie sur la page Wi-Fi de la carte (ou une position GPS). La ville, ou la position arrondie à environ 1 km, est envoyée à ce service.
- **Humeur du jour** : grognon le lundi, en forme le vendredi, avec le compte à rebours de la prochaine date (moins de 30 jours).
- **Fêtes de saison** : neige et guirlande en décembre, chauves-souris fin octobre. Avec les images « Noël » et « Halloween », il se déguise : jamais, pendant la saison ou toute l'année (Personnalité → Déguisement, ou Réglages → Costume sur la carte).
- **Journal** : à la première tape après 21 h, ou « raconte ta journée ».
- **Rencontre** : deux compagnons sur le même Wi-Fi se saluent (case « Rencontres », onglet Personnalité).
- **Comportements** (onglet Personnalité) : bercement, danse, glissade, bouderie, occupations, rêves, journal et saisons se coupent ou se règlent.

### Au quotidien
- **Outils** (bulle du menu, à la place de « Minuteur ») : minuteur, réveil, veilleuse, blague, devinette, dé, pile ou face, pas, dates, niveau à bulle, respiration, compteur, message vocal, QR codes (Wi-Fi des invités et trois liens, saisis sur la page de la carte : Réglages → Recevoir).
- **Rappels** (onglet Personnalité, 8 au plus) : à heure fixe ou toutes les x minutes, jusqu'à deux tapes ; il insiste trois fois, toutes les 5 minutes.
- **Réveil** : heure réglable sur la carte, dans le Studio ou à la voix (« réveille-moi à 7 h 30 »), tous les jours ou en semaine. La lumière et le son montent ; on le touche ou on le secoue pour l'arrêter. Il sonne même si le son est coupé. La carte doit rester allumée et à l'heure.
- **Concentration** : 4 fois 25 minutes avec 5 minutes de pause (pastille en haut de la page Outils → Minuteur, ou « on travaille »). Il se tait pendant le travail.
- **Veilleuse** : lumière chaude qui s'éteint toute seule après 30 minutes, ou d'une tape.
- **Dates** (onglet Personnalité) : compte à rebours dès une semaine avant, fête le jour venu.
- **Petits mots** (5 au plus) : « laisse un mot : pense au pain », ou la page `/mot` de la carte depuis un téléphone de la maison (lien Home Assistant activé). Une enveloppe s'affiche, il les donne un par tape.
- **Podomètre** : il compte les pas quand la carte est sur toi, et félicite à 1 000, 5 000 et 10 000. Estimation à régler sur la vraie carte.
- **Chez moi** (GPS) : Réglages → Lieux → « Chez moi », ou « ici c'est chez moi ». Il t'accueille au retour (à moins de 80 m après en avoir été à plus de 200). Sans GPS, le retour sur le Wi-Fi après 30 minutes d'absence, ou ta présence dans Home Assistant, font de même. La position reste dans la carte.
- **Voiture garée** (GPS, sans Wi-Fi) : Réglages → Lieux → « Garer ici ». Il donne la distance, et le côté quand on marche (sinon le point cardinal : la carte n'a pas de boussole).
- **Où es-tu ?** : bouton dans l'appli (onglet Carte), page `http://adresse-de-la-carte/ou?cle=…`, ou la phrase. Il sonne 30 secondes, même en sourdine ; la carte doit être sur le Wi-Fi.
- **Réglages sur la carte** : luminosité, son (muet à très fort), mise en veille après x minutes sans le toucher (ou jamais), bavardage.
- **Capteurs** (Réglages) : micro, penchement, GPS et batterie en direct, pour vérifier la carte.

### Jeux et activités
- **Simon** : quatre zones de couleur et quatre sons, la suite s'allonge (12 au maximum).
- **Boule magique** : pose ta question, secoue-le.
- **Perroquet** : parle, il répète avec une petite voix. **Message vocal** (Outils, ou « enregistre un message ») : il le rejoue au prochain double appui. Les deux utilisent le micro de la carte.
- **Chaud-froid** : va à la cachette, lance l'activité, éloigne-toi et passe-le à quelqu'un qui cherche (GPS, en extérieur).
- **Niveau à bulle** : il roule comme la bulle ; une tape fait le zéro.
- **Respiration** : deux minutes, un cercle qui gonfle et dégonfle.
- **Compteur** : une tape ajoute 1, un glissé enlève 1.
- **Pierre-feuille-ciseaux** (activités « Chifumi »), **dé** et **pile ou face** : on touche ou on secoue.
- **Blagues et devinettes** : sur demande, et parfois de lui-même. Modifiables dans Personnalité.
- **Labyrinthe** (activités) : on penche la carte, ou on glisse le doigt.

### Avec ton téléphone Android
- **Téléphone (Android)** : messages, WhatsApp, Snapchat et appels s'affichent comme sur une montre connectée, via l'appli libre [Gadgetbridge](https://gadgetbridge.org). Installe-la depuis [F-Droid](https://f-droid.org/packages/nodomain.freeyourgadget.gadgetbridge/) (la version « Bangle.js » n'est pas proposée aux Android récents). Sur la carte : appui long → Outils → Téléphone → Activé ; dans Gadgetbridge, ajoute l'appareil « Espruino Compagnon » (type Bangle.js), saisis le code affiché, puis autorise l'accès aux notifications. Le texte des messages reste caché tant que tu ne l'actives pas.
- **Avec le téléphone relié**, aussi :
  - **Musique** : il danse, annonce le titre ; pause, suivant, précédent et volume depuis Outils → Téléphone → Musique.
  - **Réponses** : deux tapes pendant une notification qui l'autorise, puis « J'arrive », « Je te rappelle », « Ok ! » ou « Pas maintenant ».
  - **Alerte d'oubli** après une minute sans liaison, **rappel des rendez-vous** dix minutes avant, **météo** (avec une appli météo compatible Gadgetbridge), **guidage** (appli de navigation reconnue), **réveil** du téléphone, **GPS** du téléphone (désactivé par défaut), batterie et pas envoyés à Gadgetbridge.
  - **Actions** (Tasker) : dans Gadgetbridge, autoriser les « intents » ; dans Tasker, réagir aux intents `fr.rbot.compagnon.LAMPE`, `.SILENCE` et `.PHOTO`.
  - Dans Gadgetbridge, activer aussi la synchronisation de l'agenda des réveils et du GPS selon ce que tu veux utiliser.

### La maison et la conversation
La bulle **Maison** est toujours dans le menu ; tant qu'aucune entité n'est ajoutée, elle explique comment faire. Avec Home Assistant, ce panneau en bulles affiche et commande tes entités (lumières, prises, volets, scènes, capteurs…), et un anneau montre la progression d'une impression 3D. La maison peut aussi faire parler le compagnon (lave-linge terminé, sonnette, garage resté ouvert). Détails : [docs/HOME-ASSISTANT.md](docs/HOME-ASSISTANT.md).

Il peut aussi discuter avec l'IA de ton choix, à la voix : [docs/IA.md](docs/IA.md).

![Onglet Maison](docs/images/studio-maison.png)

## Appli téléphone (Android)

![L'appli : essayer, images, menu](docs/images/application-android.png)

Le Studio existe aussi en application pour téléphone : [ouvrir l'appli](https://raphaelgrj-studio-compagnon.static.hf.space/). Dans Chrome, « Installer l'application » ; elle marche ensuite hors ligne.

- Elle ne contient que le compagnon public. Les compagnons privés s'importent en .zip.
- Envoi vers la carte : sur la carte, menu > Recevoir (Wi-Fi) ; l'appli crée un fichier `.cpk` à envoyer depuis http://192.168.4.1.
- Pour la reconstruire : `python mobile/build.py` produit `mobile/dist/` (fichiers statiques à héberger en HTTPS). `mobile/backend.js` reprend les règles de `studio/model.py` : toute évolution se fait des deux côtés.

## Envoyer sur la carte

Pour ajouter des entités ou changer le compagnon, le bouton « Seulement le compagnon (rapide) » suffit. Après une mise à jour du Studio, utilise « Envoyer programme + compagnon ».

1. Onglet Carte : installer PlatformIO si demandé, puis relancer le Studio.
2. Brancher la carte en USB-C et « Chercher les ports ».
3. Première fois : **Test matériel** (conseillé), puis **Envoyer programme + compagnon**.
4. Poser la carte à plat et cliquer **Calibrer**.

**Plusieurs personnages** (microSD) : coche-les à l'étape 3, puis change-en sur la carte (Réglages → Personnage). À l'étape 4, « Voir les personnages » permet de les sauvegarder sur le PC (dossier `sauvegardes_carte`), de les supprimer ou de les renvoyer.

**Éteindre** : Réglages → Éteindre, puis un second appui pour confirmer. On rallume avec le bouton PWR.

L'envoi remplace ce qu'il y a sur la carte.

**Mettre à jour le programme** : sur la carte, Réglages → À propos → « Mettre à jour » (Wi-Fi). La langue de la carte (français ou anglais) suit celle du compagnon.

## Partager

**Partager → version publique** : une archive du Studio avec les seuls compagnons non privés.

Le [site](https://raphaelgrj.github.io/IA-Compagnon/) a un onglet Compagnons pour télécharger des compagnons exportés en .zip.

## Vérifier

`bash tests/run_all.sh`

## Copyright

**© 2026 RaphaelGrj - R-Bot. Tous droits réservés.**

Le Studio Compagnon (Studio, appli, firmware, icônes, textes et compagnon « Lumo ») est la propriété de RaphaelGrj - R-Bot. Usage personnel et non commercial permis ; redistribution et vente interdites sans accord écrit. Les images et les textes que tu crées pour ton compagnon restent à toi. Détails dans [LICENSE.md](LICENSE.md).
