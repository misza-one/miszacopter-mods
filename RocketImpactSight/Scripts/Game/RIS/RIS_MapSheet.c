//! The game's map as a widget for a picture in the cockpit.
class RIS_MapSheet : Managed
{
	protected static const ResourceName LAYOUT = "{0651202E9F2646DE}UI/layouts/Map/Map.layout";
	protected static const string MAP_WIDGET = "MapWidget";

	protected Widget m_wSheet;
	protected CanvasWidget m_wMap;
	protected bool m_bPrepared;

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
	//! \return true while the game does not need the map for itself
	bool Prepare()
	{
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (!m_bPrepared && mapEntity && m_wMap)
			m_bPrepared = mapEntity.RIS_Prepare(m_wMap);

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
