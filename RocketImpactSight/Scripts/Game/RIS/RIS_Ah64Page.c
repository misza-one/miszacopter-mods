//! One page of a multipurpose display (MPD) of the AH-64D. All places and sizes are thousandths of the screen from its upper left
//! corner, y downwards. What does nothing in the game is dim. The colours are not those one sees: the screen glows, and these
//! were measured in the cockpit to look like the real ones.
class RIS_Ah64Page : RIS_ScreenPage
{
	protected static const vector BRIGHT = "0 170 5";
	protected static const vector DIM = "0 25 3";
	protected static const vector AMBER = "255 117 0";
	protected static const vector CYAN = "0 92 255";
	protected static const vector DANGER = "255 0 0";
	protected static const vector PALE = "255 170 170";
	protected static const vector PLAIN = "165 170 165";

	//! Width of a common line, heights of letters, and of those in windows
	protected static const float THIN = 3.4;
	protected static const float SMALL = 23;
	protected static const float MIDDLE = 25;

	//! Upper and lower words
	protected static const float UPPER = 50;
	protected static const float UNDER = 952;

	//! Seconds for one flash, and part of the light that is left of something that has gone. A screen glows, so for a target that shall
	//! look half as bright a colour has to be much darker.
	protected static const float FLASH = 0.4;
	protected static const float GONE = 0.5;
	protected static const float OLD = 0.14;
	protected static const float EMPTY = 0.05;

	//! Pixels for one thousandth, and what is left of all colours now
	protected float m_fScale = 1;
	protected float m_fFade = 1;

	//! Knots for one metre a second, and knots below which there is no time to the target
	protected static const float KNOTS = 1.943844;
	protected static const float SLOW = 5;

	protected HelicopterControllerComponent m_Engines;

	//! Knows the point the crew flies to
	protected SCR_HelicopterControllerComponent m_Crew;

