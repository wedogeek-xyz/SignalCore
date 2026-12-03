# Changelog — SignalCore

## 0.3.1 — 2026-12-03 « Republication »

Aucun changement de code / no code change : même contenu que 0.3.0, republié sur le Workshop pour tester le
serveur dédié (SignalJammer y était refusé). Same content as 0.3.0, republished to test the dedicated server.

## 0.3.0 — 2026-12-03 « Visibilité du satellite »

`SIG_SignalTypes.API_VERSION` = 3. Rien n'est retiré : les mods écrits pour 0.1.0 et 0.2.0 fonctionnent toujours.

### Ajouté (FR)
- **Satellite de communication fixe**, le même pour tous les mods : plein sud, 70° au-dessus de l'horizon (`SIG_Satellite`).
- **Visibilité du satellite selon l'environnement** : éventail de 9 traits partant de l'antenne (yeux du joueur) vers
  le satellite, écartés de 6° (centre, 4 en croix, 4 en diagonale). Un toit, un mur ou un tronc coupe un trait ;
  un obstacle lointain (crête) n'en coupe qu'une partie. Visibilité = traits qui passent (centre 20 %, chacun des autres 10 %).
- **Feuillage** : chaque couronne d'arbre traversée retire 30 % au poids du trait (en forêt dense, liaison dégradée).
- Le véhicule du porteur (antenne sur le toit) et les personnages ne bloquent pas.
- Mesure gardée en mémoire 1 s par zone de 2 m (performances).
- `SIG_JammingManager.GetSignalQuality(porteur, type)` et `GetSignalQualityAt(position, type, entité à ignorer)` :
  qualité = (1 − brouillage) × visibilité pour `SATELLITE`, (1 − brouillage) pour les autres types.
- Pour le debug : `SIG_Satellite.GetVisibility`, `GetClearRays`, `GetDirection`, `GetRayDirection`, `GetRayFractions`.

### Added (EN)
- **Fixed communication satellite**, the same for every mod: due south, 70° above the horizon (`SIG_Satellite`).
- **Satellite visibility from the environment**: fan of 9 rays from the antenna (player's eyes) to the satellite,
  6° apart (centre, 4 in a cross, 4 diagonal). A roof, a wall or a trunk cuts a ray; a distant obstacle (ridge) only
  cuts some. Visibility = rays that get through (centre 20 %, each other ray 10 %).
- **Foliage**: each tree crown crossed removes 30 % of the ray's weight (dense forest gives a degraded link).
- The bearer's vehicle (roof antenna) and characters do not block.
- Measurement cached for 1 s per 2 m area (performance).
- `SIG_JammingManager.GetSignalQuality(bearer, type)` and `GetSignalQualityAt(position, type, entityToIgnore)`:
  quality = (1 − jamming) × visibility for `SATELLITE`, (1 − jamming) for other types.
- For debugging: `SIG_Satellite.GetVisibility`, `GetClearRays`, `GetDirection`, `GetRayDirection`, `GetRayFractions`.

## 0.2.0 — 2026-12-03 « GPS brouillé dans l'API »

`SIG_SignalTypes.API_VERSION` = 2. Rien n'est retiré : les mods écrits pour 0.1.0 fonctionnent toujours.

### Ajouté (FR)
- **Position GPS brouillée calculée par SignalCore**, pour que tous les mods affichent la même fausse position :
  - `SIG_JammingManager.HasGpsSignal(position)` : plus de signal à partir de 80 % de brouillage GPS ;
  - `GetGpsPosition(position, graine)` : position décalée de intensité × 300 m ; direction tirée de la graine
    (ex. id du joueur), qui tourne lentement (un tour en 4 min) ; altitude du sol ;
  - `GetGpsPositionX / GetGpsPositionZ` : mêmes valeurs en `float`, pour les mods qui appellent SignalCore par réflexion.
- Réglages regroupés : `GPS_NO_SIGNAL` (0,8), `GPS_MAX_DRIFT` (300 m), `GPS_TURN_SECONDS` (240 s).

### Added (EN)
- **Jammed GPS position computed by SignalCore**, so every mod shows the same fake position:
  - `SIG_JammingManager.HasGpsSignal(position)`: no signal from 80 % GPS jamming;
  - `GetGpsPosition(position, seed)`: position offset by intensity × 300 m; direction derived from the seed
    (e.g. player id), slowly rotating (one turn in 4 min); ground altitude;
  - `GetGpsPositionX / GetGpsPositionZ`: same values as `float`, for mods calling SignalCore through reflection.
- Grouped settings: `GPS_NO_SIGNAL` (0.8), `GPS_MAX_DRIFT` (300 m), `GPS_TURN_SECONDS` (240 s).

## 0.1.0 — 2026-12-02 (première version / first release)

### Ajouté (FR)
- API commune de brouillage de signaux, sans contenu, pour que d'autres mods déclarent et lisent le brouillage.
- Types de signaux `RADIO`, `GPS`, `SATELLITE`, extensibles : un mod peut déclarer le sien (`SIG_SignalTypes.Register`).
- Sources de brouillage (`SIG_JammingSource`) : position (objet suivi ou fixe), rayon de brouillage complet, rayon total,
  types brouillés, force, allumée / éteinte. Intensité dégressive : 100 % jusqu'au rayon complet, puis linéaire jusqu'à 0 %.
- Requête `SIG_JammingManager.GetJamming(position, type)` → 0..1 (maximum des sources actives), `GetJammingAt(entité, type)`,
  événement `OnSourcesChanged`.
- Version de l'API : `SIG_SignalTypes.API_VERSION` = 1.

### Added (EN)
- Shared signal-jamming API, no content, so other mods can declare and query jamming.
- Signal types `RADIO`, `GPS`, `SATELLITE`, extensible: a mod can declare its own (`SIG_SignalTypes.Register`).
- Jamming sources (`SIG_JammingSource`): position (followed entity or fixed), full-jamming radius, total radius,
  jammed types, strength, on / off. Falloff: 100 % up to the full radius, then linear down to 0 %.
- Query `SIG_JammingManager.GetJamming(position, type)` → 0..1 (maximum of active sources), `GetJammingAt(entity, type)`,
  `OnSourcesChanged` event.
- API version: `SIG_SignalTypes.API_VERSION` = 1.

### Limites connues / Known limitations
- Testé en solo dans le Workbench avec SignalJammer ; serveur dédié à tester.
  Tested solo in Workbench with SignalJammer; dedicated server to be tested.
