# Roadmap — SignalCore

Légende : `[x]` codé · « à tester » tant que ce n'est pas validé en jeu · une version = un tag git.
Conception : `docs/CONCEPTION.md` (décisions du 2026-12-02).

## v0.1.0 — API commune de brouillage (demandes du 2026-12-02)

> Statut : A, B, C codés le 2026-12-02, **compilés sans erreur** (F7) ; testés OK en solo avec SignalJammer le 2026-12-02 (Workbench). Version 0.1.0 (tag) ; multijoueur à tester sur le serveur.

### A. Types de signaux
- [x] `SIG_SignalTypes` : types fournis `RADIO`, `GPS`, `SATELLITE`.
- [x] Types **extensibles** : `Register(id, nom affichable)` pour qu'un mod déclare le sien (ex. liaison drone).

### B. Sources de brouillage
- [x] `SIG_JammingSource` (classe de base) : position, rayon plein, rayon total, types brouillés, actif, force.
- [x] Intensité **dégressive** : 1 jusqu'au rayon plein, linéaire jusqu'à 0 au rayon total.

### C. Registre et requête
- [x] `SIG_JammingManager.Register / Unregister`, retrait dans `OnDelete`, sources du monde de jeu uniquement.
- [x] `GetJamming(position, type)` → 0..1, **maximum** des sources actives ; 0 s'il n'y a aucune source.
- [x] `GetJammingAt(entité, type)` et événement `OnSourcesChanged`.
- [x] Sources orphelines (entité supprimée sans `Unregister`) ignorées puis retirées ; registre purgé des anciens mondes du Workbench.
- [x] `SIG_SignalTypes.API_VERSION` (= 1) pour les mods dépendants.

### D. Publication
- [ ] Mod sans contenu, publié sur le Workshop avant SignalJammer et la version d'ArtySupport qui en dépend.
- [ ] Documentation courte de l'API pour les autres moddeurs (description Workshop).

## v0.2.0 — GPS brouillé dans l'API (demande du 2026-12-03)

> Statut : codé et testé OK le 2026-12-03 (Workbench, avec SignalJammer et ArtySupport). **Version 0.2.0 (tag)**. `API_VERSION` = 2.

- [x] `SIG_JammingManager.HasGpsSignal(position)` : plus de signal à partir de 80 % (`GPS_NO_SIGNAL`).
- [x] `GetGpsPosition(position, graine)` : position décalée de intensité × 300 m (`GPS_MAX_DRIFT`), direction tirée
      de la graine (id du joueur) puis un tour en 4 min (`GPS_TURN_SECONDS`) ; altitude du sol.
- [x] `GetGpsPositionX / Z` (retour float) pour les mods qui appellent par réflexion (ArtySupport).
- [x] Même position dans la tablette ArtySupport et dans la fenêtre de debug de SignalJammer : **testé OK le 2026-12-03** (Workbench).

## v0.3.0 — Visibilité du satellite (décisions du 2026-12-03)

> **Version 0.3.0 (tag) le 2026-12-03.** Statut : codé le 2026-12-03, **testé OK le 2026-12-03** (Workbench) : découvert, bâtiment, mur, véhicule, forêt ;
> derrière une crête « OK mais pas sûr » → dessin des traits ajouté pour vérifier. `API_VERSION` = 3. Code : `SIG_Satellite.c`.

- [x] **Satellite de communication fixe** (géostationnaire), partagé par tous les mods : direction **sud**, hauteur
      **70°** par défaut (constantes à un seul endroit ; réglage GM / scénario dans une version future).
- [x] **Éventail de 5 traits** (`TraceMove`) partant de l'antenne (yeux du joueur) vers le satellite : centre + 4 à ±3°
      (haut, bas, gauche, droite), longueur 1,5 km (bâtiments, relief, objets). Visibilité = somme des poids des traits
      qui passent : **centre 40 %, chaque autre 15 %** (décision du 2026-12-03 : éventail plutôt que traits parallèles).
- [x] Après le 1er test avec le dessin (2026-12-03) : **9 traits** (centre + 4 en croix + 4 en diagonale) écartés de **6°**,
      centre 20 %, chaque autre 10 % : dégradation plus progressive au coin d'un bâtiment ou derrière une crête.
      Testé OK le 2026-12-03 (sous un pont : 3/9, 30 %, liaison instable). Pas de 2e couronne à 10° (décision du 2026-12-03) :
      elle laisserait passer la liaison sur le pas d'une porte ; ajuster plutôt angle, poids ou paliers si un cas est faux.
- [x] Le **véhicule de l'opérateur est ignoré** (antenne sur le toit) ; le reste bloque. Les personnages aussi sont ignorés.
- [x] Résultat gardé en mémoire ~1 s par zone de 2 m (performances : quelques traits par seconde par tablette ouverte,
      5 traits par envoi côté serveur).
- [x] API : `SIG_JammingManager.GetSignalQuality(porteur, type)` et `GetSignalQualityAt(position antenne, type, entité à ignorer)`
      = (1 − brouillage) × visibilité (SATELLITE ; les autres types : 1 − brouillage). `SIG_Satellite.GetVisibility`,
      `GetVisibilityAt`, `GetClearRays`, `GetDirection`.
- [x] Fenêtre de debug SignalJammer : visibilité du satellite (traits qui passent / 5).
- [x] Les **arbres arrêtent les traits** : en forêt, liaison partielle avec de petites pertes de données (testé le 2026-12-03).
- [x] **Feuillage** (décision du 2026-12-03) : les traits ne s'arrêtent que sur les troncs (collisions). Arbres de 4 m et plus
      cherchés à 25 m ; couronne = haut de la boîte englobante (au-dessus de 40 % de la hauteur, côtés réduits de 15 %) ;
      chaque couronne traversée retire **30 %** au poids du trait (la moitié au 1er test, testé OK le 2026-12-03 mais trop fort).
      Testé OK avec 30 % le 2026-12-03.
- [x] `GetRayDirection(i)` et `GetRayFractions(porteur, fractions)` pour dessiner l'éventail (debug). Testé OK le 2026-12-03.

## v0.3.1 — Republication (2026-12-03)

> Même code que 0.3.0, republié sur le Workshop (« Force publish ») pour tester le serveur dédié, où SignalJammer était refusé
> (« Addon has dependencies which are not supported on any platform »). **Version 0.3.1 (tag).**

## Plus tard (non prioritaire)
- [ ] **GPS sous couvert** (version suivante, décision du 2026-12-03) : part de ciel visible (cône de traits) → petite
      dérive sans brouilleur, « pas de signal » dans un bâtiment.
- [ ] Réglage GM / scénario de la direction et de la hauteur du satellite.
- [ ] Radio en sous-sol / bunker : portée réduite.
- [ ] Forêt : par les traits si les arbres les arrêtent, sinon carte du son (`SoundWorld.GetMapValuesAtPos`, côté joueur seulement).
- [ ] Mode « leurre » (spoofing) : une source qui fausse au lieu de bloquer.
