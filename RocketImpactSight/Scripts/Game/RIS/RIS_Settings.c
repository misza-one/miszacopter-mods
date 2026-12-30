//! What the player has chosen for this mod, in one file of their own game. It is written with the usual values when it is
//! missing, and a line that is missing there is added, so that everybody sees what there is.
class RIS_Settings
{
	protected static const string FILE = "$profile:RIS_Settings.json";
	protected static const string BRIGHTNESS = "brightness";
	protected static const string SCREENS = "screens";
	protected static const string ZOOM = "fewerPixelsInSlowZoom";

	//! The knobs for the sight and for the screens, from 0 to 10
	static int s_iBrightness = 5;
	static int s_iScreens = 5;

	//! Whether the gunner's camera may draw fewer pixels when a strong zoom takes the frames away
	static bool s_bFewerPixels = true;

	protected static bool s_bIsLoaded;

	//------------------------------------------------------------------------------------------------
	//! Has to be called before one of the values is read, more often does no harm
	static void Load()
	{
		if (s_bIsLoaded)
			return;

		s_bIsLoaded = true;
		JsonLoadContext file = new JsonLoadContext();
		if (FileIO.FileExists(FILE) && !file.LoadFromFile(FILE))
			return;

		bool isComplete = file.ReadValue(BRIGHTNESS, s_iBrightness);
		isComplete = file.ReadValue(SCREENS, s_iScreens) && isComplete;
		isComplete = file.ReadValue(ZOOM, s_bFewerPixels) && isComplete;
		if (!isComplete)
			Save();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true on an Xbox or a PlayStation. There the mod begins with what costs little, and leaves the picture of the
	//! game as it is.
	static bool IsConsole()
	{
		return GetGame().IsPlatformGameConsole();
	}

	//------------------------------------------------------------------------------------------------
	static void Save()
	{
		JsonSaveContext file = new JsonSaveContext();
		file.WriteValue(BRIGHTNESS, s_iBrightness);
		file.WriteValue(SCREENS, s_iScreens);
		file.WriteValue(ZOOM, s_bFewerPixels);
		file.SaveToFile(FILE);
	}
}
