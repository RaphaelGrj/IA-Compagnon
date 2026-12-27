# Activer les votes du site (une seule fois, environ 5 minutes)

Sans ce réglage, la rubrique « Idées » marche déjà : les propositions arrivent par mail, mais il n'y a pas de vote.

1. Ouvre [sheets.new](https://sheets.new) avec ton compte Google et nomme la feuille « Porthole Pal - idées ».
2. Menu **Extensions**, **Apps Script**.
3. Efface le code affiché et colle tout le fichier [`tools/service-votes.gs`](../tools/service-votes.gs), puis enregistre.
4. **Déployer**, **Nouveau déploiement**, type **Application Web**.
   - Exécuter en tant que : **moi**
   - Qui a accès : **tout le monde**
5. Autorise le script (écrire dans cette feuille et t'envoyer des mails). Google affiche un avertissement car le script est le tien et n'est pas vérifié : « Paramètres avancés », puis « Accéder à… ».
6. Copie l'adresse qui finit par `/exec`.
7. Sur le site, **Gérer le site**, cadre « Idées et votes » : colle l'adresse, puis **Publier les changements**.

## Ensuite

- Chaque proposition t'arrive par mail et s'ajoute à l'onglet « Propositions » de la feuille.
- Pour la mettre au vote : **Gérer le site**, « Idées et votes », recopie le titre et le texte, puis publie.
- Quand c'est décidé, change son état : Prévu, Fait ou Pas retenu (le vote se ferme).
- Les votes sont comptés un par navigateur. Quelqu'un de motivé peut voter plusieurs fois : prends le résultat comme un avis, pas comme un scrutin.
