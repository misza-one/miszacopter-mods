//! What a server has chosen for this mod, in one file of its profile. It is written with the usual values when it is missing, and a line that is missing
//! there is added, so that whoever runs the server sees what there is. Only the server reads it.
class RIS_ServerSettings
{
	protected static const string FILE = "$profile:RIS_Server.json";
	protected static const string SHARES = "shareMarksWithTeam";
	protected static const string HELMETS = "pilotHelmetsInTrunk";

	protected static ref RIS_ServerSettings s_Instance;

	protected BaseWorld m_World;

	//! Whether the own side sees on its paper maps what the crews have marked (RIS_TeamMarks)
	bool m_bShares = true;

	//! Whether pilot helmets lie in the trunk of the AH-64D (RIS_HelmetStore)
	bool m_bHelmets = true;

	//------------------------------------------------------------------------------------------------
	//! It is read again for every world
	static RIS_ServerSettings Get()
	{
		if (!s_Instance || s_Instance.m_World != GetGame().GetWorld())
			s_Instance = new RIS_ServerSettings();

		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	protected void RIS_ServerSettings()
	{
		m_World = GetGame().GetWorld();

		// A file with a mistake in it stays as it is
		JsonLoadContext file = new JsonLoadContext();
		if (FileIO.FileExists(FILE) && !file.LoadFromFile(FILE))
			return;

		bool isComplete = file.ReadValue(SHARES, m_bShares);
		isComplete = file.ReadValue(HELMETS, m_bHelmets) && isComplete;
		if (isComplete)
			return;

		JsonSaveContext fresh = new JsonSaveContext();
		fresh.WriteValue(SHARES, m_bShares);
		fresh.WriteValue(HELMETS, m_bHelmets);
		fresh.SaveToFile(FILE);
	}
}
