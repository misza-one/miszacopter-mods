//! Shows the vehicles that the crew of a helicopter has marked on the paper maps of its side, with the time at which they
//! were seen. It runs on the server and knows only what the crews have told: where a vehicle goes that nobody sees any more
//! stays unknown. Nobody has told whether the real helicopter can do that for soldiers, so it is an addition. A crew can
//! switch it off for itself, and a server for everybody (RIS_Server.json in its profile).
class RIS_TeamMarks
{
	//! Seconds after which a mark is forgotten
	protected static const float KEEP_TIME = 600;

	//! Seconds since the last look within which the crew still counts as looking. The beam of the radar needs some.
	static const float LOOK_TIME = 14;

	//! Metres a vehicle has to move until its mark goes along, and seconds after which it gets a new time all the same
	protected static const float STEP = 20;
	protected static const float REFRESH_TIME = 30;

	//! Milliseconds between two looks at all of them, and how many there can be
	protected static const int INTERVAL = 1000;
	protected static const int MOST = 60;

	//! Pictures and colours of the marks as the game calls them, in the order of RIS_EMark. The colours are those on the
	//! screens.
	protected static const ref array<string> IMAGES = {string.Empty, "mark-question", "destroy", "dot"};
	protected static const ref array<string> COLORS = {string.Empty, "purple", "red", "blue"};

	protected static const string FILE = "$profile:RIS_Server.json";
	protected static const string FILE_SHARES = "shareMarksWithTeam";

	protected static ref RIS_TeamMarks s_Instance;

	protected BaseWorld m_World;
	protected ref array<ref RIS_TeamMark> m_aMarks = {};
	protected bool m_bIsAllowed = true;
	protected bool m_bRuns;

