# Le compagnon et Home Assistant

La carte parle directement à Home Assistant sur le Wi-Fi de la maison (sans MQTT ni module à installer).
**Les premiers essais sur la vraie carte sont en cours.**

## 1. Relier la carte à la maison
1. Sur la carte : appui long → **Réglages** → **Recevoir (Wi-Fi)**.
2. Scanne le QR code avec l'appareil photo : le téléphone rejoint le réseau de la carte. Un second QR code
   apparaît alors : il ouvre la page (`192.168.4.1`). S'il signale « pas d'internet », reste connecté.
3. Section « Wi-Fi de la maison » : nom et mot de passe (réseau 2,4 GHz), puis **Enregistrer**.
4. **Copie la clé affichée**, puis appui long sur la carte pour quitter.
5. Appui long → **Réglages** → la ligne **Maison** affiche l'adresse de la carte. Réserve cette adresse dans ta box.

## 2. Home Assistant
Dans `secrets.yaml` (remplace ADRESSE et CLE) :

```yaml
compagnon_evenement: "http://ADRESSE/evenement?cle=CLE"
compagnon_etat: "http://ADRESSE/etat?cle=CLE"
```

Dans `configuration.yaml`, puis redémarre Home Assistant :

```yaml
rest_command:
  compagnon:
    url: !secret compagnon_evenement
    method: post
    content_type: "application/x-www-form-urlencoded"
    payload: "e={{ evenement | default('notification') }}&texte={{ texte | default('') | urlencode }}"

sensor:
  - platform: rest
    name: Compagnon humeur
    unique_id: compagnon_humeur
    resource: !secret compagnon_etat
    value_template: "{{ value_json.humeur }}"
    json_attributes: [confiance, evasion, batterie, en_charge, ecran, evenement, depuis]
    scan_interval: 10
```

## 3. Activer et régler dans le Studio (onglet Maison)
- **Activé** : sans cette case, la carte refuse les messages de la maison.
- **Réactions** : ajoute « Lave-linge » ; son identifiant est `lave_linge`. Bouton « Copier pour Home Assistant ».
- **Actions** : adresse de Home Assistant + identifiant d'un webhook. Dans Home Assistant : automatisation,
  déclencheur « Webhook », même identifiant, « accessible uniquement sur le réseau local ». En `http://` seulement.
- **Envoyer** : depuis le téléphone, « Créer le fichier des réglages », puis envoie-le sur la page de la carte
  (les images ne repartent pas). Depuis le PC, ils partent avec le compagnon.

## 4. Panneau « Maison » : voir et commander tes entités
1. Dans Home Assistant, crée de préférence un utilisateur **sans droits d'administrateur** pour la carte, connecte-toi avec,
   puis profil → **Sécurité** → **Jetons d'accès longue durée** → créer. Le jeton ne s'affiche qu'une fois.
2. Sur la carte : menu → Réglages → **Recevoir**, ouvre la page et colle le jeton dans « Panneau Maison ».
3. Dans le Studio, onglet **Maison** : coche « Activé », mets l'adresse (`http://ADRESSE:8123`, pas `https`),
   ajoute tes entités (`light.salon`, `switch.atelier`, `sensor.temperature_atelier`...), puis envoie sur la carte.
4. Sur la carte : appui long → **Maison** (la bulle est toujours là ; sans entité, elle dit quoi faire). Une bulle teintée = allumé. Les capteurs affichent leur valeur.
   L'état est relu toutes les 5 secondes tant que le panneau est ouvert (il se ferme après 20 s sans toucher).

**Impression 3D** : indique dans « Progression » le capteur en % fourni par l'intégration de ton imprimante, et de
préférence son capteur d'**état** (Bambu Lab : `running`, `pause`, `finish`, `failed` ; Klipper/Moonraker : `printing`,
`paused`, `complete`, `cancelled`...). Avec lui, une impression annulée retire l'anneau et le compagnon le signale.
Il est relu toutes les 20 secondes ; un anneau se remplit et le compagnon annonce la fin.

**« Où en est l'impression ? »** : tant qu'elle tourne (entre 1 et 99 %), une simple tape sur le personnage lui fait
donner le pourcentage. S'il dort, il l'affiche sans bruit. Pour qu'il le **dise à voix haute**, règle une voix sur la
page de la carte (« Voix du compagnon » : ElevenLabs ou API compatible OpenAI, avec une clé et Internet) ; sinon,
texte et petit son. Avec la conversation activée, tu peux aussi le lui demander avec « Parler ».

Le jeton reste dans la carte, mais passe en clair sur ton réseau local (`http`). Tu peux le révoquer à tout moment dans Home Assistant.

