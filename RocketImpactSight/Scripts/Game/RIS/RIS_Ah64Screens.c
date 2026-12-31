//! The two displays of the pilot in the AH-64D: the weapons (WPN) on the left, the map (TSD) on the right. While a radar has the
//! helicopter or a missile is in the air, the left one shows the warnings (ASE) and goes back afterwards, unless they stand on
//! the other one already. In the real one the map comes by itself then, this is the choice of the user. The displays of the
//! gunner stay as WCS has made them.
class RIS_Ah64Screens : RIS_Screens
{
	//! Metres and degrees from which the pilot looks at both, over the hand on the stick
	protected static const float VIEW_DISTANCE = 0.62;
	protected static const float VIEW_ABOVE = 28;

	//! Parts of the model names, the left one first. Other mods put prefabs of their own there, but with the same models.
	protected static const ref array<string> PILOT_PARTS = {"AH64D_Display_Ammo.", "AH64D_Display_Pilot_Right."};
	static const int LEFT = 0;
	static const int RIGHT = 1;

	//! The pages in the order in which a key goes through them, and what the player reads at the buttons for them
	protected static const ref array<int> PAGES = {RIS_ScreenPage.WEAPONS, RIS_ScreenPage.DEFENCE, RIS_ScreenPage.RADAR, RIS_ScreenPage.NAVIGATION};

	//! Numbers of the pages on the screens, for the next helicopter
	static ref array<int> s_aNumbers = {RIS_ScreenPage.WEAPONS, RIS_ScreenPage.NAVIGATION};

	//------------------------------------------------------------------------------------------------
	//! \return the parts of the cockpit, none for another helicopter
	static array<IEntity> FindScreens(notnull IEntity vehicle)
	{
		array<IEntity> parts = RIS_Screen.FindParts(vehicle, PILOT_PARTS);
		if (parts.Count() < PILOT_PARTS.Count())
			parts.Clear();

		return parts;
	}

	//------------------------------------------------------------------------------------------------
	override protected void CreatePages(notnull IEntity vehicle, RIS_Radar radar)
	{
		m_Map = new RIS_TsdPage(radar);
		m_aPages = {m_Map, new RIS_AsePage(), new RIS_WpnPage(vehicle), new RIS_FcrPage(vehicle, radar)};
		m_aNumbers = s_aNumbers;
		m_View.SetPlace(VIEW_DISTANCE, VIEW_ABOVE);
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
		return false;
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
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override void SetWeapon(RIS_SightState selected)
	{
		m_State.m_Selected = selected;
	}

	//------------------------------------------------------------------------------------------------
	override protected RIS_Screen GetAlarmScreen()
	{
		return m_aScreens[LEFT];
	}

	//------------------------------------------------------------------------------------------------
	override int GetCalledPage(int button)
	{
		if (button == RIS_Ah64Frame.MAP)
			return RIS_ScreenPage.NAVIGATION;

		if (button == RIS_Ah64Frame.FIRE_RADAR)
			return RIS_ScreenPage.RADAR;

		if (button == RIS_Ah64Frame.WEAPONS)
			return RIS_ScreenPage.WEAPONS;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	override protected int GetNextPage(int number, int step)
	{
		int count = PAGES.Count();
		return PAGES[(PAGES.Find(number) + step + count) % count];
	}

	//------------------------------------------------------------------------------------------------
	override protected RIS_Screen GetKeyScreen(int key)
	{
		if (key == 0)
			return m_aScreens[LEFT];

		if (key == 2)
			return m_aScreens[RIGHT];

		return null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void FindSeat()
	{
		m_aSeat = {m_aScreens[LEFT], m_aScreens[RIGHT]};
	}
}
