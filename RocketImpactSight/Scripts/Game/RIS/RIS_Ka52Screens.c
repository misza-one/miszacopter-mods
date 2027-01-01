//! The large screens of the Ka-52. In the game the two in the middle show a still picture, and the outer ones, in front of
//! the pilot and of the gunner, are dark. Each of the three before a seat has a key that goes through the pages. A missile
//! calls the defence page on the left one in the middle, on the side of the pilot.
class RIS_Ka52Screens : RIS_Screens
{
	//! Parts of the model names of the screens, the left ones first
	static const ref array<string> OUTER_PARTS = {"KA52/VehParts/MFD/MFD_Left.", "KA52/VehParts/MFD/MFD_Right."};
	protected static const ref array<string> MIDDLE_PARTS = {"KA52/VehParts/MFD/MFD_Left_Middle.", "KA52/VehParts/MFD/MFD_Right_Middle."};

	//! In the middle, and the outer ones
	static const int LEFT = 0;
	static const int RIGHT = 1;
	static const int OUTER_LEFT = 2;
	static const int OUTER_RIGHT = 3;

	//! Numbers of the pages on the screens, for the next helicopter
	static ref array<int> s_aNumbers = {RIS_ScreenPage.SYSTEMS, RIS_ScreenPage.CAMERA, RIS_ScreenPage.RADAR, RIS_ScreenPage.RADAR};

	//! True after the first helicopter, from then on they are what the player has chosen
	protected static bool s_bHasBegun;

	//------------------------------------------------------------------------------------------------
	//! \return the parts of the cockpit, in the order of the numbers above, none for another helicopter
	static array<IEntity> FindScreens(notnull IEntity vehicle)
	{
		array<IEntity> parts = RIS_Screen.FindParts(vehicle, MIDDLE_PARTS);
		parts.InsertAll(RIS_Screen.FindParts(vehicle, OUTER_PARTS));
		if (parts.Count() < MIDDLE_PARTS.Count() + OUTER_PARTS.Count())
			parts.Clear();

		return parts;
	}

	//------------------------------------------------------------------------------------------------
	override protected void CreatePages(notnull IEntity vehicle, RIS_Radar radar)
	{
		m_Camera = new RIS_CameraPage(vehicle);
		radar.SetPage(m_Camera);
		m_Map = new RIS_MapPage(radar);
		m_aPages = {m_Map, new RIS_SystemsPage(), new RIS_DefencePage(), new RIS_RadarPage(radar), m_Camera};

		// For the camera the game draws the world a second time. A console shows it only to who calls it.
		if (!s_bHasBegun && RIS_Settings.IsConsole())
			s_aNumbers[RIGHT] = RIS_ScreenPage.NAVIGATION;

		s_bHasBegun = true;
		m_aNumbers = s_aNumbers;
	}

	//------------------------------------------------------------------------------------------------
	//! In English, because the user wants no other words on the keys. Those of the real cockpit stand on the pages.
	override string GetPageName(int number)
	{
		switch (number)
		{
			case RIS_ScreenPage.NAVIGATION: return "NAV";
			case RIS_ScreenPage.SYSTEMS: return "SYS";
			case RIS_ScreenPage.DEFENCE: return "DEF";
			case RIS_ScreenPage.RADAR: return "RDR";
			case RIS_ScreenPage.CAMERA: return "CAM";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override void SetWeapon(RIS_SightState selected)
	{
		m_State.m_sWeapon = string.Empty;
		m_State.m_sFireMode = string.Empty;
		if (!selected)
			return;

		m_State.m_sWeapon = RIS_Ka52Display.GetWeaponName(selected);
		m_State.m_sFireMode = RIS_Ka52Display.GetModeName(selected);
	}

	//------------------------------------------------------------------------------------------------
	//! The pilot sits on the left, the gunner on the right. The one in the middle counts for both.
	override protected void FindSeat()
	{
		m_aSeat = {m_aScreens[OUTER_LEFT], m_aScreens[LEFT], m_aScreens[RIGHT]};
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player && m_State.m_Vehicle.CoordToLocal(player.GetOrigin())[0] > 0)
			m_aSeat = {m_aScreens[LEFT], m_aScreens[RIGHT], m_aScreens[OUTER_RIGHT]};
	}

	//------------------------------------------------------------------------------------------------
	override protected RIS_Screen GetAlarmScreen()
	{
		return m_aScreens[LEFT];
	}
}
