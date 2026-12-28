//! The map with the helicopter in the middle, north above, what the radar has found, and the target of the player, with a
//! line to it. That of the other one of the crew is yellow with a word beside it. The
//! helicopter is a white aeroplane in a light blue ring, whose distance stands beside it, like on the real page.
class RIS_MapPage : RIS_TargetPage
{
	protected static const int NEARER_BUTTON = 16;
	protected static const int SCALE_BUTTON = 17;
	protected static const int FARTHER_BUTTON = 18;

	//! Metres of ground from the left to the right edge, at most and at least
	protected static const float WIDEST = 20000;
	protected static const float NARROWEST = 2000;

	//! Metres to the ring around the helicopter: the longest of these that is not longer than this part of the ground from
	//! the left to the right
	protected static const ref array<int> RINGS = {500, 1000, 2500, 5000};
	protected static const float RING_PART = 0.27;

	//! Width of a dark edge, in widths of the line in it. And of the lines of the helicopter and of the edge around them, in
	//! widths of a common line.
	protected static const float EDGES = 3;
	protected static const float BODY = 2.6;
	protected static const float RIM = 1.6;
	protected static const vector BLUE = "120 205 255";

	// Edges of the map as parts of the width of the screen
	protected static const float LEFT_EDGE = 0.045;
	protected static const float TOP_EDGE = 0.053;

	//! How much of the map stays under the shade, by day and at night
	protected static const float DAY_LIGHT = 0.42;
	protected static const float NIGHT_LIGHT = 0.33;

	//! From 0 for the most ground to 1 for the least
	protected static float s_fZoom = 0.6;

	//! Height of the word beside the target of the other one of the crew, and how far it is from there
	protected static const float OTHER_LETTER = 0.028;
	protected static const float OTHER_SIDE = 0.026;

	protected ref RIS_MapSheet m_Sheet;

