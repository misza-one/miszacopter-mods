//! The symbols in the helmet of the AH-64D pilot (IHADSS), only their strokes. Every place is given in pixels on a screen that is
//! 1080 high, from its middle, x to the right and y downwards. RIS_IhadssData has the numbers, RIS_IhadssPen puts the strokes on the
//! screen. What each symbol means, where its size comes from and what is our own stands in sources/ah64/HUD_SPIS.md, and
//! sources/ah64/hud/hud.py draws the same on photographs.
//!
//! The cursor of the rockets goes before everything else, after it the words and the target. Long lines leave them out, the marks of
//! the nose and of the way of the flight lose what would lie on them, and no upright stroke lies in the gaps of a broken cursor,
//! because it would look whole then.
class RIS_IhadssSymbols
{
	// Height of the letters, and of the heading in the middle of its scale
	protected static const float LETTER = 19;
	protected static const float HEADING_LETTER = 24;

	// The scale of the heading: pixels for a degree, degrees to its ends and to the last name, room for the number in its middle
	protected static const float TAPE = -254;
	protected static const float TAPE_NAMES = -276;
	protected static const float TAPE_NUMBER = -279;
	protected static const float TAPE_DEGREE = 1.9;
	protected static const float TAPE_END = 90;
	protected static const float TAPE_LAST = 84;
	protected static const float TAPE_ROOM = 42;
	protected static const float LUBBER_TOP = -243;
	protected static const float LUBBER_BOTTOM = -214;

	// The arrowhead below it: its tip, half its width and its height
	protected static const float WANTED_TIP = -242;
	protected static const float WANTED_SIDE = 6;
	protected static const float WANTED_HIGH = 12;

	// The line of sight, the mark on the target and the dots that say where to turn the head to it
	protected static const float SIGHT_INNER = 5;
	protected static const float SIGHT_OUTER = 15;
	protected static const float TARGET_FIELD = 22;
	protected static const float TARGET_HALF = 32;
	protected static const float DOT = 3.6;
	protected static const float DOT_PLACE = 26;
	protected static const float DOT_FROM = 50;

	// The cursor of the rockets, and where the gaps of a broken one begin and end
	protected static const float CURSOR_HALF = 34;
	protected static const float CURSOR_SIDE = 13;
	protected static const float CURSOR_GAP_FROM = 13;
	protected static const float CURSOR_GAP_TO = 25;

	// Where to put it when the target moves, and how far from the target that has to be to count
	protected static const float LEAD = 10;
	protected static const float LEAD_FROM = 12;

	//! Free room around the marks for aiming, and what is left of a cut line has to be longer than this
	protected static const float ROOM = 6;
	protected static const float SHORTEST = 18;

	// The point to fly to: half its width and the height of its tip, its lower corners, the dot in it, and where its words stand
	protected static const float POINT = 27;
	protected static const float POINT_FOOT = 13.5;
	protected static const float POINT_DOT = 2.4;
	protected static const float POINT_X = -222;
	protected static const float POINT_LINE_1 = 180;
	protected static const float POINT_LINE_2 = 207;

	// The horizon: pixels for a degree of pitch in both pictures, its ends, and between which heights it may be
	protected static const float CRUISE_DEGREE = 11.8;
	protected static const float TRANSITION_DEGREE = 5.9;
	protected static const float HORIZON_FROM = 46;
	protected static const float HORIZON_TO = 205;
	protected static const float DASH = 27;
	protected static const float DASH_STEP = 48;
	protected static const float TOP = -200;
	protected static const float BOTTOM = 190;
	protected static const float LADDER_BOTTOM = 140;
	protected static const float FOOT = 8;

	// The nose, the way of the flight, the movement over the ground at its longest, the seconds its ring looks ahead
	protected static const float NOSE = 24;
	protected static const float NOSE_ARM = 8;
	protected static const float WAY = 10;
	protected static const float WAY_WING = 11;
	protected static const int WAY_CORNERS = 20;
	protected static const float LONGEST = 200;
	protected static const float TRANSITION_KNOTS = 60;
	protected static const float HOVER_KNOTS = 6;
	protected static const float RING = 8;
	protected static const float RING_SECONDS = 3;

	// The place where the hover began: pixels for a foot, how large it is, and feet from there before it is shown
	protected static const float BEGAN_FOOT = 5;
	protected static const float BEGAN_SIZE = 27;
	protected static const float BEGAN_FROM = 5;

	// The numbers: their right ends
	protected static const float SPEED_X = -240;
	protected static const float HEIGHT_X = 288;
	protected static const float HEIGHT_Y = -18;
	protected static const float SEA_Y = -219;
	protected static const float HIGHEST = 1428;

	// The scale of climbing: right end of its marks, half its height, feet a minute at its ends
	protected static const float CLIMB_X = 341;
	protected static const float CLIMB_HALF = 172;
	protected static const float CLIMB_MOST = 1000;

	// The bar of the height: left and right, left end of its marks, feet at its top, and below which it comes back
	protected static const float BAR_LEFT = 346;
	protected static const float BAR_RIGHT = 354;
	protected static const float BAR_MARKS = 359;
	protected static const float BAR_MOST = 200;
	protected static const float BAR_BACK = 180;

