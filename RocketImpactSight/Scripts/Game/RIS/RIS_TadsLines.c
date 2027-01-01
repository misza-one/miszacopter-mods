//! What stands in the picture of the sight (TADS): above the heading of the helicopter and a mark for where the sight looks, the cross,
//! corners around the target it holds, and below speed, height, the distance of the laser, how far the sight is turned, and the weapon.
class RIS_TadsLines : RIS_Ah64Page
{
	protected static const float KMH_TO_KNOTS = 0.539957;
	protected static const float FEET = 3.28084;

	//! The symbols of this display are white, and the words of its keys, that do nothing in the game, are not so bright
	protected static const vector SIGHT_WHITE = "117 170 117";
	protected static const vector KEYS = "56 63 56";

	//! What lies between the picture and the lines, so that they are read well without an edge
	protected static const float SHADE = 0.7;

	//! Middle of the picture, and where the words of the keys begin
	protected static const float X = 500;
	protected static const float Y = 480;
	protected static const float STRIP = 922;

	//! Scale for the heading: its line, half its width, and degrees from its middle to its end
	protected static const float TAPE_Y = 128;
	protected static const float TAPE_WIDE = 230;
	protected static const float TAPE_SIDE = 90;

	//! The frame for how far the sight is turned: its lower edge, half its width and its height, and degrees to its edges
	protected static const float LOW = 852;
	protected static const float FIELD_WIDE = 94;
	protected static const float FIELD_HIGH = 64;
	protected static const float FIELD_SIDE = 120;
	protected static const float FIELD_UP = 30;
	protected static const float FIELD_DOWN = -60;

	//! Half the size of the small frame in it
	protected static const float MARK_WIDE = 18;
	protected static const float MARK_HIGH = 13;

	protected static const float SIGHT_LETTER = 26;

	protected RIS_NoseCamera m_Camera;

	//! Colour of the symbols
	protected vector m_vInk = SIGHT_WHITE;

	//! True while the picture is that of the heat, and when the sight is destroyed
	bool m_bHeat;
	bool m_bFails;

