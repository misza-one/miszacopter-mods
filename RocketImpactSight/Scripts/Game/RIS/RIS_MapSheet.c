//! The game's map as a widget for a picture in the cockpit.
class RIS_MapSheet : Managed
{
	protected static const ResourceName LAYOUT = "{0651202E9F2646DE}UI/layouts/Map/Map.layout";
	protected static const string MAP_WIDGET = "MapWidget";

	//! How much larger names have to be than on the paper map. The picture believes in many more pixels than it has.
	protected static const float NAMES = 4;

	protected Widget m_wSheet;
	protected CanvasWidget m_wMap;
	protected bool m_bPrepared;
	protected bool m_bHasNames;

	//------------------------------------------------------------------------------------------------
	void ~RIS_MapSheet()
	{
		Hide();
		if (m_wSheet)
			m_wSheet.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] picture what the map lies in
	//! \param[in] sideEdge,edge parts of the picture that stay free on the sides, and above and below
	//! \return false when it does not work
	bool Create(notnull Widget picture, float sideEdge, float edge)
	{
		m_wSheet = GetGame().GetWorkspace().CreateWidgets(LAYOUT, picture);
		if (!m_wSheet)
			return false;

		// Of the game's map screen only the map itself is needed
		m_wMap = CanvasWidget.Cast(m_wSheet.FindAnyWidget(MAP_WIDGET));
		Widget child = m_wSheet.GetChildren();
		while (child)
		{
			Widget next = child.GetSibling();
			if (child != m_wMap)
				child.RemoveFromHierarchy();

			child = next;
		}

		if (!m_wMap)
			return false;

		FrameSlot.SetAnchorMin(m_wSheet, sideEdge, edge);
		FrameSlot.SetAnchorMax(m_wSheet, 1 - sideEdge, 1 - edge);
		FrameSlot.SetOffsets(m_wSheet, 0, 0, 0, 0);
		FrameSlot.SetAnchorMin(m_wMap, 0, 0);
		FrameSlot.SetAnchorMax(m_wMap, 1, 1);
		FrameSlot.SetOffsets(m_wMap, 0, 0, 0, 0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] hasNames true when the names of places have to be readable, otherwise they are not there
	//! \param[in] hasGrid always the same for one sheet
	//! \return true while the game does not need the map for itself
	bool Prepare(bool hasNames, bool hasGrid = true)
	{
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if ((!m_bPrepared || hasNames != m_bHasNames) && mapEntity && m_wMap)
		{
			m_bHasNames = hasNames;
			m_bPrepared = mapEntity.RIS_Prepare(m_wMap, hasNames, NAMES, hasGrid);
		}

		return m_bPrepared;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] middle wanted place in the middle of the picture
	//! \param[in] ground metres of ground from the left to the right edge
	//! \param[out] shown place that is in the middle, because the picture ends at the edge of the world
	//! \return false as long as the widget is not ready
	bool Show(vector middle, float ground, out vector shown)
	{
		float width, height;
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (!m_bPrepared || !mapEntity || !m_wMap)
			return false;

		m_wMap.GetScreenSize(width, height);
		if (width <= 0)
			return false;

		shown = mapEntity.RIS_GetSheet(middle, ground, ground * height / width);
		return mapEntity.RIS_Show(m_wMap, shown, width, height, width / ground);
	}

	//------------------------------------------------------------------------------------------------
	//! \return where that picture of a set lies in its texture, null when there is none
	ImageDrawCommand GetImage(ResourceName images, string image)
	{
		if (!m_wMap || images.IsEmpty())
			return null;

		return m_wMap.CreateCommandFromImageSet(images, image, Vector(1, 1, 0));
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		if (!m_bPrepared)
			return;

		m_bPrepared = false;
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (mapEntity)
			mapEntity.RIS_Hide();
	}
}
