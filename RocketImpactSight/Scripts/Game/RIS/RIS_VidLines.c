//! The page VIDEO of the pilot in the AH-64D: the picture of the sight (TADS), its symbols green, and the words at the keys on black.
//! Those that do nothing now are dim: while somebody sits at the sight it is theirs, and the pilot only looks on.
class RIS_VidLines : RIS_TadsLines
{
	//! Middles of the keys: the upper ones from the left, the others from above
	protected static const float AHEAD_X = 314;
	protected static const float HEAD_X = 571;
	protected static const float SIGHT_X = 768;
	protected static const float HEAT_Y = 214;
	protected static const float TELEVISION_Y = 309;
	protected static const float TRACK_Y = 417;
	protected static const float KEYS_X = 972;

	//! The black field with the three views: its corner, where its letters stand, and from one to the next
	protected static const float VIEWS_TOP = 165;
	protected static const float VIEWS_END = 492;
	protected static const float VIEWS_SIDE = 82;
	protected static const float VIEWS_X = 40;
	protected static const float VIEWS_Y = 220;
	protected static const float VIEWS_STEP = 108.5;
	protected static const string VIEWS = "WNZ";
	protected static const string VIEWS_WORD = "VIEW";

	//! What the player has chosen: a way of RIS_NoseCamera, and the number of the view, -1 for one between them
	int m_iWay;
	int m_iView = -1;

	//! True while somebody sits at the sight, and where the server allows the picture of the heat
	bool m_bTaken;
	bool m_bHasHeat;

	//------------------------------------------------------------------------------------------------
	void RIS_VidLines(notnull RIS_NoseCamera camera)
	{
		m_vInk = BRIGHT;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] align as in Text
	protected void Word(string word, float x, float y, vector color, int align = 0)
	{
		float wide = RIS_LatinStrokes.GetWidth(word, SMALL);
		float left = x - wide * (align + 1) * 0.5;
		Box(left - 5, y - SMALL * 0.5 - 5, left + wide + 5, y + SMALL * 0.5 + 5, vector.Zero, true);
		Text(word, x, y, SMALL, color, align);
	}

	//------------------------------------------------------------------------------------------------
	//! With a frame when it is chosen
	protected void Key(string word, float x, float y, bool isChosen, vector color, int align = 0)
	{
		if (isChosen)
			Boxed(word, x, y, color, align);
		else
			Word(word, x, y, color, align);
	}

	//------------------------------------------------------------------------------------------------
	override protected void DrawKeys()
	{
		vector color = BRIGHT;
		if (m_bTaken)
			color = DIM;

		Key("AHEAD", AHEAD_X, UPPER, !m_bTaken && m_iWay == RIS_NoseCamera.AHEAD, color);
		Key("HEAD", HEAD_X, UPPER, !m_bTaken && m_iWay == RIS_NoseCamera.OBSERVE, color);
		Key("TADS", SIGHT_X, UPPER, m_bTaken || m_iWay == RIS_NoseCamera.TRACK, BRIGHT);

		vector heat = BRIGHT;
		if (!m_bHasHeat)
			heat = DIM;

		Word("FLIR", KEYS_X, HEAT_Y - 17, heat, 1);
		Key("WHITE", KEYS_X, HEAT_Y + 19, m_bHeat, heat, 1);
		Key("DTV", KEYS_X, TELEVISION_Y, !m_bHeat, BRIGHT, 1);
		Word("TRACK", KEYS_X, TRACK_Y, BRIGHT, 1);
		DrawViews();
		Boxed("VIDEO", 170, UNDER, BRIGHT);
		Cursor(UNDER - 60);
	}

	//------------------------------------------------------------------------------------------------
	//! Their name is written downwards in the frame of the field
	protected void DrawViews()
	{
		float middle = VIEWS_Y + VIEWS_STEP;
		Box(0, VIEWS_TOP, VIEWS_SIDE, VIEWS_END, vector.Zero, true);
		Box(VIEWS_SIDE - 12, middle - 56, VIEWS_SIDE + 12, middle + 56, vector.Zero, true);
		Stroke({0, VIEWS_TOP, VIEWS_SIDE, VIEWS_TOP, VIEWS_SIDE, middle - 60}, BRIGHT, 3);
		Stroke({VIEWS_SIDE, middle + 60, VIEWS_SIDE, VIEWS_END, 0, VIEWS_END}, BRIGHT, 3);
		for (int i = 0; i < 4; i++)
		{
			Text(VIEWS_WORD[i], VIEWS_SIDE, middle + (i - 1.5) * 26, 21, BRIGHT);
		}

		for (int view = 0; view < 3; view++)
		{
			float y = VIEWS_Y + view * VIEWS_STEP;
			if (view == m_iView)
				Boxed(VIEWS[view], VIEWS_X, y, BRIGHT);
			else
				Text(VIEWS[view], VIEWS_X, y, MIDDLE, BRIGHT);
		}
	}
}
