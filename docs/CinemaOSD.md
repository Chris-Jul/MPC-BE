# MPC-BE 1.9.4 x64 – CinemaOSD 0.2 (TEST)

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
rendu vidéo calculé dans MoveVideoWindow et limité au viewport. Elle ne modifie
ni l'image source ni la configuration de FrankyRenderer. Les bandes noires
encodées dans l'image ne peuvent pas être identifiées par ce rectangle seul.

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
