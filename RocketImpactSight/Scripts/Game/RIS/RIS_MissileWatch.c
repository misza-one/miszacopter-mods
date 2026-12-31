//! Finds the missiles of WCS in the air by itself. The warner of WCS says from where a missile was fired only where the
//! mission has chosen that, and in a helicopter that fires flares by itself it misses those from the shoulder of a
//! soldier: no alarm at all. This tells the warner of them, and knows the directions for the screens.
//! It follows the same rules: what the helicopter can detect, and on a server only what its admin allows. In a game
//! without a server nobody else decides, so there every direction is shown.
//! It belongs to the helicopter and not to its screens, which stand still behind the camera of the gunner.
class RIS_MissileWatch : Managed
{
	protected static const string WARNER = "WCS_Armament_MWSComponent";
	protected static const string AUTOMATIC = "WCS_Armament_CMDSComponent";
	protected static const string SOUNDED = "m_fLastSoundTime";
	protected static const string TELL = "ReceiveMissileLaunch_C";
	protected static const string INFO = "WCS_Armament_MWSInfoComponent";
	protected static const string FLIGHT = "WCS_Armament_FlightComputerComponent";
	protected static const string RANGE = "m_fDetectionRange";
	protected static const string SIZES = "m_eThreatSizeDetection";
	protected static const string MODES = "EWCS_Armament_MWSWarningMode";
	protected static const string MODE = "m_eWarningMode";
	protected static const string COMING_ONLY = "INCOMING_ONLY";

	//! Milliseconds between two updates
	protected static const int STEP = 100;

	//! Seconds between two looks for new ones. Each goes through some thousand entities, so it only looks while something
	//! tells of a launch.
	protected static const float INTERVAL = 0.25;

	//! Seconds for which the alarm sounds, and those after its beginning in which it was for the missile just found
	protected static const float SOUND_TIME = 5;
	protected static const float SAME_TIME = 2;

	//! Seconds for which a missile may have been fired after the last flare has gone out
	protected static const float FLARE_TIME = 1;

	//! A missile that is nearer than that when it is seen first, in metres, and flies away is one of the own helicopter.
	//! Only the server knows for sure who has fired it.
	protected static const float OWN = 400;

	//! Metres after which one counts as flying where the game does not know that it was fired
	protected static const float MOVED = 5;

	protected IEntity m_Vehicle;
	protected SCR_HelicopterControllerComponent m_Crew;
	protected GenericComponent m_Warner;
	protected ref RIS_Flares m_Flares;
	protected int m_iFlares = -1;
	protected float m_fFlared = -FLARE_TIME;
	protected typename m_Info;
	protected typename m_Flight;
	protected float m_fRange;
	protected int m_iSizes;
	protected float m_fNextLook;
	protected ref array<ref RIS_Missile> m_aMissiles = {};

	//! When one of them was in the air the last time
	protected float m_fSeen = -1;

	//! Every missile that was looked at already, also those that are not told
	protected ref array<IEntity> m_aKnown = {};
	protected ref array<IEntity> m_aFound = {};

	//! Those that may still lie somewhere, and where they were seen first
	protected ref array<IEntity> m_aWaiting = {};
	protected ref array<vector> m_aPlaces = {};

	//------------------------------------------------------------------------------------------------
	//! \return null where the warner of WCS is missing or misses nothing
	static RIS_MissileWatch Create(notnull IEntity vehicle)
	{
		typename type = WARNER.ToType();
		typename automatic = AUTOMATIC.ToType();
		if (!type || !automatic || !INFO.ToType() || !FLIGHT.ToType() || !vehicle.FindComponent(automatic))
			return null;

		GenericComponent warner = GenericComponent.Cast(vehicle.FindComponent(type));
		if (!warner)
			return null;

		return new RIS_MissileWatch(vehicle, warner);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_MissileWatch(notnull IEntity vehicle, notnull GenericComponent warner)
	{
		m_Vehicle = vehicle;
		m_Warner = warner;
		m_Crew = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
		m_Flares = new RIS_Flares(vehicle);
		m_Info = INFO.ToType();
		m_Flight = FLIGHT.ToType();
		typename type = warner.Type();
		int field = RIS_WcsLink.FindField(type, RANGE);
		if (field >= 0)
			type.GetVariableValue(warner, field, m_fRange);

		field = RIS_WcsLink.FindField(type, SIZES);
		if (field >= 0)
			type.GetVariableValue(warner, field, m_iSizes);

		GetGame().GetCallqueue().CallLater(Update, STEP, true);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_MissileWatch()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);
	}

