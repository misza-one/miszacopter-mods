//! Finds unguided rockets that are loaded on a vehicle and where they will leave it.
class RIS_RocketFinder : RIS_Weapon
{
	int m_iCount;

	protected ref array<IEntity> m_aRockets = {};
	protected ref array<RIS_RocketParams> m_aParams = {};

	//------------------------------------------------------------------------------------------------
	//! \return true when an unguided rocket is loaded, or was before
	override bool Scan(notnull IEntity vehicle)
	{
		m_aRockets.Clear();
		m_aParams.Clear();
		Collect(vehicle);

		m_iCount = 0;
		RIS_RocketParams params = MostCommon();
		m_bLoaded = params != null;
		if (!params)
			return m_Params != null;

		m_Params = params;
		vector positionSum, directionSum;
		foreach (int i, IEntity rocket : m_aRockets)
		{
			if (m_aParams[i] != m_Params)
				continue;

			if (m_iCount == 0)
				m_Params.ReadLength(rocket);

			positionSum += vehicle.CoordToLocal(rocket.GetOrigin());
			directionSum += vehicle.VectorToLocal(rocket.GetWorldTransformAxis(2));
			m_iCount++;
		}

		m_vLocalPosition = positionSum / m_iCount;
		m_vLocalDirection = directionSum.Normalized();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return rockets found by the last Scan
	array<IEntity> GetRockets()
	{
		return m_aRockets;
	}

	//------------------------------------------------------------------------------------------------
	protected void Collect(notnull IEntity parent)
	{
		IEntity child = parent.GetChildren();
		while (child)
		{
			// Crew members carry their own launchers, which are not part of the vehicle
			if (!ChimeraCharacter.Cast(child))
			{
				RIS_RocketParams params = GetParams(child);
				if (params)
				{
					m_aRockets.Insert(child);
					m_aParams.Insert(params);
				}
				else
				{
					Collect(child);
				}
			}

			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_RocketParams GetParams(notnull IEntity entity)
	{
		if (!entity.FindComponent(MissileMoveComponent))
			return null;

		EntityPrefabData data = entity.GetPrefabData();
		if (!data)
			return null;

		return RIS_RocketParams.Get(data.GetPrefabName());
	}

	//------------------------------------------------------------------------------------------------
	//! Pods can carry a mix of warheads, the sight follows the type there is most of
	protected RIS_RocketParams MostCommon()
	{
		RIS_RocketParams best;
		int bestCount;
		foreach (RIS_RocketParams candidate : m_aParams)
		{
			int count;
			foreach (RIS_RocketParams other : m_aParams)
			{
				if (other == candidate)
					count++;
			}

			if (count > bestCount)
			{
				bestCount = count;
				best = candidate;
			}
		}

		return best;
	}
}
