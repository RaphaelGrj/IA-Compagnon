# Notes de version

## 0.9.3 (en cours de développement)

Dans le Studio et le code source ; pas encore essayé sur la carte, ni dans l'installation depuis le navigateur.

- **Taille du personnage** à l'écran : curseur de 50 à 200 % sous l'aperçu (onglet Images), envoyé avec le compagnon sans changer le programme.
- **Atelier marionnette** : oreille, queue et antenne facultatives, avec une case à décocher si le personnage n'en a pas.
- **Studio** : la page se reconnecte après une relance du Studio au lieu d'afficher « Failed to fetch », et un message clair s'affiche s'il est fermé.
- **Pixel Watch** (Wear OS) : première appli montre et onglet « Montre Google » pour l'installer et y envoyer un personnage.
- **QR codes à montrer** (menu Outils) : Wi-Fi des invités et trois liens, saisis sur la page de la carte et gardés dans la carte.
- Bruits d'action : croquer, mâcher, lécher, boire, aspirer, avec un choix « Bruit » par objet dans le Studio.
- **Son du Porthole Pal** : volume de la puce audio et des bruitages fortement remonté (correctif à vérifier sur la carte).
- **Wi-Fi et IA par le câble** : dans l'onglet Carte, Wi-Fi, jeton Home Assistant et clés de l'IA partent par USB ; le Studio ne les garde pas. Boutons « Tester la connexion » et « Essayer le son ».
- **Pièces de la maison** : images et entités par pièce, import depuis Home Assistant, menu « Maison » en diapos sur la carte.
- **Porthole Watch** (premier programme, jamais essayé sur la montre) : écran 1,69", heure réglable dans l'onglet Cadran, envoi depuis le Studio.
- **Plusieurs personnages sur la microSD** : chacun a son dossier, un envoi l'ajoute aux autres, et on en change sur la carte (Réglages → Personnage). Jauges et complicité restent propres à chacun ; les réglages de la carte suivent.
- **Sa vie derrière l'écran** : des occupations qui s'enchaînent (il fait le tour de son écran, toque à la vitre, cherche le bord, lit, fait la sieste...), la nuit il se couche.
- **Il te sollicite** : un jeu, une blague, une devinette, ou à manger et à boire quand il en a besoin. Deux tapes pour dire oui.
- **Mode zen** (réglages) : il bouge et parle beaucoup moins.
- **Éteindre** : bouton dans les réglages de la carte, à confirmer d'un second appui.
- **Personnages de la carte** : dans l'onglet Carte du Studio PC, voir ceux qui y sont, les sauvegarder sur le PC, les supprimer et les renvoyer.
- **Envoi de plusieurs personnages** : dans l'onglet Carte du Studio PC, coche ceux à envoyer ; ils partent à la suite sur la microSD.
- **Nouveau personnage avec une IA** : prompt à copier dans l'onglet IA, puis bouton « Importer une fiche (JSON) » dans Personnalité ; les textes se remplissent, les images ne changent pas.
- **Import des planches** : un seul écran dans l'atelier marionnette, pour plusieurs planches à la fois, avec aperçu nommé case par case, colonnes et lignes préremplies et tolérance du fond.
- **Portrait à la demande** : avec un compagnon en corps entier, Réglages → Portrait sur la carte zoome sur la tête et les épaules, sans repasser par le Studio.
- **Lumo** : au repos il garde son sourire, en corps entier comme en portrait (les images de repos défectueuses sont retirées).
- **Appli Android** : les trois modes d'animation y sont aussi (atelier marionnette au doigt, planches, import des séquences 3D).
- **Atelier marionnette** : barre « Tolérance du fond » pour régler le détourage des images importées, et bouton « Annuler » (Ctrl+Z).
- **Images plus nettes sur microSD** (style 3D) : gardées à la taille de l'écran (341 px en corps entier au lieu de 284). Réimporte tes planches pour en profiter.
- **Effets animés en rig 2D** : joues rouges, fumée de colère, larmes, goutte de sueur, Zzz, cœurs, étoiles et surprise, ajoutés par l'atelier (désactivables).
- **Découpe assistée** (face, profils et dos) : contours et articulations créés à partir de quelques repères qu'on peut glisser ; une tape suffit pour les yeux et la bouche.
- **microSD** : les images peuvent aller sur une carte microSD au lieu de la mémoire de la carte.
- **Trois modes d'animation** : image par image, animation 2D (rig) ou animation 3D. Chaque mode garde ses propres fichiers.
- **Atelier marionnette** (Studio sur ordinateur) : quelques vues du personnage, découpées en parties, et le Studio crée des animations à 20 images par seconde.
- **Planches** : l'onglet IA donne les prompts (6 vues, expressions, clignements de profil) et le Studio les découpe.

## 0.9.2 (bêta) — 27 décembre 2026

- **Animation de démarrage** « Porthole Pal » : le hublot apparaît au centre, glisse à gauche et le nom en sort, avec le copyright en bas. Sur la carte et dans le Studio (onglet Essayer, bouton « ▶ Démarrage »).

## 0.9.1 (bêta) — 26 décembre 2026

- **Mise à jour par Wi-Fi** : sur la carte, Réglages → À propos → « Mettre à jour ». On peut aussi envoyer le fichier `firmware.bin` depuis la page Wi-Fi de la carte. Le compagnon et les réglages sont gardés.
- **Anglais** : la carte suit la langue du compagnon ; le Studio et l'appli ont un bouton FR / English ; l'installation depuis le navigateur existe en anglais.
- Proposition d'un compagnon : la langue est précisée.
- **Nouveau Lumo** : un petit robot en 3D, animé en corps entier.
- **Nouvelles icônes** de série pour le menu, les objets et les jauges.

**À faire une fois si tu avais la 0.9.0** : la mémoire de la carte est découpée autrement. Réinstalle par câble USB (depuis le site ou le Studio), puis renvoie ton compagnon.

## 0.9.0 (bêta) — 26 décembre 2026

Première version publiée.

- Studio : création du compagnon (images, expressions, personnalité, menu, Maison, essai)
- Appli Android (Studio dans le navigateur, hors ligne)
- Programme de la carte Waveshare ESP32-S3-Touch-AMOLED-1.75
- Boîtier imprimé en 3D
- Installation depuis le navigateur, compagnon Lumo
- Site : montage, matériel, compagnons, proposition d'un compagnon, dépannage, version anglaise

Bêta : tout n'a pas encore été vérifié sur la carte.
