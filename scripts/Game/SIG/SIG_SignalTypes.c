//------------------------------------------------------------------------------------------------
//! Types de signaux pouvant etre brouilles.
//! Un type est un identifiant texte (ex. "RADIO"). RADIO, GPS et SATELLITE sont fournis ;
//! un autre mod peut declarer le sien avec Register (ex. "DRONE_LINK").
//!
//! Exemple (dans un mod qui depend de SignalCore) :
//!   SIG_SignalTypes.Register("DRONE_LINK", "Liaison drone");
//!   float j = SIG_JammingManager.GetJamming(pos, "DRONE_LINK");
class SIG_SignalTypes
{
	static const string RADIO     = "RADIO";
	static const string GPS       = "GPS";
	static const string SATELLITE = "SATELLITE";

	//! Version de l'API SignalCore. Augmentee a chaque ajout ; jamais de suppression.
	static const int API_VERSION = 3;	// 2 : GPS brouille (GetGpsPosition, HasGpsSignal) ; 3 : satellite visible (SIG_Satellite, GetSignalQuality)

	protected static ref array<string> s_aIds = {};
	protected static ref array<string> s_aNames = {};

	//------------------------------------------------------------------------------------------------
	protected static void EnsureDefaults()
	{
		if (!s_aIds.IsEmpty())
			return;

		s_aIds.Insert(RADIO);
		s_aNames.Insert("Radio");
		s_aIds.Insert(GPS);
		s_aNames.Insert("GPS");
		s_aIds.Insert(SATELLITE);
		s_aNames.Insert("Satellite");
	}

	//------------------------------------------------------------------------------------------------
	//! Declare un type de signal. Sans effet (renvoie false) s'il existe deja ou si l'identifiant est vide.
	//! \param id Identifiant texte, en MAJUSCULES par convention (ex. "DRONE_LINK").
	//! \param displayName Nom affiche (attributs Game Master, messages).
	static bool Register(string id, string displayName)
	{
		EnsureDefaults();
		if (id.IsEmpty() || s_aIds.Contains(id))
			return false;

		if (displayName.IsEmpty())
			displayName = id;

		s_aIds.Insert(id);
		s_aNames.Insert(displayName);
		Print("[SIG] Type de signal enregistre : " + id + " (" + displayName + ")", LogLevel.NORMAL);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsRegistered(string id)
	{
		EnsureDefaults();
		return s_aIds.Contains(id);
	}

	//------------------------------------------------------------------------------------------------
	//! Remplit la liste avec tous les identifiants connus (fournis + declares).
	static void GetAll(notnull array<string> ids)
	{
		EnsureDefaults();
		ids.Clear();
		ids.Copy(s_aIds);
	}

	//------------------------------------------------------------------------------------------------
	//! Nom affiche d'un type ; l'identifiant lui-meme si le type est inconnu.
	static string GetDisplayName(string id)
	{
		EnsureDefaults();
		int idx = s_aIds.Find(id);
		if (idx < 0)
			return id;

		return s_aNames[idx];
	}
}
