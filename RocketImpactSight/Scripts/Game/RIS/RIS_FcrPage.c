//! The page of the fire control radar (FCR): 90 degrees ahead with a ring for every quarter of the range. The symbols are those of the
//! real one: a circle for wheels, a square between tracks, a triangle for air defence, a bow tie for a helicopter, a square for
//! anything else. Full within 1.5 km, with a dot while it moves, half as bright when the radar has not seen it for a while. The
//! diamond is the target of the player, the triangle on its tip the one the key takes next.
//! The ranges, the colours with their buttons and what is remembered are an addition: the real one always shows 8 km, magnifies a
//! piece of it, and knows no friend from foe.
class RIS_FcrPage : RIS_Ah64Page
{
	protected static const int NEXT_BUTTON = RIS_Ah64Frame.LEFT;
	protected static const int SCAN_BUTTON = RIS_Ah64Frame.LEFT + 2;
	protected static const int RANGE_BUTTON = RIS_Ah64Frame.RIGHT + 3;
	protected static const int HOSTILE_BUTTON = RIS_Ah64Frame.LOWER + 2;
	protected static const int UNKNOWN_BUTTON = RIS_Ah64Frame.LOWER + 4;
	protected static const int OWN_BUTTON = RIS_Ah64Frame.LOWER + 6;
	protected static const int CLEAR_BUTTON = RIS_Ah64Frame.LOWER + 7;

	//! Where the helicopter is, and from there to the last ring
	protected static const float X = 500;
	protected static const float Y = 812;
	protected static const float REACH = 540;
	protected static const float FOOT = 30;
	protected static const int RINGS = 4;

	//! Middle of the scale for the heading, and half its width
	protected static const float TAPE = 122;
	protected static const float TAPE_HALF = 250;

	//! Size of a symbol, how many the real page shows at most, and metres within which they are full
	protected static const float SYMBOL = 1.15;
	protected static const int MOST = 16;
	protected static const float NEAR = 1500;

	//! Seconds between two looks at what is selected
	protected static const float INTERVAL = 0.2;

	//! Metres per second from which on something moves
	protected static const float MOVES = 1;

	//! Seconds after which a target is old, when it moves and when it stands
	protected static const float OLD_MOVING = 5;
	protected static const float OLD_STANDING = 30;

	//! Null when the helicopter was not recognised
	protected RIS_Radar m_Radar;

	//! What the player has selected in WCS. The sight knows it, too, but not without the helmet.
	protected ref RIS_WcsLink m_Weapons = new RIS_WcsLink();
	protected ref RIS_SightState m_Selection = new RIS_SightState();
	protected float m_fNext;

	//! From 0 for the shortest range to 1 for the longest, while the player turns a wheel or holds a key
	protected float m_fZoom;

