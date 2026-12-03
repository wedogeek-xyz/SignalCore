# SignalCore

![SignalCore](Workshop/cover.png)

**FR** — API commune de brouillage de signaux (radio, GPS, satellite) pour les mods **Arma Reforger**.
Aucun contenu visible : à utiliser avec [SignalJammer](https://github.com/wedogeek-xyz/SignalJammer) ou un mod qui en dépend.

**EN** — Shared signal-jamming API (radio, GPS, satellite) for **Arma Reforger** mods.
No visible content: use it with [SignalJammer](https://github.com/wedogeek-xyz/SignalJammer) or a mod that depends on it.

Version **0.3.1** · API `SIG_SignalTypes.API_VERSION` = **3** · [Changelog](CHANGELOG.md) · [Roadmap](ROADMAP.md) · [Conception](docs/CONCEPTION.md)

---

## Français

### Principe
- Les **brouilleurs** déclarent des zones : position (fixe ou entité suivie), rayon de brouillage complet, rayon total,
  signaux brouillés, force, allumé ou non.
- Les mods qui utilisent un signal demandent « quel est le brouillage ici ? » et obtiennent une intensité de 0 à 1.
- Brouillage total jusqu'au rayon complet, puis baisse jusqu'à 0 au rayon total. Plusieurs brouilleurs : le plus fort l'emporte.
- Types fournis : `RADIO`, `GPS`, `SATELLITE`. Un mod peut déclarer son propre type.
- **Satellite de communication fixe** (plein sud, 70° au-dessus de l'horizon) : sa visibilité dépend de l'environnement.
  Un éventail de 9 traits part de l'antenne (yeux du joueur) ; toits, murs, relief et troncs les coupent, le feuillage les
  atténue. Le véhicule du porteur (antenne sur le toit) ne bloque pas.

### Utilisation
```c
// Brouillage à une position (0..1)
float j = SIG_JammingManager.GetJamming(position, SIG_SignalTypes.GPS);
float j2 = SIG_JammingManager.GetJammingAt(entite, SIG_SignalTypes.RADIO);

// Qualité de la liaison : (1 - brouillage) × visibilité du satellite
float q = SIG_JammingManager.GetSignalQuality(porteur, SIG_SignalTypes.SATELLITE);

// GPS brouillé : même fausse position dans tous les mods
bool ok = SIG_JammingManager.HasGpsSignal(position);
vector pos = SIG_JammingManager.GetGpsPosition(position, idJoueur);

// Nouveau type de signal
SIG_SignalTypes.Register("DRONE_LINK", "Liaison drone");
```
Sources : `SIG_JammingSource`. Changement des sources : `SIG_JammingManager.GetOnSourcesChanged()`.
Satellite (debug) : `SIG_Satellite.GetVisibility`, `GetClearRays`, `GetDirection`, `GetRayDirection`, `GetRayFractions`.

### Utiliser SignalCore sans en dépendre
Un mod peut appeler SignalCore **par réflexion** (`typename` + `Call`) : s'il est absent, rien ne change.
C'est ce que fait [ArtySupport](https://github.com/wedogeek-xyz/ArtySupport) (`ARTY_SignalLink`).

### Installation
- Joueurs et serveurs : abonnement sur le **Workshop** d'Arma Reforger (SignalCore).
- Développement : cloner ce dépôt dans `Documents/My Games/ArmaReforgerWorkbench/addons/` et ouvrir `addon.gproj` dans le Workbench.

---

## English

### How it works
- **Jammers** declare areas: position (fixed or followed entity), full-jamming radius, total radius, jammed signals,
  strength, on/off.
- Mods using a signal ask "how jammed is it here?" and get an intensity from 0 to 1.
- Full jamming up to the full radius, then down to 0 at the total radius. With several jammers, the strongest wins.
- Built-in types: `RADIO`, `GPS`, `SATELLITE`. A mod can register its own type.
- **Fixed communication satellite** (due south, 70° up): its visibility depends on the surroundings. A fan of 9 rays
  starts from the antenna (player's eyes); roofs, walls, terrain and trunks cut them, foliage weakens them. The bearer's
  vehicle (roof antenna) does not block.

### Usage
```c
float j = SIG_JammingManager.GetJamming(position, SIG_SignalTypes.GPS);           // 0..1
float q = SIG_JammingManager.GetSignalQuality(bearer, SIG_SignalTypes.SATELLITE); // (1 - jamming) × visibility
bool ok = SIG_JammingManager.HasGpsSignal(position);
vector pos = SIG_JammingManager.GetGpsPosition(position, playerId);               // same fake position in every mod
SIG_SignalTypes.Register("DRONE_LINK", "Drone link");
```

### Optional use (no dependency)
Call SignalCore **through reflection** (`typename` + `Call`): without it, nothing changes.
See [ArtySupport](https://github.com/wedogeek-xyz/ArtySupport) (`ARTY_SignalLink`).

### Install
- Players and servers: subscribe on the Arma Reforger **Workshop** (SignalCore).
- Development: clone into `Documents/My Games/ArmaReforgerWorkbench/addons/` and open `addon.gproj` in Workbench.
