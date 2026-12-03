//------------------------------------------------------------------------------------------------
//! Registre des sources de brouillage et calcul de l'intensite.
//!
//! Le registre est LOCAL a chaque machine (serveur et chaque client) : chaque source s'enregistre
//! la ou son entite existe. Les mods qui creent des sources doivent donc repliquer leur etat
//! (actif, rayons, types) pour que tous les clients calculent la meme chose.
//!
//! Le registre ne garde que des references faibles : le createur d'une source doit la garder
//! (champ "ref") et appeler Unregister dans OnDelete.
//!
//! Utilisation (mod consommateur, ex. ArtySupport) :
//!   float j = SIG_JammingManager.GetJamming(pos, SIG_SignalTypes.GPS);   // 0 = libre, 1 = brouille
//!   if (SIG_JammingManager.HasGpsSignal(pos)) gpsPos = SIG_JammingManager.GetGpsPosition(pos, playerId);
class SIG_JammingManager
{
	//! GPS : plus de signal a partir de cette intensite.
	static const float GPS_NO_SIGNAL = 0.8;
	//! GPS : decalage maximal de la position (m), multiplie par l'intensite.
	static const float GPS_MAX_DRIFT = 300;
	//! GPS : duree d'un tour complet de la direction du decalage (s).
	static const float GPS_TURN_SECONDS = 240;

	protected static ref array<SIG_JammingSource> s_aSources = {};
	protected static ref ScriptInvoker s_OnSourcesChanged;