	//------------------------------------------------------------------------------------------------
	void RIS_FcrPage(notnull IEntity vehicle, RIS_Radar radar)
	{
		m_Radar = radar;
		m_Weapons.Scan(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	override void Update(notnull RIS_ScreenState state)
	{
		if (state.m_fTime < m_fNext && m_fNext < state.m_fTime + INTERVAL * 2)
			return;

		m_fNext = state.m_fTime + INTERVAL;
		m_Weapons.ReadSelection(m_Selection);
	}

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return RADAR;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the mark that this button gives, NONE for another button
	protected static RIS_EMark GetButtonMark(int button)
	{
		switch (button)
		{
			case HOSTILE_BUTTON: return RIS_EMark.HOSTILE;
			case UNKNOWN_BUTTON: return RIS_EMark.UNKNOWN;
			case OWN_BUTTON: return RIS_EMark.OWN;
		}

		return RIS_EMark.NONE;
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		if (!m_Radar)
			return string.Empty;

		if (GetButtonMark(button) != RIS_EMark.NONE && !m_Radar.CanMark())
			return string.Empty;

		switch (button)
		{
			case RIS_ScreenButtons.PICTURE:
			case RANGE_BUTTON: return "Radar: Range " + GetKilometres() + " km";
			case NEXT_BUTTON: return "Radar: Next Target, Hold: Release";
			case HOSTILE_BUTTON: return "Mark Target: Hostile";
			case UNKNOWN_BUTTON: return "Mark Target: Unknown";
			case OWN_BUTTON: return "Mark Target: Own";
			case SCAN_BUTTON:
				if (m_Radar.IsOn())
					return "Radar: Off";
				return "Radar: One Scan, Hold: On";
			case CLEAR_BUTTON:
				if (!m_Radar.GetMemory().IsEmpty())
					return "Clear Old Targets Without Mark, Hold: All Old";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		if (!m_Radar)
			return;

		RIS_EMark mark = GetButtonMark(button);
		if (mark != RIS_EMark.NONE)
			m_Radar.Mark(mark);
		else if (button == NEXT_BUTTON)
			m_Radar.HoldButton(RIS_ERadarButton.TARGET);
		else if (button == SCAN_BUTTON)
			m_Radar.HoldButton(RIS_ERadarButton.SCAN);
		else if (button == CLEAR_BUTTON)
			m_Radar.HoldButton(RIS_ERadarButton.CLEAR);
		else if (button == RANGE_BUTTON)
			m_Radar.NextRange();
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial(int button)
	{
		return m_Radar && (button == RANGE_BUTTON || button == RIS_ScreenButtons.PICTURE);
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		return GetScale() / (m_Radar.GetRanges().Count() - 1.0);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasZoom()
	{
		return m_Radar != null;
	}

	//------------------------------------------------------------------------------------------------
	//! One notch is one range. Here the wheel sets the range, so away from the player is more.
	override bool Turn(int step)
	{
		if (!m_Radar)
			return false;

		array<int> ranges = m_Radar.GetRanges();
		m_Radar.SetRange(ranges[Math.ClampInt(GetScale() + step, 0, ranges.Count() - 1)]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool Zoom(float part)
	{
		if (!m_Radar)
			return false;

		// Whoever has changed the range in the meantime, it goes on from there
		array<int> ranges = m_Radar.GetRanges();
		float most = ranges.Count() - 1;
		if (Math.Round(m_fZoom * most) != GetScale())
			m_fZoom = GetScale() / most;

		m_fZoom = Math.Clamp(m_fZoom - part, 0, 1);
		m_Radar.SetRange(ranges[Math.Round(m_fZoom * most)]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the range in the list of the radar
	protected int GetScale()
	{
		return Math.Max(m_Radar.GetRanges().Find(Math.Round(m_Radar.GetRange())), 0);
	}

	//------------------------------------------------------------------------------------------------
	protected string GetKilometres()
	{
		int kilometres = Math.Round(m_Radar.GetRange() / 1000);
		return kilometres.ToString();
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		Box(0, 0, 1000, 1000, vector.Zero, true);
		DrawTape(state.m_Flight.m_fHeading, TAPE, TAPE_HALF, BRIGHT);
		Boxed("FCR", 160, UNDER - 2, BRIGHT);
		Cursor();
		if (!m_Radar || !m_Radar.HasAntenna())
		{
			Text("FCR NOT INSTALLED", X, 500, 34, BRIGHT);
			return;
		}

		DrawSector();
		DrawWords();
		DrawTargets(state);
		DrawWindows(state);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawSector()
	{
		float edge = m_Radar.GetSector();
		for (int ring = 1; ring <= RINGS; ring++)
		{
			float width = 3;
			if (ring == RINGS)
				width = 4;

			Circle(X, Y, REACH * ring / RINGS, BRIGHT, width, -edge, edge);
		}

		DrawRay(-edge, FOOT, REACH, 4);
		DrawRay(edge, FOOT, REACH, 4);
		for (int angle = -40; angle <= 40; angle += 10)
		{
			float size = 24;
			if (angle % 20 != 0)
				size = 16;

			DrawRay(angle, REACH - size, REACH, 3);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawRay(float angle, float from, float to, float width)
	{
		float right = Math.Sin(angle * Math.DEG2RAD);
		float up = Math.Cos(angle * Math.DEG2RAD);
		Stroke({X + right * from, Y - up * from, X + right * to, Y - up * to}, BRIGHT, width);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawWords()
	{
		Text("C SCP", 334, UPPER - 12, SMALL, DIM);
		Leads("UTIL", 768, UPPER, DIM);
		DrawDown("NTS", 30, 220, BRIGHT);
		DrawDown("ZOOM", 970, 220, DIM);
		DrawArrow(34, 329, -1);
		DrawArrow(966, 319, 1);

		string scan = "OFF";
		if (m_Radar.IsScanning())
			scan = "S";
		else if (m_Radar.IsOn())
			scan = "C";

		Choice("SCAN", scan, 28, 445, BRIGHT, -1);
		Choice("ELEV", "AUTO", 28, 654, DIM, -1);
		Choice("RNG", GetKilometres(), 972, 443, BRIGHT, 1);
		Choice("RF", "HO", 972, 634, DIM, 1);
		Choice("ACQ", "FXD", 972, 743, DIM, 1);

		RIS_EMark mark = m_Radar.GetOwnMark();
		DrawMark("HOSTILE", RIS_EMark.HOSTILE, mark, 297);
		DrawMark("UNKNOWN", RIS_EMark.UNKNOWN, mark, 503);
		DrawMark("OWN", RIS_EMark.OWN, mark, 686);
		vector lit = DIM;
		if (!m_Radar.GetMemory().IsEmpty())
			lit = BRIGHT;

		Text("CLEAR", 853, UNDER, 22, lit);
	}

	//------------------------------------------------------------------------------------------------
	//! Dim while there is nothing to mark, in a frame when the target has this mark
	protected void DrawMark(string word, RIS_EMark mark, RIS_EMark chosen, float x)
	{
		vector color = GetMarkColor(mark, BRIGHT);
		if (mark == chosen)
		{
			Boxed(word, x, UNDER, color);
			return;
		}

		if (!m_Radar.CanMark())
			m_fFade = OLD;

		Text(word, x, UNDER, 22, color);
		m_fFade = 1;
	}

	//------------------------------------------------------------------------------------------------
	//! A word written downwards
	protected void DrawDown(string word, float x, float y, vector color)
	{
		for (int i = 0, count = word.Length(); i < count; i++)
		{
			Text(word.Substring(i, 1), x, y + (i - (count - 1) * 0.5) * 26, 21, color);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] side 1 when it points to the right, -1 to the left
	protected void DrawArrow(float x, float y, int side)
	{
		Stroke({x + side * 16, y, x, y - 13, x, y - 6, x - side * 14, y - 6, x - side * 14, y + 6, x, y + 6, x, y + 13}, DIM, 3, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] x,y thousandths of the page
	//! \param[out] distance metres
	//! \return false for a place outside the sector or its range
	protected bool FindInPicture(vector position, out float x, out float y, out float distance)
	{
		float bearing = m_Radar.GetBearing(position, distance);
		float part = distance / m_Radar.GetRange() * REACH;
		x = X + Math.Sin(bearing * Math.DEG2RAD) * part;
		y = Y - Math.Cos(bearing * Math.DEG2RAD) * part;
		return part <= REACH && Math.AbsFloat(bearing) <= m_Radar.GetSector();
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawTargets(notnull RIS_ScreenState state)
	{
		float x, y, distance;
		RIS_RadarMemory memory = m_Radar.GetMemory();
		foreach (RIS_RadarTrace trace : memory.GetTraces())
		{
			if (!FindInPicture(trace.m_vPosition, x, y, distance))
				continue;

			m_fFade = OLD;
			if (trace.m_bEmpty)
				m_fFade = EMPTY;

			DrawSymbol(trace.m_eKind, x, y, GetMarkColor(trace.m_eMark, AMBER), false, false);
			int minutes = memory.GetMinutes(trace);
			if (minutes > 0)
				Text(minutes.ToString() + "M", x + 22, y, 18, GetMarkColor(trace.m_eMark, AMBER), -1);
		}

		m_fFade = 1;
		vector position;
		RIS_RadarContact target = m_Radar.GetTarget(position);
		RIS_RadarContact next = m_Radar.GetNext();
		array<RIS_RadarContact> shown = FindNearest();
		foreach (RIS_RadarContact contact : shown)
		{
			vector place = contact.m_vPosition;
			if (contact == target)
				place = position;

			if (!FindInPicture(place, x, y, distance))
				continue;

			bool isMoving = contact.m_vVelocity.Length() > MOVES;
			float age = m_Radar.GetAge(contact);
			if (age > OLD_STANDING || isMoving && age > OLD_MOVING)
				m_fFade = OLD;

			DrawSymbol(contact.m_eKind, x, y, GetMarkColor(m_Radar.GetMark(contact.m_Id), AMBER), distance < NEAR, isMoving);
			m_fFade = 1;
			if (contact == target)
				Stroke({x, y - 34, x + 34, y, x, y + 34, x - 34, y}, AMBER, 4, true);
			else if (contact == next)
				Stroke({x - 34, y - 24, x + 34, y - 24, x, y + 36}, AMBER, 4, true);
		}

		if (!target && m_Radar.GetAim(position) && FindInPicture(position, x, y, distance))
			DrawPlace(x, y);

		RIS_RadarContact other;
		if (!m_Radar.GetOtherAim(position, other) || !FindInPicture(position, x, y, distance))
			return;

		if (!other)
			DrawPlace(x, y);

		if (!m_Radar.IsOtherHidden() || Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5)
			DrawOther(state, x, y, other && other == target);
	}

	//------------------------------------------------------------------------------------------------
	//! \return as many as the page shows, the nearest ones and always the target of the player. That is the last one, so that it
	//! lies above the others.
	protected array<RIS_RadarContact> FindNearest()
	{
		vector position;
		RIS_RadarContact target = m_Radar.GetTarget(position);
		array<RIS_RadarContact> nearest = {};
		array<float> distances = {};
		foreach (RIS_RadarContact contact : m_Radar.GetContacts())
		{
			float distance;
			m_Radar.GetBearing(contact.m_vPosition, distance);
			if (contact == target)
				continue;

			int place;
			while (place < distances.Count() && distances[place] <= distance)
			{
				place++;
			}

			nearest.InsertAt(contact, place);
			distances.InsertAt(distance, place);
			if (nearest.Count() < MOST)
				continue;

			nearest.RemoveOrdered(MOST - 1);
			distances.RemoveOrdered(MOST - 1);
		}

		if (target)
			nearest.Insert(target);

		return nearest;
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawSymbol(RIS_ETargetKind kind, float x, float y, vector color, bool isFilled, bool isMoving)
	{
		float s = SYMBOL;
		vector filling = vector.Zero;
		vector dot = color;
		if (isFilled)
		{
			filling = color;
			dot = vector.Zero;
		}

		switch (kind)
		{
			case RIS_ETargetKind.WHEELS:
				Circle(x, y, 13 * s, filling, 0, 0, 360, true);
				Circle(x, y, 13 * s, color, 3.6 * s);
				break;
			case RIS_ETargetKind.TRACKS:
				Box(x - 10 * s, y - 9 * s, x + 10 * s, y + 9 * s, filling, true);
				Box(x - 10 * s, y - 9 * s, x + 10 * s, y + 9 * s, color, false, 3.6 * s);
				Stroke({x - 11 * s, y - 14 * s, x - 11 * s, y + 14 * s}, color, 4.3 * s);
				Stroke({x + 11 * s, y - 14 * s, x + 11 * s, y + 14 * s}, color, 4.3 * s);
				break;
			case RIS_ETargetKind.DEFENCE:
				Fill({x, y - 14 * s, x + 14 * s, y + 11 * s, x - 14 * s, y + 11 * s}, filling);
				Stroke({x, y - 14 * s, x + 14 * s, y + 11 * s, x - 14 * s, y + 11 * s}, color, 3.6 * s, true);
				break;
			case RIS_ETargetKind.HELICOPTER:
				Fill({x - 16 * s, y - 11 * s, x, y - 3 * s, x, y + 3 * s, x - 16 * s, y + 11 * s}, filling);
				Fill({x, y - 3 * s, x + 16 * s, y - 11 * s, x + 16 * s, y + 11 * s, x, y + 3 * s}, filling);
				Stroke({x - 16 * s, y - 11 * s, x, y - 3 * s, x + 16 * s, y - 11 * s, x + 16 * s, y + 11 * s, x, y + 3 * s, x - 16 * s, y + 11 * s}, color, 3.6 * s, true);
				break;
			default:
				Box(x - 12 * s, y - 12 * s, x + 12 * s, y + 12 * s, filling, true);
				Box(x - 12 * s, y - 12 * s, x + 12 * s, y + 12 * s, color, false, 3.6 * s);
		}

		if (isMoving)
			Circle(x, y, 4.2 * s, dot, 0, 0, 360, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the target was chosen with, after a letter for the seat: P the pilot, C the gunner. Only the gunner has the TADS,
	//! so that needs none.
	protected string GetSightWord(notnull RIS_ScreenState state)
	{
		string source = m_Radar.GetSourceWord();
		if (source == "TADS")
			return source;

		if (state.m_bIsGunner)
			return "C-" + source;

		return "P-" + source;
	}

	//------------------------------------------------------------------------------------------------
	//! How many the radar sees, what the target was chosen with and how far it is, and the weapon
	protected void DrawWindows(notnull RIS_ScreenState state)
	{
		Window(828, 84, 924, 128, BRIGHT);
		Text(m_Radar.GetContacts().Count().ToString(), 910, 106, 27, BRIGHT, 1);

		vector position;
		Window(142, 852, 388, 902, BRIGHT, vector.Zero, 10);
		if (m_Radar.GetAim(position))
		{
			float distance;
			m_Radar.GetBearing(position, distance);
			Text(GetSightWord(state), 156, 868, 22, BRIGHT, -1);
			Text("R" + GetTenths(distance), 376, 868, 22, BRIGHT, 1);
		}

		Box(410, 852, 590, 902, DIM);
		Stroke({500, 852, 500, 862}, DIM, 3);
		Box(480, 868, 520, 892, DIM);

		Window(610, 852, 860, 902, BRIGHT, vector.Zero, 10);
		RIS_SightState selection = m_Selection;
		if (state.m_bIsGunner && state.m_Selected)
			selection = state.m_Selected;

		int rounds;
		string weapon = RIS_WpnPage.GetWeaponWord(selection, rounds);
		if (!weapon.IsEmpty())
			Text(weapon + " " + rounds.ToString(), 624, 888, 21, BRIGHT, -1);
	}
}
