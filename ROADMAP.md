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

## Plus tard (non prioritaire)
- [ ] Mode « leurre » (spoofing) : une source qui fausse au lieu de bloquer.
- [ ] Obstacles (relief, bâtiments) qui atténuent le brouillage.
