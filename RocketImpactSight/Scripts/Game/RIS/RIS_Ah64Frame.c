//! Where the buttons are in the frame of a display of the AH-64D: six without a word on each side, and the fixed ones that call
//! the pages. Its numbers begin far above those of the Ka-52, so that no page takes one for the other.
class RIS_Ah64Frame : RIS_ScreenFrame
{
	//! Numbers of the first ones: the upper and the lower row from the left, the left and the right one from above
	static const int UPPER = 100;
	static const int LOWER = 106;
	static const int LEFT = 115;
	static const int RIGHT = 123;
	protected static const int END = 132;

	//! Those with a word on them
	static const int MAP = 106;
	static const int AIRCRAFT = 114;
	static const int FIRE_RADAR = 121;
	static const int WEAPONS = 122;
	static const int VIDEO = 130;

	//! Metres from the middle of the screen to the rows, and along each of them
	protected static const float ROW_HIGH = 0.0975;
	protected static const float ROW_LOW = 0.094;
	protected static const float ROW_WEST = 0.098;
	protected static const float ROW_EAST = 0.099;
	protected static const string PLACES_HIGH = "-0.043|-0.0257|-0.0083|0.009|0.0264|0.0437";
	protected static ref array<float> s_aPlacesHigh;
	protected static const string PLACES_LOW = "-0.069|-0.051|-0.0335|-0.0163|0.0008|0.0179|0.035|0.052|0.069";
	protected static ref array<float> s_aPlacesLow;
	protected static const string PLACES_WEST = "0.045|0.028|0.0105|-0.0065|-0.0235|-0.041|-0.057|-0.074";
	protected static ref array<float> s_aPlacesWest;
	protected static const string PLACES_EAST = "0.063|0.0455|0.0285|0.011|-0.006|-0.023|-0.04|-0.057|-0.074";
	protected static ref array<float> s_aPlacesEast;

	//! The knob for the brightness, in the upper left corner, and how far from it the player may look
	protected static const vector KNOB = "-0.1045 0.0795 0";
	protected static const float KNOB_REACH = 0.013;

	//! Metres from a button to the next one, half of it, and to the edge of the frame
	protected static const float HALF_STEP = 0.0088;
	protected static const float BORDER = 0.016;
	protected static const float WORD_REACH = 0.034;
	protected static const float OUTER_REACH = 0.02;

	//! The buttons are smaller than those of the Ka-52 and stand farther out of the frame
	protected static const float SMALL_MARK = 0.0145;
	protected static const float SMALL_LIFT = 0.013;
	protected static const ResourceName SMALL_MARKS = "{6469A303B93E0001}Prefabs/RIS_Ah64Marks.et";

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetPlacesHigh()
	{
		if (!s_aPlacesHigh)
			s_aPlacesHigh = RIS_Table.SplitFloats(PLACES_HIGH);

		return s_aPlacesHigh;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetPlacesLow()
	{
		if (!s_aPlacesLow)
			s_aPlacesLow = RIS_Table.SplitFloats(PLACES_LOW);

		return s_aPlacesLow;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetPlacesWest()
	{
		if (!s_aPlacesWest)
			s_aPlacesWest = RIS_Table.SplitFloats(PLACES_WEST);

		return s_aPlacesWest;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetPlacesEast()
	{
		if (!s_aPlacesEast)
			s_aPlacesEast = RIS_Table.SplitFloats(PLACES_EAST);

		return s_aPlacesEast;
	}

	//------------------------------------------------------------------------------------------------
	override float GetMarkSize()
	{
		return SMALL_MARK;
	}

	//------------------------------------------------------------------------------------------------
	override float GetMarkLift()
	{
		return SMALL_LIFT;
	}

	//------------------------------------------------------------------------------------------------
	override ResourceName GetMarks()
	{
		return SMALL_MARKS;
	}

	//------------------------------------------------------------------------------------------------
	//! WCS has a switch for the power on each screen. It only changes the still picture that lies behind the pages.
	override bool HasOthers()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool IsNear(vector place)
	{
		return Math.AbsFloat(place[0]) < ROW_EAST + OUTER_REACH && Math.AbsFloat(place[1]) < ROW_HIGH + OUTER_REACH;
	}

	//------------------------------------------------------------------------------------------------
	override array<vector> GetCorners()
	{
		float right = ROW_EAST + BORDER;
		float up = ROW_HIGH + BORDER;
		return {Vector(-right, up, 0), Vector(right, up, 0), Vector(-right, -up, 0), Vector(right, -up, 0)};
	}

	//------------------------------------------------------------------------------------------------
	override vector GetMiddle(int button)
	{
		if (button == RIS_ScreenPage.BRIGHTNESS)
			return KNOB;

		// Its words stand below the screen, where they hide nothing
		if (button < UPPER || button >= END)
			return Vector(0, -ROW_LOW - BORDER, 0);

		if (button < LOWER)
			return Vector(GetPlacesHigh()[button - UPPER], ROW_HIGH, 0);

		if (button < LEFT)
			return Vector(GetPlacesLow()[button - LOWER], -ROW_LOW, 0);

		if (button < RIGHT)
			return Vector(-ROW_WEST, GetPlacesWest()[button - LEFT], 0);

		return Vector(ROW_EAST, GetPlacesEast()[button - RIGHT], 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Every button reaches from the frame over its word on the screen. Where two rows meet, the one whose row is nearer counts.
	override int FindButton(float x, float y, int before)
	{
		if (vector.Distance(Vector(x, y, 0), KNOB) < KNOB_REACH)
			return RIS_ScreenPage.BRIGHTNESS;

		int found = -1;
		float least = float.MAX;
		for (int button = UPPER; button < END; button++)
		{
			vector middle = GetMiddle(button);
			float along = Math.AbsFloat(x - middle[0]);
			float away = Math.AbsFloat(y) - Math.AbsFloat(middle[1]);
			bool isSameSide = y * middle[1] > 0;
			if (button >= LEFT)
			{
				along = Math.AbsFloat(y - middle[1]);
				away = Math.AbsFloat(x) - Math.AbsFloat(middle[0]);
				isSameSide = x * middle[0] > 0;
			}

			float reach = HALF_STEP;
			if (button == before)
				reach += REACH_STICKY * 0.5;

			if (!isSameSide || along > reach || away > OUTER_REACH || away < -WORD_REACH)
				continue;

			// Within a row the nearest one, and the one from before a little longer
			float far = Math.AbsFloat(away) + along * 0.1;
			if (button == before)
				far -= REACH_STICKY * 0.2;

			if (far >= least)
				continue;

			least = far;
			found = button;
		}

		if (found < 0 && Math.AbsFloat(x) < ROW_EAST - WORD_REACH && Math.AbsFloat(y) < ROW_LOW - WORD_REACH)
			return RIS_ScreenButtons.PICTURE;

		return found;
	}
}
