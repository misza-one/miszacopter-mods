//! A page with what the radar has found: that of the radar itself, and the map. A square is a vehicle, a triangle a
//! helicopter. A filled one is what the radar sees now, an empty one is where it was last. The colour tells what the crew
//! takes it for. Symbols that would lie on each other are moved apart, and a line leads from each to the real place.
class RIS_TargetPage : RIS_ScreenPage
{
	protected static const int HOSTILE_BUTTON = 7;
	protected static const int UNKNOWN_BUTTON = 8;
	protected static const int OWN_BUTTON = 9;
	protected static const int CLEAR_BUTTON = 13;

	//! Seconds for one flash of the target while the radar only guesses where it is
	protected static const float FLASH = 0.6;

	//! What has no mark: seen now, and not any more
	protected static const vector FOUND = "255 180 0";
	protected static const vector LOST = "105 110 108";

	//! What is left of the colour of something the radar does not see any more, and when it has found its place empty
	protected static const float LOST_LIGHT = 0.75;
	protected static const float EMPTY_LIGHT = 0.4;

	// Sizes as parts of the width of the screen, half the side of a symbol and of the frame around a target
	protected static const float SYMBOL = 0.012;
	protected static const float FRAME = 0.023;
	protected static const float LOST_LETTER = 0.026;

	//! Room for a symbol and for a frame, in sizes of them, and how often they are moved apart at most
	protected static const float ROOM = 1.55;
	protected static const float FRAME_ROOM = 1.3;
	protected static const int ROUNDS = 14;

	//! Null in a helicopter without one
	protected RIS_Radar m_Radar;
	protected ref array<ref RIS_TargetSymbol> m_aSymbols = {};

