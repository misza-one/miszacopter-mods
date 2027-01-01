//! One page of a screen in the cockpit. Around it stand the words for the buttons in the frame, in the order of the
//! real Ka-52: the upper ones call the pages, the others belong to the page.
class RIS_ScreenPage : RIS_LinePicture
{
	//! Upper buttons of the pages there are
	static const int NAVIGATION = 1;
	static const int SYSTEMS = 2;
	static const int DEFENCE = 4;
	static const int RADAR = 5;
	static const int CAMERA = 6;

	//! Those that only the AH-64D has
	static const int WEAPONS = 7;
	static const int FLIGHT = 8;

	//! The pages in the order in which a key goes through them
	protected static const ref array<int> ORDER = {NAVIGATION, SYSTEMS, DEFENCE, RADAR, CAMERA};

	//! Number of the button for the brightness of all screens, on every page the same. The real frames have knobs.
	static const int BRIGHTNESS = 26;

	//! Seconds for which the brightness stands beside its button after it was changed, and for which the word at a button
	//! shows that it was pressed
	protected static const float NEWS = 2;
	protected static const float PRESSED = 0.25;

	//! Part of the whole zoom for one press of a button and for one notch of the wheel
	protected static const float PRESS = 0.15;
	protected static const float NOTCH = 0.05;

	//! The words at the upper buttons, and what the player reads there. Those without a hint do nothing in the game.
	protected static const string NAMES = "nlT|HBg|OBO|bKC|bKO|PlC|OnC";
	protected static ref array<string> s_aNames;
	protected static const string HINTS = "|Page: Map|Page: Systems||Page: Defence|Page: Radar|Page: Camera";
	protected static ref array<string> s_aHints;

	protected static const vector WHITE = "215 225 215";
	protected static const vector GREEN = "60 230 100";
	protected static const vector DARK_GREEN = "20 100 46";
	protected static const vector YELLOW = "255 220 60";
	protected static const vector RED = "255 0 0";
	protected static const vector GREY = "72 80 74";

	//! The marks of the crew. A screen glows, and that turns every other red into pink.
	protected static const vector SCREEN_HOSTILE = "255 0 0";
	protected static const vector SCREEN_OWN = "0 50 255";
	protected static const vector SCREEN_UNKNOWN = "170 0 255";

	protected static const vector BLACK = "0 0 0";

	// Sizes as parts of the width of the screen
	protected static const float LINE = 0.0045;
	protected static const float LABEL = 0.024;
	protected static const float SIDE_LABEL = 0.028;
	protected static const float CLOCK = 0.016;
	protected static const float LETTER = 0.04;
	protected static const float EDGE = 0.042;
	protected static const float UPPER_EDGE = 0.05;
	protected static const float BUTTON_STEP_X = 0.1175;
	protected static const float BUTTON_STEP_Y = 0.107;

	//! Pixels
	protected float m_fHeight;

	//! Numbers of the button the player looks at, and of the one they have just pressed, -1 for none
	int m_iLooked = -1;
	protected int m_iPressed = -1;

