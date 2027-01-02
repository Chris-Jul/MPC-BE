# MPC-BE 1.9.4 x64 – CinemaOSD 0.4 TEST1

Décompresser l’archive dans un dossier de test. Conserver la TEST3 et une
copie du fichier INI. Pour reprendre les préférences portables, copier le
fichier INI dans le nouveau dossier, lecteur fermé. FrankyRenderer est à
installer et à sélectionner séparément. Fermer l’ancien compagnon CinemaOSD.

## Options > CinemaOSD

Le profil Cinéma est choisi par défaut. Le profil Moniteur réduit les temps
et la liste des chapitres à 80 % et fixe l’opacité à 85 %. Le choix est manuel.
Les deux profils concernent uniquement l’affichage. La sortie audio, le mode
WASAPI, le passthrough et les filtres restent ceux de MPC-BE.

Sélectionner un profil et une rubrique. Appliquer enregistre le profil actif
et les deux jeux de valeurs dans le stockage habituel du lecteur (INI en mode
portable). Annuler abandonne les changements non appliqués. La réinitialisation
concerne le profil affiché. Les raccourcis sont communs aux deux profils.

- Comportement. La souris et la pause ne déclenchent plus la barre par défaut.
  Durée manuelle de 1 à 60 secondes ou jusqu’au prochain appui. Si le survol
  est activé avec une durée permanente, il reste temporaire (4 secondes).
  Fondu facultatif. Choisir l’image utile hors bandes noires ou la surface
  de lecture entière, bandes comprises. Choisir la position des notifications
  natives GDI et activer ou couper les messages de changement de piste.
- Informations visibles. Les deux horloges, les trois temps, le chapitre
  courant et ses marqueurs peuvent être masqués séparément.
- Tailles. Horloges et temps, barre, liste des chapitres, menus audio et
  sous-titres de 50 à 150 %. Les menus à 80 % reprennent la taille TEST3.
- Aspect et marges. Couleur, opacité des menus, contour du texte et marges.
  La marge verticale est mise à l’échelle avec l’image. Une marge minimale
  évite de rogner le curseur.
- Audio et sous-titres. Largeur adaptée au contenu, simplification facultative
  des préfixes et drapeaux entre crochets, masquage des informations techniques
  audio reconnues, limite de lignes et fermeture à la validation. Le plafond
  est réduit si l’image est trop petite. Les métadonnées restent intactes.
- Aperçu sur la vidéo. Ouvrir un fichier en lecture ou en pause puis choisir
  barre, chapitres, audio ou sous-titres. Déplacer la fenêtre des options pour
  dégager l’image. Les pistes affichées sont fictives. Les chapitres du film
  sont utilisés si disponibles. Le choix de l’aperçu n’est pas mémorisé.

## Raccourcis initiaux

Dans Options > Touches, chercher CinemaOSD pour la barre (Entrée) et les
chapitres (F9). Les commandes de menu audio et sous-titres de MPC-BE pilotent
les listes (Alt+A et Alt+S). Éviter les doublons. Entrée valide toujours dans
une liste, Échap la ferme, Haut/Bas et Page Haut/Bas permettent de naviguer.
Un clic sélectionne la piste. « Désactivés » masque les sous-titres, choisir
ensuite une piste les réactive. Aucun ancien menu au pointeur sur Alt+A / Alt+S.

## Essais sous Windows

Tester en 16:9 et 2,39:1, en mode fenêtré et plein écran standard, en 1080p
et 2160p. Vérifier la pause, le pointeur, les raccourcis modifiés, le fondu,
les longues listes, les changements de profil, l’aperçu, Annuler, Appliquer
puis la persistance après redémarrage. Vérifier aussi Ctrl+Entrée et Alt+Entrée.
La page CinemaOSD est en français. L’image utile est calculée selon le ratio
FrankyRenderer si disponible, avec repli sur le rectangle vidéo MPC-BE.
Les recadrages asymétriques et les modes vidéo exclusifs ne sont pas pris
en charge. L’heure de fin suppose une vitesse de lecture de 1×.