	//! Place in the middle of the map
	protected vector m_vMiddle;

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return NAVIGATION;
	}

	//------------------------------------------------------------------------------------------------
	override protected string GetLabel(int button)
	{
		switch (button)
		{
			case NEARER_BUTTON: return "+";
			case SCALE_BUTTON: return "M" + Math.Round(GetGround() * 0.001).ToString();
			case FARTHER_BUTTON: return "-";
		}

		return super.GetLabel(button);
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		switch (button)
		{
			case RIS_ScreenButtons.PICTURE: return "Map: Width " + GetKilometres(GetGround()) + " km";
			case NEARER_BUTTON: return "Map: Zoom In";
			case FARTHER_BUTTON: return "Map: Zoom Out";
		}

		return super.GetHint(button);
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		if (button == NEARER_BUTTON)
			Zoom(PRESS);
		else if (button == FARTHER_BUTTON)
			Zoom(-PRESS);
		else
			super.Press(button);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial(int button)
	{
		return button == NEARER_BUTTON || button == FARTHER_BUTTON || button == RIS_ScreenButtons.PICTURE;
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		return s_fZoom;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasZoom()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool Zoom(float part)
	{
		s_fZoom = Math.Clamp(s_fZoom + part, 0, 1);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres of ground from the left to the right edge
	protected static float GetGround()
	{
		return WIDEST * Math.Pow(NARROWEST / WIDEST, s_fZoom);
	}

	//------------------------------------------------------------------------------------------------
	override void Attach(notnull Widget picture, float edge)
	{
		m_Sheet = new RIS_MapSheet();
		if (!m_Sheet.Create(picture, LEFT_EDGE, edge + TOP_EDGE))
			m_Sheet = null;
	}

	//------------------------------------------------------------------------------------------------
	override void Detach()
	{
		m_Sheet = null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		vector middle;
		if (!m_Sheet || !m_Sheet.Prepare() || !m_Sheet.Show(state.m_Vehicle.GetOrigin(), GetGround(), middle))
			return;

		m_vMiddle = middle;
		float s = m_fPixels;
		AddShade(state);
		vector place = ToPicture(state.m_Vehicle.GetOrigin());
		if (m_Radar)
			AddTargets(state, place);

		vector ahead = state.m_Vehicle.GetTransformAxis(2);
		AddRing(place);
		AddHelicopter(place, ahead);
		AddNote(GetCourse(ahead), 0.5 * s, 0.105 * s, 0, WHITE);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] from the helicopter, in pixels from the upper left corner
	protected void AddTargets(notnull RIS_ScreenState state, vector from)
	{
		FindSymbols();

		// The line of the own target lies under all of them
		float x, y;
		vector position, end;
		RIS_TargetSymbol own = GetOwnSymbol();
		bool hasAim = m_Radar.GetAim(position);
		bool isPlace = hasAim && !own && FindInPicture(position, x, y);
		if (own)
			end = Vector(own.m_fX, own.m_fY, 0);
		else if (isPlace)
			end = Vector(x, y, 0);

		if (own || isPlace)
			AddLine({from[0], from[1], end[0], end[1]}, WHITE);

		// The ages of what is lost must not lie on the word of the other one
		vector others;
		RIS_RadarContact other;
		array<vector> notes = {};
		RIS_TargetSymbol symbol = GetOtherSymbol();
		bool hasOther = m_Radar.GetOtherAim(others, other);
		others = ToPicture(others);
		if (symbol)
			others = Vector(symbol.m_fX, symbol.m_fY, 0);

		if (hasOther)
			notes.Insert(GetOtherNote(others, m_Radar.GetOtherName()));

		DrawSymbols(notes);
		if (hasOther)
			AddOther(state, symbol, others, own);

		if (own && (!m_Radar.IsTargetHidden() || IsLitUp(state.m_fTime)))
			AddFrame(own, WHITE);
		else if (isPlace)
			AddPlace(end, WHITE);

		if (!hasAim)
			return;

		float distance;
		m_Radar.GetBearing(position, distance);
		string note = "cEls " + GetKilometres(distance) + " " + GetCourse(position - state.m_Vehicle.GetOrigin());
		string word = GetMarkWord(m_Radar.GetOwnMark());
		if (!word.IsEmpty())
			note += "  " + word;

		if (m_Radar.GetRecalled())
			note += "  " + m_Radar.GetAimAge();

		AddNote(note, 0.06 * m_fPixels, m_fHeight - 0.07 * m_fPixels, -1, WHITE);
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from north, always with three digits
	protected static string GetCourse(vector way)
	{
		int course = Math.Round(Math.Atan2(way[0], way[2]) * Math.RAD2DEG + 360);
		course = course % 360;
		string text = course.ToString();
		while (text.Length() < 3)
		{
			text = "0" + text;
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! \return pixels from the upper left corner of the screen
	protected vector ToPicture(vector place)
	{
		float scale = m_fPixels * (1 - 2 * LEFT_EDGE) / GetGround();
		return Vector(m_fPixels * 0.5 + (place[0] - m_vMiddle[0]) * scale, m_fHeight * 0.5 - (place[2] - m_vMiddle[2]) * scale, 0);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsInside(vector place)
	{
		float edge = (LEFT_EDGE + 0.02) * m_fPixels;
		return place[0] > edge && place[0] < m_fPixels - edge && place[1] > edge && place[1] < m_fHeight - edge;
	}

	//------------------------------------------------------------------------------------------------
	//! The game's map is made for paper, on a screen it would be blinding
	protected void AddShade(notnull RIS_ScreenState state)
	{
		float light = state.m_fLight * Math.Lerp(NIGHT_LIGHT, DAY_LIGHT, state.m_fDay);
		int shade = 255 * (1 - Math.Clamp(light, 0, 1));
		float edge = LEFT_EDGE * m_fPixels;
		float top = TOP_EDGE * m_fPixels;
		PolygonDrawCommand area = new PolygonDrawCommand();
		area.m_Vertices = {edge, top, m_fPixels - edge, top, m_fPixels - edge, m_fHeight - top, edge, m_fHeight - top};
		area.m_iColor = shade << 24;
		m_aCommands.Insert(area);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool FindInPicture(vector position, out float x, out float y)
	{
		vector place = ToPicture(position);
		x = place[0];
		y = place[1];
		return IsInside(place);
	}

	//------------------------------------------------------------------------------------------------
	//! With a dark edge
	override protected void AddOutline(notnull array<float> corners, vector color, bool closed = false)
	{
		AddEdged(corners, color, closed);
	}

	//------------------------------------------------------------------------------------------------
	//! What the other one of the crew has chosen. For the gunner that of the pilot also has its distance and course, like the
	//! own one.
	//! \param[in] symbol null when it is only a place
	//! \param[in] place pixels from the upper left corner of the screen
	//! \param[in] own symbol of the player's own target. When it is the same, only the word tells it.
	protected void AddOther(notnull RIS_ScreenState state, RIS_TargetSymbol symbol, vector place, RIS_TargetSymbol own)
	{
		string name = m_Radar.GetOtherName();
		vector position;
		RIS_RadarContact contact;
		m_Radar.GetOtherAim(position, contact);
		if (m_Radar.IsGunner())
		{
			float distance;
			m_Radar.GetBearing(position, distance);
			string note = name + " " + GetKilometres(distance) + " " + GetCourse(position - state.m_Vehicle.GetOrigin());
			AddNote(note, 0.06 * m_fPixels, m_fHeight - 0.13 * m_fPixels, -1, YELLOW);
		}

		if (!symbol && !IsInside(place))
			return;

		if (!symbol)
			AddPlace(place, YELLOW);
		else if (symbol != own)
			AddFrame(symbol, YELLOW);

		float size = OTHER_LETTER * m_fPixels;
		vector middle = GetOtherNote(place, name);
		vector half = Vector(RIS_Strokes.GetWidth(name, size) * 0.5 + size * 0.3, size * 0.8, 0);
		AddBox(middle[0] - half[0], middle[1] - half[1], middle[0] + half[0], middle[1] + half[1], BLACK);
		Write(name, middle[0], middle[1] + size * 0.5, OTHER_LETTER, YELLOW, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \return middle of the word beside that place, in pixels like the place
	protected vector GetOtherNote(vector place, string name)
	{
		float away = OTHER_SIDE * m_fPixels + RIS_Strokes.GetWidth(name, OTHER_LETTER * m_fPixels) * 0.5 + OTHER_LETTER * 0.3 * m_fPixels;
		vector middle = place + Vector(away, 0, 0);
		if (IsInside(middle + Vector(away - OTHER_SIDE * m_fPixels, 0, 0)))
			return middle;

		return place - Vector(away, 0, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! A target that is only a place on the ground looks like the target on the glass: a circle with a cross
	protected void AddPlace(vector place, vector color)
	{
		float size = 0.021 * m_fPixels;
		array<float> corners = {};
		for (int angle = 0; angle < 360; angle += 30)
		{
			corners.Insert(place[0] + Math.Sin(angle * Math.DEG2RAD) * size);
			corners.Insert(place[1] - Math.Cos(angle * Math.DEG2RAD) * size);
		}

		// Dark behind the cross, so that it does not get lost on the map
		AddBox(place[0] - size * 0.75, place[1] - size * 0.75, place[0] + size * 0.75, place[1] + size * 0.75, BLACK);
		AddEdged(corners, color, true);
		size *= 0.55;
		AddLine({place[0] - size, place[1], place[0] + size, place[1]}, color);
		AddLine({place[0], place[1] - size, place[0], place[1] + size}, color);
	}

	//------------------------------------------------------------------------------------------------
	//! It tells the distances on the map, and where to look for the helicopter
	protected void AddRing(vector place)
	{
		int distance = RINGS[0];
		foreach (int ring : RINGS)
		{
			if (ring <= GetGround() * RING_PART)
				distance = ring;
		}

		float radius = distance * m_fPixels * (1 - 2 * LEFT_EDGE) / GetGround();
		array<float> corners = {};
		for (int angle = 0; angle < 360; angle += 10)
		{
			corners.Insert(place[0] + Math.Sin(angle * Math.DEG2RAD) * radius);
			corners.Insert(place[1] - Math.Cos(angle * Math.DEG2RAD) * radius);
		}

		AddEdged(corners, BLUE, true);
		AddNote(GetKilometres(distance), place[0] + radius * 0.74, place[1] + radius * 0.74 + 0.03 * m_fPixels, -1, WHITE);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] ahead direction of the nose
	protected void AddHelicopter(vector place, vector ahead)
	{
		vector nose = Vector(ahead[0], -ahead[2], 0);
		nose.Normalize();
		vector wing = Vector(-nose[1], nose[0], 0);

		// The edge has to be all around
		float line = m_fLine;
		m_fLine = line * (BODY + 2 * RIM);
		AddPlane(place, nose, wing, line * RIM, BLACK);
		m_fLine = line * BODY;
		AddPlane(place, nose, wing, 0, WHITE);
		m_fLine = line;
	}

	//------------------------------------------------------------------------------------------------
	//! The body, the wing and the tail
	//! \param[in] more how much longer each line is at both ends
	protected void AddPlane(vector place, vector nose, vector wing, float more, vector color)
	{
		float s = m_fPixels;
		AddPart(place, nose * (0.042 * s + more), color);
		AddPart(place + nose * 0.008 * s, wing * (0.038 * s + more), color);
		AddPart(place - nose * 0.036 * s, wing * (0.016 * s + more), color);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPart(vector middle, vector half, vector color)
	{
		vector from = middle - half;
		vector to = middle + half;
		AddLine({from[0], from[1], to[0], to[1]}, color);
	}

	//------------------------------------------------------------------------------------------------
	//! With a dark edge, because the map behind it can be light
	protected void AddEdged(notnull array<float> corners, vector color, bool closed = false)
	{
		float line = m_fLine;
		m_fLine = line * EDGES;
		AddLine(corners, BLACK, closed);
		m_fLine = line;
		AddLine(corners, color, closed);
	}

	//------------------------------------------------------------------------------------------------
	//! Words on a black ground
	protected void AddNote(string note, float x, float y, int align, vector color)
	{
		float size = 0.032 * m_fPixels;
		float room = size * 0.4;
		float width = RIS_Strokes.GetWidth(note, size);
		float left = x - width * (align + 1) * 0.5;
		AddBox(left - room, y - size - room, left + width + room, y + room, BLACK);
		Write(note, x, y, 0.032, color, align);
	}
}
