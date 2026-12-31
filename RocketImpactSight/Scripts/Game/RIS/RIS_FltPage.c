//! The flight page (FLT): horizon, heading, speed, heights, climb, turn and slip, for flying when the ground cannot be seen. The real
//! one also has the torque, the temperatures and the load of the engines. The game does not tell them, so their places stay empty.
class RIS_FltPage : RIS_Ah64Page
{
	//! The middle of everything, where the nose points
	protected static const float MIDST = 500;

	//! For one degree of pitch, and between which heights the steps of the ladder are drawn
	protected static const float DEGREE = 7.6;
	protected static const float HIGHEST = 240;
	protected static const float LOWEST = 712;

	//! The ladder, from the middle to one side: both ends of a step, its foot, the number beside it, and half of the horizon
	protected static const float NEAR = 36;
	protected static const float FAR = 108;
	protected static const float FOOT = 9;
	protected static const float WORD = 136;
	protected static const float HORIZON = 210;
	protected static const float PIECE = 35;
	protected static const float DASH = 16;
	protected static const float DASH_STEP = 25;

	//! The scale for the bank, and degrees from which on its mark is white
	protected static const float ARC_Y = 460;
	protected static const float ARC_INNER = 262;
	protected static const float ARC_OUTER = 280;
	protected static const float MUCH_BANK = 20;

	//! Knots over the ground from which on there is a flight path, as in the helmet
	protected static const float LEAST_PATH = 5;

	//! Feet above the ground up to which the real one knows them, and up to which every one of them counts
	protected static const float HIGHEST_RADAR = 1428;
	protected static const float LOW = 50;

	//! The scale for the climb: for 100 feet a minute up to 500, and from the middle to the mark for 1000
	protected static const float CLIMB_X = 876;
	protected static const float CLIMB_STEP = 22;
	protected static const float CLIMB_END = 150;

	//! Degrees a second of a standard turn, from the middle to its mark, and seconds over which the turn is averaged
	protected static const float STANDARD_TURN = 3;
	protected static const float TURN_MARK = 70;
	protected static const float TURN_END = 88;
	protected static const float TURN_AVERAGE = 0.4;

	//! Radius of the ball, and degrees of slip for its width, as in the helmet
	protected static const float BALL = 11;
	protected static const float BALL_DEGREES = 10;

	//! Metres a second through the air from which on there is a slip, and below which there is none any more
	protected static const float SLIP_START = 10;
	protected static const float SLIP_END = 7;

	protected static const float FEET = 3.28084;
	protected static const vector SKY = "0 70 115";
	protected static const vector GROUND = "125 45 16";

	//! The ladder now: how far it has moved, and how it is turned
	protected float m_fShift;
	protected float m_fSinus;
	protected float m_fCosinus = 1;

