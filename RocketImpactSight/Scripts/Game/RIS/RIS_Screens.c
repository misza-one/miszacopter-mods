//! The large screens of the Ka-52. In the game the two in the middle show a still picture, and the outer ones, in front of
//! the pilot and of the gunner, are dark. Every page can be called on each of them with the buttons in its frame, also when
//! another one shows it already, and each of the three before a seat has a key that goes through the pages. Nothing else
//! changes them, only a missile calls the defence page on the left one in the middle, on the side of the pilot. What they
//! show is up to each player.
class RIS_Screens : Managed
{
	//! Parts of the model names of the screens, the left ones first
	static const ref array<string> OUTER_PARTS = {"KA52/VehParts/MFD/MFD_Left.", "KA52/VehParts/MFD/MFD_Right."};
	protected static const ref array<string> MIDDLE_PARTS = {"KA52/VehParts/MFD/MFD_Left_Middle.", "KA52/VehParts/MFD/MFD_Right_Middle."};

	//! In the middle, and the outer ones
	protected static const int LEFT = 0;
	protected static const int RIGHT = 1;
	protected static const int OUTER_LEFT = 2;
	protected static const int OUTER_RIGHT = 3;

	//! Keys, and the contexts they work in. Those for the pages belong to the screens of the seat from the left to the right.
	protected static const ref array<string> PAGE_ACTIONS = {"RIS_LeftPage", "RIS_MiddlePage", "RIS_RightPage"};

	//! The same with this at the end go to the page before
	protected static const string BACK = "Back";
	protected static const string CHANNEL_ACTION = "RIS_CameraChannel";
	protected static const string WAY_ACTION = "RIS_CameraWay";
	protected static const string NEARER_ACTION = "RIS_ScreenZoomIn";
	protected static const string FARTHER_ACTION = "RIS_ScreenZoomOut";
	protected static const string PAGE_CONTEXT = "RIS_ScreenPageContext";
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

	//! Seconds for which the defence page stays after the last missile
	protected static const float ALARM_TIME = 3;

	//! Seconds between two looks how light it is
	protected static const float SHINE_INTERVAL = 1;

	//! Longest time in seconds between two frames that counts
	protected static const float LONGEST_FRAME = 0.1;

	//! Numbers of the pages on the screens, for the next helicopter
	protected static ref array<int> s_aNumbers = {RIS_ScreenPage.SYSTEMS, RIS_ScreenPage.CAMERA, RIS_ScreenPage.RADAR, RIS_ScreenPage.RADAR};

	//! True after the first helicopter, from then on they are what the player has chosen
	protected static bool s_bHasBegun;

	protected ref array<ref RIS_Screen> m_aScreens = {};

	//! Those before the seat of the player, from the left to the right
	protected ref array<RIS_Screen> m_aSeat = {};

	//! All pages, and the picture of each
	protected ref array<ref RIS_ScreenPage> m_aPages = {};
	protected ref array<ref RIS_PagePicture> m_aPictures = {};
	protected ref RIS_CameraPage m_Camera;
	protected ref RIS_MapPage m_Map;
	protected ref RIS_ScreenState m_State = new RIS_ScreenState();
	protected ref RIS_ScreenView m_View = new RIS_ScreenView();
	protected ref RIS_Knob m_ZoomKnob = new RIS_Knob("RIS_CameraZoomKnob");
	protected ref RIS_Knob m_MapKnob = new RIS_Knob("RIS_MapZoomKnob");

	//! What the left screen showed before a radar or a missile came, -1 while there is none. Until when that lasts, and until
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
		array<IEntity> parts = RIS_Screen.FindParts(vehicle, MIDDLE_PARTS);
		parts.InsertAll(RIS_Screen.FindParts(vehicle, OUTER_PARTS));
		if (!radar || parts.Count() < MIDDLE_PARTS.Count() + OUTER_PARTS.Count())
			return null;

