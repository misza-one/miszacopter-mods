//! What the missile warner of WCS tells the crews: only the alarm, the launches, the missiles that come, or both of them. WCS reads that
//! in the header of the mission, on every computer for itself and once for each helicopter, when it is created. What the owner of a server
//! has changed there in his config.json only the server knows, a guest has the header as the scenario was released. So the server tells
//! its guests (RIS_SCR_BaseGameMode). Everything is called by name, because the sight also has to work without that addon.
class RIS_WarningMode
{
	protected static const string SETTINGS = "m_WCS_Armament_Settings";
	protected static const string SETTINGS_CLASS = "WCS_Armament_Settings";
	protected static const string MODE = "m_eMWSWarningMode";

	//! Without WCS or a mission nobody chooses anything
	static const int UNKNOWN = -1;

	//! What WCS takes when the mission says nothing about it: only the alarm (DISABLED)
	protected static const int USUAL = 0;

	//! What the header of this guest said before the server has told him something else, otherwise UNKNOWN
	protected static int s_iOwn = UNKNOWN;

	//------------------------------------------------------------------------------------------------
	//! \param[out] settings null when the mission says nothing about WCS
	//! \return the header that WCS asks, null without WCS or a mission
	protected static MissionHeader FindHeader(out Managed settings)
	{
		MissionHeader header = GetGame().GetMissionHeader();
		if (!header)
			return null;

		int field = RIS_WcsLink.FindField(header.Type(), SETTINGS);
		if (field < 0)
			return null;

		header.Type().GetVariableValue(header, field, settings);
		return header;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the number that WCS reads on this computer, UNKNOWN without WCS or a mission
	static int Get()
	{
		Managed settings;
		if (!FindHeader(settings))
			return UNKNOWN;

		if (!settings)
			return USUAL;

		int mode;
		int field = RIS_WcsLink.FindField(settings.Type(), MODE);
		if (field < 0 || !settings.Type().GetVariableValue(settings, field, mode))
			return UNKNOWN;

		return mode;
	}

	//------------------------------------------------------------------------------------------------
	//! For a guest: every helicopter that is created from now on on this computer goes by the choice of the server.
	static void Take(int mode)
	{
		int own = Get();
		if (mode == UNKNOWN || own == UNKNOWN || mode == own)
			return;

		if (s_iOwn == UNKNOWN)
			s_iOwn = own;

		Set(mode);
	}

	//------------------------------------------------------------------------------------------------
	//! The game keeps the header until it ends, also for a round without that server
	static void Restore()
	{
		if (s_iOwn != UNKNOWN)
			Set(s_iOwn);

		s_iOwn = UNKNOWN;
	}

	//------------------------------------------------------------------------------------------------
	//! Writes this number and nothing else. Whoever reads a text into the whole header (JsonLoadContext) empties what other mods keep there.
	protected static void Set(int mode)
	{
		Managed settings;
		MissionHeader header = FindHeader(settings);
		if (!header)
			return;

		if (settings)
		{
			BaseContainerTools.WritePropertyToInstance(settings, MODE, mode);
			return;
		}

		// A new one has the usual numbers of WCS for everything else
		typename type = SETTINGS_CLASS.ToType();
		if (type)
			settings = type.Spawn();

		if (settings && BaseContainerTools.WritePropertyToInstance(settings, MODE, mode))
			BaseContainerTools.WritePropertyToInstance(header, SETTINGS, settings);
	}
}
