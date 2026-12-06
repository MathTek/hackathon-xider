# Visualiseur de bâtiment

Cette étape réalise le premier objectif de `hackathon.md` : charger un modèle
OBJ et l'examiner. La pièce scannée intégrée sur `main` est conservée dans `assets/room/` avec ses
attributions. Le bâtiment de démonstration est un exemple fictif de 60 triangles,
créé pour le projet et distribué sous la licence MIT du dépôt.

## Essayer sans scan

```sh
cmake --preset default
cmake --build --preset default --parallel 8
GETTING_STARTED_PAGE=12 ./build/bin/getting_started
```

Depuis l'accueil du starter, le bouton **Explorer le bâtiment** ouvre la même
vue. **Gauche / Droite** tournent le modèle ; **Haut / Bas** l'inclinent ;
**Zoom - / Zoom +** ajustent sa taille. **Réinitialiser** rétablit la perspective
initiale. L'inclinaison et le zoom sont bornés. Le cadrage prend en compte les
trois dimensions du modèle, y compris sa profondeur.

**X - / X +** déplacent la maquette horizontalement et **Y - / Y +** la
déplacent verticalement. **Proche / Loin** règlent sa profondeur ; **Centrer**
annule seulement le déplacement, tandis que **Réinitialiser** rétablit aussi la
rotation et le zoom. Le déplacement n'a pas de limite imposée ; ses valeurs sont
affichées sous la maquette. Ces valeurs sont des unités du visualiseur, pas des
mètres : la taille réelle et l'alignement dans la pièce physique demanderont un
rendu spatial et le passthrough sur le casque.

Le visualiseur charge d’abord le scan OBJ importé, puis la **Pièce scannée**
fournie dans `assets/room/`, et enfin l’exemple fictif si ces modèles sont absents.
La pièce utilise `room-display.obj`, dont l’orientation d’inspection est déjà
appliquée. Le bouton **Réinitialiser** retrouve cette orientation pour la pièce.
**Exemple**, **Pièce scannée** et **Scan OBJ** permettent de choisir le modèle.
Un échec de chargement conserve le modèle précédent. La scène conserve son
conteneur transparent ; le panneau des outils a sa propre surface lisible.

## Préparer le plan d’intervention

Le panneau **Repères d’intervention** permet de préparer le bâtiment affiché :

1. Choisir **Accès** (vert) ou **Risque** (rouge), puis cliquer une surface du
   bâtiment avec le bouton gauche. Chaque outil place un seul repère ; le
   sélectionner à nouveau pour en ajouter un autre. **Annuler** quitte l’outil.
2. Cliquer près du repère ou utiliser **Préc. / Suiv.** pour le sélectionner.
   Son numéro apparaît sur la maquette et le panneau indique sa position dans
   la liste.
3. Modifier **Nom du repère**, puis choisir **Appliquer le nom**. Le nom doit
   contenir du texte et tenir dans 120 octets UTF-8.
4. Pour une zone à risque, utiliser **Rayon - / Rayon +**. Le rayon est borné
   entre 1 et 25 % de la diagonale du modèle. La valeur est proportionnelle à
   la maquette, sans unité métrique. **Supprimer** retire le repère sélectionné.

Le clic droit maintenu tourne la caméra ; ZQSD permet de se déplacer. Sur Mac,
un clic à deux doigts maintenu sur le trackpad sert de clic droit. Les commandes
caméra sont suspendues pendant la saisie du nom et rétablies en quittant le champ.
Les boutons de rotation, de zoom et de déplacement conservent les repères sur le
bâtiment. Le placement et le tracé suivent la géométrie déplacée, même hors du
cadre initial. Un clic sur un bouton ou un champ reste réservé à cette commande.

Chaque modification appliquée est enregistrée automatiquement dans le stockage
local de l’application. **Enregistrer** permet de réessayer après une erreur.
Un échec de sauvegarde conserve les modifications en mémoire et bloque le retour
à l’accueil ainsi que le changement de modèle ; ne pas fermer l’application avant
une sauvegarde réussie. Si le stockage local est indisponible, le panneau indique
que le plan est conservé seulement pour la session.