## 5. Exemples
Action à ajouter dans une automatisation (lave-linge, sonnette...) :

```yaml
action: rest_command.compagnon
data:
  texte: "La lessive est finie !"
```

`evenement` peut prendre tout nom d'événement du Studio : `bonne_nuit`, `reveil`, `bruit_fort`, `bonjour`, `midi`, `bonsoir`, `soleil`, `pluie`, `orage`, `neige`, `froid`, `chaud`...
Quand le compagnon dort (bouton « Dormir »), la carte répond `423` et ne réagit pas.

Dans l'autre sens (tu caresses le compagnon, la maison réagit) : déclenche sur l'attribut `evenement`
de `sensor.compagnon_humeur` (valeur `caresse`). Comme il est relu toutes les 10 secondes,
la réaction n'est pas instantanée et un geste peut être écrasé par le suivant.

## À savoir
- Wi-Fi allumé en permanence : l'autonomie sur batterie baisse nettement. La ligne « Maison » du menu permet de le couper.
- La clé passe en clair sur ton réseau local : ne publie pas ces adresses sur internet.

## Temps restant et point du matin

Dans le Studio, onglet **Maison**, deux champs facultatifs :

- **Temps restant** (carte Progression) : le capteur de durée restante de l'imprimante, en minutes, heures ou « 1:20:00 ». Une tape donne alors « 47 %, encore 1 h 20 ». Une heure de fin (date complète) n'est pas comprise.
- **Point du matin** : un capteur de température. À la première tape entre 5 h et midi, le compagnon donne la météo, cette température et l'impression en cours.

## Liste de courses, agenda et surveillances

Onglet **Maison** du Studio, puis envoie sur la carte. Le jeton (partie 4) est nécessaire.

- **Liste** : une entité `todo.…` (l'intégration « Liste de tâches locale » convient).
- **Agenda** : une entité `calendar.…`. Home Assistant ne donne que l'événement en cours ou le prochain. Il le dit au point du matin, sur demande, et l'annonce 15 minutes avant.
- **Surveillances** (8 au plus) : une entité, une condition (vaut, dépasse, passe sous), une durée et la phrase à dire. Par exemple `cover.garage` vaut `open` depuis 10 minutes. La valeur est l'état brut de Home Assistant (`on`, `off`, `open`, `closed`...). Il le dit une fois, puis attend que la condition cesse.

L'état est relu toutes les 20 secondes.

## Vivre avec la maison

Onglet **Maison** du Studio (le jeton est nécessaire) :

- **Lumière du soir** : une entité (`light.…`). Quand elle s'éteint entre 20 h et 3 h, il bâille.
- **Ma présence** : une entité `person.…`. Il t'accueille quand elle repasse à `home`, et dit « bonne route » quand tu pars.

### Laisser un mot depuis le téléphone

Ouvre la page `/mot` de la carte (même adresse et même clé que ses autres pages), ou envoie depuis Home Assistant l'événement `mot` avec un paramètre `texte`, comme les autres événements (partie 2). Le mot est gardé même s'il dort.

## Lui parler

La carte comprend ces phrases toute seule, sans IA :

| Tu dis | Il fait |
|---|---|
| « minuteur 12 minutes », « un minuteur d'une heure et demie », « préviens-moi dans 10 minutes » | lance le minuteur (180 min au plus) |
| « annule le minuteur » | l'arrête |
| « où en est l'impression ? » | dit le pourcentage et le temps restant |
| « allume le salon », « ferme le volet » | agit sur l'entité qui porte ce nom dans le Studio |
| « ajoute du lait à la liste » | ajoute à la liste de courses |
| « quel est mon prochain rendez-vous ? » | lit l'agenda |
| « on travaille », « arrête la concentration » | lance ou arrête la concentration |
| « je suis garé ici », « où est la voiture ? » | retient la place, puis donne la distance |
| « ici c'est chez moi » | retient la maison (GPS) |
| « laisse un mot : pense au pain », « lis mes messages » | garde un mot, ou le redit |
| « raconte ta journée » | dit ce que vous avez fait |

- Le nom à dire est le **nom court** de l'entité (rubrique Maison du Studio).
- Serrures, alarmes et capteurs ne se commandent jamais à la voix.
- Une phrase avec « pas » ou « ne » n'est pas prise pour un ordre.
- À la voix, il faut avoir réglé l'adresse de transcription. L'IA n'est pas nécessaire pour ces ordres.
- Tu peux aussi les taper depuis le téléphone, là où tu lui écris d'habitude.
