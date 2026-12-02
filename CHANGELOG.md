# Changelog — SignalCore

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