	//------------------------------------------------------------------------------------------------
	//! Enregistre une source. A appeler depuis EOnInit (le monde de jeu existe alors) :
	//! les sources dont l'entite n'est pas dans le monde de jeu (copie de prefab ouverte dans
	//! l'editeur du Workbench) sont refusees.
	static bool Register(SIG_JammingSource source)
	{
		if (!source)
			return false;

		IEntity owner = source.GetOwnerEntity();
		if (owner)
		{
			BaseWorld gameWorld = GetGame().GetWorld();
			if (!gameWorld || owner.GetWorld() != gameWorld)
				return false;
		}

		Purge();
		if (s_aSources.Contains(source))
			return false;

		s_aSources.Insert(source);
		NotifyChanged(source);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void Unregister(SIG_JammingSource source)
	{
		if (!source)
			return;

		if (s_aSources.Contains(source))
		{
			s_aSources.RemoveItem(source);
			NotifyChanged(source);
		}
		Purge();
	}

	//------------------------------------------------------------------------------------------------
	//! Intensite du brouillage (0..1) d'un type de signal a une position : maximum des sources actives.
	//! Renvoie 0 s'il n'y a aucune source.
	static float GetJamming(vector pos, string signalType)
	{
		float best = 0;
		foreach (SIG_JammingSource source : s_aSources)
		{
			if (!source)
				continue;

			float j = source.ComputeAt(pos, signalType);
			if (j > best)
			{
				best = j;
				if (best >= 1)
					return 1;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! Intensite a la position d'une entite (joueur, vehicule, objet). 0 si l'entite est nulle.
	static float GetJammingAt(IEntity ent, string signalType)
	{
		if (!ent)
			return 0;

		return GetJamming(ent.GetOrigin(), signalType);
	}

	//================================================================================================
	// GPS BROUILLE (API 2) : meme fausse position pour un joueur, quel que soit le mod qui la demande
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	//! Le GPS capte-t-il encore a cette position ? Non a partir de GPS_NO_SIGNAL d'intensite.
	static bool HasGpsSignal(vector truePos)
	{
		return GetJamming(truePos, SIG_SignalTypes.GPS) < GPS_NO_SIGNAL;
	}

	//------------------------------------------------------------------------------------------------
	//! Position affichee par un GPS a la vraie position truePos.
	//! - pas de brouillage : la vraie position ;
	//! - sinon : decalee de (intensite x GPS_MAX_DRIFT) m ; la direction part d'un angle propre a seed
	//!   (ex. id du joueur) puis tourne lentement (un tour en GPS_TURN_SECONDS s) : la fausse position
	//!   glisse autour de la vraie au lieu de sauter. Altitude = sol a la fausse position.
	//! Sans signal (voir HasGpsSignal), renvoie quand meme la position decalee : a l'appelant de
	//! verifier HasGpsSignal avant.
	//! Le meme seed donne la meme direction dans tous les mods (a l'heure du monde pres sur chaque machine).
	static vector GetGpsPosition(vector truePos, int seed)
	{
		float jamming = GetJamming(truePos, SIG_SignalTypes.GPS);
		if (jamming <= 0)
			return truePos;

		float angle = GetGpsDriftAngle(seed);
		float drift = jamming * GPS_MAX_DRIFT;
		vector pos = truePos;
		pos[0] = truePos[0] + Math.Sin(angle) * drift;
		pos[2] = truePos[2] + Math.Cos(angle) * drift;

		BaseWorld world = GetGame().GetWorld();
		if (world)
			pos[1] = world.GetSurfaceY(pos[0], pos[2]);

		return pos;
	}

	//------------------------------------------------------------------------------------------------
	//! Composante X (est) de GetGpsPosition : pour les mods qui appellent par reflexion (retour float).
	static float GetGpsPositionX(vector truePos, int seed)
	{
		return GetGpsPosition(truePos, seed)[0];
	}

	//------------------------------------------------------------------------------------------------
	//! Composante Z (nord) de GetGpsPosition : pour les mods qui appellent par reflexion (retour float).
	static float GetGpsPositionZ(vector truePos, int seed)
	{
		return GetGpsPosition(truePos, seed)[2];
	}

	//------------------------------------------------------------------------------------------------
	//! Direction du decalage GPS (radians) : angle de depart tire du seed, plus la rotation lente.
	protected static float GetGpsDriftAngle(int seed)
	{
		// Pseudo-hasard stable : meme seed -> meme angle de depart, sur toutes les machines
		float h = Math.Sin(seed * 12.9898 + 78.233) * 43758.5453;
		h = h - Math.Floor(h);
		float start = h * Math.PI2;

		float seconds = 0;
		BaseWorld world = GetGame().GetWorld();
		if (world)
			seconds = world.GetWorldTime() / 1000;

		return start + seconds * Math.PI2 / GPS_TURN_SECONDS;
	}

	//================================================================================================
	// QUALITE DU SIGNAL (API 3) : brouillage + environnement
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	//! Qualite d'un signal (0 = rien, 1 = parfait) pour le porteur d'un appareil (joueur, vehicule, objet) :
	//! (1 - brouillage) x visibilite du satellite pour SATELLITE (SIG_Satellite : toit, mur, relief) ;
	//! (1 - brouillage) pour les autres types. 1 si l'entite est nulle.
	static float GetSignalQuality(IEntity bearer, string signalType)
	{
		if (!bearer)
			return 1;

		float quality = 1 - GetJamming(bearer.GetOrigin(), signalType);
		if (signalType == SIG_SignalTypes.SATELLITE && quality > 0)
			quality *= SIG_Satellite.GetVisibility(bearer);

		return Math.Clamp(quality, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Comme GetSignalQuality, depuis une position d'antenne.
	//! \param ignore Entite qui ne bloque pas le satellite, avec son vehicule (peut etre nulle).
	static float GetSignalQualityAt(vector antennaPos, string signalType, IEntity ignore)
	{
		float quality = 1 - GetJamming(antennaPos, signalType);
		if (signalType == SIG_SignalTypes.SATELLITE && quality > 0)
			quality *= SIG_Satellite.GetVisibilityAt(antennaPos, ignore);

		return Math.Clamp(quality, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Remplit la liste avec les sources enregistrees (actives ou non).
	static void GetSources(notnull array<SIG_JammingSource> sources)
	{
		Purge();
		sources.Clear();
		foreach (SIG_JammingSource source : s_aSources)
		{
			sources.Insert(source);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Evenement appele avec la source concernee (SIG_JammingSource) quand une source est
	//! enregistree, retiree, allumee/eteinte ou modifiee.
	static ScriptInvoker GetOnSourcesChanged()
	{
		if (!s_OnSourcesChanged)
			s_OnSourcesChanged = new ScriptInvoker();

		return s_OnSourcesChanged;
	}

	//------------------------------------------------------------------------------------------------
	//! Appele par SIG_JammingSource a chaque modification. Ne pas appeler directement.
	static void NotifyChanged(SIG_JammingSource source)
	{
		if (s_OnSourcesChanged)
			s_OnSourcesChanged.Invoke(source);
	}

	//------------------------------------------------------------------------------------------------
	//! Retire les sources detruites sans Unregister et celles d'un ancien monde (le registre
	//! statique survit entre les mondes du Workbench).
	protected static void Purge()
	{
		BaseWorld gameWorld = GetGame().GetWorld();
		for (int i = s_aSources.Count() - 1; i >= 0; i--)
		{
			SIG_JammingSource source = s_aSources[i];
			if (!source || source.IsOrphan())
			{
				s_aSources.Remove(i);
				continue;
			}

			IEntity owner = source.GetOwnerEntity();
			if (owner && owner.GetWorld() != gameWorld)
				s_aSources.Remove(i);
		}
	}
}
