//! Names on the map of the screens. Players write in any language, and only the letters of the game know them all.
class RIS_MapNames : Managed
{
	protected static const ResourceName FONT = "{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt";

	//! Above the lines of the page
	protected static const int LAYER = 2;

	//! Width of the dark edge as a part of the size of the letters
	protected static const float EDGE = 0.05;

	protected Widget m_wFrame;
	protected ref array<TextWidget> m_aTexts = {};
	protected ref array<string> m_aShown = {};

	//! How many there are in the picture that is made now, and pixels of its letters
	protected int m_iCount;
	protected float m_fSize;

	//------------------------------------------------------------------------------------------------
	//! \param[in] picture what the map lies in
	//! \param[in] edge part of the picture that stays free above and below
	void RIS_MapNames(notnull Widget picture, float edge)
	{
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wFrame = GetGame().GetWorkspace().CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.White, LAYER, picture);
		if (!m_wFrame)
			return;

		FrameSlot.SetAnchorMin(m_wFrame, 0, edge);
		FrameSlot.SetAnchorMax(m_wFrame, 1, 1 - edge);
		FrameSlot.SetOffsets(m_wFrame, 0, 0, 0, 0);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_MapNames()
	{
		if (m_wFrame)
			m_wFrame.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] size pixels of a letter
	//! \param[in] light what is left of white, from 0 to 1
	void Begin(float size, float light)
	{
		m_iCount = 0;
		if (!m_wFrame)
			return;

		m_wFrame.SetColor(new Color(light, light, light, 1));
		if (size == m_fSize)
			return;

		m_fSize = size;
		foreach (TextWidget text : m_aTexts)
		{
			SetSize(text);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y middle as parts of the picture, from the upper left corner
	void Add(string name, float x, float y)
	{
		if (!m_wFrame)
			return;

		if (m_iCount >= m_aTexts.Count())
			AddText();

		TextWidget text = m_aTexts[m_iCount];
		if (m_aShown[m_iCount] != name)
		{
			m_aShown[m_iCount] = name;
			text.SetText(name);
		}

		FrameSlot.SetAnchorMin(text, x, y);
		FrameSlot.SetAnchorMax(text, x, y);
		text.SetVisible(true);
		m_iCount++;
	}

	//------------------------------------------------------------------------------------------------
	//! What was there before and is not any more has to go
	void End()
	{
		for (int i = m_iCount; i < m_aTexts.Count(); i++)
		{
			m_aTexts[i].SetVisible(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddText()
	{
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.INHERIT_COLOR | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		TextWidget text = TextWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.TextWidgetTypeID, flags, Color.White, 0, m_wFrame));
		text.SetFont(FONT);
		FrameSlot.SetAlignment(text, 0.5, 0.5);
		FrameSlot.SetSizeToContent(text, true);
		SetSize(text);
		m_aTexts.Insert(text);
		m_aShown.Insert(string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetSize(notnull TextWidget text)
	{
		float size = GetGame().GetWorkspace().DPIUnscale(m_fSize);
		text.SetExactFontSize(size);
		text.SetOutline(Math.Max(size * EDGE, 1), 0xFF000000);
	}
}
