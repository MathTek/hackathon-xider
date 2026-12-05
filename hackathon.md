# Projet de hackathon XIDER

## Présentation du projet

Notre projet de hackathon utilise **XIDER** pour préparer et visualiser un plan d’intervention en réalité augmentée. L’idée est de charger le modèle 3D d’un bâtiment au format `.obj`, puis de l’afficher dans XIDER pour explorer les lieux avant une intervention.

À terme, les intervenants pourraient repérer les accès, identifier les zones à risque et visualiser les étapes du plan directement sur le bâtiment. L’objectif est de rendre la préparation plus claire et de faciliter la coordination des équipes.

La première étape du prototype consiste à **charger et afficher le modèle du bâtiment**. Les indications liées au plan d’intervention pourront ensuite être ajoutées autour de cette visualisation.

## Réalisation actuelle

Le prototype affiche la pièce complète scannée, prépare les repères et le parcours,
échange des plans portables et suit les étapes avec leurs consignes. Le casque
peut demander un mode de revue en passthrough ; le calage sur le bâtiment physique
reste à réaliser et à valider sur matériel.

## Modèle utilisé

Le scan fourni dans `Pièce 1/Room/room.usdz` est conservé dans
`assets/room/room.usdz`, avec ses attributions dans
`assets/room/license.txt`. Le paquet USDZ contient 32 maillages (murs,
ouvertures, sol et mobilier), soit 3 051 triangles, et aucune image de
texture.

Le widget `guillaume::entities::Mesh` charge un OBJ. Le scan complet a donc
été exporté dans `assets/room/room.obj` : les positions des 32 objets ont
été appliquées aux sommets et aucune face n’a été retirée. Une petite image
`room.png` reprend les couleurs diffuses des matériaux USD. Ce rendu est
schématique, car le scan ne fournit pas de photographies des surfaces.

`assets/room/room-display.obj` contient la même géométrie, orientée de
30 degrés autour de l’axe vertical et inclinée de 80 degrés pour montrer
l’intérieur de la pièce. `assets/room/README.md` décrit ces fichiers.

## Affichage dans l’application

Le bouton « Explorer le bâtiment » ouvre le visualiseur dans une scène transparente,
avec un panneau pour préparer le plan d’intervention. Le scan OBJ importé est
prioritaire ; sans import, la pièce complète de `assets/room/` est affichée.
Les boutons « Exemple », « Pièce scannée » et « Scan OBJ » changent le modèle.
Rotation, inclinaison, zoom et réinitialisation permettent d’examiner la maquette.

Le panneau place des accès et des zones à risque circulaires sur les surfaces,
avec un nom et un rayon réglable. Un parcours manuel relie les repères dans l’ordre
choisi et accepte des points intermédiaires. Le tracé affiche des flèches et des
étapes numérotées. Les modifications sont sauvegardées localement par géométrie.
Sur ordinateur, « Suivre » cadre chaque étape avec une transition de caméra.
Une barre flottante permet d’avancer, de revenir et de quitter ; Échap restaure
aussi la vue initiale. L’édition du plan est suspendue pendant la visite.

Les deux hôtes utilisent la même scène dans `src/Application.hpp`. Les ressources
sont copiées à côté de l’exécutable pendant la compilation. Le guide
[`docs/building-viewer.md`](docs/building-viewer.md) explique l’import, les commandes
et les limites du prototype.

## Lancer et vérifier

Depuis la racine du dépôt :

```bash
cmake --preset default
cmake --build --preset default --parallel 8
ctest --preset default
cd build/bin
GETTING_STARTED_PAGE=12 ./getting_started
```

`GETTING_STARTED_PAGE=12` ouvre directement la pièce. Pour un lancement qui
s’arrête automatiquement, ajouter `GETTING_STARTED_MAX_FRAMES=120`.

La compilation stricte (`APP_DEV_MODE=ON`), les 15 tests CTest et un lancement
graphique de 120 images passent sur le bureau. Les écrans de fichiers et de
guidage ont été inspectés dans une prévisualisation isolée ; les transitions
sont couvertes par les tests de scène. Le build Android et le contenu de l’APK
ont été vérifiés par la CI ; aucun casque n’est connecté pour valider son
exécution réelle. Le script de formatage a été exécuté avec `clang-format`
21.1.8.

## Ancien scan LiDAR

Le premier scan, dans `Scène 1_lidarDataSet/`, contient un OBJ d’environ
255 Mo et 2,1 millions de triangles. Son chargement complet a dépassé les
ressources disponibles sur la machine de test. L’aperçu allégé généré
pendant les essais est conservé dans `Scène 1_lidarDataSet/preview/` ; il
n’est plus chargé par la scène ni inclus dans les ressources de
l’application. Ces fichiers de travail sont exclus de Git.
