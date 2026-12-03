//------------------------------------------------------------------------------------------------
//! Visibilite du satellite de communication (API 3, decisions du 2026-12-03).
//!
//! Un seul satellite fixe (geostationnaire) pour tous les mods : direction SUD, hauteur 70 degres.
//! On tire un EVENTAIL de 9 traits depuis l'antenne (tete du joueur) vers le satellite :
//! un trait central et 8 traits ecartes de 6 degres (haut, bas, gauche, droite et diagonales).
//! - obstacle proche (toit, mur) : les traits sont encore colles, tous coupes -> plus de liaison ;
//! - obstacle lointain (crete) : les traits se sont ecartes, une partie passe -> liaison degradee.
//! Visibilite = somme des poids des traits qui passent (centre 20 %, chaque autre 10 %).
//! Feuillage : les traits ne s'arretent que sur les collisions (troncs). On cherche donc les arbres
//! proches et on prend le haut de leur boite englobante (la couronne) : chaque couronne traversee
//! retire 30 % au poids du trait (decision du 2026-12-03, au lieu de la moitie apres le 1er test).
//!
//! Le vehicule du porteur (antenne sur le toit) et les personnages ne bloquent pas.
//! Resultat garde en memoire ~1 s par zone de 2 m (quelques traits par seconde au plus).
//!
//! Utilisation :
//!   float v = SIG_Satellite.GetVisibility(joueur);              // 0..1
//!   float q = SIG_JammingManager.GetSignalQuality(joueur, SIG_SignalTypes.SATELLITE);  // brouillage compris
class SIG_Satellite
{
	//! Direction du satellite (degres, 0 = nord, 90 = est, 180 = sud).
	static const float AZIMUTH = 180;
	//! Hauteur du satellite au-dessus de l'horizon (degres).
	static const float ELEVATION = 70;
	//! Ecart des 8 traits exterieurs par rapport au trait central (degres).
	static const float SPREAD = 6;
	//! Longueur des traits (m) : au-dela, plus rien ne bloque.
	static const float RAY_LENGTH = 1500;
	//! Poids du trait central ; les 8 autres se partagent le reste.
	static const float CENTER_WEIGHT = 0.2;
	//! Nombre de traits.
	static const int RAY_COUNT = 9;
	//! Feuillage : poids garde par un trait a chaque couronne d'arbre traversee.
	static const float FOLIAGE_FACTOR = 0.7;
	//! Feuillage : arbres cherches dans ce rayon (m) autour d'un point 15 m vers le satellite.
	static const float FOLIAGE_SEARCH_RADIUS = 25;
	//! Feuillage : arbres plus petits ignores (buissons) (m).
	static const float FOLIAGE_MIN_TREE_HEIGHT = 4;
	//! Feuillage : la couronne commence a cette part de la hauteur de l'arbre (dessous : tronc nu).
	static const float FOLIAGE_CROWN_START = 0.4;
	//! Feuillage : la boite englobante est reduite de cette part sur les cotes (couronne ronde).
	static const float FOLIAGE_CROWN_SHRINK = 0.15;
	//! Hauteur de l'antenne au-dessus de l'origine d'une entite qui n'est pas un personnage (m).
	static const float ANTENNA_HEIGHT = 1.7;

	// Memoire : meme zone (2 m) et meme entite ignoree pendant 1 s -> pas de nouveau trait
	protected static const float CACHE_DIST_SQ = 4;
	protected static const float CACHE_MS = 1000;
	protected static const int CACHE_MAX = 32;

	protected static ref array<ref SIG_SatelliteSample> s_aCache = {};
	protected static IEntity s_TraceIgnoreRoot;
	protected static ref array<IEntity> s_aFoundTrees = {};

	//------------------------------------------------------------------------------------------------
	//! Visibilite du satellite (0..1) pour le porteur d'une antenne (joueur, vehicule, objet).
	//! L'antenne est a hauteur des yeux d'un personnage ; son vehicule et lui-meme ne bloquent pas.
	//! 1 si l'entite est nulle.
	static float GetVisibility(IEntity bearer)
	{
		if (!bearer)
			return 1;

		return GetVisibilityAt(GetAntennaPosition(bearer), bearer);
	}

	//------------------------------------------------------------------------------------------------
	//! Visibilite du satellite (0..1) depuis une position d'antenne.
	//! \param ignore Entite qui ne bloque pas, avec tout son vehicule / objet parent (peut etre nulle).
	static float GetVisibilityAt(vector antennaPos, IEntity ignore)
	{
		return GetSample(antennaPos, ignore).m_fVisibility;
	}