	//------------------------------------------------------------------------------------------------
	void RIS_TargetPage(RIS_Radar radar)
	{
		m_Radar = radar;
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
	override protected string GetLabel(int button)
	{
		if (!m_Radar)
			return string.Empty;

		if (button == CLEAR_BUTTON && !m_Radar.GetMemory().IsEmpty())
			return "CbPOC";

		if (m_Radar.CanMark())
			return GetMarkWord(GetButtonMark(button));

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		if (GetLabel(button).IsEmpty())
			return string.Empty;

		switch (button)
		{
			case HOSTILE_BUTTON: return "Mark Target: Hostile";
			case UNKNOWN_BUTTON: return "Mark Target: Unknown";
			case OWN_BUTTON: return "Mark Target: Own";
			case CLEAR_BUTTON: return "Clear Old Targets Without Mark, Hold: All Old";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsChosen(int button)
	{
		RIS_EMark mark = GetButtonMark(button);
		return mark != RIS_EMark.NONE && m_Radar && m_Radar.GetOwnMark() == mark;
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		if (!m_Radar)
			return;

		RIS_EMark mark = GetButtonMark(button);
		if (mark != RIS_EMark.NONE)
			m_Radar.Mark(mark);
		else if (button == CLEAR_BUTTON)
			m_Radar.HoldButton(RIS_ERadarButton.CLEAR);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] x,y pixels from the upper left corner
	//! \return false for a place outside the picture
	protected bool FindInPicture(vector position, out float x, out float y)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A line that can be seen on what lies under it
	protected void AddOutline(notnull array<float> corners, vector color, bool closed = false)
	{
		AddLine(corners, color, closed);
	}

	//------------------------------------------------------------------------------------------------
	//! Finds everything there is to show, and a place for each
	protected void FindSymbols()
	{
		m_aSymbols = {};
		RIS_RadarMemory memory = m_Radar.GetMemory();
		foreach (RIS_RadarTrace trace : memory.GetTraces())
		{
			float light = LOST_LIGHT;
			if (trace.m_bEmpty)
				light = EMPTY_LIGHT;

			vector shade = GetMarkColor(trace.m_eMark, LOST) * light;
			RIS_TargetSymbol old = AddSymbol(trace, trace.m_vPosition, trace.m_bIsHelicopter, shade);
			if (old)
				old.m_iAge = memory.GetMinutes(trace);
		}

		vector position, others;
		RIS_RadarContact other;
		RIS_RadarContact target = m_Radar.GetTarget(position);
		m_Radar.GetOtherAim(others, other);
		foreach (RIS_RadarContact contact : m_Radar.GetContacts())
		{
			vector place = contact.m_vPosition;
			if (contact == target)
				place = position;
			else if (contact == other)
				place = others;

			RIS_TargetSymbol symbol = AddSymbol(contact, place, contact.m_bIsHelicopter, GetMarkColor(m_Radar.GetMark(contact.m_Id), FOUND));
			if (symbol)
				symbol.m_bIsLive = true;
		}

		// Around a target is a frame
		array<Managed> framed = {target, other, m_Radar.GetRecalled(), m_Radar.GetOtherRecalled()};
		foreach (RIS_TargetSymbol one : m_aSymbols)
		{
			one.m_fRoom = SYMBOL * ROOM * m_fPixels;
			if (framed.Contains(one.m_Source))
				one.m_fRoom = FRAME * FRAME_ROOM * m_fPixels;
		}

		SpreadSymbols();
	}

	//------------------------------------------------------------------------------------------------
	//! \return null when it is not in the picture
	protected RIS_TargetSymbol AddSymbol(notnull Managed source, vector position, bool isHelicopter, vector color)
	{
		float x, y;
		if (!FindInPicture(position, x, y))
			return null;

		RIS_TargetSymbol symbol = new RIS_TargetSymbol();
		symbol.m_Source = source;
		symbol.m_bIsHelicopter = isHelicopter;
		symbol.m_vColor = color;
		symbol.m_fRealX = x;
		symbol.m_fRealY = y;
		symbol.m_fX = x;
		symbol.m_fY = y;
		m_aSymbols.Insert(symbol);
		return symbol;
	}

	//------------------------------------------------------------------------------------------------
	//! Moves symbols apart that lie on each other
	protected void SpreadSymbols()
	{
		int count = m_aSymbols.Count();
		for (int round = 0; round < ROUNDS; round++)
		{
			bool isDone = true;
			for (int i = 0; i < count; i++)
			{
				RIS_TargetSymbol one = m_aSymbols[i];
				for (int k = i + 1; k < count; k++)
				{
					RIS_TargetSymbol two = m_aSymbols[k];
					float room = one.m_fRoom + two.m_fRoom;
					float across = two.m_fX - one.m_fX;
					float down = two.m_fY - one.m_fY;
					if (across >= room || across <= -room || down >= room || down <= -room)
						continue;

					float away = Math.Sqrt(across * across + down * down);
					if (away > room - 0.5)
						continue;

					// At the same place any direction is right, as long as it is always the same one
					isDone = false;
					if (away < 0.01)
					{
						across = Math.Sin(k);
						down = Math.Cos(k);
						away = 1;
						room += 1;
					}

					float push = (room - away) * 0.5 / away;
					one.m_fX = one.m_fX - across * push;
					one.m_fY = one.m_fY - down * push;
					two.m_fX = two.m_fX + across * push;
					two.m_fY = two.m_fY + down * push;
				}
			}

			if (isDone)
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] source contact or trace, or null
	//! \return null when it is not in the picture
	protected RIS_TargetSymbol GetSymbol(Managed source)
	{
		foreach (RIS_TargetSymbol symbol : m_aSymbols)
		{
			if (source && symbol.m_Source == source)
				return symbol;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] notes middles of the words that stand there already, in pixels from the upper left corner
	protected void DrawSymbols(notnull array<vector> notes)
	{
		array<vector> places = {};
		array<int> ages = {};
		foreach (RIS_TargetSymbol symbol : m_aSymbols)
		{
			AddWay(symbol);
			places.Insert(Vector(symbol.m_fX, symbol.m_fY, 0));
			ages.Insert(symbol.m_iAge);
		}

		foreach (RIS_TargetSymbol mark : m_aSymbols)
		{
			AddMark(mark);
		}

		AddAges(places, ages, notes);
	}

	//------------------------------------------------------------------------------------------------
	//! From a symbol that was moved to the real place
	protected void AddWay(notnull RIS_TargetSymbol symbol)
	{
		float across = symbol.m_fX - symbol.m_fRealX;
		float down = symbol.m_fY - symbol.m_fRealY;
		float away = Math.Sqrt(across * across + down * down);
		float size = SYMBOL * m_fPixels;
		if (away <= size * 1.2)
			return;

		float part = (away - size) / away;
		AddLine({symbol.m_fRealX, symbol.m_fRealY, symbol.m_fRealX + across * part, symbol.m_fRealY + down * part}, symbol.m_vColor * 0.7);
		AddBox(symbol.m_fRealX - m_fLine, symbol.m_fRealY - m_fLine, symbol.m_fRealX + m_fLine, symbol.m_fRealY + m_fLine, symbol.m_vColor);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddMark(notnull RIS_TargetSymbol symbol)
	{
		float size = SYMBOL * m_fPixels;
		float left = symbol.m_fX - size;
		float right = symbol.m_fX + size;
		float top = symbol.m_fY - size;
		float bottom = symbol.m_fY + size;
		array<float> corners = {left, top, right, top, right, bottom, left, bottom};
		if (symbol.m_bIsHelicopter)
			corners = {left, bottom, symbol.m_fX, top, right, bottom};

		AddOutline(corners, symbol.m_vColor, true);
		if (symbol.m_bIsLive)
			AddArea(corners, symbol.m_vColor);
	}

	//------------------------------------------------------------------------------------------------
	//! Around a target
	protected void AddFrame(notnull RIS_TargetSymbol symbol, vector color)
	{
		float size = FRAME * m_fPixels;
		float left = symbol.m_fX - size;
		float right = symbol.m_fX + size;
		float top = symbol.m_fY - size;
		float bottom = symbol.m_fY + size;
		AddOutline({left, top, right, top, right, bottom, left, bottom}, color, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the symbol for the target of the player, null when that is only a place, not in the picture or not there
	protected RIS_TargetSymbol GetOwnSymbol()
	{
		vector unused;
		RIS_TargetSymbol symbol = GetSymbol(m_Radar.GetTarget(unused));
		if (symbol)
			return symbol;

		return GetSymbol(m_Radar.GetRecalled());
	}

	//------------------------------------------------------------------------------------------------
	//! \return the same for the target of the other one of the crew
	protected RIS_TargetSymbol GetOtherSymbol()
	{
		vector unused;
		RIS_RadarContact other;
		m_Radar.GetOtherAim(unused, other);
		RIS_TargetSymbol symbol = GetSymbol(other);
		if (symbol)
			return symbol;

		return GetSymbol(m_Radar.GetOtherRecalled());
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] now world time in seconds
	//! \return false for the dark half of a flash
	protected static bool IsLitUp(float now)
	{
		return Math.Mod(now, FLASH) < FLASH * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	//! Writes how old the marks are, from the first minute on
	//! \param[in] places all marks there are, in pixels from the upper left corner
	//! \param[in] ages whole minutes for each of them
	//! \param[in] notes middles of the words that stand there already
	protected void AddAges(notnull array<vector> places, notnull array<int> ages, notnull array<vector> notes)
	{
		array<int> told = {};
		foreach (vector note : notes)
			told.Insert(0);

		foreach (int number, vector place : places)
		{
			if (ages[number] > 0)
				AddAge(ages[number], place, places, notes, told);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Beside, above or below the mark, wherever it hides nothing. Where several of the same age are close together one of
	//! them speaks for all.
	//! \param[in] places all marks there are
	//! \param[inout] notes,told where the ages stand that are written already, and what they say
	protected void AddAge(int minutes, vector place, notnull array<vector> places, notnull array<vector> notes, notnull array<int> told)
	{
		string age = minutes.ToString() + " MiH";
		float size = LOST_LETTER * m_fPixels;
		float room = size * 0.3;
		float mark = 0.019 * m_fPixels;
		vector half = Vector(RIS_Strokes.GetWidth(age, size) * 0.5 + room, size * 0.5 + room, 0);
		foreach (int number, vector note : notes)
		{
			if (told[number] == minutes && vector.Distance(note, place) < half[0] * 3)
				return;
		}

		array<vector> sides = {Vector(half[0] + mark, 0, 0), Vector(-half[0] - mark, 0, 0), Vector(0, -half[1] - mark, 0), Vector(0, half[1] + mark, 0)};
		foreach (vector side : sides)
		{
			vector middle = place + side;
			bool isFree = IsInside(middle - half) && IsInside(middle + half);
			foreach (vector other : places)
			{
				isFree = isFree && (Math.AbsFloat(other[0] - middle[0]) >= half[0] + mark * 0.9 || Math.AbsFloat(other[1] - middle[1]) >= half[1] + mark * 0.9);
			}

			foreach (vector note : notes)
			{
				isFree = isFree && (Math.AbsFloat(note[0] - middle[0]) >= half[0] * 2 || Math.AbsFloat(note[1] - middle[1]) >= half[1] * 2);
			}

			if (!isFree)
				continue;

			AddBox(middle[0] - half[0], middle[1] - half[1], middle[0] + half[0], middle[1] + half[1], BLACK);
			Write(age, middle[0], middle[1] + size * 0.5, LOST_LETTER, WHITE, 0);
			notes.Insert(middle);
			told.Insert(minutes);
			return;
		}
	}
}
