//! Flight settings of one type of unguided rocket or gun shell, read from its prefab.
class RIS_RocketParams
{
	float m_fInitSpeed;
	float m_fCarrierSpeedShare = 1;
	float m_fMass;
	float m_fThrustStart;
	float m_fThrustTime;
	float m_fThrustForce;
	float m_fForwardFriction;
	float m_fSideFriction;
	float m_fAlignTorque;
	float m_fGravityDistance;
	float m_fTimeToLive;
	float m_fWindInfluence = 1;
	float m_fLength = 1.5;

	//! Loss of speed of a gun shell in the air, per metre. A rocket has none, it uses the friction.
	float m_fShellDrag;

	//! Results are kept per prefab, null marks a projectile whose flight is not known
	protected static ref map<ResourceName, ref RIS_RocketParams> s_mCache = new map<ResourceName, ref RIS_RocketParams>();

	//------------------------------------------------------------------------------------------------
	//! \param[in] prefab projectile prefab
	//! \return flight settings, or null when the projectile is guided or has no rocket motor
	static RIS_RocketParams Get(ResourceName prefab)
	{
		RIS_RocketParams params = Find(prefab);
		if (params && params.IsShell())
			return null;

		return params;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] prefab projectile prefab
	//! \return flight settings, or null when the projectile is not a gun shell
	static RIS_RocketParams GetShell(ResourceName prefab)
	{
		RIS_RocketParams params = Find(prefab);
		if (params && !params.IsShell())
			return null;

		return params;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for a gun shell, which has no motor
	bool IsShell()
	{
		return m_fShellDrag > 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static RIS_RocketParams Find(ResourceName prefab)
	{
		if (prefab.IsEmpty())
			return null;

		RIS_RocketParams params;
		if (s_mCache.Find(prefab, params))
			return params;

		params = Read(prefab);
		s_mCache.Insert(prefab, params);
		return params;
	}

	//------------------------------------------------------------------------------------------------
	//! A long rocket turns more slowly than a short one
	//! \param[in] rocket any rocket of this type
	void ReadLength(notnull IEntity rocket)
	{
		vector mins, maxs;
		rocket.GetBounds(mins, maxs);
		if (maxs[2] - mins[2] > 0.1)
			m_fLength = maxs[2] - mins[2];
	}

	//------------------------------------------------------------------------------------------------
	protected static RIS_RocketParams Read(ResourceName prefab)
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;

		IEntitySource source = resource.GetResource().ToEntitySource();
		if (!source)
			return null;

		IEntityComponentSource move;
		for (int i, count = source.GetComponentCount(); i < count; i++)
		{
			IEntityComponentSource component = source.GetComponent(i);
			if (!component)
				continue;

			string className = component.GetClassName();
			if (IsGuidance(className))
				return null;

			typename type = className.ToType();
			if (!type)
				continue;

			if (type.IsInherited(ShellMoveComponent))
				return ReadShell(component);

			if (type.IsInherited(MissileMoveComponent))
				move = component;
		}

		if (!move)
			return null;

		RIS_RocketParams params = new RIS_RocketParams();
		move.Get("InitSpeed", params.m_fInitSpeed);
		move.Get("ParentSpeedMultiplier", params.m_fCarrierSpeedShare);
		move.Get("Mass", params.m_fMass);
		move.Get("ThrustInitTime", params.m_fThrustStart);
		move.Get("ThrustTime", params.m_fThrustTime);
		move.Get("ThrustForce", params.m_fThrustForce);
		move.Get("ForwardAirFriction", params.m_fForwardFriction);
		move.Get("SideAirFriction", params.m_fSideFriction);
		move.Get("AlignTorque", params.m_fAlignTorque);
		move.Get("DistanceEnableGravitation", params.m_fGravityDistance);
		move.Get("TimeToLive", params.m_fTimeToLive);
		move.Get("WindInfluenceMultiplier", params.m_fWindInfluence);

		if (params.m_fMass <= 0 || params.m_fThrustForce <= 0)
			return null;

		return params;
	}

	//------------------------------------------------------------------------------------------------
	protected static RIS_RocketParams ReadShell(notnull IEntityComponentSource move)
	{
		float drag;
		RIS_RocketParams params = new RIS_RocketParams();
		move.Get("InitSpeed", params.m_fInitSpeed);
		move.Get("Mass", params.m_fMass);
		move.Get("AirDrag", drag);
		move.Get("TimeToLive", params.m_fTimeToLive);
		if (params.m_fMass <= 0 || drag <= 0)
			return null;

		params.m_fShellDrag = drag / params.m_fMass;
		return params;
	}

	//------------------------------------------------------------------------------------------------
	//! Guided missiles steer themselves, so an impact point would be misleading
	protected static bool IsGuidance(string className)
	{
		return className.Contains("Seeker") || className.Contains("FlightComputer") || className.Contains("Guidance");
	}
}
