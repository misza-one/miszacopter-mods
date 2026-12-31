//! The map with the helicopter in the middle, north above, what the radar has found, and the target of the player, with a
//! line to it. That of the other one of the crew is yellow with a word beside it. The
//! helicopter is a white aeroplane in a light blue ring, whose distance stands beside it, like on the real page.
//! Below the targets lies what the paper map of the player shows. That and the buttons for it are an addition.
class RIS_MapPage : RIS_TargetPage
{
	protected static const int NEARER_BUTTON = 16;
	protected static const int SCALE_BUTTON = 17;
	protected static const int FARTHER_BUTTON = 18;

	//! These switch what comes from the paper map
	protected static const int POINTS_BUTTON = 10;
	protected static const int TEAM_BUTTON = 11;
	protected static const int GROUP_BUTTON = 12;
	protected static const int TASKS_BUTTON = 24;
	protected static const int NAMES_BUTTON = 22;

	//! And this one whether the paper maps of the own side show what the crew has marked
	protected static const int SHARE_BUTTON = 19;

	//! Names stand there only with less ground than this from the left to the right, in metres. Their size is a part of the
	//! width of the screen.
	protected static const float NAMES_GROUND = 12500;
	protected static const float NAME = 0.032;
	protected static const float LETTER_WIDTH = 0.5;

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

	//! How much larger than the page the picture of the map is, so that it can move with the helicopter between two of them
	protected static const float LARGER = 1.08;

	protected ref RIS_TurnedMap m_Sheet;
	protected ref RIS_MapPoints m_Points = new RIS_MapPoints();
	protected ref RIS_MapSymbols m_Symbols;
	protected ref RIS_MapNames m_Names;

	//! What lies on the map now, and where the distance of the ring stands, in pixels from the upper left corner
	protected ref array<ref RIS_MapPoint> m_aPoints = {};
	protected vector m_vRingNote;