		RIS_Screens screens = new RIS_Screens();
		screens.Setup(vehicle, radar, parts);
		return screens;
	}

	//------------------------------------------------------------------------------------------------
	protected void Setup(notnull IEntity vehicle, notnull RIS_Radar radar, notnull array<IEntity> parts)
	{
		m_State.m_Vehicle = vehicle;
		m_State.m_Radar = radar;
		m_State.m_Defence = new RIS_WcsDefence(vehicle);
		m_State.m_Gunner = RIS_GunnerCamera.Find(vehicle);
		m_Camera = new RIS_CameraPage(vehicle);
		radar.SetPage(m_Camera);
		m_Map = new RIS_MapPage(radar);
		m_aPages = {m_Map, new RIS_SystemsPage(), new RIS_DefencePage(), new RIS_RadarPage(radar), m_Camera};
		foreach (RIS_ScreenPage page : m_aPages)
		{
			m_aPictures.Insert(new RIS_PagePicture(page));
		}

		// For the camera the game draws the world a second time. A console shows it only to who calls it.
		if (!s_bHasBegun && RIS_Settings.IsConsole())
			s_aNumbers[RIGHT] = RIS_ScreenPage.NAVIGATION;

		s_bHasBegun = true;
		foreach (int i, IEntity part : parts)
		{
			m_aScreens.Insert(new RIS_Screen(part, this));
			m_aScreens[i].SetPage(FindPage(s_aNumbers[i]));
		}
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
		m_State.m_Defence.HideDisplay(IsAnyInView());
		UpdateKeys();
		UpdateAlarm(now);
		foreach (RIS_PagePicture picture : m_aPictures)
		{
			picture.Update(m_State, m_aScreens);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] selected what the player on this seat can fire, null when that is not known
	void SetWeapon(RIS_SightState selected)
	{
		m_State.m_sWeapon = string.Empty;
		m_State.m_sFireMode = string.Empty;
		if (!selected)
			return;

		m_State.m_sWeapon = RIS_Ka52Display.GetWeaponName(selected);
		m_State.m_sFireMode = RIS_Ka52Display.GetModeName(selected);
	}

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
	//! The pilot sits on the left, the gunner on the right. The one in the middle counts for both.
	protected void FindSeat()
	{
		m_aSeat = {m_aScreens[OUTER_LEFT], m_aScreens[LEFT], m_aScreens[RIGHT]};
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player && m_State.m_Vehicle.CoordToLocal(player.GetOrigin())[0] > 0)
			m_aSeat = {m_aScreens[LEFT], m_aScreens[RIGHT], m_aScreens[OUTER_RIGHT]};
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
				s_aNumbers[i] = number;
		}

		// What the player has chosen stays, whatever was there before a missile came
		if (screen == m_aScreens[LEFT])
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
		foreach (int i, string action : PAGE_ACTIONS)
		{
			int step;
			if (input.GetActionTriggered(action))
				step = 1;
			else if (input.GetActionTriggered(action + BACK))
				step = -1;
			else
				continue;

			Show(m_aSeat[i], RIS_ScreenPage.GetNext(m_aSeat[i].GetPage().GetNumber(), step));
			Click();
		}

		if (m_ZoomKnob.Update())
			m_Camera.ZoomTo(m_ZoomKnob.GetPart());

		if (m_MapKnob.Update())
			m_Map.ZoomTo(m_MapKnob.GetPart());

		bool isLookedAt;
		foreach (RIS_Screen screen : m_aScreens)
		{
			isLookedAt = isLookedAt || screen.GetPage() == m_Camera && screen.IsLookedAt();
		}

		m_Camera.SetLookedAt(isLookedAt);
		if (IsShown(m_Camera))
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

		if (IsShown(m_Camera))
			return m_Camera;

		if (IsShown(m_Map))
			return m_Map;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! While a radar has the helicopter or missiles are in the air, the left screen shows what is known of them. Whoever
	//! chooses another page there keeps it until the next missile comes.
	protected void UpdateAlarm(float now)
	{
		RIS_Screen screen = m_aScreens[LEFT];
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
