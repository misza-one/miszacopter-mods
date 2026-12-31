//! The page of the aircraft survivability equipment (ASE): radars that have the helicopter stand on a ring in their direction,
//! without a distance, because the warner does not know it. The real one knows nothing of missiles without a radar. The red arc
//! with an arrow, MISSILE, LAUNCH, the flashing ring and the number of the flares are an addition.
class RIS_AsePage : RIS_Ah64Page
{
	protected static const float X = 500;
	protected static const float Y = 508;
	protected static const float RADIUS = 322;

	//! Degrees from the middle of an arc to its ends, and between two directions of the warner for missiles
	protected static const float ARC = 17;
	protected static const float SECTOR = 45;

	//! Degrees between an arrow and the sign of a radar within which both would lie on each other
	protected static const float BESIDE = 20;

	//! Seconds for which a new radar has thick lines, and for which one that has gone still shows
	protected static const float NEW_TIME = 3;
	protected static const float GONE_TIME = 10;

	//! As many radars as the real page shows
	protected static const int MOST = 7;

	//! Metres between two looks within which it is the same radar
	protected static const float SAME = 50;

	//! Parts of the names the batteries give their radars, and what the warner calls them
	protected static const string NAMES_OF_RADARS = "125|XOK|HAWK";
	protected static ref array<string> s_aNamesOfRadars;
	protected static const string CODES = "3|HK|HK";
	protected static ref array<string> s_aCodes;
	protected static const string ALONE = "S";

	protected ref array<ref RIS_AseSign> m_aSigns = {};
	protected SCR_HelicopterControllerComponent m_Crew;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetNamesOfRadars()
	{
		if (!s_aNamesOfRadars)
			s_aNamesOfRadars = RIS_Table.Split(NAMES_OF_RADARS);

		return s_aNamesOfRadars;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetCodes()
	{
		if (!s_aCodes)
			s_aCodes = RIS_Table.Split(CODES);

		return s_aCodes;
	}

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return DEFENCE;
	}

