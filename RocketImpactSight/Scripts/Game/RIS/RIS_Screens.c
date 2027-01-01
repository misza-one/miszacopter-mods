//! The large screens in a cockpit. Every page of the helicopter can be called on each of them with the buttons in its frame,
//! also when another one shows it already, and those before a seat have keys that go through the pages. Nothing else changes
//! them, only a missile calls the defence page. What they show is up to each player. Which screens and pages there are, a class
//! of its own knows for each helicopter.
class RIS_Screens : Managed
{
	//! Keys, and the contexts they work in. Those for the pages belong to the screens of the seat from the left to the right.
	protected static const ref array<string> PAGE_ACTIONS = {"RIS_LeftPage", "RIS_MiddlePage", "RIS_RightPage"};

	protected static const int MIDDLE_KEY = 1;

	//! The same with this at the end go to the page before
	protected static const string BACK = "Back";
	protected static const string CHANNEL_ACTION = "RIS_CameraChannel";
	protected static const string WAY_ACTION = "RIS_CameraWay";
	protected static const string NEARER_ACTION = "RIS_ScreenZoomIn";
	protected static const string FARTHER_ACTION = "RIS_ScreenZoomOut";
	protected static const string PAGE_CONTEXT = "RIS_ScreenPageContext";
	protected static const string MIDDLE_CONTEXT = "RIS_MiddleScreenContext";
	protected static const string CAMERA_CONTEXT = "RIS_ScreenCameraContext";
	protected static const string ZOOM_CONTEXT = "RIS_ScreenZoomContext";

	//! Parts of the whole zoom in a second while its key is down
	protected static const float ZOOM_SPEED = 0.4;

	//! These work only while the player looks at the picture of the camera
	protected static const string MOVE_CONTEXT = "RIS_CameraMoveContext";
	protected static const string MOVE_LEFT_ACTION = "RIS_CameraLeft";
	protected static const string MOVE_RIGHT_ACTION = "RIS_CameraRight";
	protected static const string MOVE_UP_ACTION = "RIS_CameraUp";
	protected static const string MOVE_DOWN_ACTION = "RIS_CameraDown";

	//! With this begins what the player reads at a button that calls a page
	protected static const string HINT_BEGIN = "Page: ";

	//! Seconds for which the defence page stays after the last missile
	protected static const float ALARM_TIME = 3;

	//! Seconds between two looks how light it is
	protected static const float SHINE_INTERVAL = 1;

	//! Longest time in seconds between two frames that counts
	protected static const float LONGEST_FRAME = 0.1;

	//! Numbers of the pages on the screens, the same list for all helicopters of that kind, so that the next one begins with them
	protected ref array<int> m_aNumbers;

	protected ref array<ref RIS_Screen> m_aScreens = {};

	//! Those before the seat of the player, from the left to the right
	protected ref array<RIS_Screen> m_aSeat = {};

	//! All pages, and the picture of each
	protected ref array<ref RIS_ScreenPage> m_aPages = {};
	protected ref array<ref RIS_PagePicture> m_aPictures = {};

	//! Null in a helicopter without it
	protected ref RIS_CameraPage m_Camera;
	protected ref RIS_ScreenPage m_Map;
	protected ref RIS_ScreenState m_State = new RIS_ScreenState();
	protected ref RIS_ScreenView m_View = new RIS_ScreenView();
	protected ref RIS_Knob m_ZoomKnob = new RIS_Knob("RIS_CameraZoomKnob");
	protected ref RIS_Knob m_MapKnob = new RIS_Knob("RIS_MapZoomKnob");

	//! What that screen showed before a radar or a missile came, -1 while there is none. Until when that lasts, and until
	//! when another missile belongs to the same attack.
	protected int m_iBefore = -1;
	protected float m_fAlarm;
	protected float m_fAttack;

	protected float m_fNextShine;

	//------------------------------------------------------------------------------------------------
	//! \param[in] radar null in a helicopter without one
	//! \return null for a helicopter without these screens
	static RIS_Screens Create(notnull IEntity vehicle, RIS_Radar radar)
	{
		RIS_Screens screens;
		array<IEntity> parts = RIS_Ka52Screens.FindScreens(vehicle);
		if (radar && !parts.IsEmpty())
		{
			screens = new RIS_Ka52Screens();
			screens.Setup(vehicle, radar, parts);
			return screens;
		}

		parts = RIS_Ah64Screens.FindScreens(vehicle);
		if (parts.IsEmpty())
			return null;

		screens = new RIS_Ah64Screens();
		screens.Setup(vehicle, radar, parts);
		return screens;
	}