	//------------------------------------------------------------------------------------------------
	void RIS_TadsLines(notnull RIS_NoseCamera camera)
	{
		m_Camera = camera;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the display has power
	bool IsOn(notnull RIS_ScreenState state)
	{
		return IsPowered(state);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		if (m_bFails)
		{
			Box(0, 0, 1000, 1000, vector.Zero, true);
			Text("TADS FAIL", X, Y, 34, m_vInk);
			DrawKeys();
			return;
		}

		AddShade(SHADE);

		DrawTape(state.m_Flight.m_fHeading, TAPE_Y, TAPE_WIDE, m_vInk, false);
		DrawBearing();
		if (m_bHeat)
			Text("FLIR", 150, 214, SIGHT_LETTER, m_vInk, -1);
		else
			Text("DTV", 150, 214, SIGHT_LETTER, m_vInk, -1);

		DrawCross(state.m_fTime);
		DrawField();
		DrawNumbers(state);
		DrawKeys();
	}

	//------------------------------------------------------------------------------------------------
	//! The nose is a line below the middle of the scale, the sight an open arrow that stops at the end of the scale
	protected void DrawBearing()
	{
		Stroke({X, TAPE_Y - 15, X, TAPE_Y + 8}, m_vInk, 4);
		float x = X + Math.Clamp(m_Camera.m_fAzimuth / TAPE_SIDE, -1, 1) * TAPE_WIDE;
		Stroke({x - 11, TAPE_Y + 36, x, TAPE_Y + 13, x + 11, TAPE_Y + 36}, m_vInk, 4);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawCross(float now)
	{
		Stroke({X + 26, Y, X + 104, Y}, m_vInk, 4);
		Stroke({X - 26, Y, X - 104, Y}, m_vInk, 4);
		Stroke({X, Y + 26, X, Y + 104}, m_vInk, 4);
		Stroke({X, Y - 26, X, Y - 104}, m_vInk, 4);

		// The sight holds a target, and they flash while something hides that
		if (!m_Camera.m_bTracks || m_Camera.m_bHidden && Math.Mod(now, FLASH) < FLASH * 0.5)
			return;

		for (int right = -1; right <= 1; right += 2)
		{
			for (int down = -1; down <= 1; down += 2)
			{
				float x = X + right * 150;
				float y = Y + down * 110;
				Stroke({x, y - down * 34, x, y, x - right * 34, y}, m_vInk, 4);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! All that the real sight can see, and in it where it looks now
	protected void DrawField()
	{
		Box(X - FIELD_WIDE, LOW - FIELD_HIGH, X + FIELD_WIDE, LOW, m_vInk);
		Stroke({X, LOW - FIELD_HIGH, X, LOW - FIELD_HIGH + 10}, m_vInk);
		Stroke({X, LOW - 10, X, LOW}, m_vInk);
		float x = X + Math.Clamp(m_Camera.m_fAzimuth / FIELD_SIDE, -1, 1) * FIELD_WIDE;
		float y = LOW - FIELD_HIGH * Math.Clamp((m_Camera.m_fElevation - FIELD_DOWN) / (FIELD_UP - FIELD_DOWN), 0, 1);
		x = Math.Clamp(x, X - FIELD_WIDE + MARK_WIDE, X + FIELD_WIDE - MARK_WIDE);
		y = Math.Clamp(y, LOW - FIELD_HIGH + MARK_HIGH, LOW - MARK_HIGH);
		Box(x - MARK_WIDE, y - MARK_HIGH, x + MARK_WIDE, y + MARK_HIGH, m_vInk);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawNumbers(notnull RIS_ScreenState state)
	{
		int speed = Math.Round(GetSpeed(state));
		Text(speed.ToString(), 392, LOW - 90, SIGHT_LETTER, m_vInk, 1);
		int height = Math.Round(state.m_Flight.m_fHeight * FEET);
		if (height >= 50)
			height = Math.Round(state.m_Flight.m_fHeight * FEET / 10) * 10;

		Text(height.ToString(), 612, LOW - 90, SIGHT_LETTER, m_vInk, -1);
		Text("TADS", 250, LOW - 34, SIGHT_LETTER, m_vInk, 1);
		if (m_Camera.m_fRange >= 0)
		{
			int range = Math.Round(m_Camera.m_fRange);
			float wide = Text(range.ToString(), 386, LOW - 34, SIGHT_LETTER, m_vInk, 1);
			DrawStar(386 - wide - SIGHT_LETTER * 0.6, LOW - 34);
		}

		string source = "FXD";
		bool isSeen;
		vector position;
		if (state.m_Radar && state.m_Radar.GetAim(position))
			source = state.m_Radar.GetTargetWord(isSeen);

		Text(source, 706, LOW - 48, SIGHT_LETTER, m_vInk);
		DrawWeapon(state.m_Selected);
	}

	//------------------------------------------------------------------------------------------------
	//! \return knots through the air, without those up or down, as in the helmet of the pilot
	protected float GetSpeed(notnull RIS_ScreenState state)
	{
		Physics physics = state.m_Vehicle.GetPhysics();
		if (!physics)
			return Math.AbsFloat(state.m_Flight.m_fGroundSpeed) * KMH_TO_KNOTS;

		vector air = physics.GetVelocity() - RIS_RocketSimulator.GetWind();
		air[1] = 0;
		return air.Length() * KNOTS;
	}

	//------------------------------------------------------------------------------------------------
	//! The distance is one of the laser
	protected void DrawStar(float x, float y)
	{
		float wide = SIGHT_LETTER * 0.3;
		float high = SIGHT_LETTER * 0.32;
		Stroke({x - wide, y - high, x + wide, y + high}, m_vInk);
		Stroke({x - wide, y + high, x + wide, y - high}, m_vInk);
		Stroke({x, y - high * 1.3, x, y + high * 1.3}, m_vInk);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] selected null while that is not known
	protected void DrawWeapon(RIS_SightState selected)
	{
		if (!selected)
			return;

		int rounds;
		string word = RIS_WpnPage.GetWeaponWord(selected, rounds);
		if (word.IsEmpty())
			return;

		Text(word, 616, LOW - 12, SIGHT_LETTER, m_vInk, -1);
		Text(rounds.ToString(), 796, LOW - 12, SIGHT_LETTER, m_vInk, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! The words of the keys below, on black
	protected void DrawKeys()
	{
		Box(0, STRIP, 1000, 1000, vector.Zero, true);
		Text("AZ/EL", 330, UNDER, SMALL, KEYS);
		Text("ACM", 450, UNDER, SMALL, KEYS);
		Text("FREEZE", 575, UNDER, SMALL, KEYS);
		Text("FILTER", 715, UNDER, SMALL, KEYS);
	}
}
