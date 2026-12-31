//! A picture of the map as it was at one moment, copied from the one the game draws into (RIS_MapPicture).
class RIS_MapCopy : Managed
{
	RTTextureWidget m_wPicture;
	protected ImageWidget m_wImage;

	//! Place in its middle, and metres of ground from the left to the right edge
	vector m_vMiddle;
	float m_fGround;

	//------------------------------------------------------------------------------------------------
	//! \param[in] units,resolution those of the picture it is copied from, so that every point stays the same
	void RIS_MapCopy(float units, float resolution)
	{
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
		m_wImage = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, flags | WidgetFlags.STRETCH, Color.White, 0, m_wPicture));
		if (!m_wImage)
			return;

		FrameSlot.SetAnchorMin(m_wImage, 0, 0);
		FrameSlot.SetAnchorMax(m_wImage, 1, 1);
		FrameSlot.SetOffsets(m_wImage, 0, 0, 0, 0);
		Keep();
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_MapCopy()
	{
		if (m_wPicture)
			m_wPicture.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which it is copied
	void Take(notnull RIS_MapPicture source)
	{
		m_vMiddle = source.m_vMiddle;
		m_fGround = source.m_fGround;
		if (!m_wPicture || !m_wImage)
			return;

		m_wPicture.SetVisible(true);
		m_wImage.SetImageTexture(0, source.m_wPicture);
		m_wImage.SetImage(0);
	}

	//------------------------------------------------------------------------------------------------
	//! What it has got stays in it
	void Keep()
	{
		if (m_wPicture)
			m_wPicture.SetVisible(false);
	}
}
