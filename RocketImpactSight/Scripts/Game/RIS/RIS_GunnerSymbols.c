//! The symbols in the helmet of the gunner of the AH-64D. They are those of the pilot at the same places, only fewer, and none of them
//! ever lies on a screen of the cockpit.
class RIS_GunnerSymbols : RIS_IhadssSymbols
{
	// The arrow below the scale for the look of the pilot (alternate sensor bearing): half its width, its height, both ends of its stem
	protected static const float PILOT_SIDE = 5.5;
	protected static const float PILOT_HIGH = 11;
	protected static const float PILOT_STEM = 10;
	protected static const float PILOT_LOW = 21;

	//! Degrees from the nose that count as straight ahead. The head is not seen more exactly, and beside the line in the middle the arrow
	//! would be hard to read.
	protected static const float PILOT_AHEAD = 3;

	//! Room between a symbol and a screen
	protected static const float SCREEN_ROOM = 8;

	//------------------------------------------------------------------------------------------------
	override void Draw(notnull RIS_IhadssData data, notnull RIS_IhadssPen pen)
	{
		m_Pen = pen;
		m_aKept.Clear();
		m_aWords.Clear();
		m_bCursor = false;
		m_bLead = false;

		// The scale with its names, the number and what stands below it
		float top = TAPE_NUMBER - HEADING_LETTER * 0.5;
		if (IsFree(data, 0, (top + LUBBER_BOTTOM) * 0.5, TAPE_END * TAPE_DEGREE + PILOT_SIDE, (LUBBER_BOTTOM - top) * 0.5))
		{
			DrawHeading(data);
			if (data.m_bPilot)
				DrawPilot(data.m_fPilot);
		}

		if (IsFree(data, 0, 0, SIGHT_OUTER, SIGHT_OUTER))
			DrawArms(0, 0, SIGHT_INNER, SIGHT_OUTER);

		if (data.m_bTarget && IsTargetFree(data))
			DrawTarget(data);

		if (data.m_bPointInView && IsFree(data, data.m_vPoint[0], data.m_vPoint[1], POINT, POINT))
			DrawPointMark(data);

		m_Pen = null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] right degrees from the nose, beyond the scale it stays at the end of that
	protected void DrawPilot(float right)
	{
		// From there on it comes back to its place without a jump
		if (Math.AbsFloat(right) < PILOT_AHEAD * 2)
			right = Math.Max(Math.AbsFloat(right) - PILOT_AHEAD, 0) * 2 * GetSide(right);

		float x = Math.Clamp(right, -TAPE_END, TAPE_END) * TAPE_DEGREE;
		m_aPoints.Clear();
		AddPoint(x - PILOT_SIDE, WANTED_TIP + PILOT_HIGH);
		AddPoint(x, WANTED_TIP);
		AddPoint(x + PILOT_SIDE, WANTED_TIP + PILOT_HIGH);
		m_Pen.Area(m_aPoints);
		m_Pen.Line(x, WANTED_TIP + PILOT_STEM, x, WANTED_TIP + PILOT_LOW);
	}

	//------------------------------------------------------------------------------------------------
	//! The dots for a target out of view stand around the line of sight
	protected bool IsTargetFree(notnull RIS_IhadssData data)
	{
		if (!data.m_bTargetInView)
			return IsFree(data, 0, 0, DOT_PLACE + DOT, DOT_PLACE + DOT);

		return IsFree(data, data.m_vTarget[0], data.m_vTarget[1], TARGET_HALF, TARGET_HALF);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when nothing of that size would lie on a screen
	protected bool IsFree(notnull RIS_IhadssData data, float x, float y, float halfWidth, float halfHeight)
	{
		halfWidth += SCREEN_ROOM;
		halfHeight += SCREEN_ROOM;
		array<float> screens = data.m_aScreens;
		for (int i = 0, count = screens.Count(); i < count; i += 4)
		{
			if (x + halfWidth > screens[i] && x - halfWidth < screens[i + 2] && y + halfHeight > screens[i + 1] && y - halfHeight < screens[i + 3])
				return false;
		}

		return true;
	}
}