	//! Degrees a second to the right
	protected float m_fTurn;
	protected float m_fHeading;
	protected float m_fTime = -1;
	protected bool m_bSlips;

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return FLIGHT;
	}

	//------------------------------------------------------------------------------------------------
	override void Update(notnull RIS_ScreenState state)
	{
		float passed = state.m_fTime - m_fTime;
		float turned = Math.MapAngle(state.m_Flight.m_fHeading - m_fHeading);
		m_fTime = state.m_fTime;
		m_fHeading = state.m_Flight.m_fHeading;
		if (passed <= 0)
			return;

		// The page was not on a screen
		if (passed > 1)
			m_fTurn = 0;
		else
			m_fTurn = Math.Lerp(m_fTurn, turned / passed, Math.Clamp(passed / TURN_AVERAGE, 0, 1));
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		Box(0, 0, 1000, 1000, vector.Zero, true);
		DrawLadder(state.m_Flight.m_fPitch, state.m_Flight.m_fBank);
		DrawBank(state.m_Flight.m_fBank);
		Stroke({MIDST - 92, MIDST, MIDST - 24, MIDST, MIDST - 12, MIDST + 14, MIDST, MIDST, MIDST + 12, MIDST + 14, MIDST + 24, MIDST, MIDST + 92, MIDST}, BRIGHT, 5);
		DrawPath(state);
		DrawNumbers(state);
		DrawClimb(state.m_Flight.m_fClimb * FEET * 60);
		DrawTurn(state);
		DrawTape(state.m_Flight.m_fHeading, 152, 230, BRIGHT);

		Leads("ENG", 226, UPPER + 8, DIM);
		Leads("FUEL", 423, UPPER + 8, DIM);
		Leads("PERF", 571, UPPER + 8, DIM);
		Leads("UTIL", 768, UPPER + 8, DIM);
		Leads("SET", 823, UNDER, DIM);
		Boxed("FLT", 160, UNDER - 2, BRIGHT);
		Cursor();
		vector way;
		DrawWay(state, 60, 716, way);
	}

	//------------------------------------------------------------------------------------------------
	//! Blue above the horizon, brown below it
	protected void DrawLadder(float pitch, float bank)
	{
		m_fShift = pitch * DEGREE;
		m_fSinus = Math.Sin(-bank * Math.DEG2RAD);
		m_fCosinus = Math.Cos(-bank * Math.DEG2RAD);
		for (float x = -HORIZON; x < HORIZON; x += PIECE)
		{
			DrawTurned(x, 0, x + PIECE, 0, GROUND);
		}

		for (int step = -90; step <= 90; step += 10)
		{
			if (step != 0)
				DrawStep(step);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawStep(int step)
	{
		float y = -step * DEGREE;
		vector color = SKY;
		if (step < 0)
			color = GROUND;

		for (int side = -1; side <= 1; side += 2)
		{
			// The number stands only beside a step that is there
			if (!IsInside(side * NEAR, y) || !IsInside(side * WORD, y))
				continue;

			if (step > 0)
			{
				DrawTurned(side * NEAR, y, side * FAR, y, color);
				DrawTurned(side * FAR, y, side * FAR, y + FOOT, color);
			}
			else
			{
				for (int i = 0; i < 3; i++)
				{
					float begin = NEAR + i * DASH_STEP;
					DrawTurned(side * begin, y, side * (begin + DASH), y, color);
				}
			}

			Text(Math.AbsInt(step).ToString(), GetTurnedX(side * WORD, y), GetTurnedY(side * WORD, y), SMALL, color);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected float GetTurnedX(float x, float y)
	{
		return MIDST + x * m_fCosinus - (y + m_fShift) * m_fSinus;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetTurnedY(float x, float y)
	{
		return MIDST + x * m_fSinus + (y + m_fShift) * m_fCosinus;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsInside(float x, float y)
	{
		float height = GetTurnedY(x, y);
		return height > HIGHEST && height < LOWEST && Math.AbsFloat(GetTurnedX(x, y) - MIDST) <= HORIZON + 1;
	}

	//------------------------------------------------------------------------------------------------
	//! A line that belongs to the ladder, when it has room
	protected void DrawTurned(float fromX, float fromY, float toX, float toY, vector color)
	{
		if (IsInside(fromX, fromY) && IsInside(toX, toY))
			Stroke({GetTurnedX(fromX, fromY), GetTurnedY(fromX, fromY), GetTurnedX(toX, toY), GetTurnedY(toX, toY)}, color, 4);
	}

	//------------------------------------------------------------------------------------------------
	//! The mark turns with the horizon, so it always points to the sky
	protected void DrawBank(float bank)
	{
		for (int angle = -30; angle <= 30; angle += 10)
		{
			float right = Math.Sin(angle * Math.DEG2RAD);
			float up = Math.Cos(angle * Math.DEG2RAD);
			Stroke({MIDST + right * ARC_INNER, ARC_Y - up * ARC_INNER, MIDST + right * ARC_OUTER, ARC_Y - up * ARC_OUTER}, BRIGHT, 4);
		}

		vector color = BRIGHT;
		if (Math.AbsFloat(bank) > MUCH_BANK)
			color = PLAIN;

		float shown = Math.Clamp(-bank, -40, 40) * Math.DEG2RAD;
		float side = Math.Sin(shown);
		float high = Math.Cos(shown);
		float tipX = MIDST + side * 260;
		float tipY = ARC_Y - high * 260;
		float footX = MIDST + side * 238;
		float footY = ARC_Y - high * 238;
		Fill({tipX, tipY, footX + high * 11, footY + side * 11, footX - high * 11, footY - side * 11}, color);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the helicopter really goes, seen from the nose. Not drawn when that is beside the ladder, as in slow flight to a side.
	protected void DrawPath(notnull RIS_ScreenState state)
	{
		Physics physics = state.m_Vehicle.GetPhysics();
		if (!physics || physics.GetVelocity().Length() * KNOTS < LEAST_PATH)
			return;

		vector way = state.m_Vehicle.VectorToLocal(physics.GetVelocity()).Normalized();
		float x = MIDST + Math.Atan2(way[0], way[2]) * Math.RAD2DEG * DEGREE;
		float y = MIDST - Math.Asin(Math.Clamp(way[1], -1, 1)) * Math.RAD2DEG * DEGREE;
		if (Math.AbsFloat(x - MIDST) > HORIZON || y < HIGHEST || y > LOWEST)
			return;

		Circle(x, y, 15, BRIGHT, 5);
		Stroke({x - 34, y, x - 15, y}, BRIGHT, 5);
		Stroke({x + 15, y, x + 34, y}, BRIGHT, 5);
		Stroke({x, y - 15, x, y - 32}, BRIGHT, 5);
	}

	//------------------------------------------------------------------------------------------------
	//! Knots through the air on the left, feet above the sea and above the ground on the right, the same as in the helmet
	protected void DrawNumbers(notnull RIS_ScreenState state)
	{
		string speed = Math.Round(state.m_Flight.m_fLevelSpeed / 3.6 * KNOTS).ToString();
		if (state.m_Selected && state.m_Selected.m_bHovers)
		{
			float wide = RIS_LatinStrokes.GetWidth(speed, 34);
			Window(80, MIDST - 27, 104 + wide, MIDST + 27, BRIGHT);
		}

		Text(speed, 92, MIDST, 34, BRIGHT, -1);
		int sea = Math.Round(state.m_Flight.m_fAltitude * FEET / 10) * 10;
		Text(sea.ToString(), 930, 210, 30, BRIGHT, 1);
		float feet = state.m_Flight.m_fHeight * FEET;
		if (feet > HIGHEST_RADAR)
			return;

		int height = Math.Round(feet);
		if (height >= LOW)
			height = Math.Round(feet / 10) * 10;

		Text(height.ToString(), 846, MIDST, 34, BRIGHT, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] climb feet a minute
	protected void DrawClimb(float climb)
	{
		for (int i = -5; i <= 5; i++)
		{
			float end = CLIMB_X + 24;
			if (i % 5 == 0)
				end = CLIMB_X + 32;

			Stroke({CLIMB_X, MIDST - i * CLIMB_STEP, end, MIDST - i * CLIMB_STEP}, BRIGHT, 4);
		}

		Stroke({CLIMB_X, MIDST - CLIMB_END, CLIMB_X + 32, MIDST - CLIMB_END}, BRIGHT, 4);
		Stroke({CLIMB_X, MIDST + CLIMB_END, CLIMB_X + 32, MIDST + CLIMB_END}, BRIGHT, 4);

		float part = Math.AbsFloat(climb) / 100;
		float away = part * CLIMB_STEP;
		if (part > 5)
			away = Math.Min(5 * CLIMB_STEP + (part - 5) / 5 * (CLIMB_END - 5 * CLIMB_STEP), CLIMB_END);

		if (climb < 0)
			away = -away;

		float y = MIDST - away;
		Fill({CLIMB_X - 4, y, CLIMB_X - 26, y - 12, CLIMB_X - 26, y + 12}, BRIGHT);
		if (part <= 10)
			return;

		int hundreds = Math.Round(part) * 100;
		float below = CLIMB_END + 28;
		if (climb > 0)
			below = -below;

		Text(hundreds.ToString(), CLIMB_X + 16, MIDST + below, MIDDLE, PLAIN);
	}

	//------------------------------------------------------------------------------------------------
	//! The square stands below one of the outer marks in a turn of 3 degrees a second. The ball below it is that of the helmet.
	protected void DrawTurn(notnull RIS_ScreenState state)
	{
		for (int i = -1; i <= 1; i++)
		{
			float x = MIDST + i * TURN_MARK;
			Stroke({x - 13, 852, x - 13, 830, x, 818, x + 13, 830, x + 13, 852}, BRIGHT);
		}

		float turn = MIDST + Math.Clamp(m_fTurn / STANDARD_TURN * TURN_MARK, -TURN_END, TURN_END);
		Box(turn - 8, 833, turn + 8, 851, BRIGHT, true);

		Stroke({410, 900, 590, 900}, BRIGHT, 4);
		Stroke({MIDST - 16, 868, MIDST - 16, 898}, BRIGHT);
		Stroke({MIDST + 16, 868, MIDST + 16, 898}, BRIGHT);
		float needed = SLIP_START;
		if (m_bSlips)
			needed = SLIP_END;

		m_bSlips = state.m_Flight.m_fLevelSpeed / 3.6 > needed;
		float off;
		if (m_bSlips)
			off = Math.Clamp(state.m_Flight.m_fSlip / BALL_DEGREES, -3, 3) * 2 * BALL;

		Circle(MIDST + off, 884, BALL, BRIGHT, 0, 0, 360, true);
	}
}
