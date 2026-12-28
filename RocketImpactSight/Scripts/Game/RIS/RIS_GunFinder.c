//! Finds the fixed gun that the pilot has selected, and where its shells leave it.
class RIS_GunFinder : RIS_Weapon
{
	//! Rounds of the belt to look at. A belt can mix two calibres, the sight follows the heavier one.
	protected static const int BELT_ROUNDS = 3;

	protected BaseWeaponManagerComponent m_Manager;
	protected WeaponSlotComponent m_Slot;

	//! The gun that the values of the sight belong to
	protected IEntity m_Gun;

	//------------------------------------------------------------------------------------------------
	//! \return true when the pilot has selected another weapon since the last scan
	bool IsSwitched()
	{
		return m_Manager && m_Manager.GetCurrentSlot() != m_Slot;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the selected weapon is a gun with shells in it, or one that had some before
	override bool Scan(notnull IEntity vehicle)
	{
		m_bLoaded = false;
		m_Slot = null;
		m_Manager = BaseWeaponManagerComponent.Cast(vehicle.FindComponent(BaseWeaponManagerComponent));
		if (m_Manager)
			m_Slot = m_Manager.GetCurrentSlot();

		if (!m_Slot)
			return false;

		IEntity gun = m_Slot.GetWeaponEntity();
		if (!gun)
			return false;

		WeaponComponent weapon = WeaponComponent.Cast(gun.FindComponent(WeaponComponent));
		if (!weapon)
			return false;

		// Without shells the sight goes on with what it knows about this gun
		BaseMuzzleComponent muzzle = weapon.GetCurrentMuzzle();
		if (!muzzle || !muzzle.GetMagazine())
			return gun == m_Gun;

		RIS_RocketParams shell = GetShell(muzzle.GetMagazine());
		if (!shell || !FindBarrels(vehicle, gun, muzzle))
			return gun == m_Gun;

		m_Gun = gun;
		m_iRounds = muzzle.GetMagazine().GetAmmoCount();
		m_bLoaded = m_iRounds > 0;
		m_Params = shell;
		if (gun.GetPrefabData())
			m_sPrefab = gun.GetPrefabData().GetPrefabName();

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_RocketParams GetShell(notnull BaseMagazineComponent magazine)
	{
		RIS_RocketParams heaviest;
		for (int i = 0; i < BELT_ROUNDS; i++)
		{
			RIS_RocketParams shell = RIS_RocketParams.GetShell(magazine.GetAmmoType(i));
			if (shell && (!heaviest || shell.m_fMass > heaviest.m_fMass))
				heaviest = shell;
		}

		return heaviest;
	}

	//------------------------------------------------------------------------------------------------
	//! The barrels fire in turn, so the sight follows the middle between them
	protected bool FindBarrels(notnull IEntity vehicle, notnull IEntity gun, notnull BaseMuzzleComponent muzzle)
	{
		IEntityComponentSource source = muzzle.GetComponentSource(gun);
		if (!source)
			return false;

		BaseContainerList barrels = source.GetObjectArray("ProjectileSpawnPositions");
		if (!barrels || barrels.Count() == 0)
			return false;

		vector positionSum, directionSum;
		int count = barrels.Count();
		for (int i = 0; i < count; i++)
		{
			PointInfo barrel = PointInfo.Cast(BaseContainerTools.CreateInstanceFromContainer(barrels.Get(i)));
			if (!barrel)
				return false;

			vector place[4];
			barrel.Init(gun);
			barrel.GetWorldTransform(place);
			positionSum += vehicle.CoordToLocal(place[3]);
			directionSum += vehicle.VectorToLocal(place[2]);
		}

		m_vLocalPosition = positionSum / count;
		m_vLocalDirection = directionSum.Normalized();
		return true;
	}
}
