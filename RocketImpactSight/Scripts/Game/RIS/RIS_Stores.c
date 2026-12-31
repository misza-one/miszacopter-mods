//! What hangs at one place under a wing.
class RIS_Station : Managed
{
	//! Prefab of the rockets or missiles there, the last ones when all are fired, and how many are left
	ResourceName m_sPrefab;
	int m_iCount;

	//! As many as there were at most
	int m_iMost;
}

//! What an AH-64D carries: two places under each wing and the tips of the wings, and the shells of the gun below the nose. It counts the rockets and missiles
//! that really hang there, so it is right for every loadout and for other mods, too.
class RIS_Stores : Managed
{
	//! Numbers of the places, from the left to the right
	static const int OUTER_LEFT = 0;
	static const int INNER_LEFT = 1;
	static const int INNER_RIGHT = 2;
	static const int OUTER_RIGHT = 3;
	static const int LEFT_TIP = 4;
	static const int RIGHT_TIP = 5;
	static const int COUNT = 6;

	//! Metres from the middle of the helicopter to the boundary between the two places
	protected static const float BOUNDARY = 2;

	//! Only these hang at the tips of the wings, some centimetres beside the outer place, so they are known by their name
	protected static const string AT_TIP = "AIM92";
	protected static const string GUN = "M230";

	//! Seconds between two looks
	protected static const float INTERVAL = 0.5;

	protected IEntity m_Vehicle;
	protected ref array<ref RIS_Station> m_aStations = {};
	protected float m_fNext;

	//! Shells of the gun, -1 while there is no gun
	int m_iShells = -1;

	//------------------------------------------------------------------------------------------------
	void RIS_Stores(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		for (int i = 0; i < COUNT; i++)
		{
			m_aStations.Insert(new RIS_Station());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] now world time in seconds
	void Update(float now)
	{
		if (now < m_fNext && m_fNext < now + INTERVAL * 2)
			return;

		m_fNext = now + INTERVAL;
		m_iShells = -1;
		foreach (RIS_Station station : m_aStations)
		{
			station.m_iCount = 0;
		}

		Collect(m_Vehicle);
		foreach (RIS_Station station : m_aStations)
		{
			station.m_iMost = Math.Max(station.m_iMost, station.m_iCount);
		}
	}

	//------------------------------------------------------------------------------------------------
	RIS_Station GetStation(int number)
	{
		return m_aStations[number];
	}

	//------------------------------------------------------------------------------------------------
	//! \return how many of these are left on all places together
	int CountAll(ResourceName prefab)
	{
		int count;
		foreach (RIS_Station station : m_aStations)
		{
			if (station.m_sPrefab == prefab)
				count += station.m_iCount;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected void Collect(notnull IEntity parent)
	{
		IEntity child = parent.GetChildren();
		while (child)
		{
			// The crew carries launchers of its own
			if (!ChimeraCharacter.Cast(child) && !AddStore(child))
				Collect(child);

			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for a rocket or a missile, nothing hangs on those
	protected bool AddStore(notnull IEntity entity)
	{
		EntityPrefabData data = entity.GetPrefabData();
		if (!data)
			return false;

		ResourceName prefab = data.GetPrefabName();
		if (!entity.FindComponent(MissileMoveComponent))
		{
			if (prefab.Contains(GUN))
				CountShells(entity);

			return false;
		}

		float side = m_Vehicle.CoordToLocal(entity.GetOrigin())[0];
		int number = INNER_LEFT;
		if (prefab.Contains(AT_TIP) && side < 0)
			number = LEFT_TIP;
		else if (prefab.Contains(AT_TIP))
			number = RIGHT_TIP;
		else if (side < -BOUNDARY)
			number = OUTER_LEFT;
		else if (side > BOUNDARY)
			number = OUTER_RIGHT;
		else if (side > 0)
			number = INNER_RIGHT;

		// After something else was hung there, what was there before does not count any more
		RIS_Station station = m_aStations[number];
		if (station.m_iCount == 0 && station.m_sPrefab != prefab)
			station.m_iMost = 0;

		station.m_sPrefab = prefab;
		station.m_iCount++;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void CountShells(notnull IEntity gun)
	{
		WeaponComponent weapon = WeaponComponent.Cast(gun.FindComponent(WeaponComponent));
		if (!weapon || !weapon.GetCurrentMuzzle())
			return;

		BaseMagazineComponent magazine = weapon.GetCurrentMuzzle().GetMagazine();
		m_iShells = 0;
		if (magazine)
			m_iShells = magazine.GetAmmoCount();
	}
}