	//! Pictures of the paper map that were needed before, by their set and name. Null for one that is not there.
	protected ref map<string, ref ImageDrawCommand> m_mImages = new map<string, ref ImageDrawCommand>();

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
			case POINTS_BUTTON: return "TqK";
			case TEAM_BUTTON: return "METKi";
			case GROUP_BUTTON: return "gPyn";
			case TASKS_BUTTON: return "3Adq";
			case NAMES_BUTTON: return "HA3B";
			case SHARE_BUTTON: return "nPd";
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
			case POINTS_BUTTON: return GetLayerHint(RIS_EMapLayer.POINTS, "Bases and Spawn Points");
			case TEAM_BUTTON: return GetLayerHint(RIS_EMapLayer.TEAM, "Marks of the Team");
			case GROUP_BUTTON: return GetLayerHint(RIS_EMapLayer.GROUP, "Squads");
			case TASKS_BUTTON: return GetLayerHint(RIS_EMapLayer.TASKS, "Tasks");
			case NAMES_BUTTON: return GetLayerHint(RIS_EMapLayer.NAMES, "Names of Places");
			case SHARE_BUTTON: return GetShareHint();
		}

		return super.GetHint(button);
	}

	//------------------------------------------------------------------------------------------------
	protected string GetShareHint()
	{
		if (!m_Radar)
			return string.Empty;

		if (m_Radar.IsSharing())
			return "Marks: Hide from the Maps of the Team";

		return "Marks: Show on the Maps of the Team";
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetLayerHint(RIS_EMapLayer layer, string name)
	{
		if (RIS_MapPoints.IsShown(layer))
			return "Map: Hide " + name;

		return "Map: Show " + name;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the layer that this button switches, -1 for another button
	protected static int GetLayer(int button)
	{
		switch (button)
		{
			case POINTS_BUTTON: return RIS_EMapLayer.POINTS;
			case TEAM_BUTTON: return RIS_EMapLayer.TEAM;
			case GROUP_BUTTON: return RIS_EMapLayer.GROUP;
			case TASKS_BUTTON: return RIS_EMapLayer.TASKS;
			case NAMES_BUTTON: return RIS_EMapLayer.NAMES;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsChosen(int button)
	{
		int layer = GetLayer(button);
		if (layer >= 0)
			return RIS_MapPoints.IsShown(layer);

		if (button == SHARE_BUTTON)
			return m_Radar && m_Radar.IsSharing();

		return super.IsChosen(button);
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		int layer = GetLayer(button);
		if (layer >= 0)
		{
			RIS_MapPoints.Switch(layer);
			m_Points.Refresh();
		}
		else if (button == SHARE_BUTTON && m_Radar)
		{
			m_Radar.Share(!m_Radar.IsSharing());
		}
		else if (button == NEARER_BUTTON)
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
		ZoomTo(s_fZoom + part);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] part from 0 for the most ground to 1 for the least
	override void ZoomTo(float part)
	{
		s_fZoom = Math.Clamp(part, 0, 1);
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
		RTTextureWidget page = RTTextureWidget.Cast(picture);
		if (!m_Sheet && page)
			m_Sheet = new RIS_TurnedMap(page, LARGER, true, LEFT_EDGE, edge + TOP_EDGE);

		m_Symbols = new RIS_MapSymbols(picture, LEFT_EDGE, TOP_EDGE, edge);
		m_Names = new RIS_MapNames(picture, edge);
	}

	//------------------------------------------------------------------------------------------------
	override void Detach()
	{
		if (m_Sheet)
			m_Sheet.Hide();

		m_Symbols = null;
		m_Names = null;
	}

	//------------------------------------------------------------------------------------------------
	override void Update(notnull RIS_ScreenState state)
	{
		if (m_Sheet)
			m_Sheet.Rebind();
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (!m_Sheet || !m_Symbols || !mapEntity)
			return;

		// The map ends at the edge of the world, so there the helicopter leaves the middle
		float part = 1 - 2 * LEFT_EDGE;
		m_vMiddle = mapEntity.RIS_GetSheet(state.m_Vehicle.GetOrigin(), GetGround(), GetGround() * (m_fHeight / m_fPixels - 2 * TOP_EDGE) / part);
		if (!m_Sheet.Show(m_vMiddle, 0, GetGround() / part, 0.5, 1, state.m_fTime, RIS_MapPoints.IsShown(RIS_EMapLayer.NAMES)))
			return;

		float s = m_fPixels;
		vector place = ToPicture(state.m_Vehicle.GetOrigin());
		AddPoints(state);
		if (m_Radar)
			AddTargets(state, place);

		vector ahead = state.m_Vehicle.GetTransformAxis(2);
		AddRing(place);
		AddHelicopter(place, ahead);
		AddNote(GetCourse(ahead), 0.5 * s, 0.105 * s, 0, WHITE);
		ShowNames(place);
	}

	//------------------------------------------------------------------------------------------------
	//! What comes from the paper map
	protected void AddPoints(notnull RIS_ScreenState state)
	{
		m_Symbols.Begin(GetShade(state));
		m_aPoints = m_Points.Get(state.m_Vehicle, state.m_fTime);
		foreach (RIS_MapPoint point : m_aPoints)
		{
			vector place = GetPlace(point);
			if (IsInside(place))
				AddPoint(point, place);
		}

		m_Symbols.End();
	}

	//------------------------------------------------------------------------------------------------
	//! \return pixels from the upper left corner of the screen
	protected vector GetPlace(notnull RIS_MapPoint point)
	{
		vector place = ToPicture(point.m_vPosition);

		// A task lies on what it is about, so it stands beside that as on the paper map
		if (point.m_eLayer == RIS_EMapLayer.TASKS)
			place[0] = place[0] + point.m_fSize * 0.8 * m_fPixels;

		return place;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPoint(notnull RIS_MapPoint point, vector place)
	{
		if (!point.m_sImage.IsEmpty() && AddImage(point, place))
			return;

		if (point.m_iIdentity >= 0 && m_Symbols.Add(point, place[0] / m_fPixels, place[1] / m_fHeight, point.m_fSize, point.m_fSize * m_fPixels / m_fHeight, m_fLight))
			return;

		float size = point.m_fSize * 0.5 * m_fPixels;
		if (point.m_eLayer == RIS_EMapLayer.TASKS)
		{
			array<float> corners = {place[0], place[1] - size, place[0] + size, place[1] + size * 0.8, place[0] - size, place[1] + size * 0.8};
			AddEdged(corners, point.m_vColor, true);
			return;
		}

		// A place to come back is an empty circle, a player a full one
		array<float> round = {};
		if (point.m_eLayer == RIS_EMapLayer.GROUP)
			size *= 0.6;

		for (int angle = 0; angle < 360; angle += 30)
		{
			round.Insert(place[0] + Math.Sin(angle * Math.DEG2RAD) * size);
			round.Insert(place[1] - Math.Cos(angle * Math.DEG2RAD) * size);
		}

		AddEdged(round, point.m_vColor, true);
		if (point.m_eLayer == RIS_EMapLayer.GROUP)
			AddArea(round, point.m_vColor);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the game has no such picture
	protected bool AddImage(notnull RIS_MapPoint point, vector place)
	{
		ImageDrawCommand source = GetImage(point.m_sImages, point.m_sImage);
		if (!source)
			return false;

		// As on the paper map a dark edge lies below it
		ImageDrawCommand edge = GetImage(point.m_sEdges, point.m_sImage);
		if (edge)
			AddPicture(edge, place, point, BLACK);

		AddPicture(source, place, point, point.m_vColor);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return null when the game has no such picture
	protected ImageDrawCommand GetImage(ResourceName images, string image)
	{
		if (images.IsEmpty() || image.IsEmpty())
			return null;

		string key = images + image;
		ImageDrawCommand source;
		if (m_mImages.Find(key, source))
			return source;

		source = m_Sheet.GetImage(images, image);
		if (source && !source.m_pTexture)
			source = null;

		m_mImages.Set(key, source);
		return source;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPicture(notnull ImageDrawCommand source, vector place, notnull RIS_MapPoint point, vector color)
	{
		vector size = Vector(1, point.m_fRatio, 0) * point.m_fSize * m_fPixels;
		int red = color[0] * m_fLight;
		int green = color[1] * m_fLight;
		int blue = color[2] * m_fLight;
		ImageDrawCommand image = new ImageDrawCommand();
		image.m_pTexture = source.m_pTexture;
		for (int i = 0; i < 4; i++)
		{
			image.m_fUV[i] = source.m_fUV[i];
		}

		image.m_iFlags = source.m_iFlags | WidgetFlags.BLEND;
		image.m_iColor = 0xFF000000 | red << 16 | green << 8 | blue;
		image.m_Size = size;
		image.m_Position = place - size * 0.5;
		image.m_Pivot = size * 0.5;
		image.m_fRotation = point.m_fTurn;
		m_aCommands.Insert(image);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place middle of a name in pixels, and half its width
	//! \param[in] taken the same for all that must not be hidden
	//! \param[in] size pixels of a letter
	//! \return true when the name can stand there
	protected bool IsFree(vector place, notnull array<vector> taken, float size)
	{
		vector half = Vector(place[2], 0, 0);
		if (!IsInside(place - half) || !IsInside(place + half))
			return false;

		foreach (vector other : taken)
		{
			if (Math.AbsFloat(other[0] - place[0]) < other[2] + place[2] + size * 0.3 && Math.AbsFloat(other[1] - place[1]) < size * 1.3)
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Beside what they belong to, wherever they hide nothing. The most important ones come first.
	//! \param[in] helicopter pixels from the upper left corner
	protected void ShowNames(vector helicopter)
	{
		float size = NAME * m_fPixels;
		m_Names.Begin(size, m_fLight);
		if (GetGround() > NAMES_GROUND)
		{
			m_Names.End();
			return;
		}

		// The numbers of the page, the helicopter and the targets
		vector half = Vector(0, size, 0);
		vector wide = Vector(0, 0, size * 1.2);
		array<vector> taken = {helicopter - half + wide, helicopter + half + wide, m_vRingNote + wide, Vector(0.5 * m_fPixels, 0.09 * m_fPixels, size * 1.2)};
		// Below stands what the target is, for the gunner that of the pilot as well
		vector unused;
		RIS_RadarContact other;
		if (m_Radar && (m_Radar.GetAim(unused) || m_Radar.GetOtherAim(unused, other)))
		{
			vector note = Vector(0.32 * m_fPixels, m_fHeight - 0.085 * m_fPixels, 0.27 * m_fPixels);
			taken.Insert(note);
			if (m_Radar.IsGunner())
				taken.Insert(note - Vector(0, 0.06 * m_fPixels, 0));
		}

		foreach (RIS_TargetSymbol symbol : m_aSymbols)
		{
			taken.Insert(Vector(symbol.m_fX, symbol.m_fY, SYMBOL * m_fPixels));
		}

		foreach (RIS_MapPoint task : m_aPoints)
		{
			if (task.m_eLayer == RIS_EMapLayer.TASKS)
				taken.Insert(GetPlace(task) + Vector(0, 0, task.m_fSize * 0.4 * m_fPixels));
		}

		foreach (RIS_MapPoint point : m_aPoints)
		{
			if (point.m_sText.IsEmpty())
				continue;

			// Above it as on the paper map, or else below
			vector away = Vector(0, point.m_fSize * 0.38 * m_fPixels + size * 0.6, 0);
			vector place = ToPicture(point.m_vPosition) - away;
			place[2] = point.m_sText.Length() * size * LETTER_WIDTH * 0.5;
			if (!IsFree(place, taken, size))
				place = place + away * 2;

			if (!IsFree(place, taken, size))
				continue;

			taken.Insert(place);
			m_Names.Add(point.m_sText, place[0] / m_fPixels, place[1] / m_fHeight);
		}

		m_Names.End();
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
	//! \return how much of its light has to go, from 0 to 1
	protected static float GetShade(notnull RIS_ScreenState state)
	{
		return 1 - Math.Clamp(state.m_fLight * Math.Lerp(NIGHT_LIGHT, DAY_LIGHT, state.m_fDay), 0, 1);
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
		m_vRingNote = place + Vector(radius * 0.74 + 0.035 * m_fPixels, radius * 0.74 + 0.015 * m_fPixels, 0);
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