	//------------------------------------------------------------------------------------------------
	//! \return when the alarm has begun the last time, in seconds, zero or less before the first one
	static float GetSounded(notnull GenericComponent warner)
	{
		// It begins with a time before the world began
		float sounded;
		int field = RIS_WcsLink.FindField(warner.Type(), SOUNDED);
		if (field < 0 || !warner.Type().GetVariableValue(warner, field, sounded))
			return 0;

		return sounded * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for so many seconds after the alarm has begun
	static bool IsSounding(notnull GenericComponent warner, float now, float seconds = SOUND_TIME)
	{
		float sounded = GetSounded(warner);
		return sounded > 0 && now - sounded < seconds;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the alarm for missiles that others have told of, null while none of them comes
	protected RIS_ThreatAlarm GetThreats()
	{
		if (!m_Crew || !m_Crew.RIS_GetThreatAlarm() || !m_Crew.RIS_GetThreatAlarm().IsOn())
			return null;

		return m_Crew.RIS_GetThreatAlarm();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLocalPlayerInside()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		return player && player != m_Vehicle && player.GetRootParent() == m_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the mission has chosen for the warner of WCS, as WCS calls it
	protected string GetMode()
	{
		int mode;
		typename modes = MODES.ToType();
		int field = RIS_WcsLink.FindField(m_Warner.Type(), MODE);
		if (!modes || field < 0 || !m_Warner.Type().GetVariableValue(m_Warner, field, mode))
			return string.Empty;

		return typename.EnumToString(modes, mode);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] isLaunch,isComing what may be told: every launch, and whether a missile comes here
	//! \return false when nothing may be told
	protected bool GetRules(out bool isLaunch, out bool isComing)
	{
		isLaunch = true;
		isComing = true;
		if (RplSession.Mode() == RplMode.None)
			return true;

		string mode = GetMode();
		isLaunch = mode != COMING_ONLY;
		isComing = mode != "LAUNCH_ONLY";
		return mode == "LAUNCH_ONLY" || mode == COMING_ONLY || mode == "LAUNCH_AND_INCOMING";
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		if (!m_Vehicle || !m_Warner)
			return;

		if (!IsLocalPlayerInside())
		{
			m_aMissiles.Clear();
			m_iFlares = -1;
			return;
		}

		float now = m_Vehicle.GetWorld().GetWorldTime() * 0.001;
		int flares = m_Flares.Count();
		if (flares >= 0 && flares < m_iFlares)
			m_fFlared = now;

		m_iFlares = flares;
		bool isWarned = now - m_fFlared < FLARE_TIME || IsSounding(m_Warner, now);
		if (!isWarned && m_aMissiles.IsEmpty())
			return;

		if (isWarned && (now >= m_fNextLook || m_fNextLook > now + INTERVAL * 2))
		{
			m_fNextLook = now + INTERVAL;
			Look(now);
		}

		for (int i = m_aMissiles.Count() - 1; i >= 0; i--)
		{
			if (!m_aMissiles[i].Update(m_Vehicle, now))
				m_aMissiles.Remove(i);
		}

		if (!m_aMissiles.IsEmpty())
			m_fSeen = now;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the missile that the alarm sounds for was found, and the crew may know whether it comes here
	bool IsSure()
	{
		bool isLaunch, isComing;
		return GetRules(isLaunch, isComing) && isComing && m_fSeen >= GetSounded(m_Warner);
	}

	//------------------------------------------------------------------------------------------------
	//! Tells the warner of a missile, like the server does with those it does not miss. The warner decides what comes of it:
	//! the alarm at once, or where the mission wants that only when the missile comes here.
	protected void Tell(notnull IEntity entity, vector start)
	{
		RplId id = RplId.Invalid();
		RplComponent replication = RplComponent.Cast(entity.FindComponent(RplComponent));
		if (replication)
			id = replication.Id();

		// Not in the call itself: a call by name inside another one loses the instance
		int size = GetSize(entity);
		GetGame().GetScriptModule().Call(m_Warner, TELL, false, null, start, size, id);
	}

	//------------------------------------------------------------------------------------------------
	//! Adds what it knows to the lists, one entry for each direction. Where a server tells of launches only, nobody knows
	//! which of them comes here, so each one counts as coming. A battery tells of its missile itself, and only the helicopter
	//! it flies to: like its radar the crew hears that with the own receiver, so no rule of the server for missiles is asked.
	//! \param[inout] sectors,incoming see RIS_WcsDefence
	void AddDirections(float now, notnull array<int> sectors, notnull array<bool> incoming)
	{
		if (!m_Vehicle)
			return;

		bool isLaunch, isComing;
		if (!m_aMissiles.IsEmpty() && GetRules(isLaunch, isComing))
		{
			foreach (RIS_Missile missile : m_aMissiles)
			{
				bool comes = Comes(missile, now, isLaunch, isComing);
				if (comes || isLaunch)
					AddDirection(missile.m_vStart, comes, sectors, incoming);
			}
		}

		RIS_ThreatAlarm threats = GetThreats();
		if (!threats)
			return;

		foreach (int i, vector place : threats.GetPlaces())
		{
			if (threats.IsMissile(i))
				AddDirection(place, true, sectors, incoming);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] isLaunch,isComing see GetRules
	protected bool Comes(notnull RIS_Missile missile, float now, bool isLaunch, bool isComing)
	{
		return !isComing || missile.IsComing(now) || isLaunch && !missile.IsJudged();
	}

	//------------------------------------------------------------------------------------------------
	//! Adds the places from which those missiles were fired that AddDirections calls coming
	void AddPlaces(float now, notnull array<vector> places)
	{
		bool isLaunch, isComing;
		if (!m_aMissiles.IsEmpty() && GetRules(isLaunch, isComing))
		{
			foreach (RIS_Missile missile : m_aMissiles)
			{
				if (Comes(missile, now, isLaunch, isComing))
					places.Insert(missile.m_vStart);
			}
		}

		RIS_ThreatAlarm threats = GetThreats();
		if (!threats)
			return;

		foreach (int i, vector place : threats.GetPlaces())
		{
			if (threats.IsMissile(i))
				places.Insert(place);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Adds what may be told to the lists, one entry for each missile, by the same rules as AddDirections
	//! \param[inout] sectors,names from where it comes, and what the game calls it: a file or the name of a radar
	void AddNames(float now, notnull array<int> sectors, notnull array<string> names)
	{
		if (!m_Vehicle)
			return;

		bool isLaunch, isComing;
		bool isAllowed = GetRules(isLaunch, isComing);
		foreach (RIS_Missile missile : m_aMissiles)
		{
			if (!isAllowed || !isLaunch && !missile.IsComing(now))
				continue;

			string name;
			if (missile.m_Entity && missile.m_Entity.GetPrefabData())
				name = missile.m_Entity.GetPrefabData().GetPrefabName();

			sectors.Insert(GetSector(m_Vehicle, missile.m_vStart));
			names.Insert(name);
		}

		RIS_ThreatAlarm threats = GetThreats();
		if (!threats)
			return;

		foreach (int i, vector place : threats.GetPlaces())
		{
			if (!threats.IsMissile(i))
				continue;

			sectors.Insert(GetSector(m_Vehicle, place));
			names.Insert(threats.GetName(i));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees clockwise from the nose to that place, more than -360 and less than 360
	static float GetBearing(notnull IEntity vehicle, vector place)
	{
		vector nose = vehicle.GetWorldTransformAxis(2);
		vector way = place - vehicle.GetOrigin();
		return (Math.Atan2(way[0], way[2]) - Math.Atan2(nose[0], nose[2])) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! \return 0 when that place is ahead, then clockwise in steps of 45 degrees
	static int GetSector(notnull IEntity vehicle, vector place)
	{
		int sector = Math.Round(GetBearing(vehicle, place) / 45);
		return (sector + 16) % 8;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddDirection(vector place, bool comes, notnull array<int> sectors, notnull array<bool> incoming)
	{
		int sector = GetSector(m_Vehicle, place);
		int known = sectors.Find(sector);
		if (known < 0)
		{
			sectors.Insert(sector);
			incoming.Insert(comes);
		}
		else if (comes)
		{
			incoming[known] = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Look(float now)
	{
		for (int i = m_aKnown.Count() - 1; i >= 0; i--)
		{
			if (!m_aKnown[i] || m_aKnown[i].IsDeleted())
				m_aKnown.Remove(i);
		}

		for (int k = m_aWaiting.Count() - 1; k >= 0; k--)
		{
			if (m_aWaiting[k] && !m_aWaiting[k].IsDeleted())
				continue;

			m_aWaiting.Remove(k);
			m_aPlaces.Remove(k);
		}

		m_aFound.Clear();
		m_Vehicle.GetWorld().QueryEntitiesBySphere(m_Vehicle.GetOrigin(), m_fRange, AddMissile, null, EQueryEntitiesFlags.DYNAMIC);
		foreach (IEntity entity : m_aFound)
		{
			vector start;
			if (!IsFlying(entity, start))
				continue;

			m_aKnown.Insert(entity);
			if (IsOwn(entity) || !(GetSize(entity) & m_iSizes))
				continue;

			m_aMissiles.Insert(new RIS_Missile(entity, start, m_Vehicle, now));
			if (!IsSounding(m_Warner, now, SAME_TIME) && !GetThreats())
				Tell(entity, start);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddMissile(IEntity entity)
	{
		if (Projectile.Cast(entity) && entity.FindComponent(m_Info) && !m_aKnown.Contains(entity))
			m_aFound.Insert(entity);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Missiles also hang under helicopters and lie in launchers. Only the server knows which ones were fired, a guest has
	//! to see them move.
	//! \param[out] start where it was seen first
	protected bool IsFlying(notnull IEntity entity, out vector start)
	{
		if (entity.GetParent())
			return false;

		start = entity.GetOrigin();
		bool isLaunched;
		GenericComponent flight = GenericComponent.Cast(entity.FindComponent(m_Flight));
		if (flight && GetGame().GetScriptModule().Call(flight, "HasLaunched", false, isLaunched) && isLaunched)
			return true;

		int known = m_aWaiting.Find(entity);
		if (known < 0)
		{
			m_aWaiting.Insert(entity);
			m_aPlaces.Insert(start);
			return false;
		}

		float moved = vector.Distance(start, m_aPlaces[known]);
		start = m_aPlaces[known];
		return moved > MOVED;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsOwn(notnull IEntity entity)
	{
		RplId launcher;
		GenericComponent flight = GenericComponent.Cast(entity.FindComponent(m_Flight));
		RplComponent own = RplComponent.Cast(m_Vehicle.FindComponent(RplComponent));
		if (own && GetGame().GetScriptModule().Call(flight, "GetLauncherVehicleRplId", false, launcher) && launcher.IsValid())
			return launcher == own.Id();

		vector way = entity.GetOrigin() - m_Vehicle.GetOrigin();
		return way.Length() < OWN && vector.Dot(entity.GetWorldTransformAxis(2), way) > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the bit of m_iSizes that belongs to it
	protected int GetSize(notnull IEntity entity)
	{
		int size;
		GenericComponent info = GenericComponent.Cast(entity.FindComponent(m_Info));
		if (info)
			GetGame().GetScriptModule().Call(info, "GetThreatSize", false, size);

		return size;
	}
}