	//! Seconds for which that still shows
	protected float m_fPressed;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetNames()
	{
		if (!s_aNames)
			s_aNames = RIS_Table.Split(NAMES);

		return s_aNames;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetHints()
	{
		if (!s_aHints)
			s_aHints = RIS_Table.Split(HINTS);

		return s_aHints;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the player reads at an upper button, empty when it does nothing
	static string GetPageHint(int button)
	{
		return GetHints()[button];
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] number of a page
	//! \param[in] step 1 for the one that comes after it, -1 for the one before
	//! \return number of that page
	static int GetNext(int number, int step)
	{
		int count = ORDER.Count();
		return ORDER[(ORDER.Find(number) + step + count) % count];
	}

	//------------------------------------------------------------------------------------------------
	//! The word at that button shows for a moment that it was pressed
	void ShowPressed(int button)
	{
		m_iPressed = button;
		m_fPressed = PRESSED;
	}

	//------------------------------------------------------------------------------------------------
	void UpdatePressed(float passed)
	{
		m_fPressed -= passed;
		if (m_fPressed <= 0)
			m_iPressed = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the upper button that calls this page
	int GetNumber()
	{
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the page this button calls on this page only, -1 for none
	int GetCalledPage(int button)
	{
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the word at one of the other buttons, empty when it does nothing
	protected string GetLabel(int button)
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while what the button stands for is chosen
	protected bool IsChosen(int button)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the player reads at one of the other buttons, empty when it does nothing
	string GetHint(int button)
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	void Press(int button);

	//------------------------------------------------------------------------------------------------
	//! \return true when this page has something to zoom now
	bool HasZoom()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] part 1 for the whole way to the nearest, -1 for the way to the farthest
	//! \return false when this page has nothing to zoom
	bool Zoom(float part)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] part from 0 for the farthest to 1 for the nearest
	void ZoomTo(float part);

	//------------------------------------------------------------------------------------------------
	//! \return true when the wheel changes something at this button or, with the number for that, over the picture
	bool IsDial(int button)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return how far the page is zoomed, from 0 to 1
	float GetTurned()
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] step 1 when the wheel is turned away from the player, otherwise -1
	bool Turn(int step)
	{
		return Zoom(step * NOTCH);
	}

	//------------------------------------------------------------------------------------------------
	//! Puts what lies below the lines into the picture
	//! \param[in] edge part of the picture that stays free above and below
	void Attach(notnull Widget picture, float edge);

	//------------------------------------------------------------------------------------------------
	void Detach();

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the page is on a screen
	void Update(notnull RIS_ScreenState state);

	//------------------------------------------------------------------------------------------------
	//! \param[in] width,height pixels of the screen
	array<ref CanvasWidgetCommand> Paint(notnull RIS_ScreenState state, float width, float height)
	{
		m_fPixels = width;
		m_fHeight = height;
		m_fLight = state.m_fLight;
		m_fLine = Math.Max(LINE * width, 1);
		m_aCommands = {};
		Draw(state);
		DrawFrame(state);
		return m_aCommands;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(notnull RIS_ScreenState state);

	//------------------------------------------------------------------------------------------------
	protected void DrawFrame(notnull RIS_ScreenState state)
	{
		float s = m_fPixels;
		float bottom = m_fHeight - UPPER_EDGE * s;
		AddLine({EDGE * s, UPPER_EDGE * s, s - EDGE * s, UPPER_EDGE * s, s - EDGE * s, bottom, EDGE * s, bottom}, WHITE, true);

		foreach (int i, string name : GetNames())
		{
			vector color = WHITE;
			if (GetHints()[i].IsEmpty())
				color = GREY;

			// The way to the page that tells of missiles and radars, on every screen
			if (i == DEFENCE && state.m_Defence && state.m_Defence.IsIncoming())
				color = RED;
			else if (i == DEFENCE && state.m_Defence && (state.m_Defence.IsAttacked() || state.m_Defence.IsTracked()))
				color = YELLOW;

			WriteLabel(name, i, color, i == GetNumber());
		}

		Write(state.m_sClock, 0.99 * s, 0.035 * s, CLOCK, GREEN, 1);
		for (int button = RIS_ScreenButtons.LOWER; button < RIS_ScreenButtons.LEFT; button++)
		{
			vector shade = WHITE;
			if (GetHint(button).IsEmpty())
				shade = GREY;

			WriteLabel(GetLabel(button), button, shade, IsChosen(button));
		}

		for (int side = RIS_ScreenButtons.LEFT; side < RIS_ScreenButtons.RIGHT + RIS_ScreenButtons.COUNT; side++)
		{
			if (side != BRIGHTNESS)
				WriteDown(GetLabel(side), side, IsChosen(side));
		}

		// Its word is the one on the knob of the real head-up display
		WriteDown("zPK", BRIGHTNESS, false);
		if (state.m_fTime - state.m_fKnobTurned > NEWS)
			return;

		float y = m_fHeight * 0.5 + (BRIGHTNESS - RIS_ScreenButtons.RIGHT - 3) * BUTTON_STEP_Y * s;
		AddBox(s * 0.88, y - 0.03 * s, s * 0.95, y + 0.03 * s, BLACK);
		Write(state.m_iKnob.ToString(), s * 0.915, y + LETTER * s * 0.5, LETTER, WHITE, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! A word above the lower or below the upper buttons
	protected void WriteLabel(string word, int button, vector color, bool isChosen)
	{
		if (word.IsEmpty())
			return;

		float size = LABEL * m_fPixels;
		float y = 0.037 * m_fPixels;
		if (button >= RIS_ScreenButtons.LOWER)
			y = m_fHeight - 0.013 * m_fPixels;

		float x = m_fPixels * (0.5 + (Math.Mod(button, RIS_ScreenButtons.COUNT) - 3) * BUTTON_STEP_X);
		float half = RIS_Strokes.GetWidth(word, size) * 0.5 + size * 0.4;
		if (MarkLabel(x - half, y - size * 1.4, x + half, y + size * 0.4, button, isChosen))
			color = BLACK;

		Write(word, x, y, LABEL, color, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Marks the word of what is chosen with a frame, as the real screens do, and the one whose button was just pressed
	//! \return true when the word has to be dark
	protected bool MarkLabel(float left, float top, float right, float bottom, int button, bool isChosen)
	{
		bool isFilled = button == m_iPressed || isChosen && IsFilled(button);
		if (button == m_iPressed)
			AddBox(left, top, right, bottom, YELLOW);
		else if (isFilled)
			AddBox(left, top, right, bottom, GREEN);
		else if (isChosen)
			AddLine({left, top, right, top, right, bottom, left, bottom}, WHITE, true);

		// The same colour as the light around the button itself
		float room = m_fLine;
		if (button == m_iLooked)
			AddLine({left - room, top - room, right + room, top - room, right + room, bottom + room, left - room, bottom + room}, YELLOW, true);

		return isFilled;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the word of this button is filled while it is chosen, and not just framed
	protected bool IsFilled(int button)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A word beside the left or the right buttons, one letter below the other
	protected void WriteDown(string word, int button, bool isChosen)
	{
		int count = word.Length();
		if (count == 0)
			return;

		float size = SIDE_LABEL * m_fPixels;
		float step = size * 1.2;
		float x = 0.0215 * m_fPixels;
		if (button >= RIS_ScreenButtons.RIGHT)
			x = m_fPixels - x;

		float y = m_fHeight * 0.5 + (Math.Mod(button, RIS_ScreenButtons.COUNT) - 3) * BUTTON_STEP_Y * m_fPixels - (count - 1) * step * 0.5;
		vector color = WHITE;
		if (MarkLabel(x - size * 0.7, y - size * 0.75, x + size * 0.7, y + (count - 1) * step + size * 0.75, button, isChosen))
			color = BLACK;

		for (int i = 0; i < count; i++)
		{
			Write(word[i], x, y + i * step + size * 0.5, SIDE_LABEL, color, 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected vector GetMarkColor(RIS_EMark mark, vector otherwise)
	{
		switch (mark)
		{
			case RIS_EMark.UNKNOWN: return SCREEN_UNKNOWN;
			case RIS_EMark.HOSTILE: return SCREEN_HOSTILE;
			case RIS_EMark.OWN: return SCREEN_OWN;
		}

		return otherwise;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place pixels from the upper left corner of the screen
	//! \return false when a mark there would lie on the frame
	protected bool IsInside(vector place)
	{
		float edge = UPPER_EDGE * m_fPixels;
		return place[0] > edge && place[0] < m_fPixels - edge && place[1] > edge && place[1] < m_fHeight - edge;
	}

	//------------------------------------------------------------------------------------------------
	//! A filled rectangle. The game complains about one without a size.
	protected void AddBox(float left, float top, float right, float bottom, vector color)
	{
		if (right - left < 0.5 || bottom - top < 0.5)
			return;

		AddArea({left, top, right, top, right, bottom, left, bottom}, color);
	}

	//------------------------------------------------------------------------------------------------
	//! Makes everything darker that lies below the lines, as the picture of a camera. The colour of its widget cannot do that to heat.
	//! \param[in] part how black, from 0 to 1
	protected void AddShade(float part)
	{
		int alpha = part * 255;
		PolygonDrawCommand shade = new PolygonDrawCommand();
		shade.m_Vertices = {0, 0, m_fPixels, 0, m_fPixels, m_fHeight, 0, m_fHeight};
		shade.m_iColor = alpha << 24;
		m_aCommands.Insert(shade);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddArea(notnull array<float> corners, vector color)
	{
		int red = color[0] * m_fLight;
		int green = color[1] * m_fLight;
		int blue = color[2] * m_fLight;
		PolygonDrawCommand area = new PolygonDrawCommand();
		area.m_Vertices = corners;
		area.m_iColor = 0xFF000000 | red << 16 | green << 8 | blue;
		m_aCommands.Insert(area);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] from,to degrees from the upward line, clockwise
	protected void AddArc(float x, float y, float radius, float from, float to, vector color)
	{
		array<float> corners = {};
		int steps = Math.Max(Math.Ceil((to - from) / 10), 1);
		for (int i = 0; i <= steps; i++)
		{
			float angle = (from + (to - from) * i / steps) * Math.DEG2RAD;
			corners.Insert(x + Math.Sin(angle) * radius);
			corners.Insert(y - Math.Cos(angle) * radius);
		}

		AddLine(corners, color);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] angle degrees from the upward line, clockwise
	//! \param[in] from,to pixels from the middle
	protected void AddRay(float x, float y, float angle, float from, float to, vector color)
	{
		float right = Math.Sin(angle * Math.DEG2RAD);
		float down = -Math.Cos(angle * Math.DEG2RAD);
		AddLine({x + right * from, y + down * from, x + right * to, y + down * to}, color);
	}
}
