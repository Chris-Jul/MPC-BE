# MPC-BE 1.9.4 x64 – CinemaOSD 0.3 (TEST3)

Version de test native basée sur le tag officiel MPC-BE 1.9.4.
Aucun lanceur, compagnon .NET, AutoHotkey, port HTTP ou service externe requis.
Le moteur FrankyRenderer est à sélectionner comme d'habitude (non fourni).

## Raccourcis

- **Entrée** : afficher/masquer la barre pendant la lecture. Dans la liste des
  chapitres, valider et aller au chapitre choisi.
- **F9** : ouvrir/fermer la liste des chapitres à gauche.
- **Haut / Bas** : sélectionner ; **Page Haut / Page Bas** : avancer de huit lignes.
- **Échap** : fermer la barre ou la liste sans changer de chapitre. Lorsque
  l'OSD est masqué, les raccourcis habituels de MPC-BE restent opérationnels.
- La barre apparaît également en pause et pendant quatre secondes lorsque
  le pointeur atteint le bord inférieur de l'image ou du viewport.

La barre, les deux horloges, la couleur orange des informations, le curseur
orange, la progression bleue et les marqueurs de chapitres reprennent
CinemaOSD v0.2. L'heure de fin est calculée à vitesse 1x.

La surimpression native est une fenêtre transparente appartenant au lecteur,
sans focus ni capture globale des touches. Elle suit le rectangle destiné au
rendu vidéo calculé dans MoveVideoWindow et limité au viewport.

**Correctif TEST2 :** lorsque FrankyRenderer est chargé, CinemaOSD interroge
son canal de contrôle local (commande en lecture seule `status`) et utilise
le ratio de l'image utile, bandes noires exclues, comme dans le compagnon
CinemaOSD v0.2. La mesure est actualisée hors du thread d'interface et
invalidée à la fermeture ou au changement de film. En attendant les premières
mesures ou en l'absence de FrankyRenderer, le rectangle MPC-BE reste utilisé.
La correction ne modifie ni l'image source ni la configuration du renderer.
Elle suppose une image centrée et à proportions conservées dans le rectangle
MPC-BE ; les zooms spécifiques et recadrages asymétriques du renderer ne sont
pas déterminés par le ratio seul.

**Correctif TEST3 :** les notifications natives MPC-BE (audio, sous-titres,
volume, lecture/pause, etc.) suivent également le rectangle visible de la
vidéo avec FrankyRenderer en plein écran standard ou en mode fenêtré. Les
notifications GDI conservent leurs couleurs et leur durée habituelles.
Le rectangle vidéo MPC-BE sert de repli quand la mesure du renderer est
indisponible. Les chemins exclusifs Bitmap et madVR ne sont pas modifiés.

**Nouveauté 0.3 :** les raccourcis natifs « menu audio » et « menu sous-titres »
ouvrent un panneau CinemaOSD en bas à droite de la vidéo, au-dessus des
timings, sur fond sombre avec sélection orange et indication de la piste active.
Les libellés et la sélection utilisent les commandes de MPC-BE, sans changer
les filtres audio ni le moteur de rendu. Le menu sous-titres propose
« Désactivés » et la sélection d'une piste réactive les sous-titres si besoin.
Haut/Bas, Page Haut/Bas, Entrée et Échap permettent de naviguer et valider ;
un clic gauche sur une ligne sélectionne également la piste. Les longues
listes défilent. Rappuyer sur le raccourci de la liste permet de la fermer.
**TEST2 :** Alt+A et Alt+S ouvrent exclusivement les sélecteurs CinemaOSD.
Le menu historique au pointeur ne s'affiche plus depuis les commandes de
sélection audio/sous-titres, même si le contexte vidéo n'est pas compatible.
Une transition de focus temporaire liée à Alt est tolérée jusqu'à 750 ms.
Les menus de réglages et menus contextuels généraux restent inchangés.

**TEST3 :** sélecteurs compacts (police -20 %, hauteur des lignes -25 %).
Largeur calculée d'après les libellés, le titre et le pied de page, limitée à
la largeur disponible. Les mentions entre crochets Default/Forced et les
préfixes redondants sont masqués uniquement à l'affichage ; les noms explicites
de piste (Forced, Audio 1, etc.) et les caractéristiques audio sont conservés.
Les commandes de piste, la configuration audio et les timings sont inchangés.

## Essai recommandé

1. Décompresser dans un nouveau dossier, séparé du MPC-BE habituel. Fermer
   le compagnon CinemaOSD v0.2 avant de lancer ce lecteur.
2. Choisir le mode de stockage des préférences dans le dossier du lecteur
   et FrankyRenderer dans les options, comme pour le MPC-BE habituel.
3. Ouvrir la mire 2,39:1 de l'archive CinemaOSD v0.2 (60 s, 4 chapitres).
   Appuyer sur Entrée en plein écran standard (non exclusif).
4. Vérifier la barre et les deux horloges **dans l'image** et non dans les
   bandes noires. Appuyer sur F9 : liste à gauche, sélection orange. Choisir
   « Éclaircie », valider par Entrée : environ 30 secondes.
   Changer de piste audio et de sous-titres : la notification doit apparaître
   à l'intérieur du bord supérieur de l'image, hors bandes noires.
   Ouvrir le menu de pistes audio, puis les sous-titres : la barre doit rester
   visible, la liste être au-dessus des timings et la piste active cochée.
   Vérifier Entrée, Échap, le clic direct, la désactivation/réactivation
   des sous-titres et une liste longue.
5. Ouvrir la mire 16:9 (12 chapitres) ; tester les flèches et Page Haut/Bas,
   les changements de taille, 1080p et 2160p, la pause et Échap.
6. Tester un film HDR/Dolby Vision, les sous-titres, le changement de fichier,
   Alt+Tab et la fermeture du lecteur. Tester aussi Ctrl+Entrée / Alt+Entrée.
7. Si la sortie ou l'OSD natif apparaît incorrectement, revenir à l'ancien
   exécutable. Ne pas remplacer l'installation de production avant validation.

Limites de la première version : lecture de fichiers vidéo, chapitres du
splitter MPC-BE, composition du bureau (plein écran standard). Les modes
exclusifs ne sont pas pris en charge. La gestion des touches ne remplace pas
les raccourcis modifiés avec Ctrl, Alt ou Maj. L'OSD natif historique reste
disponible. Aucun réglage ni composant de synchronisation Kodi ajouté.

La compilation et l'intégrité de l'archive sont vérifiées par GitHub Actions ;
le rendu avec FrankyRenderer et le comportement des raccourcis doivent être
validés sur un système Windows réel.
