# SignalCore — contexte pour reprendre le travail

Mod **Arma Reforger** (Enfusion / Enforce Script), projet Workbench, jeu **1.9**.
API commune de brouillage de signaux (radio, GPS, satellite, types ajoutés par d'autres mods) : un registre de sources
de brouillage et une seule question, « quelle intensité de brouillage pour tel signal à telle position ? ».
Dépendances : ArmaReforger (`58D0FB3206B6F859`). GUID du projet : `6B04B12CC0835C1B`.
Version actuelle : **aucune (v0.1.0 codée, à tester)**. Suite : voir `ROADMAP.md`. Conception : `docs/CONCEPTION.md`.

Préfixe des classes et dossiers : **`SIG_`** (`scripts/Game/SIG/`).

## Façon de travailler
Voir les préférences globales (`~/.claude/CLAUDE.md`) et le skill **reforger-modding** (pièges, fiches, outils).
Spécifique à ce mod :
- **Aucun contenu** (pas de prefab, layout, son) : script seul, léger et stable. D'autres mods en dépendent
  (SignalJammer `6B04B155C8759562`, ArtySupport à partir de v0.7.0) → ne jamais casser l'API publiée.
- Les brouilleurs eux-mêmes sont dans **SignalJammer**, pas ici.

## Principe de conception
- Types de signaux = identifiants texte, **extensibles** (`RADIO`, `GPS`, `SATELLITE` fournis).
- Intensité **dégressive** : 1 jusqu'au rayon plein, linéaire jusqu'à 0 au rayon total ; plusieurs sources → **maximum**.
- Sans source enregistrée, `GetJamming` renvoie toujours 0 (les mods dépendants marchent comme avant).

## Fichiers
| Fichier | Rôle |
|---|---|
| `docs/CONCEPTION.md` | Décisions, architecture, API, effets prévus (SignalCore + SignalJammer + ArtySupport) |
| `scripts/Game/SIG/SIG_SignalTypes.c` | Types de signaux (RADIO, GPS, SATELLITE + `Register`), `API_VERSION` |
| `scripts/Game/SIG/SIG_JammingSource.c` | Une source : position (entité ou fixe), rayons, force, types, actif ; calcul dégressif `ComputeAt` |
| `scripts/Game/SIG/SIG_JammingManager.c` | Registre local (références faibles), `GetJamming` (max), `OnSourcesChanged`, purge |
| `scripts/Game/SIG/SIG_Satellite.c` | Satellite fixe (sud, 70°) : éventail de 9 traits (6°) depuis l'antenne, visibilité pondérée, mémoire 1 s / 2 m ; `GetSignalQuality` dans le manager |

## Savoir-faire propre à ce mod
- (rien pour l'instant)
