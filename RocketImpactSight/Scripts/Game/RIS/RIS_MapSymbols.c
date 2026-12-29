//! The military symbols on the map of the screens, put together by the game itself, so that they are those of the paper map.
//! They lie above the shade that darkens the map, and below the lines of the page.
class RIS_MapSymbols : Managed
{
	protected Widget m_wFrame;
	protected ImageWidget m_wShade;
	protected ref array<Widget> m_aSymbols = {};

	//! What each of them shows
	protected ref array<string> m_aShown = {};
	protected int m_iCount;

	//------------------------------------------------------------------------------------------------
	//! \param[in] picture what the map lies in
	//! \param[in] sideEdge,topEdge parts of the map that the shade leaves free
	//! \param[in] edge part of the picture that stays free above and below
	void RIS_MapSymbols(notnull Widget picture, float sideEdge, float topEdge, float edge)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wShade = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, flags | WidgetFlags.STRETCH, Color.Black, 0, picture));
		if (m_wShade)
		{
			FrameSlot.SetAnchorMin(m_wShade, sideEdge, edge + topEdge);
			FrameSlot.SetAnchorMax(m_wShade, 1 - sideEdge, 1 - edge - topEdge);
			FrameSlot.SetOffsets(m_wShade, 0, 0, 0, 0);
		}

		m_wFrame = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.White, 0, picture);
		if (!m_wFrame)
			return;

		FrameSlot.SetAnchorMin(m_wFrame, 0, edge);
		FrameSlot.SetAnchorMax(m_wFrame, 1, 1 - edge);
		FrameSlot.SetOffsets(m_wFrame, 0, 0, 0, 0);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_MapSymbols()
	{
		if (m_wShade)
			m_wShade.RemoveFromHierarchy();

		if (m_wFrame)
			m_wFrame.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] shade how much of the light of the map goes, from 0 to 1
	void Begin(float shade)
	{
		m_iCount = 0;
		if (m_wShade)
			m_wShade.SetColor(new Color(0, 0, 0, shade));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y middle as parts of the picture, from the upper left corner
	//! \param[in] width,height the same way
	//! \param[in] light what is left of the colour, from 0 to 1
	//! \return false when the game has no such symbol
	bool Add(notnull RIS_MapPoint point, float x, float y, float width, float height, float light)
	{
		if (!m_wFrame || !point.m_Tint)
			return false;

		if (m_iCount >= m_aSymbols.Count())
		{
			WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
			m_aSymbols.Insert(GetGame().GetWorkspace().CreateWidget(WidgetType.OverlayWidgetTypeID, flags, Color.White, 0, m_wFrame));
			m_aShown.Insert(string.Empty);
		}

		Widget symbol = m_aSymbols[m_iCount];
		string shown = point.m_iIdentity.ToString() + " " + point.m_iDimension.ToString() + " " + point.m_iIcons.ToString();
		if (m_aShown[m_iCount] != shown)
		{
			if (!Compose(point, symbol))
				return false;

			m_aShown[m_iCount] = shown;
		}

		symbol.SetColor(new Color(point.m_Tint.R() * light, point.m_Tint.G() * light, point.m_Tint.B() * light, 1));
		FrameSlot.SetAnchorMin(symbol, x - width * 0.5, y - height * 0.5);
		FrameSlot.SetAnchorMax(symbol, x + width * 0.5, y + height * 0.5);
		FrameSlot.SetOffsets(symbol, 0, 0, 0, 0);
		symbol.SetVisible(true);
		m_iCount++;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! What was there before and is not any more has to go
	void End()
	{
		for (int i = m_iCount; i < m_aSymbols.Count(); i++)
		{
			m_aSymbols[i].SetVisible(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] parent gets the parts of the symbol
	protected bool Compose(notnull RIS_MapPoint point, notnull Widget parent)
	{
		SCR_GroupIdentityCore core = SCR_GroupIdentityCore.Cast(SCR_GroupIdentityCore.GetInstance(SCR_GroupIdentityCore));
		if (!core || !core.GetSymbols())
			return false;

		SCR_WidgetTools.RemoveChildrenFromHierarchy(parent);
		SCR_MilitarySymbol symbol = new SCR_MilitarySymbol();
		symbol.Set(point.m_iIdentity, point.m_iDimension, point.m_iIcons, EMilitarySymbolAmplifier.NONE);
		core.GetSymbols().CreateWidgets(symbol, parent);
		return parent.GetChildren() != null;
	}
}
