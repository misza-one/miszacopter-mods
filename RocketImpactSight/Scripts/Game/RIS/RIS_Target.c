//! The place the pilot wants to hit. It is an ordinary marker on the player's own map, so it can
//! be dragged and deleted there like any other marker, and nobody else sees it.
class RIS_Target
{
	static const string NAME = "Rocket target";

	//! True after the player has put it there, until the sight has taken it over
	protected static bool s_bNew;
	protected static const string ICON = "target-reference-point";

	//! Orange in the game's list of marker colours
	protected static const int COLOR = 1;

	//------------------------------------------------------------------------------------------------
	//! \param[out] position target on the ground
	//! \return true when the player has a target on the map
	static bool Get(notnull BaseWorld world, out vector position)
	{
		SCR_MapMarkerBase marker = FindMarker();
		if (!marker)
			return false;

		int place[2];
		marker.GetWorldPos(place);
		position = Vector(place[0], 0, place[1]);
		position[1] = RIS_Obstacles.GetGround(world, position);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Put the target on the map, in place of the old one
	static void Set(vector position)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager)
			return;

		Remove();
		s_bNew = true;
		ResourceName imageset;
		string image;
		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetWorldPos(Math.Round(position[0]), Math.Round(position[2]));
		marker.SetCustomText(NAME);
		marker.SetIconEntry(FindIcon(imageset, image));
		marker.SetColorEntry(COLOR);
		manager.InsertStaticMarker(marker, true);
	}

	//------------------------------------------------------------------------------------------------
	static void Remove()
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		SCR_MapMarkerBase marker = FindMarker();
		if (!marker)
			return;

		// The game removes only markers it does not keep disabled for being out of view
		manager.SetStaticMarkerDisabled(marker, false);
		manager.RemoveStaticMarker(marker);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once after the player has put it there
	static bool IsNew()
	{
		bool isNew = s_bNew;
		s_bNew = false;
		return isNew;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] imageset file with the icon
	//! \param[out] image name of the icon in that file
	//! \param[in] wanted name of the icon to look for
	//! \return number of that icon in the game's list of marker icons
	static int FindIcon(out ResourceName imageset, out string image, string wanted = ICON)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager || !manager.GetMarkerConfig())
			return 0;

		SCR_MapMarkerEntryPlaced icons = SCR_MapMarkerEntryPlaced.Cast(manager.GetMarkerConfig().GetMarkerEntryConfigByType(SCR_EMapMarkerType.PLACED_CUSTOM));
		if (!icons)
			return 0;

		ResourceName glow;
		int i;
		while (icons.GetIconEntry(i, imageset, glow, image))
		{
			if (image == wanted)
				return i;

			i++;
		}

		icons.GetIconEntry(0, imageset, glow, image);
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] wanted name of a colour
	//! \return its number in the game's list of marker colours, the first one when it has none of that name
	static int FindColor(string wanted)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager || !manager.GetMarkerConfig())
			return 0;

		SCR_MapMarkerEntryPlaced look = SCR_MapMarkerEntryPlaced.Cast(manager.GetMarkerConfig().GetMarkerEntryConfigByType(SCR_EMapMarkerType.PLACED_CUSTOM));
		if (look)
			return RIS_TeamMarks.FindColor(look, wanted);

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_MapMarkerBase FindMarker()
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager)
			return null;

		SCR_MapMarkerBase marker = FindIn(manager.GetStaticMarkers());
		if (!marker)
			marker = FindIn(manager.GetDisabledMarkers());

		return marker;
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_MapMarkerBase FindIn(notnull array<SCR_MapMarkerBase> markers)
	{
		int player = SCR_PlayerController.GetLocalPlayerId();
		foreach (SCR_MapMarkerBase marker : markers)
		{
			if (marker.GetMarkerOwnerID() == player && marker.GetCustomText() == NAME)
				return marker;
		}

		return null;
	}
}
