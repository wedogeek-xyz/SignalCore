# SignalCore + SignalJammer — Conception

Décisions prises avec l'utilisateur le 2026-12-02 (grill). Jeu : Arma Reforger 1.9.
Fichier de référence de l'API commune ; SignalJammer et ArtySupport y renvoient.

---

## 1. Ce que fait le jeu (constaté dans les scripts vanilla)

| Élément | API | Remarque |
|---|---|---|
| Radio (objet) | `BaseRadioComponent` | `SetPower`, `IsPowered`, `SetEncryptionKey`, `TransceiversCount`, `GetTransceiver(i)`, `IsEditorRadio` |
| Émetteur-récepteur | `BaseTransceiver` | fréquence (kHz), `GetRange` / **`SetRange` (serveur seulement, 1–65535 m)**, `IsMuted` / `SetMuteState` |
| Toutes les radios d'une zone | ~~`GetRadioManager().GetTransceiversInRange`~~ **fait planter le moteur** → registre maison des `SCR_RadioComponent` | |
| Voix (VoN) | `VoNComponent` / `SCR_VoNComponent` | Le **moteur** calcule la portée et une qualité 0–1 ; le script n'est prévenu qu'après (`OnReceive(..., quality)`, invoker `m_OnReceivedVON`). La qualité ne peut pas être modifiée. |
| Message scripté | `BaseTransceiver.BeginTransmission` → `OnDelivery(receiver, freq, quality)` | Contrôle total côté script. |
| Brouillage, GPS, satellite | — | **N'existent pas** dans le jeu : tout est à inventer. |

Conséquence : on ne peut pas « abîmer » la voix. On agit **autour** :
réduire la portée d'émission (serveur), couper le son d'un récepteur très brouillé, ajouter des parasites chez le joueur.

---

## 2. Décisions

