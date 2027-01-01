//! Two pilot helmets lie ready in the trunk of every AH-64D, because its helmet displays work only with one and hardly anybody begins with it. In the
//! seat the key for the inventory opens the trunk, too: the own helmet goes in there with the goggles on it, then one of these goes onto the head. Only
//! the server lays them in, and it never takes anything out. It counts those in the trunk and those the crew wears and adds what is missing: soon after
//! the helicopter has appeared, when a player takes a seat of the crew, and some time after one has left it. A server can switch it off
//! (RIS_ServerSettings).
class RIS_HelmetStore
{
	protected static const ResourceName HELMET = "{483A80042765275F}Prefabs/Characters/HeadGear/Helmet_SPH4_01/Helmet_SPH4_01.et";

	//! One for the pilot and one for the gunner
	protected static const int WANTED = 2;

	//! Milliseconds until a new helicopter gets them
	protected static const int FIRST_TIME = 2000;

	//! Milliseconds after new ones in which no more come. Otherwise somebody could carry out as many as they like.
	protected static const int PAUSE = 60000;

	protected IEntity m_Vehicle;
	protected int m_iNotBefore;

	//------------------------------------------------------------------------------------------------
	//! \return null for a helicopter that needs none, for a server that wants none, and in the game of a guest
	static RIS_HelmetStore Create(notnull IEntity vehicle)
	{
		if (!Replication.IsServer() || SCR_Global.IsEditMode(vehicle) || vehicle.GetWorld() != GetGame().GetWorld())
			return null;

		if (!RIS_Ah64Display.IsIn(vehicle) || !RIS_ServerSettings.Get().m_bHelmets)
			return null;

		return new RIS_HelmetStore(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	protected void RIS_HelmetStore(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		Ask(FIRST_TIME);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_HelmetStore()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Fill);
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody sits in the helicopter now
	void Enter(IEntity occupant)
	{
		if (GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(occupant) > 0)
			Ask(0);
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody has got out, perhaps with a helmet of these
	void Leave()
	{
		Ask(PAUSE);
	}

	//------------------------------------------------------------------------------------------------
	protected void Ask(int delay)
	{
		GetGame().GetCallqueue().Remove(Fill);
		GetGame().GetCallqueue().CallLater(Fill, delay);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while a saved game is still being read. What lay in the trunk comes back later than the helicopter.
	protected static bool IsLoading()
	{
		PersistenceSystem saved = PersistenceSystem.GetInstance();
		if (!saved || !saved.WasDataLoaded())
			return false;

		EPersistenceSystemState state = saved.GetState();
		return state == EPersistenceSystemState.INIT || state == EPersistenceSystemState.SETUP;
	}

	//------------------------------------------------------------------------------------------------
	protected void Fill()
	{
		if (!m_Vehicle)
			return;

		if (IsLoading())
		{
			Ask(FIRST_TIME);
			return;
		}

		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(m_Vehicle);
		if (damage && damage.GetState() == EDamageState.DESTROYED)
			return;

		InventoryStorageManagerComponent things = InventoryStorageManagerComponent.Cast(m_Vehicle.FindComponent(InventoryStorageManagerComponent));
		BaseInventoryStorageComponent trunk = BaseInventoryStorageComponent.Cast(m_Vehicle.FindComponent(UniversalInventoryStorageComponent));
		if (!things || !trunk)
			return;

		int missing = WANTED - CountIn(trunk) - CountWorn();
		if (missing <= 0)
			return;

		int now = System.GetTickCount();
		if (now < m_iNotBefore)
		{
			Ask(m_iNotBefore - now);
			return;
		}

		m_iNotBefore = now + PAUSE;
		for (int i = 0; i < missing; i++)
		{
			things.TrySpawnPrefabToStorage(HELMET, trunk, -1, EStoragePurpose.PURPOSE_DEPOSIT);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountIn(notnull BaseInventoryStorageComponent trunk)
	{
		int count;
		array<IEntity> things = {};
		trunk.GetAll(things, false);
		foreach (IEntity thing : things)
		{
			if (RIS_Ah64Display.IsHelmet(thing))
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected int CountWorn()
	{
		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return 0;

		int count;
		array<BaseCompartmentSlot> seats = {};
		manager.GetCompartments(seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (RIS_Ah64Display.HasHelmet(seat.GetOccupant()))
				count++;
		}

		return count;
	}
}
