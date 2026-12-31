//! What the radar finds: the sector ahead with the helicopter at its lower corner. The target of the player has a white
//! frame. That of the other one of the crew has a yellow frame and a word beside it. What the radar does not see any more
//! stays with its age, also after it was switched off.
class RIS_RadarPage : RIS_TargetPage
{
	protected static const int SWITCH_BUTTON = 10;
	protected static const int SCAN_BUTTON = 11;
	protected static const int TARGET_BUTTON = 12;
	protected static const int NEARER_BUTTON = 16;
	protected static const int FARTHER_BUTTON = 18;

	// Sizes as parts of the width of the screen
	protected static const float REACH = 0.5;
	protected static const float FOOT = 0.075;
	protected static const float PLACE = 0.016;
	protected static const float SMALL_LETTER = 0.03;
	protected static const float CORNER = 0.065;

	//! Metres from one ring to the next, up to these ranges of the picture and beyond. And the part of the range from which a
	//! ring has no number, because that of the range stands there.
	protected static const float NEAR_RANGE = 2500;
	protected static const float MIDDLE_RANGE = 5500;
	protected static const float NEAR_STEP = 500;
	protected static const float MIDDLE_STEP = 1000;
	protected static const float FAR_STEP = 2000;
	protected static const float LAST_NUMBER = 0.93;