	//------------------------------------------------------------------------------------------------
	override array<ref CanvasWidgetCommand> Paint(notnull RIS_ScreenState state, float width, float height)
	{
		m_fPixels = width;
		m_fHeight = height;
		m_fLight = state.m_fLight;
		m_fScale = width / 1000;
		m_fFade = 1;
		m_aCommands = {};
		if (IsPowered(state))
			Draw(state);
		else
			Darken();

		return m_aCommands;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to hide all of the page, also what a page has above its lines
	protected void Darken()
	{
		Box(0, 0, 1000, 1000, vector.Zero, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the generators run, before that the screens are dark
	protected bool IsPowered(notnull RIS_ScreenState state)
	{
		if (!m_Engines)
			m_Engines = HelicopterControllerComponent.Cast(state.m_Vehicle.FindComponent(HelicopterControllerComponent));

		return !m_Engines || m_Engines.IsEngineOn();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsFlash(notnull RIS_ScreenState state)
	{
		return Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	protected int GetColor(vector color)
	{
		float light = m_fLight * m_fFade;
		int red = color[0] * light;
		int green = color[1] * light;
		int blue = color[2] * light;
		return 0xFF000000 | red << 16 | green << 8 | blue;
	}

	//------------------------------------------------------------------------------------------------
	protected void Scale(notnull array<float> corners)
	{
		foreach (int i, float corner : corners)
		{
			corners[i] = corner * m_fScale;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Stroke(notnull array<float> corners, vector color, float width = THIN, bool isClosed = false)
	{
		Scale(corners);
		LineDrawCommand line = new LineDrawCommand();
		line.m_Vertices = corners;
		line.m_iColor = GetColor(color);
		line.m_fWidth = Math.Max(width * m_fScale, 1);
		line.m_bShouldEnclose = isClosed;
		m_aCommands.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	protected void Fill(notnull array<float> corners, vector color)
	{
		Scale(corners);
		PolygonDrawCommand area = new PolygonDrawCommand();
		area.m_Vertices = corners;
		area.m_iColor = GetColor(color);
		m_aCommands.Insert(area);
	}

	//------------------------------------------------------------------------------------------------
	protected void Box(float left, float top, float right, float bottom, vector color, bool isFilled = false, float width = THIN)
	{
		if (isFilled)
			Fill({left, top, right, top, right, bottom, left, bottom}, color);
		else
			Stroke({left, top, right, top, right, bottom, left, bottom}, color, width, true);
	}

	//------------------------------------------------------------------------------------------------
	//! A black window with round corners and a frame
	protected void Window(float left, float top, float right, float bottom, vector color, vector filling = vector.Zero, float radius = 12)
	{
		array<float> corners = {};
		for (int i = 0; i < 4; i++)
		{
			float x = right - radius;
			float y = bottom - radius;
			if (i > 1)
				x = left + radius;

			if (i == 0 || i == 3)
				y = top + radius;

			for (int k = 0; k < 4; k++)
			{
				float angle = (i * 90 - 90 + k * 30) * Math.DEG2RAD;
				corners.Insert(x + Math.Cos(angle) * radius);
				corners.Insert(y + Math.Sin(angle) * radius);
			}
		}

		array<float> area = {};
		area.Copy(corners);
		Fill(area, filling);
		Stroke(corners, color, THIN, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] from,to degrees from above, clockwise
	protected void Circle(float x, float y, float radius, vector color, float width = THIN, float from = 0, float to = 360, bool isFilled = false)
	{
		array<float> corners = {};
		int steps = Math.Max(Math.Round((to - from) / 360 * Math.Max(16, radius * 0.3)), 6);
		bool isWhole = to - from >= 360;
		int count = steps;
		if (!isWhole)
			count++;

		for (int i = 0; i < count; i++)
		{
			float angle = (from + (to - from) * i / steps) * Math.DEG2RAD;
			corners.Insert(x + Math.Sin(angle) * radius);
			corners.Insert(y - Math.Cos(angle) * radius);
		}

		if (isFilled)
			Fill(corners, color);
		else
			Stroke(corners, color, width, isWhole);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] angle degrees from above, clockwise
	//! \param[in] from,to distances from x and y
	protected void Dashes(float x, float y, float angle, float from, float to, vector color, float width)
	{
		float right = Math.Sin(angle * Math.DEG2RAD);
		float down = -Math.Cos(angle * Math.DEG2RAD);
		for (float at = from; at < to; at += 19)
		{
			float end = Math.Min(at + 11, to);
			Stroke({x + right * at, y + down * at, x + right * end, y + down * end}, color, width);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] y middle of the letters
	//! \param[in] align -1 when x is the left end of the word, 0 its middle, 1 its right end
	//! \param[in] width of the lines, 0 for the usual one
	//! \return width of the word
	protected float Text(string word, float x, float y, float height, vector color, int align = 0, float width = 0)
	{
		float wide = RIS_LatinStrokes.GetWidth(word, height);
		if (width <= 0)
			width = Math.Max(height * 0.125, 2.4);

		array<ref array<float>> strokes = RIS_LatinStrokes.Write(word, x - wide * (align + 1) * 0.5, y + height * 0.5, height);
		foreach (array<float> stroke : strokes)
		{
			Stroke(stroke, color, width);
		}

		return wide;
	}

	//------------------------------------------------------------------------------------------------
	//! What is chosen stands in a frame
	protected void Boxed(string word, float x, float y, vector color, int align = 0)
	{
		float wide = RIS_LatinStrokes.GetWidth(word, SMALL);
		float left = x - wide * (align + 1) * 0.5;
		Box(left - 6, y - SMALL * 0.5 - 6, left + wide + 6, y + SMALL * 0.5 + 6, vector.Zero, true);
		Box(left - 6, y - SMALL * 0.5 - 6, left + wide + 6, y + SMALL * 0.5 + 6, color, false, 3);
		Text(word, x, y, SMALL, color, align);
	}

	//------------------------------------------------------------------------------------------------
	//! A word and below it what is chosen
	protected void Choice(string word, string chosen, float x, float y, vector color, int align = 0)
	{
		Text(word, x, y - 17, SMALL, color, align);
		Boxed(chosen, x, y + 19, color, align);
	}

	//------------------------------------------------------------------------------------------------
	//! A word that calls another page has an arrow above it
	protected void Leads(string word, float x, float y, vector color, int align = 0)
	{
		float wide = Text(word, x, y, SMALL, color, align);
		float left = x - wide * (align + 1) * 0.5;
		float top = y - SMALL * 0.5 - 9;
		Stroke({left - 1, top, left + wide + 1, top}, color, 2.8);
		Stroke({left + wide - 10, top - 5, left + wide + 1, top, left + wide - 10, top + 5}, color, 2.8);
	}

	//------------------------------------------------------------------------------------------------
	//! A number in a window of its own, like the heading
	protected void Number(string word, float x, float y, float width = 84, float height = MIDDLE)
	{
		Window(x - width * 0.5, y - 21, x + width * 0.5, y + 21, BRIGHT, vector.Zero, 13);
		Text(word, x, y, height, BRIGHT);
	}

	//------------------------------------------------------------------------------------------------
	//! Around the target of the other one of the crew: corners, when the player has chosen something else, and below them who it is, the
	//! pilot (PLT) or the gunner (CPG). The real one shows only the line of sight of the other, this is after the pages of the Ka-52.
	protected void DrawOther(notnull RIS_ScreenState state, float x, float y, bool isSame)
	{
		string word = "CPG";
		if (state.m_bIsGunner)
			word = "PLT";

		Text(word, x, y + 54, 20, AMBER);
		for (int right = -1; right <= 1 && !isSame; right += 2)
		{
			for (int down = -1; down <= 1; down += 2)
			{
				float cornerX = x + right * 34;
				float cornerY = y + down * 34;
				Stroke({cornerX - right * 14, cornerY, cornerX, cornerY, cornerX, cornerY - down * 14}, AMBER, 4);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! 180 degrees of the horizon
	//! \param[in] heading degrees from north in the middle
	//! \param[in] y line on which the marks stand
	//! \param[in] half half the width of the scale
	//! \param[in] hasArrow true for an arrow below its middle
	protected void DrawTape(float heading, float y, float half, vector color, bool hasArrow = true)
	{
		int first = Math.Ceil((heading - 90) / 10);
		for (int i = first; i * 10 <= heading + 90; i++)
		{
			float x = 500 + (i * 10 - heading) / 90 * half;
			int tens = (i + 72) % 36;
			float high = 9;
			if (tens % 3 == 0)
				high = 15;

			Stroke({x, y, x, y - high}, color, 3);
			if (tens % 3 != 0 || Math.AbsFloat(x - 500) < 46)
				continue;

			string word = tens.ToString();
			if (tens % 9 == 0)
				word = "NESW".Substring(tens / 9, 1);

			Text(word, x, y - 32, 21, color);
		}

		Text(GetThree(heading), 500, y - 34, 30, color);
		if (!hasArrow)
			return;

		Stroke({500, y + 4, 500, y + 34}, color, 4);
		Stroke({491, y + 14, 500, y + 3, 509, y + 14}, color, 4);
	}

	//------------------------------------------------------------------------------------------------
	//! The own helicopter with its nose above: a circle with a dot, the tail and its rotor
	protected void OwnShip(float x, float y, float size)
	{
		Circle(x, y, 20 * size, CYAN, 6.5 * size);
		Circle(x, y, 4.5 * size, CYAN, 0, 0, 360, true);
		Stroke({x, y + 20 * size, x, y + 50 * size}, CYAN, 7.2 * size);
		Stroke({x, y + 40 * size, x - 12 * size, y + 40 * size, x - 12 * size, y + 49 * size, x, y + 49 * size}, CYAN, 5.2 * size);
	}

	//------------------------------------------------------------------------------------------------
	//! The cursor of the display, which rests in its corner
	protected void Cursor(float y = 930)
	{
		float x = 66;
		Circle(x, y, 15, BRIGHT, 4);
		for (int angle = 45; angle < 360; angle += 90)
		{
			float right = Math.Sin(angle * Math.DEG2RAD);
			float down = -Math.Cos(angle * Math.DEG2RAD);
			Stroke({x + right * 15, y + down * 15, x + right * 46, y + down * 46}, BRIGHT, 4);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] mark what the crew takes a target for
	override protected vector GetMarkColor(RIS_EMark mark, vector otherwise)
	{
		switch (mark)
		{
			case RIS_EMark.HOSTILE: return DANGER;
			case RIS_EMark.UNKNOWN: return PLAIN;
			case RIS_EMark.OWN: return CYAN;
		}

		return otherwise;
	}

	//------------------------------------------------------------------------------------------------
	//! A target that is only a place: from the map, or one that is remembered
	protected void DrawPlace(float x, float y)
	{
		Circle(x, y, 20, PLAIN, 4);
		Stroke({x - 11, y, x + 11, y}, PLAIN, 4);
		Stroke({x, y - 11, x, y + 11}, PLAIN, 4);
	}

	//------------------------------------------------------------------------------------------------
	//! A window with the name of the target of the crew, how far it is, the own speed over the ground in knots, and the time to it
	//! \param[in] left,top its corner
	//! \param[out] way from the helicopter to there, level
	//! \return false when the crew flies nowhere and has no target, then there is no window
	protected bool DrawWay(notnull RIS_ScreenState state, float left, float top, out vector way)
	{
		string name;
		vector position;
		if (!FindWay(state, name, position))
			return false;

		way = position - state.m_Vehicle.GetOrigin();
		way[1] = 0;
		float distance = way.Length();
		float knots = Math.AbsFloat(state.m_Flight.m_fGroundSpeed) / 3.6 * KNOTS;
		Window(left, top, left + 236, top + 88, BRIGHT);
		Text(name, left + 14, top + 24, MIDDLE, BRIGHT, -1);
		Text(GetTenths(distance) + "KM", left + 222, top + 24, MIDDLE, BRIGHT, 1);
		Text(Math.Round(knots).ToString(), left + 42, top + 64, MIDDLE, BRIGHT, -1);
		string time = "-:--";
		if (knots > SLOW)
		{
			int seconds = Math.Round(distance / knots * KNOTS);
			if (seconds < 6000)
				time = (seconds / 60).ToString() + ":" + (seconds % 60).ToString(2);
		}

		Text(time, left + 222, top + 64, MIDDLE, BRIGHT, 1);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The point the crew has chosen to fly to, or else the target
	//! \param[out] name what the page calls it
	protected bool FindWay(notnull RIS_ScreenState state, out string name, out vector position)
	{
		vector from;
		int number;
		SCR_HelicopterControllerComponent crew = GetCrew(state);
		if (crew)
			number = crew.RIS_GetPoint(position, from);

		if (number > 0)
		{
			name = "W" + number.ToString(2);
			return true;
		}

		if (!state.m_Radar || !state.m_Radar.GetAim(position))
			return false;

		name = state.m_Radar.GetSourceWord();
		RIS_RadarContact target = state.m_Radar.GetTarget(position);
		if (target && state.m_Radar.GetMark(target.m_Id) != RIS_EMark.NONE)
			name = "T" + state.m_Radar.GetMarkNumber(target.m_Id).ToString(2);

		state.m_Radar.GetAim(position);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_HelicopterControllerComponent GetCrew(notnull RIS_ScreenState state)
	{
		if (!m_Crew)
			m_Crew = SCR_HelicopterControllerComponent.Cast(state.m_Vehicle.FindComponent(SCR_HelicopterControllerComponent));

		return m_Crew;
	}

	//------------------------------------------------------------------------------------------------
	//! \return kilometres with one digit behind the point
	protected static string GetTenths(float metres)
	{
		int tenths = Math.Round(metres / 100);
		return (tenths / 10).ToString() + "." + (tenths % 10).ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees, always with three digits
	protected static string GetThree(float degrees)
	{
		int whole = Math.Round(degrees + 720);
		string text = (whole % 360).ToString();
		while (text.Length() < 3)
		{
			text = "0" + text;
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from the nose to that place, clockwise
	protected static float GetBearing(notnull RIS_ScreenState state, vector place)
	{
		vector way = place - state.m_Vehicle.GetOrigin();
		return Math.Repeat(Math.Atan2(way[0], way[2]) * Math.RAD2DEG - state.m_Flight.m_fHeading, 360);
	}
}
