//! What the missile warning and the flares of WCS know. Everything is called by name, because the sight also has to
//! work without that addon. The server decides what a crew is told of missiles, and this tells no more: there WCS
//! only sounds the alarm at first, and says neither from where the missile comes nor whether it comes here.
class RIS_WcsDefence : Managed
{
	protected static const string WARNER = "WCS_Armament_MWSComponent";
	protected static const string AUTOMATIC = "WCS_Armament_CMDSComponent";
	protected static const string FLARE_ACTION = "WCS_Armament_DeployFlares";
	protected static const string MODES = "EWCS_Armament_MWSWarningMode";
	protected static const string MODE = "m_eMode";
	protected static const string SHOWN = "m_bShowWidgets";
	protected static const string PICTURE = "m_wRoot";

	//! Seconds for which flares count as fired after the last one
	protected static const float FLARE_TIME = 1;

	//! Seconds after which flares that go out do not belong any more to the last press of the key, and between two reports
	//! of that to the other one of the crew
	protected static const float HAND_TIME = 4;
	protected static const float REPORT_TIME = 1;

	//! More missiles than that at the same time are not shown
	protected static const int MOST = 8;

	//! Seconds between two looks
	protected static const float INTERVAL = 0.1;

	//! Null when WCS is missing
	protected GenericComponent m_Warner;
	protected ref RIS_Flares m_Flares;
	protected GenericComponent m_Automatic;
	protected SCR_HelicopterControllerComponent m_Crew;
	protected float m_fNextLook;

	//! What WCS draws on the screen of the player for the same warning
	protected Widget m_wDisplay;

	//! Where each missile was fired from: 0 is ahead, then clockwise in steps of 45 degrees. And whether it comes here, which
	//! is also true when the server does not tell that.
	ref array<int> m_aSectors = {};
	ref array<bool> m_aIncoming = {};

	//! True while the alarm sounds for a missile of which nothing else is known
	protected bool m_bUnsure;

	//! The same for each radar that has the helicopter, and what they are called. These the crew hears itself, so no rule of
	//! the server for missiles is asked.
	ref array<int> m_aRadars = {};
	ref array<string> m_aRadarNames = {};

	//! True while the alarm sounds
	bool m_bAlarm;

	//! True while flares leave the helicopter that nobody of the crew has fired. WCS 9.1 does that by itself at a missile
	//! from the shoulder of a soldier, but its warner misses just those launches, so this may be all the crew gets to know.
	protected bool m_bFlares;
	protected int m_iFlares = -1;
	protected float m_fFlared = -FLARE_TIME;

	//! When somebody of the crew had their finger on the key for the flares, what they have reported of that, and when this
	//! player reports it again
	protected float m_fByHand = -HAND_TIME;
	protected int m_iHandFlares = -1;
	protected float m_fNextReport;