	//! Lower corner of the sector and its radius, in pixels
	protected float m_fX;
	protected float m_fY;
	protected float m_fReach;

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return RADAR;
	}

	//------------------------------------------------------------------------------------------------
	override protected string GetLabel(int button)
	{
		if (button == SWITCH_BUTTON)
			return "BKl";

		if (button == SCAN_BUTTON)
			return "Ob3OP";

		if (!IsLit())
			return string.Empty;

		switch (button)
		{
			case TARGET_BUTTON: return "cEls";
			case NEARER_BUTTON: return "+";
			case FARTHER_BUTTON: return "-";
		}

		return super.GetLabel(button);
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		if (button == RIS_ScreenButtons.PICTURE && IsLit())
			return "Radar: Range " + GetKilometres(m_Radar.GetRange()) + " km";

		if (GetLabel(button).IsEmpty())
			return string.Empty;

		switch (button)
		{
			case SWITCH_BUTTON:
				if (m_Radar.IsOn())
					return "Radar: Off";
				return "Radar: On";
			case SCAN_BUTTON: return "Radar: One Scan";
			case TARGET_BUTTON: return "Radar: Next Target, Hold: Release";
			case NEARER_BUTTON: return "Radar: Shorter Range";
			case FARTHER_BUTTON: return "Radar: Longer Range";
		}

		return super.GetHint(button);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when there is something to show: the radar is on, or it has found something before
	protected bool IsLit()
	{
		return m_Radar.IsOn() || m_Radar.HasTarget() || !m_Radar.GetMemory().IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsChosen(int button)
	{
		if (button == SWITCH_BUTTON)
			return m_Radar.IsOn() && !m_Radar.IsScanning();

		if (button == SCAN_BUTTON)
			return m_Radar.IsScanning();

		return super.IsChosen(button);
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		switch (button)
		{
			case SWITCH_BUTTON: m_Radar.SwitchTo(!m_Radar.IsOn()); break;
			case SCAN_BUTTON: m_Radar.Scan(); break;
			case TARGET_BUTTON: m_Radar.HoldButton(RIS_ERadarButton.TARGET); break;
			case NEARER_BUTTON: Zoom(PRESS); break;
			case FARTHER_BUTTON: Zoom(-PRESS); break;
			default: super.Press(button);
		}
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial(int button)
	{
		return IsLit() && (button == NEARER_BUTTON || button == FARTHER_BUTTON || button == RIS_ScreenButtons.PICTURE);
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		return m_Radar.GetRangePart();
	}

	//------------------------------------------------------------------------------------------------
	//! Here the wheel sets the range, so away from the player is more
	override bool Turn(int step)
	{
		return Zoom(-step * NOTCH);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasZoom()
	{
		return IsLit();
	}

	//------------------------------------------------------------------------------------------------
	override bool Zoom(float part)
	{
		if (!IsLit())
			return false;

		m_Radar.ChangeRange(-part);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		float s = m_fPixels;
		m_fX = 0.5 * s;
		m_fY = m_fHeight - FOOT * s;
		m_fReach = REACH * s;
		if (!IsLit())
		{
			// The two letters in the middle look like the Russian one that Latin does not have
			Write("PlC BsIKl", m_fX, m_fHeight * 0.5, LETTER, GREEN, 0);
			return;
		}

		DrawSector();
		FindSymbols();
		array<vector> notes = {};
		DrawSymbols(notes);
		DrawOther(state.m_fTime);
		DrawOwn(state.m_fTime);
		DrawWords();
	}

	//------------------------------------------------------------------------------------------------
	//! Rings of the distance, the edges, the line ahead and the beam
	protected void DrawSector()
	{
		float range = m_Radar.GetRange();
		float step = FAR_STEP;
		if (range <= NEAR_RANGE)
			step = NEAR_STEP;
		else if (range <= MIDDLE_RANGE)
			step = MIDDLE_STEP;

		AddArc(m_fX, m_fY, m_fReach, -m_Radar.GetSector(), m_Radar.GetSector(), DARK_GREEN);
		int rings = Math.Floor(range / step);
		for (int ring = 1; ring <= rings; ring++)
		{
			float part = ring * step / range;
			AddArc(m_fX, m_fY, part * m_fReach, -m_Radar.GetSector(), m_Radar.GetSector(), DARK_GREEN);

			// Half kilometres have no number, and that of the range stands above
			int metres = ring * step;
			if (metres % 1000 != 0 || part > LAST_NUMBER)
				continue;

			float x, y;
			FindPlace(m_Radar.GetSector(), part, x, y);
			Write((metres / 1000).ToString(), x + LETTER * 0.3 * m_fPixels, y + SMALL_LETTER * 1.2 * m_fPixels, SMALL_LETTER, GREEN, -1);
		}

		AddRay(m_fX, m_fY, -m_Radar.GetSector(), 0, m_fReach, DARK_GREEN);
		AddRay(m_fX, m_fY, 0, 0, m_fReach, DARK_GREEN);
		AddRay(m_fX, m_fY, m_Radar.GetSector(), 0, m_fReach, DARK_GREEN);
		if (m_Radar.IsOn())
			AddRay(m_fX, m_fY, m_Radar.GetBeam(), 0, m_fReach, GREEN);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawOwn(float now)
	{
		float x, y;
		vector position;
		RIS_TargetSymbol symbol = GetOwnSymbol();
		if (symbol && (!m_Radar.IsTargetHidden() || IsLitUp(now)))
			AddFrame(symbol, WHITE);
		else if (!symbol && !m_Radar.GetTarget(position) && m_Radar.GetAim(position) && FindInPicture(position, x, y))
			DrawPlace(x, y, WHITE);
	}

	//------------------------------------------------------------------------------------------------
	//! What the other one of the crew has chosen. When the player has chosen the same, only the word tells it.
	protected void DrawOther(float now)
	{
		vector position;
		RIS_RadarContact other;
		if (!m_Radar.GetOtherAim(position, other))
			return;

		float x, y;
		RIS_TargetSymbol symbol = GetOtherSymbol();
		if (symbol)
		{
			x = symbol.m_fX;
			y = symbol.m_fY;
			if (symbol != GetOwnSymbol() && (!m_Radar.IsOtherHidden() || IsLitUp(now)))
				AddFrame(symbol, YELLOW);
		}
		else if (other || !FindInPicture(position, x, y))
		{
			return;
		}
		else
		{
			DrawPlace(x, y, YELLOW);
		}

		// To the side where there is more room
		int side = -1;
		if (x > m_fX)
			side = 1;

		Write(m_Radar.GetOtherName(), x - side * FRAME * 1.4 * m_fPixels, y + SMALL_LETTER * 0.5 * m_fPixels, SMALL_LETTER, YELLOW, side);
	}

	//------------------------------------------------------------------------------------------------
	//! A target that is only a place on the ground
	protected void DrawPlace(float x, float y, vector color)
	{
		float size = PLACE * m_fPixels * 0.55;
		AddLine({x - size, y, x + size, y}, color);
		AddLine({x, y - size, x, y + size}, color);
		AddArc(x, y, PLACE * m_fPixels, 0, 360, color);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] x,y pixels from the upper left corner
	//! \return false for a place outside the sector or its range
	override protected bool FindInPicture(vector position, out float x, out float y)
	{
		float distance;
		float bearing = m_Radar.GetBearing(position, distance);
		FindPlace(bearing, distance / m_Radar.GetRange(), x, y);
		return distance <= m_Radar.GetRange() && Math.AbsFloat(bearing) <= m_Radar.GetSector();
	}

	//------------------------------------------------------------------------------------------------
	//! Range of the picture, and distance and speed of the target, or how old its place is
	protected void DrawWords()
	{
		float left = CORNER * m_fPixels;
		float right = m_fPixels - left;
		Write(GetKilometres(m_Radar.GetRange()) + " KM", right, left + LETTER * m_fPixels, LETTER, GREEN, 1);
		if (!m_Radar.IsOn())
			Write("BsIKl", left, left + LETTER * m_fPixels, LETTER, YELLOW, -1);

		vector position;
		if (!m_Radar.GetAim(position))
			return;

		float distance;
		m_Radar.GetBearing(position, distance);
		Write("d " + GetKilometres(distance), left, m_fHeight - left, LETTER, WHITE, -1);
		RIS_EMark mark = m_Radar.GetOwnMark();
		Write(GetMarkWord(mark), left, m_fHeight - left - LETTER * 1.6 * m_fPixels, LETTER, GetMarkColor(mark, WHITE), -1);
		if (m_Radar.GetRecalled())
			Write(m_Radar.GetAimAge(), right, m_fHeight - left, LETTER, YELLOW, 1);

		RIS_RadarContact target = m_Radar.GetTarget(position);
		if (!target)
			return;

		vector speed = target.m_vVelocity;
		speed[1] = 0;
		int hourly = Math.Round(speed.Length() * 3.6);
		Write("V " + hourly.ToString(), right, m_fHeight - left, LETTER, WHITE, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] bearing degrees from the line ahead
	//! \param[in] part part of the way to the edge
	//! \param[out] x,y place in the picture
	protected void FindPlace(float bearing, float part, out float x, out float y)
	{
		x = m_fX + Math.Sin(bearing * Math.DEG2RAD) * m_fReach * part;
		y = m_fY - Math.Cos(bearing * Math.DEG2RAD) * m_fReach * part;
	}
}