| Sujet | Choix |
|---|---|
| Voix radio | **Portée réduite + parasites** (et récepteur coupé si brouillage très fort) |
| Intensité | **Dégressive** : 100 % jusqu'au rayon plein, puis baisse jusqu'à 0 % au rayon total |
| Forme du brouilleur | **Composant** + **objets prêts en GM** + **attribut GM sur n'importe quel objet** (pas d'objet portable pour l'instant) |
| Liaison entre mods | **Mini-mod API commun `SignalCore`** ; `SignalJammer` et `ArtySupport` en dépendent |
| Types de signaux | **Extensible** : `RADIO`, `GPS`, `SATELLITE` fournis, chaque mod peut déclarer le sien (identifiant texte) |
| Camp | Un brouilleur gêne **tout le monde** |
| Contre-jeu | **Allumer / Éteindre** (action) et **destruction** ; **pas d'indicateur** à l'écran |
| GPS (ArtySupport) | **Imprécision progressive** puis « pas de signal GPS » au-delà d'un seuil |
| Satellite (ArtySupport) | Liaison des **demandes de tir, sans limite de portée** ; brouillée → demande refusée. **Satellite seul** (la radio n'entre pas en jeu) |
| Noms | `SignalCore` (préfixe `SIG_`) et `SignalJammer` (préfixe `JAM_`) |

Choix techniques fixés par Claude (modifiables) :
- **Plusieurs brouilleurs** au même endroit : on garde la **valeur la plus forte** (pas de cumul).
- **Courbe** entre rayon plein et rayon total : **linéaire**.
- Le **serveur fait autorité** ; l'état des brouilleurs est répliqué ; chaque machine calcule l'intensité localement.

---

## 3. Architecture

```
            ┌─────────────────────────── SignalCore (SIG_) ───────────────────────────┐
            │  SIG_SignalTypes      RADIO, GPS, SATELLITE + types déclarés par mods   │
            │  SIG_JammingSource    (classe de base) position, rayons, types, actif   │
            │  SIG_JammingManager   registre des sources, GetJamming(pos, type) 0..1  │
            └───────────────▲──────────────────────────────────────▲─────────────────┘
                            │ dépend                                │ dépend
      ┌──────── SignalJammer (JAM_) ────────┐        ┌──────── ArtySupport (ARTY_) ────────┐
      │ JAM_JammerComponent (une source)     │        │ GPS : dérive / pas de signal         │
      │ prefabs GM, attribut GM, action      │        │ Satellite : demande de tir refusée   │
      │ effets RADIO : portée, mute, bruit   │        └──────────────────────────────────────┘
      └──────────────────────────────────────┘
```

Sans `SignalJammer` (aucune source), `GetJamming` renvoie toujours 0 : ArtySupport fonctionne comme avant.

---

## 4. SignalCore — API (esquisse)

```c
//! Identifiants des types de signaux. Les mods peuvent en déclarer d'autres.
class SIG_SignalTypes
{
	static const string RADIO     = "RADIO";
	static const string GPS       = "GPS";
	static const string SATELLITE = "SATELLITE";

	//! Déclare un type (ex. "DRONE_LINK") avec un nom affichable (GM). Sans effet s'il existe déjà.
	static void Register(string id, string displayName);
	static bool IsRegistered(string id);
	static void GetAll(out array<string> ids);
	static string GetDisplayName(string id);
}

//! Source de brouillage. SignalCore ne fournit que la classe de base ; SignalJammer l'implémente.
class SIG_JammingSource
{
	void   SetOwnerEntity(IEntity owner);  // la source suit cette entite (pas de parametre au constructeur)
	vector GetPosition();          // position monde actuelle (suit l'objet)
	float  GetFullRadius();        // rayon de brouillage complet (m)
	float  GetMaxRadius();         // rayon total (m), > rayon plein
	bool   IsActive();             // allumé et non détruit
	bool   Jams(string signalType);
	float  GetStrength();          // 0..1, multiplie le résultat (1 par défaut)

	//! Intensité de cette source à une position : 1 jusqu'au rayon plein, linéaire jusqu'à 0 au rayon total.
	float ComputeAt(vector pos, string signalType);
}

//! Registre global (une instance par machine, alimentée localement par chaque source qui existe chez elle).
class SIG_JammingManager
{
	static void Register(SIG_JammingSource source);
	static void Unregister(SIG_JammingSource source);

	//! Intensité du brouillage (0..1) pour un type de signal à une position : max des sources actives.
	static float GetJamming(vector pos, string signalType);

	//! Variante pratique : intensité à la position d'une entité (joueur, véhicule, objet).
	static float GetJammingAt(IEntity ent, string signalType);

	//! Appelé quand une source apparaît, disparaît, s'allume/s'éteint ou change de réglage.
	static ScriptInvoker GetOnSourcesChanged();
}
```

Règles :
- Le registre est **statique** : retirer chaque source dans `OnDelete` et ignorer les sources dont
  `owner.GetWorld() != GetGame().GetWorld()` (copies créées par l'éditeur de prefab du Workbench — piège connu).
- Pas de prefab, pas de layout, pas de contenu : SignalCore doit rester léger et stable (les autres mods en dépendent).
- Coût : `GetJamming` parcourt les sources (quelques unités) → appelable plusieurs fois par seconde sans souci.

---

## 5. SignalJammer — brouilleurs

### 5.1 `JAM_JammerComponent` (hérite d'un `ScriptComponent`, crée et enregistre une `SIG_JammingSource`)
Attributs (prefab) :
- `m_fFullRadius` (déf. 200 m), `m_fMaxRadius` (déf. 800 m) ;
- `m_aJammedTypes` (déf. RADIO, GPS, SATELLITE) ;
- `m_bActiveAtStart` (déf. oui).

Réplication : `RplProp` pour actif, rayons, types → chaque client recalcule l'intensité localement.
L'objet doit exister chez tous les clients même loin : `RplComponent { Streamable Disabled }` (piège connu).

Destruction : écouter le `SCR_DamageManagerComponent` de l'objet (état **Destroyed**) → désactiver la source.

### 5.2 Objets prêts à poser en GM
- **Boîte de brouillage** (petite caisse électronique) ;
- **Mât de brouillage** (antenne) — rayons plus grands.
Chacun : `JAM_JammerComponent`, `SCR_EditableEntityComponent`, action **Allumer / Éteindre**, modèle **interactif** (sinon action invisible).
Attributs GM : rayon plein, rayon total, types brouillés (une case par type enregistré), allumé.

### 5.3 Attribut GM « Brouilleur » sur n'importe quel objet
Le moteur ne permet pas d'ajouter un composant à une entité déjà créée. Solution prévue :
l'attribut fait apparaître une entité invisible **`JAM_AttachedJammer`** (porteuse du composant), **sans lien de
hiérarchie** : le serveur suit l'objet choisi (toutes les 1 s) et **réplique sa position** (`RplProp`, si déplacement > 2 m) ;
la source utilise cette position, même chez un client où l'objet n'est pas chargé. Objet supprimé ou détruit → brouilleur supprimé.
Désactiver l'attribut supprime l'entité. *(À valider : attributs GM sur une entité quelconque — voir la fiche `gm-editor.md`.)*

### 5.4 Effets sur la RADIO (voix)
**Serveur** (toutes les ~1 s) :
1. Chaque seconde, pour chaque radio d'inventaire (registre `JAM_RadioRegistry`) : intensité `RADIO` à la position de son porteur.
2. Pour chaque émetteur-récepteur trouvé (radios de GM exclues : `IsEditorRadio`) :
   intensité `j` à la position de la radio → `SetRange(portéeOrigine × (1 − j))` (minimum 1 m).
3. Mémoriser la portée d'origine (map émetteur → portée) et la **rendre** quand la radio sort de la zone,
   quand le brouilleur s'éteint ou est détruit.

**Chaque client** (joueur local, toutes les ~0,5 s) :
- intensité `j` à la position du joueur ;
- **parasites** : à chaque réception radio (`SCR_VoNComponent.m_OnReceivedVON`), jouer un bruit de friture dont le volume suit `j` ;
- si `j ≥ 0,9` : couper le son des récepteurs du joueur (`SetMuteState`) et rendre l'état initial ensuite. *(À vérifier : effet de `SetMuteState` côté client.)*

---

## 6. ArtySupport (nouvelle version) — GPS et satellite

ArtySupport déclare dépendre de **SignalCore** seulement (pas de SignalJammer).

**GPS** (page Outils, `ARTY_FireMissionDialog.GetGpsPosition`) :
> **Mise à jour du 2026-12-03 (SignalCore 0.2.0, ArtySupport 0.7.1)** : le calcul ci-dessous est désormais fait par
> SignalCore (`SIG_JammingManager.HasGpsSignal` / `GetGpsPosition(pos, id joueur)`), pour que tous les mods affichent
> la même fausse position. ArtySupport ne fait plus que l'appeler par réflexion.
- `j = SIG_JammingManager.GetJamming(position du porteur, GPS)` ;
- `j < 0,8` : position affichée = vraie position + **dérive** de `j × 300 m`, direction qui **varie lentement**
  (pas de saut à chaque image) ;
- `j ≥ 0,8` : « Position GPS : pas de signal » (comportement déjà présent quand il n'y a pas de personnage).
- La position calculée (azimut + distance) part de la position GPS dérivée → erreur réelle sur le tir.

**Satellite** (demande de tir, côté **serveur**, à la réception de `ARTY_RequestFireMission`) :
- `j = GetJamming(position du demandeur, SATELLITE)` ;
- `j ≥ seuil` (déf. 0,5, réglable) → demande **refusée** avec « Liaison satellite indisponible » (message au demandeur et aux GM, comme les autres refus) ;
- la portée de la tablette reste **illimitée** quand la liaison passe.
- Annuler une mission passe aussi par le satellite (même règle).

---

## 7. Points à vérifier en jeu avant de coder les détails
1. `SetRange` sur le serveur réduit-il bien la portée de la **voix** (VoN) entre deux joueurs ?
2. `SetMuteState` sur le client coupe-t-il la réception de la voix, et est-ce répliqué (ne pas gêner les autres) ?
3. Quel **son de parasites** vanilla réutiliser (chercher dans `Sounds/Items/Equipment/Radios/` et les `.acp` radio).
4. Brouilleur attaché à un véhicule qui roule : position suivie chez un client (multijoueur).
5. Seuil satellite (0,5) et seuil GPS (0,8) : à régler après une partie.

## 8. Créer les projets (à faire par l'utilisateur dans le Workbench)
1. Dans le lanceur **Arma Reforger Tools**, créer le projet **SignalCore** (dépendance : ArmaReforger).
2. Créer le projet **SignalJammer** ; dans ses réglages de projet, ajouter la dépendance **SignalCore**.
3. Dans **ArtySupport**, ajouter la dépendance **SignalCore** (version ArtySupport concernée seulement).
4. Prévenir Claude : il copie les modèles (`CLAUDE.md`, `.gitignore`), déplace les ROADMAP, fait le `git init`.