Le plan est associé à une empreinte de la géométrie : l’exemple et un scan différent
ont des plans distincts, et changer seulement la texture conserve les repères.
Une modification des triangles peut créer une nouvelle empreinte. Un plan enregistré
illisible reste intact et désactive l’édition de ce modèle. Jusqu’à 128 repères
peuvent être ajoutés par plan. Un clic hors du modèle ne place rien ; la surface
la plus proche est choisie, même si d’autres faces sont derrière.

## Tracer un parcours d’intervention

1. Placer les accès et les zones à risque nécessaires, puis choisir **Tracer**.
2. Cliquer l’accès de départ : **P1** apparaît sur la maquette. Un parcours
   commence toujours par un accès existant.
3. Cliquer les repères à rejoindre dans l’ordre souhaité. Un clic sur une surface
   entre les repères ajoute un point intermédiaire pour dessiner un détour.
   Le bouton **+ repère** ajoute aussi le repère actuellement sélectionné avec
   **Préc. / Suiv.**, ce qui facilite le choix de repères superposés.
4. Choisir **Terminer** pour quitter le tracé. **Tracer** permet de le poursuivre.
   **Retirer point** annule la dernière étape ; **Effacer tracé** retire uniquement
   le parcours et conserve les accès et risques.

Les points **P1, P2, …** et les flèches bleues indiquent l’ordre et le sens du
parcours. Les segments sont droits : ajouter des points aux angles et aux détours.
Un trajet peut revenir à un accès déjà visité. Le panneau affiche le nombre de
points ; une première étape seule peut être sauvegardée pour reprendre plus tard.
La limite est de 128 points par parcours, avec un parcours par bâtiment.

Le tracé est enregistré automatiquement dans le même plan local que les repères
et reste attaché à la maquette pendant la rotation et le zoom. Les plans créés
avant l’ajout de cette fonction conservent leurs repères et démarrent avec un
parcours vide. Si un repère utilisé dans le tracé est supprimé, le parcours est
également effacé et le panneau le signale, pour éviter de relier deux étapes à
travers une étape supprimée. Les mêmes protections de sauvegarde s’appliquent.

## Exporter et importer un plan

**Fichiers** ouvre l'écran d'échange pour le bâtiment courant. Le champ indique
le chemin du fichier `.xiderplan` ; il peut être remplacé par le chemin souhaité.
Sur ordinateur, le dossier proposé est `Documents/XIDER/plans/`.

- **Exporter** écrit les repères et le parcours, avec l'identité de la géométrie.
  Un fichier existant demande confirmation avant remplacement.
- **Importer** vérifie le document et affiche le nombre de repères et d'étapes.
  **Confirmer** remplace le plan du bâtiment courant et revient au visualiseur ;
  **Annuler** conserve le plan actuel. Un autre bâtiment ou un document invalide
  est refusé. Les modèles et textures ne sont pas inclus dans le fichier.
- **Retour au bâtiment** conserve le modèle choisi et sa position d'inspection.
  Un échec de sauvegarde après import conserve le nouveau plan en mémoire et
  bloque la navigation ; **Enregistrer** permet de réessayer.

Sur Quest, le dossier proposé est le dossier externe de l'application, sous
`Android/data/com.etib.getting_started/files/plans/`. Le même modèle doit être
embarqué sur les deux appareils. Avec un casque connecté et autorisé :

```sh
adb push intervention.xiderplan /sdcard/Android/data/com.etib.getting_started/files/plans/intervention.xiderplan
adb pull /sdcard/Android/data/com.etib.getting_started/files/plans/intervention.xiderplan
```

Créer ce dossier avec `adb shell mkdir -p` s'il n'existe pas encore. Le document
est versionné et lisible comme texte ; ne pas le modifier à la main. Le partage
copie le fichier, sans synchronisation automatique entre les appareils.

Les chemins longs restent dans un champ de largeur fixe. Les flèches déplacent
le curseur et font défiler le texte ; l’indication sous le champ signale les
parties masquées. Début/Fin, Maj + flèches et les raccourcis de sélection,
copie/coupe/collage (Cmd sur Mac, Ctrl ailleurs sur le bureau) agissent sur le
chemin complet. Le curseur affiché ne fait pas partie du fichier enregistré.
Le presse-papiers système est relié au bureau ; sans cette passerelle, les
raccourcis utilisent seulement la copie locale à l’application.

