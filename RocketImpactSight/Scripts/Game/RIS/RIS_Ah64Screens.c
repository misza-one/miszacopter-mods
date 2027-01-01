//! The displays of the AH-64D. The pilot has two: the weapons (WPN) on the left, the map (TSD) on the right. While a radar has the
//! helicopter or a missile is in the air, the left one shows the warnings (ASE) and goes back afterwards, unless they stand on
//! the other one already. In the real one the map comes by itself then, this is the choice of the user. The gunner has three: the
//! radar (FCR) on the left, the picture of the sight (TADS) between the hands, the map on the right. Nothing changes by itself
//! there, and the warnings of WCS stay until the gunner has called ours. Every page can be called on each of them, and nobody sees
//! those of the other seat, so only the own ones are drawn.
class RIS_Ah64Screens : RIS_Screens
{
	//! Metres and degrees from which the pilot looks at both, over the hand on the stick
	protected static const float VIEW_DISTANCE = 0.62;
	protected static const float VIEW_ABOVE = 28;

	//! The same for the gunner. From lower the own arms, whose hands lie on the grips of the middle one, would hide a corner of the others.
	protected static const float GUNNER_DISTANCE = 0.64;
	protected static const float GUNNER_ABOVE = 26;

	//! Parts of the model names. Other mods put prefabs of their own there, but with the same models.
	protected static const string PILOT_LEFT_PART = "AH64D_Display_Ammo.";
	protected static const string PILOT_RIGHT_PART = "AH64D_Display_Pilot_Right.";

	//! Numbers of the screens, those of the pilot first
	static const int LEFT = 0;
	static const int RIGHT = 1;
	static const int GUNNER_LEFT = 2;
	static const int SIGHT = 3;
	static const int GUNNER_RIGHT = 4;

	//! Metres ahead of the origin of the helicopter between the two seats
	protected static const float BETWEEN_SEATS = 2.1;

	//! Seconds between two looks for the parts of the gunner's cockpit while they are missing
	protected static const float LOOK_STEP = 1;

	//! Numbers of the pages on the screens, for the next helicopter
	static ref array<int> s_aNumbers;

	//! True while the player sits on the gunner's seat, and whether they have been on one of them since they came in
	protected bool m_bIsGunner;
	protected bool m_bHasSeat;
	protected float m_fNextLook;

	//! The helmet display of WCS, which would lie on what the gunner wants to read
	protected ref RIS_Ah64Cross m_Helmet;

	//! The point the crew flies to: the key for it, and its mark on the paper map
	protected ref RIS_PointChooser m_Point;
	protected ref RIS_PointMarker m_PointMarker;

