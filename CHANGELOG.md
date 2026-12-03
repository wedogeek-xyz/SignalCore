# Changelog — SignalCore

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