	//------------------------------------------------------------------------------------------------
	//! In every frame, so that a radar that was there only for a moment is not lost
	override void Update(notnull RIS_ScreenState state)
	{
		if (!m_Crew)
			m_Crew = SCR_HelicopterControllerComponent.Cast(state.m_Vehicle.FindComponent(SCR_HelicopterControllerComponent));

		if (m_Crew && m_Crew.RIS_GetThreatAlarm())
			Hear(m_Crew.RIS_GetThreatAlarm(), state.m_fTime);

		for (int i = m_aSigns.Count() - 1; i >= 0; i--)
		{
			if (state.m_fTime - m_aSigns[i].m_fHeard > GONE_TIME)
				m_aSigns.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Hear(notnull RIS_ThreatAlarm alarm, float now)
	{
		foreach (int i, vector place : alarm.GetPlaces())
		{
			RIS_AseSign sign;
			foreach (RIS_AseSign known : m_aSigns)
			{
				if (vector.Distance(known.m_vPlace, place) < SAME)
					sign = known;
			}

			if (!sign)
			{
				sign = new RIS_AseSign();
				sign.m_vPlace = place;
				sign.m_fBegun = now;
				sign.m_sCode = ALONE;
				string name = alarm.GetName(i);
				foreach (int k, string part : GetNamesOfRadars())
				{
					if (name.Contains(part))
						sign.m_sCode = GetCodes()[k];
				}

				m_aSigns.Insert(sign);
			}

			sign.m_fHeard = now;
			sign.m_bMissile = alarm.IsMissile(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		Box(0, 0, 1000, 1000, vector.Zero, true);
		int heard;
		foreach (RIS_AseSign sign : m_aSigns)
		{
			if (state.m_fTime - sign.m_fHeard < 1)
				heard++;
		}

		DrawWords(state, heard);
		DrawRadars(state);
		DrawMissiles(state);
		OwnShip(X, Y, 1.3);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawWords(notnull RIS_ScreenState state, int heard)
	{
		Choice("CHAFF", "SAFE", 226, UPPER + 22, DIM);
		Number(GetThree(state.m_Flight.m_fHeading), X, UPPER + 8);
		Leads("UTIL", 768, UPPER + 12, DIM);
		Window(698, UPPER + 40, 838, UPPER + 122, BRIGHT);
		Text("RLWR " + Math.Min(heard, MOST).ToString(), 768, UPPER + 102, SMALL, BRIGHT);
		Choice("CHAFF MODE", "PROGRAM", 28, 222, DIM, -1);
		Choice("AUTOPAGE", "TRACK", 972, 240, BRIGHT, 1);
		Boxed("ASE", 160, UNDER - 2, BRIGHT);
		Cursor();
		int flares = state.m_Defence.GetFlares();
		if (flares < 0)
			return;

		Window(92, 800, 236, 888, BRIGHT);
		Text("FLARE", 164, 826, SMALL, BRIGHT);
		Text(flares.ToString(), 164, 863, MIDDLE, BRIGHT);
	}

	//------------------------------------------------------------------------------------------------
	//! The same answers as in the Ka-52 (RIS_WcsDefence): red for one that comes, yellow for one that flies elsewhere
	protected void DrawMissiles(notnull RIS_ScreenState state)
	{
		RIS_WcsDefence defence = state.m_Defence;
		bool isIncoming = defence.IsIncoming();
		bool isKnown = defence.m_aIncoming.Contains(true);
		bool isFlash = IsFlash(state);
		if (isIncoming && !isKnown && isFlash)
			Circle(X, Y, RADIUS, DANGER, 14);
		else
			Circle(X, Y, RADIUS, BRIGHT, 4);

		foreach (int i, int sector : defence.m_aSectors)
		{
			float angle = sector * SECTOR;
			if (!defence.m_aIncoming[i])
			{
				Circle(X, Y, RADIUS, AMBER, 14, angle - ARC, angle + ARC);
				continue;
			}

			// The arrow stays while the arc flashes, so the direction is there at any moment
			if (isFlash)
				Circle(X, Y, RADIUS, DANGER, 14, angle - ARC, angle + ARC);

			DrawArrow(state, angle);
		}

		if (isIncoming)
		{
			Window(388, 852, 612, 906, DANGER, "12 0 0");
			Text("MISSILE", X, 879, 32, PALE, 0, 5);
		}
		else if (defence.IsAttacked())
		{
			Window(396, 852, 604, 906, AMBER, "8 7 0");
			Text("LAUNCH", X, 879, 32, AMBER, 0, 5);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! From the ring towards the helicopter, or from the sign of a radar that stands there, too
	//! \param[in] angle where the missile comes from
	protected void DrawArrow(notnull RIS_ScreenState state, float angle)
	{
		float right = Math.Sin(angle * Math.DEG2RAD);
		float down = -Math.Cos(angle * Math.DEG2RAD);
		float begin = RADIUS * 0.93;
		foreach (RIS_AseSign sign : m_aSigns)
		{
			if (Math.AbsFloat(Math.MapAngle(GetBearing(state, sign.m_vPlace) - angle)) < BESIDE)
				begin = RADIUS * 0.66;
		}

		float neck = begin - 52;
		float tip = begin - 104;
		Stroke({X + right * begin, Y + down * begin, X + right * neck, Y + down * neck}, DANGER, 11);
		Fill({X + right * tip, Y + down * tip, X + right * neck - down * 24, Y + down * neck + right * 24, X + right * neck + down * 24, Y + down * neck - right * 24}, DANGER);
	}

	//------------------------------------------------------------------------------------------------
	//! Those that follow the helicopter stand in a frame, with a line to it. After a launch both flash. The most dangerous come
	//! first.
	protected void DrawRadars(notnull RIS_ScreenState state)
	{
		int count;
		for (int turn = 0; turn < 3; turn++)
		{
			foreach (RIS_AseSign sign : m_aSigns)
			{
				bool isGone = state.m_fTime - sign.m_fHeard >= 1;
				int kind = 1;
				if (isGone)
					kind = 2;
				else if (sign.m_bMissile)
					kind = 0;

				if (kind != turn || count >= MOST)
					continue;

				count++;
				if (isGone)
					m_fFade = GONE;

				float angle = GetBearing(state, sign.m_vPlace);
				bool isLit = !sign.m_bMissile || isGone || IsFlash(state);
				if (isLit && !isGone)
					Dashes(X, Y, angle, 36, RADIUS * 0.7, AMBER, 4);

				float away = RADIUS * 0.83;
				DrawSign(X + Math.Sin(angle * Math.DEG2RAD) * away, Y - Math.Cos(angle * Math.DEG2RAD) * away, sign.m_sCode, isLit && !isGone, state.m_fTime - sign.m_fBegun < NEW_TIME);
				m_fFade = 1;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A triangle with the number of the system at its upper right
	protected void DrawSign(float x, float y, string code, bool isFramed, bool isNew)
	{
		float size = 1.3;
		float half = 14 * size;
		float width = 4 * size;
		if (isNew)
			width = 6 * size;

		Stroke({x, y - half, x + half * 0.9, y + half * 0.75, x - half * 0.9, y + half * 0.75}, AMBER, width, true);
		Text(code, x + half * 0.75, y - half * 1.15, 17 * size, AMBER, -1, 2.8 * size);
		if (isFramed)
			Box(x - 27 * size, y - 33 * size, x + 31 * size, y + 21 * size, AMBER, false, 4 * size);
	}
}