	// The ball, and how many degrees of slip move it by its own width
	protected static const float BALL_Y = 234;
	protected static const float BALL = 9;
	protected static const float BALL_ROOM = 13;
	protected static const float BALL_DEGREES = 10;

	// The window of the sensor: 180 degrees wide, from 20 above the nose to 45 below it, and what the pilot sees of that
	protected static const float WINDOW_SIDE = 88;
	protected static const float WINDOW_TOP = 248;
	protected static const float WINDOW_BOTTOM = 307;
	protected static const float WINDOW_WIDE = 180;
	protected static const float WINDOW_ABOVE = 20;
	protected static const float WINDOW_HIGH = 65;
	protected static const float VIEW_SIDE = 20;
	protected static const float VIEW_UP = 15;

	// Where the head of an infrared missile looks, and what says that it has found something
	protected static const float SEEKER = 26;
	protected static const float SEEKER_FROM = 30;
	protected static const float SEEKER_TO = 39;

	// The words beside the window
	protected static const float LINE_1 = 267;
	protected static const float LINE_2 = 294;
	protected static const float LEFT = -300;
	protected static const float RANGE_X = -104;
	protected static const float RIGHT = 104;
	protected static const float SOURCE_X = 212;
	protected static const float MESSAGE_Y = 204;

	//! Only valid inside of Draw
	protected RIS_IhadssPen m_Pen;

	//! What long lines leave out: left, top, right and bottom of every field. The first is that of the cursor while there is one.
	protected ref array<float> m_aKept = {};
	protected bool m_bCursor;
	protected float m_fCursorX;
	protected float m_fCursorY;

	//! Where to put the cursor when that is not on the target
	protected bool m_bLead;
	protected float m_fLeadX;
	protected float m_fLeadY;

	//! The same as the first for the words, which are drawn last but go before the target
	protected ref array<float> m_aWords = {};

	//! Used again for every path, and what is left of a long line while that is cut
	protected ref array<float> m_aPoints = {};
	protected ref array<float> m_aPieces = {};
	protected ref array<float> m_aRest = {};

	//! How the horizon lies now
	protected float m_fSinus;
	protected float m_fCosinus;
	protected float m_fShift;

	//! True while the bar of the height is there
	protected bool m_bBar;

