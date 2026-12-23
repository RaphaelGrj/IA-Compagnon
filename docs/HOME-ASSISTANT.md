# Le compagnon et Home Assistant

La carte parle directement à Home Assistant sur le Wi-Fi de la maison (sans MQTT ni module à installer).
**Pas encore essayé sur une vraie carte.**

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
4. Sur la carte : appui long → **Maison**. Une bulle teintée = allumé. Les capteurs affichent leur valeur.
   L'état est relu toutes les 5 secondes tant que le panneau est ouvert (il se ferme après 20 s sans toucher).

**Impression 3D** : indique dans « Progression » le capteur en % fourni par l'intégration de ton imprimante.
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