Le panneau utilise deux onglets : **Fichiers** pour les échanges et **Consignes**
pour les étapes. Les commandes de retour et les messages restent dans la carte.
Le déplacement artificiel de la caméra est suspendu dans ce panneau, puis rétabli
au retour au bâtiment. Un changement d’onglet conserve les champs ; une consigne
invalide bloque la sortie et reste modifiable.

## Donner des consignes aux étapes

Dans le panneau **Fichiers**, l’onglet **Consignes** permet de parcourir les
points, d'ajouter une courte consigne et de marquer une étape terminée.
**Appliquer consigne** garde la saisie ; changer d'étape, exporter ou revenir au
bâtiment applique aussi une consigne valide. Une saisie invalide bloque ce départ
et reste modifiable. **Réouvrir étape** remet une étape à faire. L’aperçu sous le champ montre
la consigne valide complète sur plusieurs lignes distinctes. Le champ conserve
le même défilement et les mêmes raccourcis que celui du chemin. Une saisie
refusée ne remplace jamais silencieusement le texte précédent.

Les modifications sont sauvegardées au retour au bâtiment et voyagent avec le
fichier `.xiderplan`. Les anciens plans sont lus avec leurs étapes à faire et
sans consigne ajoutée. Les consignes peuvent contenir jusqu'à 120 octets UTF-8,
sur une ligne ; elles sont affichées entièrement sur plusieurs lignes dans la
barre de guidage.

## Suivre le parcours avec la caméra

Sur ordinateur, choisir **Terminer** après le tracé, puis **Suivre**. La caméra
cadre le premier point depuis sa surface. La barre flottante affiche le numéro
d’étape et le nom du repère, ou « Point intermédiaire ».

- **Suiv.** et **Préc.** cadrent les étapes une par une, avec une
  transition progressive. La visite attend une commande à chaque étape.
- **Valider** marque explicitement l’étape terminée et l’enregistre sans avancer.
  **Réouvrir** permet de la remettre à faire.
- **Quitter** ou **Échap** ramène la caméra à sa position et orientation de départ.
- Pendant la visite et le retour, le déplacement libre, les transformations du
  modèle, le changement de bâtiment et l’édition géométrique sont suspendus.
  La validation de l’étape reste disponible.

Le suivi conserve le parcours et ses données enregistrées. Il cadre les points
de la maquette : les déplacements entre les cadrages ne calculent ni collisions
ni passages praticables. Sur Meta Quest, le suivi automatique est indisponible ;
le casque conserve sa caméra suivie physiquement. Les étapes peuvent être lues et
validées dans l’écran du plan.

## Préparer le scan du collègue

Demander un export **OBJ avec faces triangulées**, orienté avec **Y vers le haut**.
Le scan doit contenir une surface ; un nuage de points seul ne suffit pas.
Les coordonnées doivent être finies et les indices de faces valides.

Pour la couleur, demander des UV et **un seul atlas PNG ou JPEG**. L'importeur
ne lit pas les matériaux MTL ni leurs multiples textures : les regrouper dans
un atlas lors de l'export. Sans atlas, le modèle est affiché sans texture.

Importer depuis la racine du dépôt, avec Python 3.9 ou plus récent :

```sh
python3 tools/import-building.py "/chemin/vers/batiment.obj" \
  --texture "/chemin/vers/atlas.png"
```

Omettre `--texture` pour un modèle sans texture. L'importeur vérifie la géométrie,
résout les indices négatifs et triangule les polygones plans convexes. Il refuse
les faces dégénérées, croisées, non planes ou non convexes ; les corriger et trianguler
dans l'outil d'export. La signature de l'image est vérifiée à l'import ; son
décodage complet est effectué par l'application.

Les fichiers préparés sont `assets/building/scan.obj` et, si fourni,
`assets/building/scan-texture`. Ce dernier conserve les octets PNG/JPEG ; le
décodeur identifie le format par son contenu. L'import conserve les coordonnées
du scan et ne modifie pas les fichiers d'origine.

