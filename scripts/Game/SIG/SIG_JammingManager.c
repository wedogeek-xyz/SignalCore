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
class SIG_JammingManager
{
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
