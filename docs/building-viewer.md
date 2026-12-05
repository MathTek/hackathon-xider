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
Les boutons de rotation et de zoom conservent les repères sur le bâtiment.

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

## Limites de cette étape

- La vue est une maquette redimensionnée pour l'exploration, sans échelle
  métrique ni calage sur le bâtiment physique.
- Le casque conserve le mode VR du starter. Le passthrough, les ancrages AR
  et l’enchaînement des étapes d’intervention restent les étapes suivantes.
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
Le test graphique manuel reste distinct :

```sh
GETTING_STARTED_PAGE=12 GETTING_STARTED_MAX_FRAMES=120 ./build/bin/getting_started
```