Un scan existant n'est remplacé qu'avec `--force`. Un remplacement sans texture
retire l'ancien atlas pour éviter d'appliquer la texture du bâtiment précédent.
La validation des entrées précède l'écriture des fichiers de destination. Une erreur
d'écriture restaure le modèle et l'atlas précédents ; si la restauration échoue
aussi, l'importeur conserve les sauvegardes et indique leur emplacement.
La reconstruction supprime les anciennes ressources de bâtiment du dossier
d'exécution avant de copier les nouvelles, pour ne pas réutiliser un atlas retiré.

Reconstruire et redémarrer ensuite l'application. Le scan est proposé
automatiquement ; le bouton **Scan OBJ** permet de le sélectionner à
nouveau. Les ressources déjà chargées ne sont pas rechargées à chaud.

## Sur Meta Quest

La scène et les ressources sont partagées avec Android. Après import :

```sh
cd platforms/android
./gradlew assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -n com.etib.getting_started/android.app.NativeActivity
```

Dans l'accueil, choisir **Explorer le bâtiment**. Le modèle et l'atlas sont
embarqués dans l'APK ; aucun chemin du poste de développement n'est utilisé.
Le placement utilise le rayon de visée au relâchement du bouton **A** de la
manette droite, après avoir sélectionné un outil. Le fonctionnement sur casque physique reste à valider.
Voir `platforms/android/README.md` pour les prérequis Android.

L'application demande le passthrough automatiquement quand le runtime du casque
le prend en charge. Le bouton **Désactiver AR** revient en VR ; **Activer AR**
le redemande et **Annuler AR** annule une demande encore en attente. L'état
affiché suit le runtime et les échecs restent visibles. Les déplacements
artificiels sont suspendus pendant le passthrough ;
le suivi physique de la tête reste actif. Sur ordinateur ou matériel incompatible,
le bouton indique **AR indisponible**.

Ce mode présente encore la maquette virtuelle sur le fond réel. Le calage à
l’échelle 1:1 sur le bâtiment et les ancrages spatiaux persistants ne sont pas
implémentés. Ils demandent un parcours de calibration et une validation avec
le casque et des références physiques ; le déplacement X/Y/Z du visualiseur
ne fournit pas ce calage.

## Limites de cette étape

- La vue est une maquette redimensionnée pour l'exploration, sans échelle
  métrique ni calage sur le bâtiment physique.
- Le casque demande le passthrough dès qu'il est disponible et garde la VR en
  repli. Le calage spatial, les ancrages persistants et le guidage situé restent
  à réaliser et tester sur
  le matériel. Aucune validation physique n'a été effectuée dans cette session.
- Les zones sont des cercles orientés selon la surface à leur centre ; elles
  ne se déforment pas pour épouser les angles ou les courbes du scan.
- Simplifier les scans lourds et mesurer les performances sur l'appareil cible.
  Le rendu de Mesh de guillaume transforme les sommets sur le CPU à chaque
  image ; cette vue ne garantit pas les performances d'un scan de grande taille.
- Les essais du véritable scan et sur un casque physique nécessitent ces
  ressources ; ils ne sont pas remplacés par les tests desktop.

## Vérification

`ctest --preset default` couvre les scripts existants, les limites de la vue et
l'importeur (géométrie invalide, indices, atlas et remplacement protégé), ainsi
que la suppression des anciennes ressources lors de la reconstruction. Les tests
couvrent aussi les intersections 3D, les plans invalides, les conversions de clics,
les commandes d’édition et la conservation des données après un échec de sauvegarde.
Ils vérifient aussi l’ordre des parcours, leurs références aux repères, la lecture
des anciens plans et les extrémités des segments réellement produits par le moteur
de rendu, y compris après rotation et changement d’échelle.
Le suivi caméra couvre les transitions, les limites d’étapes, les lentilles
invalides, la restauration initiale et les clics sur la barre flottante après
rotation, avec conservation du plan et blocage de l’édition pendant la visite.
Le test graphique manuel reste distinct :

```sh
GETTING_STARTED_PAGE=12 GETTING_STARTED_MAX_FRAMES=120 ./build/bin/getting_started
```
