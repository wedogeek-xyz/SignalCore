# Textes Workshop — SignalCore 0.3.0

## Summary (résumé court)

FR :
API commune de brouillage de signaux (radio, GPS, satellite) pour les autres mods. Aucun contenu : à utiliser avec SignalJammer ou un mod qui en dépend.

EN :
Shared signal-jamming API (radio, GPS, satellite) for other mods. No content: use it with SignalJammer or a mod that depends on it.

---

## Description

### FR

**SignalCore** est une petite bibliothèque, sans contenu visible, qui permet aux mods de parler le même langage sur le brouillage des signaux.

- Les **brouilleurs** (par exemple ceux de **SignalJammer**) déclarent des zones de brouillage : position, rayon de brouillage complet, rayon total, signaux brouillés.
- Les mods qui utilisent un signal (radio, GPS, liaison satellite…) demandent simplement « quel est le brouillage ici ? » et obtiennent une intensité de 0 à 100 %.
- Le brouillage est total jusqu'au rayon complet, puis baisse jusqu'à 0 % au rayon total. Plusieurs brouilleurs : le plus fort l'emporte.
- Types fournis : `RADIO`, `GPS`, `SATELLITE`. Un mod peut déclarer son propre type (ex. liaison drone).

**Pour les moddeurs**
- `SIG_JammingManager.GetJamming(position, SIG_SignalTypes.GPS)` → 0..1
- `SIG_JammingManager.GetJammingAt(entité, type)`, événement `GetOnSourcesChanged()`
- Sources : `SIG_JammingSource` (position fixe ou entité suivie, rayons, types, force, allumée)
- Nouveau type : `SIG_SignalTypes.Register("DRONE_LINK", "Liaison drone")`
- GPS brouillé (même fausse position dans tous les mods) : `SIG_JammingManager.HasGpsSignal(position)`, `GetGpsPosition(position, idJoueur)`
- Satellite de communication fixe (sud, 70°) : visibilité selon l'environnement (toits, murs, relief, feuillage),
  `SIG_JammingManager.GetSignalQuality(porteur, SIG_SignalTypes.SATELLITE)` → brouillage et obstacles ensemble
- Version de l'API : `SIG_SignalTypes.API_VERSION` (= 3)

Version 0.3.0 : testée dans le Workbench (0.1.0 testée sur serveur dédié). Retours bienvenus !

### EN

**SignalCore** is a small library, with no visible content, that lets mods share the same signal-jamming logic.

- **Jammers** (for example from **SignalJammer**) declare jamming areas: position, full-jamming radius, total radius, jammed signals.
- Mods that use a signal (radio, GPS, satellite link…) just ask "how jammed is it here?" and get an intensity from 0 to 100 %.
- Jamming is total up to the full radius, then falls to 0 % at the total radius. With several jammers, the strongest wins.
- Built-in types: `RADIO`, `GPS`, `SATELLITE`. A mod can declare its own type (e.g. drone link).

**For modders**
- `SIG_JammingManager.GetJamming(position, SIG_SignalTypes.GPS)` → 0..1
- `SIG_JammingManager.GetJammingAt(entity, type)`, `GetOnSourcesChanged()` event
- Sources: `SIG_JammingSource` (fixed position or followed entity, radii, types, strength, on/off)
- New type: `SIG_SignalTypes.Register("DRONE_LINK", "Drone link")`
- Jammed GPS (same fake position in every mod): `SIG_JammingManager.HasGpsSignal(position)`, `GetGpsPosition(position, playerId)`
- Fixed communication satellite (south, 70°): visibility from the environment (roofs, walls, terrain, foliage),
  `SIG_JammingManager.GetSignalQuality(bearer, SIG_SignalTypes.SATELLITE)` → jamming and obstacles combined
- API version: `SIG_SignalTypes.API_VERSION` (= 3)

Version 0.3.0: tested in Workbench (0.1.0 tested on a dedicated server). Feedback welcome!

---

## Tags
Misc, Scripts