	//------------------------------------------------------------------------------------------------
	void Draw(notnull RIS_IhadssData data, notnull RIS_IhadssPen pen)
	{
		m_Pen = pen;
		m_aKept.Clear();
		m_bCursor = false;
		m_bLead = false;
		bool isCruise = data.m_ePicture == RIS_EIhadssPicture.CRUISE;
		bool isTransition = data.m_ePicture == RIS_EIhadssPicture.TRANSITION;

		KeepWords(data);
		DrawHeading(data);
		if (data.m_bImpact)
			DrawCursor(data.m_vImpact[0], data.m_vImpact[1], data.m_bWhole);

		if (data.m_bLineOfSight)
			DrawArms(0, 0, SIGHT_INNER, SIGHT_OUTER);

		if (data.m_bTarget)
			DrawTarget(data);

		if (!data.m_sPoint.IsEmpty())
			DrawPoint(data);

		if (data.m_iSeeker > 0)
			DrawSeeker(data.m_vSeeker[0], data.m_vSeeker[1], data.m_iSeeker);

		// What belongs only to flying goes away with left Shift + H
		if (!data.m_bLess)
		{
			if (isCruise)
				DrawHorizon(data.m_fPitch, data.m_fBank);
			else if (isTransition)
				DrawDashedHorizon(data.m_fPitch, data.m_fBank);

			if (data.m_bPath && (isCruise || isTransition))
				DrawPath(data.m_vPath[0], data.m_vPath[1]);

			if (isTransition)
				DrawMovement(data, TRANSITION_KNOTS);
			else if (!isCruise)
				DrawMovement(data, HOVER_KNOTS);

			if (data.m_bBegan && data.m_ePicture == RIS_EIhadssPicture.BOB_UP)
				DrawBegan(data.m_fBeganRight, data.m_fBeganAhead);

			if (data.m_bNose)
				DrawNose(data.m_vNose[0], data.m_vNose[1]);

			DrawClimb(data.m_fClimb);
			DrawBar(data.m_fHeight);
			DrawBall(data);
			DrawWindow(data);
		}

		DrawNumbers(data, isCruise && !data.m_bLess);
		DrawWords(data);
		m_Pen = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawHeading(notnull RIS_IhadssData data)
	{
		for (int i = 0; i < 36; i++)
		{
			float off = GetTurn(i * 10, data.m_fHeading);
			if (Math.AbsFloat(off) > TAPE_END)
				continue;

			float x = off * TAPE_DEGREE;
			bool isNamed = i % 3 == 0;
			float half = 4;
			if (isNamed)
				half = 8;

			m_Pen.Line(x, TAPE - half, x, TAPE + half);
			if (!isNamed || Math.AbsFloat(off) >= TAPE_LAST)
				continue;

			string name = GetCompassName(i);
			if (Math.AbsFloat(x) > TAPE_ROOM + RIS_LatinStrokes.GetWidth(name, LETTER) * 0.5)
				m_Pen.Text(name, x, TAPE_NAMES, LETTER, 0);
		}

		int heading = Math.Round(data.m_fHeading);
		heading = heading % 360;
		m_Pen.Text(heading.ToString(3), 0, TAPE_NUMBER, HEADING_LETTER, 0);
		m_Pen.Line(0, LUBBER_TOP, 0, LUBBER_BOTTOM);
		if (!data.m_bWanted || data.m_bLess && data.m_sPoint.IsEmpty())
			return;

		float wanted = Math.Clamp(GetTurn(data.m_fWanted, data.m_fHeading), -TAPE_END, TAPE_END) * TAPE_DEGREE;
		m_Pen.Line(wanted - WANTED_SIDE, WANTED_TIP + WANTED_HIGH, wanted, WANTED_TIP);
		m_Pen.Line(wanted, WANTED_TIP, wanted + WANTED_SIDE, WANTED_TIP + WANTED_HIGH);
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from one heading to the other, positive to the right
	protected static float GetTurn(float to, float from)
	{
		return Math.Repeat(to - from + 180, 360) - 180;
	}

	//------------------------------------------------------------------------------------------------
	//! \return -1 for what is negative, otherwise 1
	protected static float GetSide(float value)
	{
		if (value < 0)
			return -1;

		return 1;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] tens tens of degrees
	protected static string GetCompassName(int tens)
	{
		switch (tens)
		{
			case 0: return "N";
			case 9: return "E";
			case 18: return "S";
			case 27: return "W";
		}

		return tens.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Where the rockets hit, a tall I. This has to be drawn before everything that gives way to it.
	protected void DrawCursor(float x, float y, bool isWhole)
	{
		m_bCursor = true;
		m_fCursorX = x;
		m_fCursorY = y;
		Keep(x, y, CURSOR_SIDE, CURSOR_HALF);
		m_Pen.Line(x - CURSOR_SIDE, y - CURSOR_HALF, x + CURSOR_SIDE, y - CURSOR_HALF);
		m_Pen.Line(x - CURSOR_SIDE, y + CURSOR_HALF, x + CURSOR_SIDE, y + CURSOR_HALF);
		if (isWhole)
		{
			m_Pen.Line(x, y - CURSOR_HALF, x, y + CURSOR_HALF);
			return;
		}

		m_Pen.Line(x, y - CURSOR_HALF, x, y - CURSOR_GAP_TO);
		m_Pen.Line(x, y - CURSOR_GAP_FROM, x, y + CURSOR_GAP_FROM);
		m_Pen.Line(x, y + CURSOR_GAP_TO, x, y + CURSOR_HALF);
	}

	//------------------------------------------------------------------------------------------------
	//! The four arms of a cross. Upright ones that lie on the bar of the cursor would close its gaps, and none lies on a word or on
	//! the diamond beside the target.
	protected void DrawArms(float x, float y, float inner, float outer)
	{
		float middle = (inner + outer) * 0.5;
		float half = (outer - inner) * 0.5;
		if (IsArmFree(x + middle, y, half))
			m_Pen.Line(x + inner, y, x + outer, y);

		if (IsArmFree(x - middle, y, half))
			m_Pen.Line(x - inner, y, x - outer, y);

		if (!IsOnCursor(x, y + middle) && IsArmFree(x, y + middle, half))
			m_Pen.Line(x, y + inner, x, y + outer);

		if (!IsOnCursor(x, y - middle) && IsArmFree(x, y - middle, half))
			m_Pen.Line(x, y - inner, x, y - outer);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y middle of the arm
	//! \param[in] half of its length
	protected bool IsArmFree(float x, float y, float half)
	{
		if (m_bLead && Math.AbsFloat(x - m_fLeadX) < LEAD + half && Math.AbsFloat(y - m_fLeadY) < LEAD + half)
			return false;

		return !IsOnWord(x, y);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsOnCursor(float x, float y)
	{
		return m_bCursor && Math.AbsFloat(x - m_fCursorX) < 5 && Math.AbsFloat(y - m_fCursorY) < CURSOR_HALF + 2;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsOnWord(float x, float y)
	{
		for (int i = 0, count = m_aWords.Count(); i < count; i += 4)
		{
			if (x > m_aWords[i] && x < m_aWords[i + 2] && y > m_aWords[i + 1] && y < m_aWords[i + 3])
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true on the cursor of the rockets, with some room around it, and on a word
	protected bool IsTaken(float x, float y)
	{
		if (m_bCursor && Math.AbsFloat(x - m_fCursorX) < CURSOR_SIDE + ROOM && Math.AbsFloat(y - m_fCursorY) < CURSOR_HALF + ROOM)
			return true;

		return IsOnWord(x, y);
	}

	//------------------------------------------------------------------------------------------------
	//! A broken cross on the target, or dots beside the line of sight on the side where it is
	protected void DrawTarget(notnull RIS_IhadssData data)
	{
		float x = data.m_vTarget[0];
		float y = data.m_vTarget[1];
		if (!data.m_bTargetInView)
		{
			if (Math.AbsFloat(x) > DOT_FROM)
				DrawCircle(DOT_PLACE * GetSide(x), 0, DOT, 12, true);

			if (Math.AbsFloat(y) > DOT_FROM)
				DrawCircle(0, DOT_PLACE * GetSide(y), DOT, 12, true);

			return;
		}

		if (IsOnWindow(data, x, y))
			return;

		// The cursor belongs somewhere else than on the target when that moves
		m_fLeadX = data.m_vAim[0];
		m_fLeadY = data.m_vAim[1];
		m_bLead = data.m_bAim && (Math.AbsFloat(m_fLeadX - x) >= LEAD_FROM || Math.AbsFloat(m_fLeadY - y) >= LEAD_FROM);
		Keep(x, y, TARGET_FIELD, TARGET_FIELD);
		DrawArms(x, y, 8, 17);
		DrawArms(x, y, 23, 32);
		if (!m_bLead)
			return;

		Keep(m_fLeadX, m_fLeadY, LEAD, LEAD);
		m_aPoints.Clear();
		AddPoint(m_fLeadX, m_fLeadY - LEAD);
		AddPoint(m_fLeadX + LEAD, m_fLeadY);
		AddPoint(m_fLeadX, m_fLeadY + LEAD);
		AddPoint(m_fLeadX - LEAD, m_fLeadY);
		m_Pen.Path(m_aPoints, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for a mark that has come to lie on the lower window or a word, because the pilot looks up. Half a mark between
	//! words would only make them hard to read.
	protected bool IsOnWindow(notnull RIS_IhadssData data, float x, float y)
	{
		return IsOnWord(x, y) || !data.m_bLess && Math.AbsFloat(x) < WINDOW_SIDE + ROOM && y > WINDOW_TOP - ROOM && y < WINDOW_BOTTOM + ROOM;
	}

	//------------------------------------------------------------------------------------------------
	//! The place to fly to is a diamond without its lower corner, as large as the mark of the flight path needs to lie in it. Its name,
	//! how far it is and in what time the helicopter is there stand above the lower window.
	protected void DrawPoint(notnull RIS_IhadssData data)
	{
		DrawPointWord(data.m_sPoint, LEFT, POINT_LINE_1);
		DrawPointWord(data.m_sPointRange, POINT_X, POINT_LINE_1);
		DrawPointWord(data.m_sPointTime, POINT_X, POINT_LINE_2);
		DrawPointMark(data);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawPointMark(notnull RIS_IhadssData data)
	{
		float x = data.m_vPoint[0];
		float y = data.m_vPoint[1];
		if (!data.m_bPointInView || IsOnWindow(data, x, y))
			return;

		Keep(x, y, POINT, POINT);
		m_aPoints.Clear();
		AddPoint(x, y - POINT);
		AddPoint(x + POINT, y);
		AddPoint(x + POINT_FOOT, y + POINT_FOOT);
		AddPoint(x - POINT_FOOT, y + POINT_FOOT);
		AddPoint(x - POINT, y);
		m_Pen.Path(m_aPoints, true);
		DrawCircle(x, y, POINT_DOT, 12, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x its left end. Long lines leave the word free.
	protected void DrawPointWord(string word, float x, float y)
	{
		if (word.IsEmpty())
			return;

		float half = RIS_LatinStrokes.GetWidth(word, LETTER) * 0.5;
		Keep(x + half, y, half, LETTER * 0.5);
		DrawWord(word, x, y, -1);
	}

	//------------------------------------------------------------------------------------------------
	//! A broken circle while it searches, with four strokes around when it has found something, a whole one when it holds that. A
	//! dot in the middle would cover a helicopter that is far away.
	protected void DrawSeeker(float x, float y, int step)
	{
		if (step > 2)
		{
			DrawCircle(x, y, SEEKER, 28, false);
			return;
		}

		if (step == 2)
		{
			m_Pen.Line(x + SEEKER_FROM, y, x + SEEKER_TO, y);
			m_Pen.Line(x - SEEKER_FROM, y, x - SEEKER_TO, y);
			m_Pen.Line(x, y + SEEKER_FROM, x, y + SEEKER_TO);
			m_Pen.Line(x, y - SEEKER_FROM, x, y - SEEKER_TO);
		}

		for (int i = 0; i < 8; i++)
		{
			m_aPoints.Clear();
			for (int k = 0; k < 5; k++)
			{
				float angle = Math.PI2 * (i + 0.16 + 0.17 * k) / 8;
				AddPoint(x + SEEKER * Math.Sin(angle), y - SEEKER * Math.Cos(angle));
			}

			m_Pen.Path(m_aPoints, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! It moves by half a degree for a degree of pitch, as the real one: it is not on the horizon one sees
	protected void DrawHorizon(float pitch, float bank)
	{
		TakeAttitude(pitch * CRUISE_DEGREE, bank);
		for (int side = -1; side <= 1; side += 2)
		{
			if (IsInside(side * HORIZON_FROM, 0) && IsInside(side * HORIZON_TO, 0))
				DrawTurned(side * HORIZON_FROM, 0, side * HORIZON_TO, 0);
		}

		DrawRung(20, 34, 97);
		DrawRung(10, 22, 86);
		DrawRung(-10, 22, 86);
		DrawRung(-20, 34, 97);
	}

	//------------------------------------------------------------------------------------------------
	//! One step of the ladder on both sides, below the horizon broken in three. Its feet point to the horizon.
	protected void DrawRung(int degrees, float near, float far)
	{
		float y = -degrees * CRUISE_DEGREE;
		if (m_fShift + y > LADDER_BOTTOM)
			return;

		float foot = FOOT;
		if (degrees < 0)
			foot = -FOOT;

		for (int side = -1; side <= 1; side += 2)
		{
			// A piece that would not fit is left out, and the number stands only beside a step that is whole
			bool isWhole = true;
			if (degrees > 0)
			{
				isWhole = IsInside(side * near, y) && IsInside(side * far, y) && IsInside(side * far, y + foot);
				if (isWhole)
				{
					bool isLeft = DrawTurned(side * near, y, side * far, y);
					isWhole = DrawTurned(side * far, y, side * far, y + foot) || isLeft;
				}
			}
			else
			{
				float piece = (far - near) / 3;
				for (int i = 0; i < 3; i++)
				{
					float begin = near + piece * i;
					if (i > 0)
						begin += 4;

					float end = near + piece * (i + 1);
					bool isThere = IsInside(side * begin, y) && IsInside(side * end, y) && (i < 2 || IsInside(side * end, y + foot));
					if (isThere)
					{
						isThere = DrawTurned(side * begin, y, side * end, y);
						if (i == 2)
							isThere = DrawTurned(side * end, y, side * end, y + foot) || isThere;
					}

					isWhole = isWhole && isThere;
				}
			}

			if (!isWhole)
				continue;

			float wordX = GetTurnedX(side * (far + 20), y + foot * 0.5);
			float wordY = GetTurnedY(side * (far + 20), y + foot * 0.5);
			if (!IsKept(wordX, wordY, 14, 10))
				m_Pen.Text(Math.AbsInt(degrees).ToString(), wordX, wordY, LETTER, 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A quarter of a degree for a degree of pitch
	protected void DrawDashedHorizon(float pitch, float bank)
	{
		TakeAttitude(pitch * TRANSITION_DEGREE, bank);
		for (int i = 0; i < 4; i++)
		{
			float begin = HORIZON_FROM + i * DASH_STEP;
			for (int side = -1; side <= 1; side += 2)
			{
				if (IsInside(side * begin, 0) && IsInside(side * (begin + DASH), 0))
					DrawTurned(side * begin, 0, side * (begin + DASH), 0);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeAttitude(float shift, float bank)
	{
		m_fShift = shift;
		m_fSinus = Math.Sin(-bank * Math.DEG2RAD);
		m_fCosinus = Math.Cos(-bank * Math.DEG2RAD);
	}

	//------------------------------------------------------------------------------------------------
	protected float GetTurnedX(float x, float y)
	{
		return x * m_fCosinus - (y + m_fShift) * m_fSinus;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetTurnedY(float x, float y)
	{
		return x * m_fSinus + (y + m_fShift) * m_fCosinus;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsInside(float x, float y)
	{
		float height = GetTurnedY(x, y);
		return height > TOP && height < BOTTOM;
	}

	//------------------------------------------------------------------------------------------------
	protected bool DrawTurned(float fromX, float fromY, float toX, float toY)
	{
		return DrawLong(GetTurnedX(fromX, fromY), GetTurnedY(fromX, fromY), GetTurnedX(toX, toY), GetTurnedY(toX, toY), false);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the helicopter flies to: a circle with wings and a tail. In an attack it often lies on the cursor: then it is left out,
	//! and beside the cursor it loses what would lie on it.
	protected void DrawPath(float x, float y)
	{
		// Less than two thirds of the circle would be left, and nobody would know what that is
		float room = ROOM + WAY * 0.5;
		if (m_bCursor && Math.AbsFloat(x - m_fCursorX) < CURSOR_SIDE + room && Math.AbsFloat(y - m_fCursorY) < CURSOR_HALF + room)
			return;

		m_aPoints.Clear();
		for (int i = 0; i <= WAY_CORNERS; i++)
		{
			float angle = Math.PI2 * i / WAY_CORNERS;
			float nextX = x + WAY * Math.Sin(angle);
			float nextY = y - WAY * Math.Cos(angle);
			if (!IsTaken(nextX, nextY))
			{
				AddPoint(nextX, nextY);
				continue;
			}

			EndPath();
		}

		EndPath();
		DrawFree(x - WAY, y, x - WAY - WAY_WING, y);
		DrawFree(x + WAY, y, x + WAY + WAY_WING, y);
		DrawFree(x, y - WAY, x, y - WAY - WAY_WING);
	}

	//------------------------------------------------------------------------------------------------
	//! Draw the open path that has been collected, when it is one
	protected void EndPath()
	{
		if (m_aPoints.Count() > 2)
			m_Pen.Path(m_aPoints, false);

		m_aPoints.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! A short line, only when neither of its ends lies on something more important
	protected void DrawFree(float fromX, float fromY, float toX, float toY)
	{
		if (!IsTaken(fromX, fromY) && !IsTaken(toX, toY))
			m_Pen.Line(fromX, fromY, toX, toY);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the nose points: the four corners of a diamond. One that would grow together with the line of sight is left out.
	protected void DrawNose(float x, float y)
	{
		DrawCorner(x, y - NOSE, 0, -1);
		DrawCorner(x + NOSE, y, 1, 0);
		DrawCorner(x, y + NOSE, 0, 1);
		DrawCorner(x - NOSE, y, -1, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] outX,outY where the corner points
	protected void DrawCorner(float x, float y, float outX, float outY)
	{
		if (Math.AbsFloat(x) < SIGHT_OUTER + 5 && Math.AbsFloat(y) < SIGHT_OUTER + 5 || IsTaken(x, y))
			return;

		m_aPoints.Clear();
		AddPoint(x - (outX + outY) * NOSE_ARM, y - (outY + outX) * NOSE_ARM);
		AddPoint(x, y);
		AddPoint(x - (outX - outY) * NOSE_ARM, y - (outY - outX) * NOSE_ARM);
		m_Pen.Path(m_aPoints, false);
	}

	//------------------------------------------------------------------------------------------------
	//! A line out of the middle to where the helicopter moves over the ground, ahead is up. The ring shows where its end will be
	//! in a moment. Both give way only to the cursor, because the target may lie right in their way.
	//! \param[in] most knots at which the line is as long as it gets
	protected void DrawMovement(notnull RIS_IhadssData data, float most)
	{
		float right = data.m_fRight;
		float ahead = data.m_fAhead;
		float speed = Math.Sqrt(right * right + ahead * ahead);
		if (speed > 0.01)
		{
			float length = LONGEST * Math.Min(1, speed / most) / speed;
			DrawLong(0, 0, right * length, -ahead * length, true);
		}

		if (!data.m_bPush)
			return;

		// Beyond its scale the line stands still, then the ring begins in the middle
		if (speed > most)
		{
			right = 0;
			ahead = 0;
		}

		right += data.m_fPushRight * RING_SECONDS;
		ahead += data.m_fPushAhead * RING_SECONDS;
		speed = Math.Sqrt(right * right + ahead * ahead);
		float far;
		if (speed > 0.01)
			far = LONGEST * Math.Min(1, speed / most) / speed;

		if (!m_bCursor || Math.AbsFloat(right * far - m_fCursorX) > CURSOR_SIDE + 10 || Math.AbsFloat(-ahead * far - m_fCursorY) > CURSOR_HALF + 10)
			DrawCircle(right * far, -ahead * far, RING, 16, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the hover began, an octagon 12 feet wide
	//! \param[in] right,ahead feet from the helicopter to there
	protected void DrawBegan(float right, float ahead)
	{
		float far = Math.Sqrt(right * right + ahead * ahead);
		if (far < BEGAN_FROM)
			return;

		float scale = Math.Min(BEGAN_FOOT, LONGEST / far);
		m_aPoints.Clear();
		for (int i = 0; i < 8; i++)
		{
			float angle = (22.5 + 45 * i) * Math.DEG2RAD;
			AddPoint(right * scale + BEGAN_SIZE * Math.Sin(angle), -ahead * scale - BEGAN_SIZE * Math.Cos(angle));
		}

		m_Pen.Path(m_aPoints, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] climb feet a minute
	protected void DrawClimb(float climb)
	{
		for (int i = -10; i <= 10; i++)
		{
			int step = Math.AbsInt(i);
			if (step > 5 && step < 10)
				continue;

			float length = 9;
			if (step == 0)
				length = 25;
			else if (step == 5 || step == 10)
				length = 17;

			float height = HEIGHT_Y - i * CLIMB_HALF / 10;
			m_Pen.Line(CLIMB_X - length, height, CLIMB_X, height);
		}

		float y = HEIGHT_Y - Math.Clamp(climb / CLIMB_MOST, -1, 1) * CLIMB_HALF;
		m_aPoints.Clear();
		AddPoint(CLIMB_X - 37, y - 6.5);
		AddPoint(CLIMB_X - 26, y);
		AddPoint(CLIMB_X - 37, y + 6.5);
		m_Pen.Area(m_aPoints);
		if (Math.AbsFloat(climb) <= CLIMB_MOST)
			return;

		int hundreds = Math.Round(Math.AbsFloat(climb) / 100) * 100;
		m_Pen.Text(hundreds.ToString(), CLIMB_X, y - 18 * GetSide(climb), LETTER, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] height feet over the ground
	protected void DrawBar(float height)
	{
		if (height > BAR_MOST)
			m_bBar = false;
		else if (height < BAR_BACK)
			m_bBar = true;

		if (!m_bBar)
			return;

		float bottom = HEIGHT_Y + CLIMB_HALF;
		float foot = 2 * CLIMB_HALF / BAR_MOST;
		float top = bottom - Math.Max(height, 0) * foot;
		m_aPoints.Clear();
		AddPoint(BAR_LEFT, bottom);
		AddPoint(BAR_RIGHT, bottom);
		AddPoint(BAR_RIGHT, top);
		AddPoint(BAR_LEFT, top);
		if (bottom - top > 0.5)
			m_Pen.Area(m_aPoints);

		for (int feet = 0; feet <= 200; feet += 10)
		{
			bool isLong = feet % 50 == 0;
			if (feet > 50 && !isLong)
				continue;

			float length = 9;
			if (isLong)
				length = 17;

			m_Pen.Line(BAR_MARKS, bottom - feet * foot, BAR_MARKS + length, bottom - feet * foot);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawBall(notnull RIS_IhadssData data)
	{
		m_Pen.Line(-BALL_ROOM, BALL_Y - 12, -BALL_ROOM, BALL_Y + 12);
		m_Pen.Line(BALL_ROOM, BALL_Y - 12, BALL_ROOM, BALL_Y + 12);
		float off;
		if (data.m_bSlips)
			off = Math.Clamp(data.m_fSlip / BALL_DEGREES, -3, 3) * 2 * BALL;

		DrawCircle(off, BALL_Y, BALL, 18, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the pilot looks, and as a dot where the camera of the gunner looks
	protected void DrawWindow(notnull RIS_IhadssData data)
	{
		DrawBox(-WINDOW_SIDE, WINDOW_TOP, WINDOW_SIDE, WINDOW_BOTTOM);
		float zero = GetWindowY(0);
		m_Pen.Line(-WINDOW_SIDE, zero, -WINDOW_SIDE + 7, zero);
		m_Pen.Line(WINDOW_SIDE, zero, WINDOW_SIDE - 7, zero);
		m_Pen.Line(0, WINDOW_TOP, 0, WINDOW_TOP + 6);
		m_Pen.Line(0, WINDOW_BOTTOM, 0, WINDOW_BOTTOM - 6);

		float wide = GetWindowX(VIEW_SIDE);
		float high = GetWindowY(0) - GetWindowY(VIEW_UP);
		float x = Math.Clamp(GetWindowX(data.m_fHeadRight), -WINDOW_SIDE + wide, WINDOW_SIDE - wide);
		float y = Math.Clamp(GetWindowY(data.m_fHeadUp), WINDOW_TOP + high, WINDOW_BOTTOM - high);
		DrawBox(x - wide, y - high, x + wide, y + high);
		if (!data.m_bCamera)
			return;

		x = Math.Clamp(GetWindowX(data.m_fCameraRight), -WINDOW_SIDE + 5, WINDOW_SIDE - 5);
		y = Math.Clamp(GetWindowY(data.m_fCameraUp), WINDOW_TOP + 5, WINDOW_BOTTOM - 5);
		DrawCircle(x, y, DOT, 12, true);
	}

	//------------------------------------------------------------------------------------------------
	protected static float GetWindowX(float degrees)
	{
		return degrees * 2 * WINDOW_SIDE / WINDOW_WIDE;
	}

	//------------------------------------------------------------------------------------------------
	protected static float GetWindowY(float degrees)
	{
		return WINDOW_TOP + (WINDOW_ABOVE - degrees) * (WINDOW_BOTTOM - WINDOW_TOP) / WINDOW_HIGH;
	}

	//------------------------------------------------------------------------------------------------
	//! Speed through the air, height over the ground and, in fast flight, over the sea. A frame says that the helicopter holds that.
	protected void DrawNumbers(notnull RIS_IhadssData data, bool hasSea)
	{
		int speed = Math.Round(data.m_fSpeed);
		DrawNumber(speed.ToString(), SPEED_X, 0, data.m_bHolds);
		if (data.m_fHeight <= HIGHEST)
		{
			int height = Math.Round(data.m_fHeight);
			if (height >= 50)
				height = Math.Round(data.m_fHeight / 10) * 10;

			DrawNumber(height.ToString(), HEIGHT_X, HEIGHT_Y, data.m_bHolds);
		}

		if (!hasSea)
			return;

		int sea = Math.Round(data.m_fSea / 10) * 10;
		m_Pen.Text(sea.ToString(), HEIGHT_X, SEA_Y, LETTER, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x its right end
	protected void DrawNumber(string number, float x, float y, bool isHeld)
	{
		m_Pen.Text(number, x, y, LETTER, 1);
		if (!isHeld)
			return;

		float left = x - RIS_LatinStrokes.GetWidth(number, LETTER) - 8;
		float right = x + 8;
		float top = y - LETTER * 0.5 - 7;
		float bottom = y + LETTER * 0.5 + 7;
		m_aPoints.Clear();
		AddPoint(left + 5, top);
		AddPoint(right - 5, top);
		AddPoint(right, top + 5);
		AddPoint(right, bottom - 5);
		AddPoint(right - 5, bottom);
		AddPoint(left + 5, bottom);
		AddPoint(left, bottom - 5);
		AddPoint(left, top + 5);
		m_Pen.Path(m_aPoints, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Remember where words will stand
	protected void KeepWords(notnull RIS_IhadssData data)
	{
		m_aWords.Clear();
		KeepWord(data.m_sReason, 0, MESSAGE_Y, 0);
		KeepWord(data.m_sRange, RANGE_X, LINE_1, 1);
		KeepWord(data.m_sSource, SOURCE_X, LINE_1, -1);
		KeepWord(data.m_sWeapon, RIGHT, LINE_2, -1);
		KeepWord(data.m_sStatus, LEFT, LINE_2, -1);
		if (data.m_bLess)
			return;

		KeepWord(data.m_sSight, LEFT, LINE_1, -1);
		KeepWord(data.m_sOther, RIGHT, LINE_1, -1);
	}

	//------------------------------------------------------------------------------------------------
	protected void KeepWord(string word, float x, float y, int align)
	{
		if (word.IsEmpty())
			return;

		float width = RIS_LatinStrokes.GetWidth(word, LETTER);
		float left = x - width * (align + 1) * 0.5;
		m_aWords.Insert(left - 4);
		m_aWords.Insert(y - LETTER * 0.5 - 4);
		m_aWords.Insert(left + width + 4);
		m_aWords.Insert(y + LETTER * 0.5 + 4);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawWords(notnull RIS_IhadssData data)
	{
		if (!data.m_bLess)
		{
			DrawWord(data.m_sSight, LEFT, LINE_1, -1);
			DrawWord(data.m_sOther, RIGHT, LINE_1, -1);
		}

		DrawWord(data.m_sStatus, LEFT, LINE_2, -1);
		DrawWord(data.m_sRange, RANGE_X, LINE_1, 1);
		DrawWord(data.m_sSource, SOURCE_X, LINE_1, -1);
		DrawWord(data.m_sWeapon, RIGHT, LINE_2, -1);
		DrawWord(data.m_sReason, 0, MESSAGE_Y, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawWord(string word, float x, float y, int align)
	{
		if (!word.IsEmpty())
			m_Pen.Text(word, x, y, LETTER, align);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawBox(float left, float top, float right, float bottom)
	{
		m_aPoints.Clear();
		AddPoint(left, top);
		AddPoint(right, top);
		AddPoint(right, bottom);
		AddPoint(left, bottom);
		m_Pen.Path(m_aPoints, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawCircle(float x, float y, float radius, int corners, bool isFilled)
	{
		m_aPoints.Clear();
		for (int i = 0; i < corners; i++)
		{
			float angle = Math.PI2 * i / corners;
			AddPoint(x + radius * Math.Sin(angle), y - radius * Math.Cos(angle));
		}

		if (isFilled)
			m_Pen.Area(m_aPoints);
		else
			m_Pen.Path(m_aPoints, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPoint(float x, float y)
	{
		m_aPoints.Insert(x);
		m_aPoints.Insert(y);
	}

	//------------------------------------------------------------------------------------------------
	//! Long lines that are drawn after this leave that place free
	protected void Keep(float x, float y, float halfWidth, float halfHeight)
	{
		m_aKept.Insert(x - halfWidth - ROOM);
		m_aKept.Insert(y - halfHeight - ROOM);
		m_aKept.Insert(x + halfWidth + ROOM);
		m_aKept.Insert(y + halfHeight + ROOM);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when something of that size would stand in a place that is kept free
	protected bool IsKept(float x, float y, float halfWidth, float halfHeight)
	{
		for (int i = 0, count = m_aKept.Count(); i < count; i += 4)
		{
			if (x > m_aKept[i] - halfWidth && x < m_aKept[i + 2] + halfWidth && y > m_aKept[i + 1] - halfHeight && y < m_aKept[i + 3] + halfHeight)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A line that gives way
	//! \param[in] onlyCursor true when it gives way to the cursor alone, but with more room
	//! \return false when nothing is left of it
	protected bool DrawLong(float fromX, float fromY, float toX, float toY, bool onlyCursor)
	{
		float wayX = toX - fromX;
		float wayY = toY - fromY;
		m_aPieces.Clear();
		m_aPieces.Insert(0);
		m_aPieces.Insert(1);
		if (!onlyCursor)
		{
			for (int i = 0, count = m_aKept.Count(); i < count; i += 4)
			{
				Cut(fromX, fromY, wayX, wayY, m_aKept[i], m_aKept[i + 1], m_aKept[i + 2], m_aKept[i + 3]);
			}
		}
		else if (m_bCursor)
		{
			float side = CURSOR_SIDE + 4;
			float half = CURSOR_HALF + 4;
			Cut(fromX, fromY, wayX, wayY, m_fCursorX - side, m_fCursorY - half, m_fCursorX + side, m_fCursorY + half);
		}

		bool isLeft;
		float length = Math.Sqrt(wayX * wayX + wayY * wayY);
		for (int i = 0, count = m_aPieces.Count(); i < count; i += 2)
		{
			// What is left of a line that was cut is only shown when it cannot be taken for a mark of its own
			float begin = m_aPieces[i];
			float end = m_aPieces[i + 1];
			if (end - begin < 0.999 && (end - begin) * length <= SHORTEST)
				continue;

			m_Pen.Line(fromX + wayX * begin, fromY + wayY * begin, fromX + wayX * end, fromY + wayY * end);
			isLeft = true;
		}

		return isLeft;
	}

	//------------------------------------------------------------------------------------------------
	//! Take what lies in that field out of the pieces of a line. They are given as parts of its length.
	protected void Cut(float fromX, float fromY, float wayX, float wayY, float left, float top, float right, float bottom)
	{
		float begin = 0;
		float end = 1;
		if (!Clip(fromX, wayX, left, right, begin, end) || !Clip(fromY, wayY, top, bottom, begin, end) || begin >= end)
			return;

		m_aRest.Clear();
		for (int i = 0, count = m_aPieces.Count(); i < count; i += 2)
		{
			AddPiece(m_aPieces[i], Math.Min(m_aPieces[i + 1], begin));
			AddPiece(Math.Max(m_aPieces[i], end), m_aPieces[i + 1]);
		}

		m_aPieces.Copy(m_aRest);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPiece(float begin, float end)
	{
		if (end - begin < 0.000001)
			return;

		m_aRest.Insert(begin);
		m_aRest.Insert(end);
	}

	//------------------------------------------------------------------------------------------------
	//! In one direction: between which parts of the line it is inside
	//! \return false when it never is
	protected static bool Clip(float from, float way, float low, float high, inout float begin, inout float end)
	{
		if (Math.AbsFloat(way) < 0.000001)
			return from > low && from < high;

		float first = (low - from) / way;
		float second = (high - from) / way;
		begin = Math.Max(begin, Math.Min(first, second));
		end = Math.Min(end, Math.Max(first, second));
		return true;
	}
}
