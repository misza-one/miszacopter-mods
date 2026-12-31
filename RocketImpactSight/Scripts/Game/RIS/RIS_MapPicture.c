//! The picture the game draws its map into, and what is on it.
class RIS_MapPicture : Managed
{
	RTTextureWidget m_wPicture;
	ref RIS_MapSheet m_Sheet = new RIS_MapSheet();

	//! Place in its middle, and metres of ground from the left to the right edge
	vector m_vMiddle;
	float m_fGround;

	protected bool m_bGrid;

	//------------------------------------------------------------------------------------------------
	//! \param[in] units width and height the map believes to have, which decides how large lines and names are on it
	//! \param[in] resolution as for the picture of a page
	//! \param[in] hasGrid true for the lines of the grid
	void RIS_MapPicture(float units, float resolution, bool hasGrid)
	{
		m_bGrid = hasGrid;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wPicture = RTTextureWidget.Cast(workspace.CreateWidget(WidgetType.RTTextureWidgetTypeID, flags, Color.FromInt(0), 0, workspace));
		if (!m_wPicture)
			return;

		float size = workspace.DPIUnscale(units);
		FrameSlot.SetAnchorMin(m_wPicture, 0, 0);
		FrameSlot.SetAnchorMax(m_wPicture, 0, 0);
		FrameSlot.SetPos(m_wPicture, 0, 0);
		FrameSlot.SetSize(m_wPicture, size, size);
		m_wPicture.SetResolutionScale(resolution);
		m_Sheet.Create(m_wPicture, 0, 0);
		m_wPicture.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_MapPicture()
	{
		m_Sheet = null;
		if (m_wPicture)
			m_wPicture.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! The game draws into it from now on, in every frame
	//! \param[in] place wanted in the middle
	//! \return false while that is not possible, then it has to be called again in the next frame
	bool Begin(vector place, float ground, bool hasNames)
	{
		if (!m_wPicture)
			return false;

		Light(true);
		if (!m_Sheet.Prepare(hasNames, m_bGrid) || !m_Sheet.Show(place, ground, m_vMiddle))
			return false;

		m_fGround = ground;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the game draws into it: right after the map was somewhere else, width and place only
	//! fit after the second time
	void Continue()
	{
		m_Sheet.Show(m_vMiddle, m_fGround, m_vMiddle);
	}

	//------------------------------------------------------------------------------------------------
	//! What was drawn last stays in it, and the game has nothing to draw any more. The sheet stays prepared.
	void End()
	{
		Light(false);
	}

	//------------------------------------------------------------------------------------------------
	//! The player's own map gets back what it needs
	void Hide()
	{
		m_Sheet.Hide();
		if (m_wPicture)
			m_wPicture.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Light(bool isOn)
	{
		if (m_wPicture)
			m_wPicture.SetVisible(isOn);

		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (mapEntity && !mapEntity.IsOpen())
			mapEntity.EnableVisualisation(isOn);
	}
}