	//------------------------------------------------------------------------------------------------
	//! \return null where the game is not the server
	static RIS_TeamMarks GetInstance()
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld())
			return null;

		if (!s_Instance || s_Instance.m_World != GetGame().GetWorld())
		{
			s_Instance = new RIS_TeamMarks();
			s_Instance.m_World = GetGame().GetWorld();
			s_Instance.Load();
		}

		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_TeamMarks()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] image picture of a mark on the paper map
	static bool IsHostile(string image)
	{
		return image == IMAGES[RIS_EMark.HOSTILE];
	}

	//------------------------------------------------------------------------------------------------
	bool IsAllowed()
	{
		return m_bIsAllowed;
	}

	//------------------------------------------------------------------------------------------------
	//! What somebody of a crew has seen
	//! \param[in] age seconds since then
	//! \param[in] player who tells it
	void Tell(RplId helicopter, RplId vehicle, RIS_EMark mark, vector place, float age, int player)
	{
		int side;
		if (!m_bIsAllowed || mark == RIS_EMark.NONE || !FindSide(player, side))
			return;

		float seen = GetNow() - Math.Max(age, 0);
		RIS_TeamMark known = Find(vehicle, side);
		if (!known)
		{
			if (GetNow() - seen > KEEP_TIME)
				return;

			if (m_aMarks.Count() >= MOST)
				Remove(0);

			known = new RIS_TeamMark();
			known.m_Vehicle = vehicle;
			known.m_iSide = side;
			known.m_fSeen = seen - 1;
			m_aMarks.Insert(known);
		}

		known.m_Helicopter = helicopter;
		known.m_eMark = mark;
		if (seen > known.m_fSeen)
		{
			known.m_vPlace = place;
			known.m_fSeen = seen;
			known.m_sClock = GetClock(age);
		}

		Run();
	}

	//------------------------------------------------------------------------------------------------
	//! A crew has given a vehicle another mark, or none
	void Change(RplId helicopter, RplId vehicle, RIS_EMark mark)
	{
		for (int i = m_aMarks.Count() - 1; i >= 0; i--)
		{
			RIS_TeamMark known = m_aMarks[i];
			if (known.m_Vehicle != vehicle || known.m_Helicopter != helicopter)
				continue;

			if (mark == RIS_EMark.NONE)
			{
				Remove(i);
				continue;
			}

			if (known.m_eMark != mark)
				Hide(known);

			known.m_eMark = mark;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody of that crew has seen that it is destroyed
	void TellWreck(RplId helicopter, RplId vehicle)
	{
		IEntity entity = RIS_NetworkNumber.Find(vehicle);
		if (entity && RIS_Radar.IsDestroyed(entity))
			Change(helicopter, vehicle, RIS_EMark.NONE);
	}

	//------------------------------------------------------------------------------------------------
	//! Takes away what that crew has told
	//! \param[in] onlyOld true to leave what it sees now
	void Clear(RplId helicopter, bool onlyOld)
	{
		for (int i = m_aMarks.Count() - 1; i >= 0; i--)
		{
			if (m_aMarks[i].m_Helicopter == helicopter && !(onlyOld && GetNow() - m_aMarks[i].m_fSeen < LOOK_TIME))
				Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_TeamMark Find(RplId vehicle, int side)
	{
		foreach (RIS_TeamMark mark : m_aMarks)
		{
			if (mark.m_Vehicle == vehicle && mark.m_iSide == side)
				return mark;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] side its number, -1 for everybody
	//! \return false when it is not known who may see what this player marks. Then nobody does.
	protected bool FindSide(int player, out int side)
	{
		side = -1;
		FactionManager factions = GetGame().GetFactionManager();
		Faction own = SCR_FactionManager.SGetPlayerFaction(player);
		if (factions && own)
			side = factions.GetFactionIndex(own);

		return side >= 0 || RplSession.Mode() == RplMode.None;
	}

	//------------------------------------------------------------------------------------------------
	protected void Run()
	{
		if (m_bRuns)
			return;

		m_bRuns = true;
		GetGame().GetCallqueue().CallLater(Update, INTERVAL, true);
		Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		float now = GetNow();
		for (int i = m_aMarks.Count() - 1; i >= 0; i--)
		{
			RIS_TeamMark mark = m_aMarks[i];
			IEntity vehicle = RIS_NetworkNumber.Find(mark.m_Vehicle);
			bool isNewWreck = !mark.m_bIsWreck && vehicle && RIS_Radar.IsDestroyed(vehicle);
			if (now - mark.m_fSeen > KEEP_TIME || isNewWreck && now - mark.m_fSeen < LOOK_TIME)
			{
				Remove(i);
				continue;
			}

			// Nobody has seen how it was destroyed, so nobody hears of it here either
			if (isNewWreck)
				mark.m_bIsWreck = true;

			bool isMoved = vector.DistanceXZ(mark.m_vPlace, mark.m_vShown) > STEP;
			if (!mark.m_Shown || isMoved || mark.m_fSeen - mark.m_fShown > REFRESH_TIME)
				Show(mark);
		}

		if (!m_aMarks.IsEmpty())
			return;

		m_bRuns = false;
		GetGame().GetCallqueue().Remove(Update);
	}

	//------------------------------------------------------------------------------------------------
	//! The game cannot move such a mark, so there is a new one first and then the old one goes
	protected void Show(notnull RIS_TeamMark mark)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager || !manager.GetMarkerConfig())
			return;

		SCR_MapMarkerEntryPlaced look = SCR_MapMarkerEntryPlaced.Cast(manager.GetMarkerConfig().GetMarkerEntryConfigByType(SCR_EMapMarkerType.PLACED_CUSTOM));
		if (!look)
			return;

		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetWorldPos(mark.m_vPlace[0], mark.m_vPlace[2]);
		marker.SetIconEntry(FindImage(look, IMAGES[mark.m_eMark]));
		marker.SetColorEntry(FindColor(look, COLORS[mark.m_eMark]));
		marker.SetCustomText("Ka-52 " + mark.m_sClock);

		// Such a mark does not need its flags. They tell the map of the helicopter what it is about.
		marker.SetFlags(mark.m_Vehicle);
		if (mark.m_iSide >= 0)
			marker.AddMarkerFactionFlags(mark.m_iSide);

		manager.InsertStaticMarker(marker, false, true);
		Hide(mark);
		mark.m_Shown = marker;
		mark.m_vShown = mark.m_vPlace;
		mark.m_fShown = mark.m_fSeen;
	}

	//------------------------------------------------------------------------------------------------
	protected void Hide(notnull RIS_TeamMark mark)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (mark.m_Shown && manager)
			manager.RemoveStaticMarker(mark.m_Shown);

		mark.m_Shown = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Remove(int number)
	{
		Hide(m_aMarks[number]);
		m_aMarks.RemoveOrdered(number);
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of that picture in the game, the first one when it is not there
	protected static int FindImage(notnull SCR_MapMarkerEntryPlaced look, string image)
	{
		foreach (int i, SCR_MarkerIconEntry entry : look.GetIconEntries())
		{
			ResourceName images, edges;
			string name;
			entry.GetIconResource(images, edges, name);
			if (name == image)
				return i;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the same for a colour
	protected static int FindColor(notnull SCR_MapMarkerEntryPlaced look, string color)
	{
		foreach (int i, SCR_MarkerColorEntry entry : look.GetColorEntries())
		{
			if (entry.GetName() == color)
				return i;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetNow()
	{
		return m_World.GetWorldTime() * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] age seconds ago
	//! \return hours and minutes that the clocks in the game showed then. They can go faster than time does.
	protected string GetClock(float age)
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(m_World);
		if (!world || !world.GetTimeAndWeatherManager())
			return string.Empty;

		float hours = world.GetTimeAndWeatherManager().GetTimeOfTheDay();
		float day = world.GetTimeAndWeatherManager().GetDayDuration();
		if (day > 0)
			hours -= age * 24 / day;

		int minutes = Math.Floor(hours * 60);
		minutes = (minutes % 1440 + 1440) % 1440;
		int hour = minutes / 60;
		int rest = minutes % 60;
		return hour.ToString(2) + ":" + rest.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	//! Whoever runs the server finds the switch in the file
	protected void Load()
	{
		JsonLoadContext file = new JsonLoadContext();
		if (FileIO.FileExists(FILE) && file.LoadFromFile(FILE) && file.ReadValue(FILE_SHARES, m_bIsAllowed))
			return;

		JsonSaveContext fresh = new JsonSaveContext();
		fresh.WriteValue(FILE_SHARES, m_bIsAllowed);
		fresh.SaveToFile(FILE);
	}
}