	//------------------------------------------------------------------------------------------------
	protected void Setup(notnull IEntity vehicle, RIS_Radar radar, notnull array<IEntity> parts)
	{
		m_State.m_Vehicle = vehicle;
		m_State.m_Radar = radar;
		m_State.m_Defence = new RIS_WcsDefence(vehicle);
		m_State.m_Gunner = RIS_GunnerCamera.Find(vehicle);
		CreatePages(vehicle, radar);
		foreach (RIS_ScreenPage page : m_aPages)
		{
			m_aPictures.Insert(new RIS_PagePicture(page));
		}

		foreach (int i, IEntity part : parts)
		{
			m_aScreens.Insert(CreateScreen(part));
			m_aScreens[i].SetPage(FindPage(m_aNumbers[i]));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_Screen CreateScreen(notnull IEntity part)
	{
		return new RIS_Screen(part, this);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to make all pages there are, and the list of those the screens begin with
	protected void CreatePages(notnull IEntity vehicle, RIS_Radar radar);

	//------------------------------------------------------------------------------------------------
	//! \return what speaks in this helicopter instead of the sound of WCS
	RIS_VoiceAlarm CreateVoice()
	{
		return new RIS_Ka52Voice();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the gunner has some of them, too
	bool IsForGunner()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where the buttons are in the frames of the screens
	RIS_ScreenFrame CreateFrame()
	{
		return new RIS_ScreenFrame();
	}

	//------------------------------------------------------------------------------------------------
	RIS_WcsDefence GetDefence()
	{
		return m_State.m_Defence;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the player can see the cockpit
	//! \param[in] eye where the player looks from
	//! \param[in] look direction in which the player looks
	//! \param[in] now world time in seconds
	//! \param[in] light brightness that suits the daylight, from 0 to 1
	//! \param[in] brightness knows what the player has chosen
	void Update(vector eye, vector look, float now, float light, notnull RIS_Brightness brightness)
	{
		foreach (RIS_Screen screen : m_aScreens)
		{
			if (!screen.IsFitted())
				return;
		}

		foreach (RIS_Screen screen : m_aScreens)
		{
			screen.Show();
		}

		m_State.m_vEye = eye;
		m_State.m_vLook = look;
		m_State.m_fPassed = Math.Clamp(now - m_State.m_fTime, 0, LONGEST_FRAME);
		m_State.m_fTime = now;
		UpdateLight(now, brightness.GetForScreen(light));
		FindSeat();
		m_State.m_Defence.Update(now);
		m_State.m_Flight.Update(m_State.m_Vehicle, false, now);
		UpdateClock();
		m_View.Update(m_aSeat, m_State);
		m_State.m_bAtScreens = m_View.IsWanted();
		m_State.m_Defence.HideDisplay(IsWarnedInView());
		UpdateKeys();
		UpdateAlarm(now);
		foreach (RIS_PagePicture picture : m_aPictures)
		{
			picture.Update(m_State, m_aScreens);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] selected what the player on this seat can fire, null when that is not known
	void SetWeapon(RIS_SightState selected);

	//------------------------------------------------------------------------------------------------
	protected void UpdateClock()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(m_State.m_Vehicle.GetWorld());
		if (!world || !world.GetTimeAndWeatherManager())
			return;

		int hours, minutes, seconds;
		world.GetTimeAndWeatherManager().GetHoursMinutesSeconds(hours, minutes, seconds);
		m_State.m_sClock = hours.ToString(2) + ":" + minutes.ToString(2) + ":" + seconds.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] light brightness the screens should have. Beyond 1 their colours end, and the rest is up to the material.
	protected void UpdateLight(float now, float light)
	{
		int knob = RIS_Brightness.GetScreenKnob();
		bool isTurned = knob != m_State.m_iKnob && m_State.m_iKnob >= 0;
		if (isTurned)
			m_State.m_fKnobTurned = now;

		m_State.m_iKnob = knob;
		m_State.m_fLight = Math.Min(light, 1);
		m_State.m_fDay = RIS_Daylight.Get(m_State.m_Vehicle.GetWorld());
		if (!isTurned && now < m_fNextShine && m_fNextShine < now + SHINE_INTERVAL * 2)
			return;

		m_fNextShine = now + SHINE_INTERVAL;
		RIS_PagePicture.SetLight(m_State.m_fDay, Math.Max(light, 1));
	}

	//------------------------------------------------------------------------------------------------
	//! Has to find the screens before the seat of the player
	protected void FindSeat();

	//------------------------------------------------------------------------------------------------
	//! \return the screen on which a radar or a missile calls the defence page
	protected RIS_Screen GetAlarmScreen();

	//------------------------------------------------------------------------------------------------
	//! \return what the player reads at a button that calls this page, empty when there is none
	string GetPageHint(int number)
	{
		return RIS_ScreenPage.GetPageHint(number);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the short name of a page on the keys of a Stream Deck, as on the display itself. Empty when there is none for it.
	string GetPageName(int number)
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! For the mod Vehicle Deck, which asks for it by its name: the pages the player can call from this seat, so that a new one stands
	//! on its keys without a change there
	//! \return for each page, in the order of the key, its number, its short name and what it is, "7 WPN Weapons", with | between them
	string GetPageList()
	{
		string list;
		foreach (int number : GetOrder())
		{
			string name = GetPageName(number);
			if (name.IsEmpty())
				continue;

			string hint = GetPageHint(number);
			hint.Replace(HINT_BEGIN, string.Empty);
			if (!list.IsEmpty())
				list += "|";

			list += string.Format("%1 %2 %3", number, name, hint);
		}

		return list;
	}

	//------------------------------------------------------------------------------------------------
	//! \return numbers of the pages the player can call from this seat, in the order in which a key goes through them
	protected array<int> GetOrder()
	{
		array<int> order = {};
		foreach (RIS_ScreenPage page : m_aPages)
		{
			order.Insert(page.GetNumber());
		}

		return order;
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the page this button calls on every page, -1 for one that belongs to the page
	int GetCalledPage(int button)
	{
		if (button < RIS_ScreenButtons.LOWER)
			return button;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] step 1 for the page after this one, -1 for the one before
	protected int GetNextPage(int number, int step)
	{
		return RIS_ScreenPage.GetNext(number, step);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] key number in PAGE_ACTIONS
	//! \return the screen of this seat whose pages the key goes through, null when there is none
	protected RIS_Screen GetKeyScreen(int key)
	{
		return m_aSeat[key];
	}

	//------------------------------------------------------------------------------------------------
	//! The screens stay as they are, but the eyes of the player go elsewhere until the next update
	void LeaveView()
	{
		m_View.Stop(true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the view that brings the eyes of the player before them
	RIS_ScreenView GetView()
	{
		return m_View;
	}

	//------------------------------------------------------------------------------------------------
	//! For the time in which the player cannot see them
	//! \param[in] keepsKey true when the key for the view of them still counts
	void Hide(bool keepsKey = false)
	{
		if (m_Camera)
			m_Camera.SetLookedAt(false);

		m_View.Stop(keepsKey);
		foreach (RIS_Screen screen : m_aScreens)
		{
			screen.Hide();
		}

		foreach (RIS_PagePicture picture : m_aPictures)
		{
			picture.Hide();
		}

		m_State.m_Defence.HideDisplay(false);
	}

	//------------------------------------------------------------------------------------------------
	//! For a player who has just left their seat
	void Leave()
	{
		Hide();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while one of them that the player sees tells of radars and missiles, so that WCS must not do that, too
	protected bool IsWarnedInView()
	{
		return IsAnyInView();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player sees at least one of them
	protected bool IsAnyInView()
	{
		foreach (RIS_Screen screen : m_aScreens)
		{
			if (screen.IsInView(m_State.m_vEye))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] corners those of the screens before the seat of the player with their frames, four of each, in the coordinates of
	//! the helicopter
	void AddSeatCorners(notnull array<vector> corners)
	{
		foreach (RIS_Screen screen : m_aSeat)
		{
			screen.AddCorners(corners);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the view of the screens (RIS_ScreenView) is on
	bool IsViewed()
	{
		return m_View.IsWanted();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks at one of them, or has chosen to do that
	bool AreLookedAt()
	{
		if (m_View.IsWanted())
			return true;

		foreach (RIS_Screen screen : m_aScreens)
		{
			if (screen.IsLookedAt())
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Shows a page on this screen. The others stay as they are.
	//! \param[in] number upper button that calls the page
	void Show(notnull RIS_Screen screen, int number)
	{
		RIS_ScreenPage page = FindPage(number);
		if (!page)
			return;

		screen.SetPage(page);
		foreach (int i, RIS_Screen other : m_aScreens)
		{
			if (other == screen)
				m_aNumbers[i] = number;
		}

		// What the player has chosen stays, whatever was there before a missile came
		if (screen == GetAlarmScreen())
			m_iBefore = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_ScreenPage FindPage(int number)
	{
		foreach (RIS_ScreenPage page : m_aPages)
		{
			if (page.GetNumber() == number)
				return page;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateKeys()
	{
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(PAGE_CONTEXT);

		// A key without a screen must not stand in the list of keys either
		if (GetKeyScreen(MIDDLE_KEY))
			input.ActivateContext(MIDDLE_CONTEXT);

		foreach (int i, string action : PAGE_ACTIONS)
		{
			int step;
			if (input.GetActionTriggered(action))
				step = 1;
			else if (input.GetActionTriggered(action + BACK))
				step = -1;
			else
				continue;

			RIS_Screen paged = GetKeyScreen(i);
			if (!paged)
				continue;

			Show(paged, GetNextPage(paged.GetPage().GetNumber(), step));
			Click();
		}

		if (m_Camera && m_ZoomKnob.Update())
			m_Camera.ZoomTo(m_ZoomKnob.GetPart());

		if (m_MapKnob.Update())
			m_Map.ZoomTo(m_MapKnob.GetPart());

		bool isLookedAt;
		foreach (RIS_Screen screen : m_aScreens)
		{
			isLookedAt = isLookedAt || m_Camera && screen.GetPage() == m_Camera && screen.IsLookedAt();
		}

		if (m_Camera)
			m_Camera.SetLookedAt(isLookedAt);

		if (m_Camera && IsShown(m_Camera))
		{
			input.ActivateContext(CAMERA_CONTEXT);
			if (input.GetActionTriggered(CHANNEL_ACTION) && m_Camera.ChangeChannel())
				Click();

			if (input.GetActionTriggered(WAY_ACTION))
			{
				m_Camera.ChangeWay();
				Click();
			}
		}

		if (isLookedAt)
			MoveCamera(input);

		RIS_ScreenPage zoomed = FindZoomed();
		if (!zoomed)
			return;

		input.ActivateContext(ZOOM_CONTEXT);
		float zoom = input.GetActionValue(NEARER_ACTION) - input.GetActionValue(FARTHER_ACTION);
		if (zoom != 0)
			zoomed.Zoom(zoom * ZOOM_SPEED * m_State.m_fPassed);
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveCamera(notnull InputManager input)
	{
		input.ActivateContext(MOVE_CONTEXT);
		float right = input.GetActionValue(MOVE_RIGHT_ACTION) - input.GetActionValue(MOVE_LEFT_ACTION);
		float up = input.GetActionValue(MOVE_UP_ACTION) - input.GetActionValue(MOVE_DOWN_ACTION);
		m_Camera.Move(right, up, m_State.m_fPassed);
	}

	//------------------------------------------------------------------------------------------------
	protected void Click()
	{
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the page the keys for the zoom belong to: that on the screen the player looks at, otherwise the camera or the
	//! map. Null when there is nothing to zoom.
	protected RIS_ScreenPage FindZoomed()
	{
		foreach (RIS_Screen screen : m_aScreens)
		{
			if (screen.IsLookedAt() && screen.GetPage().HasZoom())
				return screen.GetPage();
		}

		if (m_Camera && IsShown(m_Camera))
			return m_Camera;

		if (IsShown(m_Map))
			return m_Map;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! While a radar has the helicopter or missiles are in the air, one screen shows what is known of them. Whoever
	//! chooses another page there keeps it until the next missile comes.
	protected void UpdateAlarm(float now)
	{
		RIS_Screen screen = GetAlarmScreen();
		if (!screen)
			return;

		RIS_ScreenPage defence = FindPage(RIS_ScreenPage.DEFENCE);
		bool isAttacked = m_State.m_Defence.IsAttacked();
		if (isAttacked || m_State.m_Defence.IsTracked())
		{
			// One of the three before the player is enough
			if (!IsShown(defence) && (now > m_fAlarm || isAttacked && now > m_fAttack))
			{
				m_iBefore = screen.GetPage().GetNumber();
				screen.SetPage(defence);
			}

			m_fAlarm = now + ALARM_TIME;
			if (isAttacked)
				m_fAttack = m_fAlarm;

			return;
		}

		if (m_iBefore < 0 || now < m_fAlarm)
			return;

		if (screen.GetPage() == defence)
			screen.SetPage(FindPage(m_iBefore));

		m_iBefore = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when one of the screens before the player shows that page
	protected bool IsShown(RIS_ScreenPage page)
	{
		foreach (RIS_Screen screen : m_aSeat)
		{
			if (screen.GetPage() == page)
				return true;
		}

		return false;
	}
}