	//------------------------------------------------------------------------------------------------
	//! Nombre de traits qui passent (0..RAY_COUNT) pour le porteur : pour l'affichage de debug.
	static int GetClearRays(IEntity bearer)
	{
		if (!bearer)
			return RAY_COUNT;

		return GetSample(GetAntennaPosition(bearer), bearer).m_iClearRays;
	}

	//------------------------------------------------------------------------------------------------
	//! Position de l'antenne : yeux d'un personnage, sinon origine + ANTENNA_HEIGHT.
	static vector GetAntennaPosition(notnull IEntity bearer)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(bearer);
		if (character)
			return character.EyePosition();

		vector pos = bearer.GetOrigin();
		pos[1] = pos[1] + ANTENNA_HEIGHT;
		return pos;
	}

	//------------------------------------------------------------------------------------------------
	//! Direction (unitaire) de l'antenne vers le satellite.
	static vector GetDirection()
	{
		float az = AZIMUTH * Math.DEG2RAD;
		float el = ELEVATION * Math.DEG2RAD;
		vector dir;
		dir[0] = Math.Sin(az) * Math.Cos(el);
		dir[1] = Math.Sin(el);
		dir[2] = Math.Cos(az) * Math.Cos(el);
		return dir;
	}

	//------------------------------------------------------------------------------------------------
	//! Direction (unitaire) d'un trait de l'eventail, ecarte de SPREAD degres du centre :
	//! 0 = centre ; 1..4 = haut, bas, droite, gauche ; 5..8 = diagonales (haut-droite, haut-gauche,
	//! bas-droite, bas-gauche).
	static vector GetRayDirection(int index)
	{
		vector dir = GetDirection();
		if (index <= 0 || index >= RAY_COUNT)
			return dir;

		// Deux axes unitaires perpendiculaires au trait central : haut-bas et gauche-droite (horizontal)
		float az = AZIMUTH * Math.DEG2RAD;
		float el = ELEVATION * Math.DEG2RAD;
		vector up;
		up[0] = -Math.Sin(az) * Math.Sin(el);
		up[1] = Math.Cos(el);
		up[2] = -Math.Cos(az) * Math.Sin(el);
		vector right;
		right[0] = Math.Cos(az);
		right[1] = 0;
		right[2] = -Math.Sin(az);

		// Part de chaque axe pour ce trait (-1, 0 ou 1)
		float u = 0;
		float r = 0;
		if (index == 1)
			u = 1;
		else if (index == 2)
			u = -1;
		else if (index == 3)
			r = 1;
		else if (index == 4)
			r = -1;
		else
		{
			if (index <= 6)
				u = 1;
			else
				u = -1;
			if (index == 5 || index == 7)
				r = 1;
			else
				r = -1;
		}

		vector axis = up * u + right * r;
		axis.Normalize();

		float spread = SPREAD * Math.DEG2RAD;
		vector rayDir = dir + axis * (Math.Sin(spread) / Math.Cos(spread));
		rayDir.Normalize();
		return rayDir;
	}

	//------------------------------------------------------------------------------------------------
	//! Pour l'affichage de debug : remplit, pour chaque trait (meme ordre que GetRayDirection) :
	//! - fractions : part du trait parcourue avant un obstacle (1 = passe jusqu'au bout) ;
	//! - crowns : nombre de couronnes d'arbres traversees (feuillage).
	//! Renvoie la position de l'antenne d'ou partent les traits.
	static vector GetRayFractions(notnull IEntity bearer, notnull array<float> fractions, notnull array<int> crowns)
	{
		vector antennaPos = GetAntennaPosition(bearer);
		SIG_SatelliteSample sample = GetSample(antennaPos, bearer);
		fractions.Clear();
		fractions.InsertAll(sample.m_aFractions);
		crowns.Clear();
		crowns.InsertAll(sample.m_aCrowns);
		return sample.m_vPos;
	}

	//------------------------------------------------------------------------------------------------
	protected static SIG_SatelliteSample GetSample(vector antennaPos, IEntity ignore)
	{
		IEntity root = null;
		if (ignore)
			root = ignore.GetRootParent();

		float now = 0;
		BaseWorld world = GetGame().GetWorld();
		if (world)
			now = world.GetWorldTime();

		// Recherche en memoire (et retrait des mesures trop vieilles)
		for (int i = s_aCache.Count() - 1; i >= 0; i--)
		{
			SIG_SatelliteSample sample = s_aCache[i];
			if (now - sample.m_fTime > CACHE_MS || now < sample.m_fTime)
			{
				s_aCache.Remove(i);
				continue;
			}

			if (sample.m_IgnoreRoot == root && vector.DistanceSq(sample.m_vPos, antennaPos) <= CACHE_DIST_SQ)
				return sample;
		}

		SIG_SatelliteSample fresh = new SIG_SatelliteSample();
		fresh.m_vPos = antennaPos;
		fresh.m_IgnoreRoot = root;
		fresh.m_fTime = now;
		Measure(world, antennaPos, root, fresh);

		if (s_aCache.Count() >= CACHE_MAX)
			s_aCache.Remove(0);
		s_aCache.Insert(fresh);
		return fresh;
	}

	//------------------------------------------------------------------------------------------------
	//! Tire les traits de l eventail et remplit la mesure.
	protected static void Measure(BaseWorld world, vector start, IEntity ignoreRoot, SIG_SatelliteSample sample)
	{
		sample.m_fVisibility = 1;
		sample.m_iClearRays = RAY_COUNT;
		if (!world)
			return;

		float sideWeight = (1 - CENTER_WEIGHT) / (RAY_COUNT - 1);

		TraceParam trace = new TraceParam();
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.ANY_CONTACT;
		trace.LayerMask = EPhysicsLayerDefs.Projectile;

		FindTrees(world, start);

		s_TraceIgnoreRoot = ignoreRoot;
		float visibility = 0;
		int clear = 0;
		sample.m_aFractions.Clear();
		sample.m_aCrowns.Clear();
		for (int i = 0; i < RAY_COUNT; i++)
		{
			trace.Start = start;
			trace.End = start + GetRayDirection(i) * RAY_LENGTH;
			trace.TraceEnt = null;

			float hit = world.TraceMove(trace, TraceFilter);
			sample.m_aFractions.Insert(hit);
			if (hit < 1)
			{
				sample.m_aCrowns.Insert(0);
				continue;
			}

			int crowns = CountCrowns(trace.Start, trace.End);
			sample.m_aCrowns.Insert(crowns);

			clear++;
			float weight = sideWeight;
			if (i == 0)
				weight = CENTER_WEIGHT;
			visibility += weight * Math.Pow(FOLIAGE_FACTOR, crowns);
		}
		s_TraceIgnoreRoot = null;
		s_aFoundTrees.Clear();

		sample.m_fVisibility = Math.Clamp(visibility, 0, 1);
		sample.m_iClearRays = clear;
	}

	//------------------------------------------------------------------------------------------------
	//! Arbres proches (assez grands) dans s_aFoundTrees. Les traits montent vite (70 degres) : seuls les
	//! arbres a quelques dizaines de metres, du cote du satellite, peuvent les couvrir.
	protected static void FindTrees(BaseWorld world, vector antennaPos)
	{
		s_aFoundTrees.Clear();
		vector center = antennaPos + GetDirection() * 15;
		world.QueryEntitiesBySphere(center, FOLIAGE_SEARCH_RADIUS, AddTree);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AddTree(IEntity e)
	{
		if (!BaseTree.Cast(e))
			return true;

		vector mins, maxs;
		e.GetWorldBounds(mins, maxs);
		if (maxs[1] - mins[1] >= FOLIAGE_MIN_TREE_HEIGHT)
			s_aFoundTrees.Insert(e);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Nombre de couronnes (haut de la boite englobante, reduite sur les cotes) traversees par le trait.
	protected static int CountCrowns(vector from, vector to)
	{
		int count = 0;
		foreach (IEntity tree : s_aFoundTrees)
		{
			if (!tree)
				continue;

			vector mins, maxs;
			tree.GetWorldBounds(mins, maxs);
			float height = maxs[1] - mins[1];
			vector crownMins = mins;
			vector crownMaxs = maxs;
			crownMins[1] = mins[1] + height * FOLIAGE_CROWN_START;
			for (int a = 0; a < 3; a += 2)
			{
				float shrink = (maxs[a] - mins[a]) * FOLIAGE_CROWN_SHRINK;
				crownMins[a] = mins[a] + shrink;
				crownMaxs[a] = maxs[a] - shrink;
			}

			if (Math3D.IntersectionRayBox(from, to, crownMins, crownMaxs) >= 0)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Ne bloquent pas : l'entite du porteur et tout son vehicule / objet, et les personnages.
	protected static bool TraceFilter(notnull IEntity e, vector start = "0 0 0", vector dir = "0 0 0")
	{
		if (s_TraceIgnoreRoot && (e == s_TraceIgnoreRoot || e.GetRootParent() == s_TraceIgnoreRoot))
			return false;

		if (ChimeraCharacter.Cast(e))
			return false;

		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! Une mesure gardee en memoire par SIG_Satellite.
class SIG_SatelliteSample
{
	vector m_vPos;
	IEntity m_IgnoreRoot;
	float m_fTime;
	float m_fVisibility = 1;
	int m_iClearRays;
	ref array<float> m_aFractions = {};
	ref array<int> m_aCrowns = {};
}