	//------------------------------------------------------------------------------------------------
	void RIS_WcsDefence(notnull IEntity vehicle)
	{
		typename warner = WARNER.ToType();
		if (warner)
			m_Warner = GenericComponent.Cast(vehicle.FindComponent(warner));

		m_Flares = new RIS_Flares(vehicle);
		typename automatic = AUTOMATIC.ToType();
		if (automatic)
			m_Automatic = GenericComponent.Cast(vehicle.FindComponent(automatic));

		m_Crew = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! \return null when WCS is missing
	GenericComponent GetWarner()
	{
		return m_Warner;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while something tells of missiles
	bool IsAttacked()
	{
		return m_bAlarm || m_bFlares || !m_aSectors.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! The page and the voice both go by this, so that "Атака" is never heard without the red sign.
	//! \return true while a missile comes. One of which nobody tells where it flies counts, too, because the warner of WCS does
	//! not tell more than that on a server where nothing else was chosen.
	bool IsIncoming()
	{
		return m_bUnsure || m_aIncoming.Contains(true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while a radar has the helicopter
	bool IsTracked()
	{
		return !m_aRadars.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected void AddRadars()
	{
		m_aRadars.Clear();
		m_aRadarNames.Clear();
		if (!m_Crew || !m_Crew.RIS_GetThreatAlarm())
			return;

		m_aRadarNames = m_Crew.RIS_GetThreatAlarm().GetNames();
		foreach (vector place : m_Crew.RIS_GetThreatAlarm().GetPlaces())
		{
			int sector = RIS_MissileWatch.GetSector(m_Crew.GetOwner(), place);
			if (!m_aRadars.Contains(sector))
				m_aRadars.Insert(sector);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] isOn true when WCS fires flares by itself as soon as a missile comes. A switch in the cockpit is for that.
	//! \return false in a helicopter without that
	bool GetAutomatic(out bool isOn)
	{
		return m_Automatic && GetGame().GetScriptModule().Call(m_Automatic, "IsCMDSActive", false, isOn);
	}

	//------------------------------------------------------------------------------------------------
	//! Notices when somebody of the crew fires flares by hand
	protected void UpdateHand(float now)
	{
		if (!m_Crew)
			return;

		int reported = m_Crew.RIS_GetHandFlares();
		if (reported != m_iHandFlares && m_iHandFlares >= 0)
			m_fByHand = now;

		m_iHandFlares = reported;
		if (GetGame().GetInputManager().GetActionValue(FLARE_ACTION) <= 0)
			return;

		m_fByHand = now;
		if (now < m_fNextReport && m_fNextReport < now + REPORT_TIME * 2)
			return;

		m_fNextReport = now + REPORT_TIME;
		m_Crew.RIS_TellHandFlares();
	}

	//------------------------------------------------------------------------------------------------
	void Update(float now)
	{
		UpdateHand(now);
		if (now < m_fNextLook && m_fNextLook < now + INTERVAL * 2)
			return;

		m_fNextLook = now + INTERVAL;
		m_aSectors.Clear();
		m_aIncoming.Clear();
		m_bAlarm = false;
		m_bUnsure = false;
		int flares = GetFlares();
		if (flares >= 0 && flares < m_iFlares)
			m_fFlared = now;

		m_iFlares = flares;
		m_bFlares = now - m_fFlared < FLARE_TIME && now - m_fByHand > HAND_TIME;
		AddRadars();
		if (!m_Warner)
			return;

		m_bAlarm = RIS_MissileWatch.IsSounding(m_Warner, now) || m_Crew && m_Crew.RIS_GetThreatAlarm() && m_Crew.RIS_GetThreatAlarm().IsOn();
		AddWarnings();
		RIS_MissileWatch watch;
		if (m_Crew)
			watch = m_Crew.RIS_GetMissileWatch();

		if (watch)
			watch.AddDirections(now, m_aSectors, m_aIncoming);

		// The alarm goes on for some seconds after a missile has passed. That one is known, and it does not come any more.
		m_bUnsure = m_bAlarm && m_aSectors.IsEmpty() && !(watch && watch.IsSure());
	}

	//------------------------------------------------------------------------------------------------
	//! \return what WCS knows of the missiles, null before the first one and where the server has not chosen that
	protected Managed GetDisplay()
	{
		Managed display;
		if (!m_Warner || !GetGame().GetScriptModule().Call(m_Warner, "GetWarningDisplay", false, display))
			return null;

		return display;
	}

	//------------------------------------------------------------------------------------------------
	//! The ring and the word that WCS draws on the screen say the same as the defence page and the frames of the screens. The
	//! user wants never two of them at the same time, but always one. WCS makes its picture visible again in every frame, but
	//! leaves alone how solid it is, and goes on counting the missiles.
	//! \param[in] isHidden true while the player sees one of the screens
	void HideDisplay(bool isHidden)
	{
		if (!m_wDisplay)
		{
			Managed display = GetDisplay();
			if (!display)
				return;

			int field = RIS_WcsLink.FindField(display.Type(), PICTURE);
			if (field < 0 || !display.Type().GetVariableValue(display, field, m_wDisplay) || !m_wDisplay)
				return;
		}

		float solid = 1;
		if (isHidden)
			solid = 0;

		if (m_wDisplay.GetOpacity() != solid)
			m_wDisplay.SetOpacity(solid);
	}

	//------------------------------------------------------------------------------------------------
	//! What the warner of WCS knows itself
	protected void AddWarnings()
	{
		ScriptModule script = GetGame().GetScriptModule();
		Managed display = GetDisplay();
		if (!display)
			return;

		bool isShown;
		int field = RIS_WcsLink.FindField(display.Type(), SHOWN);
		if (field < 0 || !display.Type().GetVariableValue(display, field, isShown) || !isShown)
			return;

		int mode;
		field = RIS_WcsLink.FindField(display.Type(), MODE);
		typename modes = MODES.ToType();
		string rule;
		if (modes && field >= 0 && display.Type().GetVariableValue(display, field, mode))
			rule = typename.EnumToString(modes, mode);

		bool isIncomingOnly = rule == "INCOMING_ONLY";

		for (int i = 0; i < MOST; i++)
		{
			int sector = -1;
			bool isIncoming;
			if (!script.Call(display, "GetThreatSector", false, sector, i) || sector < 0)
				return;

			script.Call(display, "IsThreatIncoming", false, isIncoming, i);
			if (isIncomingOnly && !isIncoming)
				continue;

			// Then it judges none of them
			if (rule == "LAUNCH_ONLY")
				isIncoming = true;

			m_aSectors.Insert(sector);
			m_aIncoming.Insert(isIncoming);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return flares that are left, -1 when nobody knows
	int GetFlares()
	{
		return m_Flares.Count();
	}
}
