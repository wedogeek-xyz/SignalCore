//------------------------------------------------------------------------------------------------
//! Une source de brouillage : une position (fixe ou celle d'une entite), deux rayons, des types brouilles.
//!
//! Intensite a une distance d (0..1, multipliee par la force) :
//!   d <= rayon plein          -> 1
//!   rayon plein < d < total   -> baisse lineaire
//!   d >= rayon total          -> 0
//!
//! Utilisation (ex. SignalJammer) :
//!   m_Source = new SIG_JammingSource();
//!   m_Source.SetOwnerEntity(GetOwner());
//!   m_Source.SetRadii(200, 800);
//!   m_Source.AddType(SIG_SignalTypes.RADIO);
//!   m_Source.SetActive(true);
//!   SIG_JammingManager.Register(m_Source);
//!   ... et SIG_JammingManager.Unregister(m_Source) dans OnDelete.
//!
//! Chaque modification appelle SIG_JammingManager.NotifyChanged (evenement OnSourcesChanged).
//! La classe peut etre derivee (ex. position calculee autrement) en surchargeant GetPosition / IsActive.
class SIG_JammingSource
{
	protected IEntity m_Owner;
	protected bool m_bBoundToEntity;	// vrai si creee avec une entite : si elle disparait, la source est orpheline
	protected vector m_vFixedPosition;
	protected float m_fFullRadius = 200;
	protected float m_fMaxRadius = 800;
	protected float m_fStrength = 1;
	protected bool m_bActive;
	protected ref array<string> m_aTypes = {};

	//------------------------------------------------------------------------------------------------
	//! Lie la source a une entite (elle suit sa position). A appeler avant Register.
	//! Sans entite, la source utilise SetFixedPosition.
	//! (Pas de parametre au constructeur : les classes derivees n'ont pas a le reprendre.)
	void SetOwnerEntity(IEntity owner)
	{
		m_Owner = owner;
		m_bBoundToEntity = (owner != null);
	}

	//------------------------------------------------------------------------------------------------
	// LECTURE
	//------------------------------------------------------------------------------------------------
	IEntity GetOwnerEntity()
	{
		return m_Owner;
	}

	//------------------------------------------------------------------------------------------------
	//! Position monde actuelle : celle de l'entite si elle existe, sinon la position fixe.
	vector GetPosition()
	{
		if (m_Owner)
			return m_Owner.GetOrigin();

		return m_vFixedPosition;
	}

	//------------------------------------------------------------------------------------------------
	float GetFullRadius()
	{
		return m_fFullRadius;
	}

	//------------------------------------------------------------------------------------------------
	float GetMaxRadius()
	{
		return m_fMaxRadius;
	}

	//------------------------------------------------------------------------------------------------
	float GetStrength()
	{
		return m_fStrength;
	}

	//------------------------------------------------------------------------------------------------
	//! Allumee et, si elle est liee a une entite, cette entite existe encore.
	bool IsActive()
	{
		return m_bActive && !IsOrphan();
	}

	//------------------------------------------------------------------------------------------------
	//! Vrai si la source etait liee a une entite qui a ete supprimee (oubli de Unregister).
	bool IsOrphan()
	{
		return m_bBoundToEntity && !m_Owner;
	}

	//------------------------------------------------------------------------------------------------
	bool Jams(string signalType)
	{
		return m_aTypes.Contains(signalType);
	}

	//------------------------------------------------------------------------------------------------
	void GetTypes(notnull array<string> types)
	{
		types.Clear();
		types.Copy(m_aTypes);
	}

	//------------------------------------------------------------------------------------------------
	//! Intensite de cette source (0..1) pour un type de signal a une position.
	float ComputeAt(vector pos, string signalType)
	{
		if (!IsActive() || m_fStrength <= 0 || !Jams(signalType))
			return 0;

		float d = vector.Distance(GetPosition(), pos);
		if (d >= m_fMaxRadius)
			return 0;

		if (d <= m_fFullRadius)
			return m_fStrength;

		// m_fMaxRadius > m_fFullRadius garanti par SetRadii
		float t = (m_fMaxRadius - d) / (m_fMaxRadius - m_fFullRadius);
		return m_fStrength * t;
	}

	//------------------------------------------------------------------------------------------------
	// MODIFICATION (notifie le registre)
	//------------------------------------------------------------------------------------------------
	void SetFixedPosition(vector pos)
	{
		m_vFixedPosition = pos;
		SIG_JammingManager.NotifyChanged(this);
	}

	//------------------------------------------------------------------------------------------------
	//! \param fullRadius Rayon de brouillage complet (m), >= 0.
	//! \param maxRadius Rayon total (m). Ramene a fullRadius + 1 s'il est plus petit.
	void SetRadii(float fullRadius, float maxRadius)
	{
		m_fFullRadius = Math.Max(fullRadius, 0);
		m_fMaxRadius = Math.Max(maxRadius, m_fFullRadius + 1);
		SIG_JammingManager.NotifyChanged(this);
	}

	//------------------------------------------------------------------------------------------------
	//! \param strength Force globale 0..1 (1 = brouillage complet dans le rayon plein).
	void SetStrength(float strength)
	{
		m_fStrength = Math.Clamp(strength, 0, 1);
		SIG_JammingManager.NotifyChanged(this);
	}

	//------------------------------------------------------------------------------------------------
	void SetActive(bool active)
	{
		if (m_bActive == active)
			return;

		m_bActive = active;
		SIG_JammingManager.NotifyChanged(this);
	}

	//------------------------------------------------------------------------------------------------
	void AddType(string signalType)
	{
		if (signalType.IsEmpty() || m_aTypes.Contains(signalType))
			return;

		m_aTypes.Insert(signalType);
		SIG_JammingManager.NotifyChanged(this);
	}

	//------------------------------------------------------------------------------------------------
	void RemoveType(string signalType)
	{
		if (!m_aTypes.Contains(signalType))
			return;

		m_aTypes.RemoveItem(signalType);
		SIG_JammingManager.NotifyChanged(this);
	}

	//------------------------------------------------------------------------------------------------
	//! Remplace la liste des types brouilles.
	void SetTypes(notnull array<string> types)
	{
		m_aTypes.Clear();
		foreach (string t : types)
		{
			if (!t.IsEmpty() && !m_aTypes.Contains(t))
				m_aTypes.Insert(t);
		}
		SIG_JammingManager.NotifyChanged(this);
	}
}