	//------------------------------------------------------------------------------------------------
	//! \return the parts of the cockpit, those of the pilot alone when one of the gunner is missing, none for another helicopter
	static array<IEntity> FindScreens(notnull IEntity vehicle)
	{
		array<IEntity> parts = RIS_Screen.FindParts(vehicle, {PILOT_LEFT_PART, PILOT_RIGHT_PART});
		if (parts.Count() < 2)
		{
			parts.Clear();
			return parts;
		}

		array<IEntity> others = FindGunnerScreens(vehicle);
		if (others.Count() == 3)
			parts.InsertAll(others);

		return parts;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<IEntity> FindGunnerScreens(notnull IEntity vehicle)
	{
		return RIS_Screen.FindParts(vehicle, {RIS_Ah64Screen.GUNNER_LEFT_PART, RIS_Ah64Screen.SIGHT_PART, RIS_Ah64Screen.GUNNER_RIGHT_PART});
	}

	//------------------------------------------------------------------------------------------------
	override protected RIS_Screen CreateScreen(notnull IEntity part)
	{
		return new RIS_Ah64Screen(part, this);
	}

	//------------------------------------------------------------------------------------------------
	override protected void CreatePages(notnull IEntity vehicle, RIS_Radar radar)
	{
		m_Helmet = new RIS_Ah64Cross(vehicle);
		m_Point = new RIS_PointChooser(vehicle);
		m_PointMarker = new RIS_PointMarker(vehicle);
		m_Map = new RIS_TsdPage(radar);
		m_aPages = {m_Map, new RIS_AsePage(), new RIS_WpnPage(vehicle), new RIS_FcrPage(vehicle, radar), new RIS_FltPage()};
		if (FindGunnerScreens(vehicle).Count() == 3)
			CreateSight();

		if (!s_aNumbers)
		{
			s_aNumbers = {RIS_ScreenPage.WEAPONS, RIS_ScreenPage.NAVIGATION, RIS_ScreenPage.RADAR, RIS_ScreenPage.CAMERA, RIS_ScreenPage.NAVIGATION};

			// For the picture of the sight the game draws the world a second time. A console shows it only to who calls it.
			if (RIS_Settings.IsConsole())
				s_aNumbers[SIGHT] = RIS_ScreenPage.WEAPONS;
		}

		m_aNumbers = s_aNumbers;
	}

	//------------------------------------------------------------------------------------------------
	protected void CreateSight()
	{
		m_Camera = new RIS_TadsPage(m_State.m_Vehicle);
		m_aPages.Insert(m_Camera);
		if (m_State.m_Radar)
			m_State.m_Radar.SetPage(m_Camera);
	}

	//------------------------------------------------------------------------------------------------
	//! For a guest of a server the parts of a helicopter come one after the other. So those of the gunner can still be missing when
	//! somebody sits down in it, and join the others here.
	protected void AddGunnerScreens()
	{
		array<IEntity> parts = FindGunnerScreens(m_State.m_Vehicle);
		if (parts.Count() < 3)
			return;

		foreach (IEntity part : parts)
		{
			m_aScreens.Insert(CreateScreen(part));
		}

		// A picture knows only the screens there were when it was made, and a page only the picture it was put into first
		m_aPictures.Clear();
		CreatePages(m_State.m_Vehicle, m_State.m_Radar);
		foreach (RIS_ScreenPage page : m_aPages)
		{
			m_aPictures.Insert(new RIS_PagePicture(page));
		}

		foreach (int i, RIS_Screen screen : m_aScreens)
		{
			screen.SetPage(FindPage(m_aNumbers[i]));
		}

		m_bHasSeat = false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasGunnerScreens()
	{
		return m_aScreens.Count() > GUNNER_RIGHT;
	}

	//------------------------------------------------------------------------------------------------
	override RIS_ScreenFrame CreateFrame()
	{
		return new RIS_Ah64Frame();
	}

	//------------------------------------------------------------------------------------------------
	override RIS_VoiceAlarm CreateVoice()
	{
		return new RIS_Ah64Voice();
	}

	//------------------------------------------------------------------------------------------------
	override bool IsForGunner()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override string GetPageHint(int number)
	{
		switch (number)
		{
			case RIS_ScreenPage.NAVIGATION: return "Page: Map";
			case RIS_ScreenPage.DEFENCE: return "Page: Warnings";
			case RIS_ScreenPage.WEAPONS: return "Page: Weapons";
			case RIS_ScreenPage.RADAR: return "Page: Radar";
			case RIS_ScreenPage.CAMERA: return "Page: Camera";
			case RIS_ScreenPage.FLIGHT: return "Page: Flight";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override string GetPageName(int number)
	{
		switch (number)
		{
			case RIS_ScreenPage.NAVIGATION: return "TSD";
			case RIS_ScreenPage.DEFENCE: return "ASE";
			case RIS_ScreenPage.WEAPONS: return "WPN";
			case RIS_ScreenPage.RADAR: return "FCR";
			case RIS_ScreenPage.FLIGHT: return "FLT";
		}

		if (number != RIS_ScreenPage.CAMERA)
			return string.Empty;

		if (m_bIsGunner)
			return "TADS";

		return "VIDEO";
	}

	//------------------------------------------------------------------------------------------------
	override void SetWeapon(RIS_SightState selected)
	{
		m_State.m_Selected = selected;
	}

	//------------------------------------------------------------------------------------------------
	//! The gunner needs the radar where it is, so there nothing changes by itself
	override protected RIS_Screen GetAlarmScreen()
	{
		if (m_bIsGunner)
			return null;

		return m_aScreens[LEFT];
	}

	//------------------------------------------------------------------------------------------------
	//! Our warnings do not come by themselves for the gunner either. So those of WCS stay until ours stand on a screen in view: never
	//! two of them at the same time, but always one.
	override protected bool IsWarnedInView()
	{
		if (!m_bIsGunner)
			return super.IsWarnedInView();

		foreach (RIS_Screen screen : m_aSeat)
		{
			if (screen.GetPage().GetNumber() == RIS_ScreenPage.DEFENCE && screen.IsInView(m_State.m_vEye))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override int GetCalledPage(int button)
	{
		if (button == RIS_Ah64Frame.MAP)
			return RIS_ScreenPage.NAVIGATION;

		if (button == RIS_Ah64Frame.FIRE_RADAR || button == RIS_TedacFrame.SIGHT_RADAR)
			return RIS_ScreenPage.RADAR;

		if (button == RIS_Ah64Frame.WEAPONS)
			return RIS_ScreenPage.WEAPONS;

		if (button == RIS_TedacFrame.SIGHT || button == RIS_Ah64Frame.VIDEO)
			return RIS_ScreenPage.CAMERA;

		if (button == RIS_Ah64Frame.AIRCRAFT)
			return RIS_ScreenPage.FLIGHT;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	override protected array<int> GetOrder()
	{
		if (m_bIsGunner)
			return {RIS_ScreenPage.WEAPONS, RIS_ScreenPage.DEFENCE, RIS_ScreenPage.RADAR, RIS_ScreenPage.CAMERA, RIS_ScreenPage.NAVIGATION, RIS_ScreenPage.FLIGHT};

		// The camera comes last, so that nobody goes through it on the way: with it the game draws the world a second time
		array<int> order = {RIS_ScreenPage.WEAPONS, RIS_ScreenPage.DEFENCE, RIS_ScreenPage.RADAR, RIS_ScreenPage.NAVIGATION, RIS_ScreenPage.FLIGHT};
		if (m_Camera)
			order.Insert(RIS_ScreenPage.CAMERA);

		return order;
	}

	//------------------------------------------------------------------------------------------------
	override protected int GetNextPage(int number, int step)
	{
		array<int> order = GetOrder();
		int count = order.Count();
		return order[(order.Find(number) + step + count) % count];
	}

	//------------------------------------------------------------------------------------------------
	override protected RIS_Screen GetKeyScreen(int key)
	{
		if (m_bIsGunner && m_aSeat.IsEmpty())
			return null;

		if (m_bIsGunner)
			return m_aSeat[key];

		if (key == 0)
			return m_aScreens[LEFT];

		if (key == 2)
			return m_aScreens[RIGHT];

		return null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void FindSeat()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		bool isGunner = player && m_State.m_Vehicle.CoordToLocal(player.GetOrigin())[2] > BETWEEN_SEATS;
		if (isGunner && !HasGunnerScreens() && (m_State.m_fTime >= m_fNextLook || m_fNextLook > m_State.m_fTime + LOOK_STEP * 2))
		{
			m_fNextLook = m_State.m_fTime + LOOK_STEP;
			AddGunnerScreens();
		}

		if (isGunner != m_bIsGunner || !m_bHasSeat)
			TakeSeat(isGunner);
	}

	//------------------------------------------------------------------------------------------------
	override void Update(vector eye, vector look, float now, float light, notnull RIS_Brightness brightness)
	{
		super.Update(eye, look, now, light, brightness);
		m_Point.Update(eye, look, now);
		m_PointMarker.Update(now);

		// The pilot has a helmet display of our own, that does the same by itself
		if (m_bIsGunner && m_View.IsWanted())
			m_Helmet.Hide(true);
		else
			m_Helmet.Show();
	}

	//------------------------------------------------------------------------------------------------
	override void Hide(bool keepsKey = false)
	{
		super.Hide(keepsKey);
		m_Helmet.Show();
		m_Point.Rest();

		// The paper map hides the screens, and there the player has to see the point they have just put
		m_PointMarker.Update(GetGame().GetWorld().GetWorldTime() * 0.001);
	}

	//------------------------------------------------------------------------------------------------
	override void Leave()
	{
		super.Leave();
		m_PointMarker.Remove();
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeSeat(bool isGunner)
	{
		m_bHasSeat = true;
		m_bIsGunner = isGunner;
		foreach (int i, RIS_Screen screen : m_aScreens)
		{
			RIS_Ah64Screen.Cast(screen).SetOwn(isGunner == (i >= GUNNER_LEFT));
		}

		m_State.m_bIsGunner = isGunner;
		RIS_TsdPage.Cast(m_Map).SetGunner(isGunner);
		if (m_Camera)
			RIS_TadsPage.Cast(m_Camera).SetGunner(isGunner);

		if (!isGunner)
		{
			m_aSeat = {m_aScreens[LEFT], m_aScreens[RIGHT]};
			m_View.SetPlace(VIEW_DISTANCE, VIEW_ABOVE);
			return;
		}

		m_aSeat = {};
		m_View.SetPlace(GUNNER_DISTANCE, GUNNER_ABOVE);
		if (HasGunnerScreens())
			m_aSeat = {m_aScreens[GUNNER_LEFT], m_aScreens[SIGHT], m_aScreens[GUNNER_RIGHT]};
	}
}
