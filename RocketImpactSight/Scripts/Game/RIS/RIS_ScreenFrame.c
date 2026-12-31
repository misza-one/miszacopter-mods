//! Where the buttons are in the frame of a screen, here those of the Ka-52: seven on each side, with the same step between them.
class RIS_ScreenFrame : Managed
{
	//! Metres from the middle of the screen to the rows of buttons
	protected static const float ROW_UP = 0.0971;
	protected static const float ROW_DOWN = 0.0969;
	protected static const float ROW_LEFT = 0.1298;
	protected static const float ROW_RIGHT = 0.1285;

	//! Metres from one button to the next
	protected static const float STEP_ACROSS = 0.0276;
	protected static const float STEP_DOWN = 0.0251;

	//! How far from its row the player may look, in metres. Towards the screen that includes the word for the button.
	protected static const float REACH_OUT = 0.03;
	protected static const float REACH_IN = 0.036;

	//! The button the player looks at stays the one until they look this much farther than half the way to the next one
	protected static const float REACH_STICKY = 0.004;

	//! Metres from the middle of a button to the edge of the frame
	protected static const float EDGE = 0.012;

	//! Light around the button: width in metres, and how far it lies before the screen, just before the frame
	protected static const float MARK = 0.021;
	protected static const float MARK_LIFT = 0.006;

	//! The switch that the game offers for the button the player looks at
	protected static const ResourceName BUTTONS = "{6469A303B934B007}Prefabs/RIS_ScreenButtons.et";

	//! One switch for each button that the game can mark
	protected static const ResourceName MARKS = "{6469A303B934B00D}Prefabs/RIS_ButtonMarks.et";

	//------------------------------------------------------------------------------------------------
	float GetMarkSize()
	{
		return MARK;
	}

	//------------------------------------------------------------------------------------------------
	float GetMarkLift()
	{
		return MARK_LIFT;
	}

	//------------------------------------------------------------------------------------------------
	ResourceName GetButtons()
	{
		return BUTTONS;
	}

	//------------------------------------------------------------------------------------------------
	ResourceName GetMarks()
	{
		return MARKS;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when switches of the helicopter itself in the frame stay usable
	bool HasOthers()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place metres from the middle of the screen, to the right and up
	//! \return true on the screen or its frame, and a little beside it
	bool IsNear(vector place)
	{
		return Math.AbsFloat(place[0]) < ROW_LEFT + REACH_OUT && Math.AbsFloat(place[1]) < ROW_UP + REACH_OUT;
	}

	//------------------------------------------------------------------------------------------------
	//! \return corners of the frame, in metres from the middle of the screen, to the right and up
	array<vector> GetCorners()
	{
		array<vector> corners = {};
		for (int i = 0; i < 4; i++)
		{
			float right = ROW_RIGHT + EDGE;
			float up = ROW_UP + EDGE;
			if (i % 2 == 0)
				right = -ROW_LEFT - EDGE;
			if (i > 1)
				up = -ROW_DOWN - EDGE;

			corners.Insert(Vector(right, up, 0));
		}

		return corners;
	}

	//------------------------------------------------------------------------------------------------
	//! \return place of a button in metres from the middle of the screen, to the right and up
	vector GetMiddle(int button)
	{
		// Its words stand below the screen, where they hide nothing
		if (button == RIS_ScreenButtons.PICTURE)
			return Vector(0, -ROW_DOWN - EDGE, 0);

		int step = button % RIS_ScreenButtons.COUNT - RIS_ScreenButtons.COUNT / 2;
		if (button < RIS_ScreenButtons.LOWER)
			return Vector(step * STEP_ACROSS, ROW_UP, 0);

		if (button < RIS_ScreenButtons.LEFT)
			return Vector(step * STEP_ACROSS, -ROW_DOWN, 0);

		if (button < RIS_ScreenButtons.RIGHT)
			return Vector(-ROW_LEFT, -step * STEP_DOWN, 0);

		return Vector(ROW_RIGHT, -step * STEP_DOWN, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Every row reaches from its frame over its words on the screen. In the corners, where two of them meet, the nearer
	//! one counts.
	//! \param[in] x,y place on the screen in metres from its middle, to the right and up
	//! \param[in] before number of the button the player has looked at until now
	//! \return number of the button there, RIS_ScreenButtons.PICTURE between them and -1 for none
	int FindButton(float x, float y, int before)
	{
		int found = -1;
		float least = float.MAX;
		for (int row = 0; row < 4; row++)
		{
			// Along the row, and from it to the outside
			float along = x;
			float step = STEP_ACROSS;
			float away = y - ROW_UP;
			if (row == 1)
				away = -y - ROW_DOWN;

			if (row > 1)
			{
				along = -y;
				step = STEP_DOWN;
				away = -x - ROW_LEFT;
				if (row == 3)
					away = x - ROW_RIGHT;
			}

			if (away > REACH_OUT || away < -REACH_IN || Math.AbsFloat(away) >= least)
				continue;

			int nearest = Math.Round(along / step);
			if (before >= 0 && before / RIS_ScreenButtons.COUNT == row)
			{
				int last = before % RIS_ScreenButtons.COUNT - RIS_ScreenButtons.COUNT / 2;
				if (Math.AbsFloat(along - last * step) < step * 0.5 + REACH_STICKY)
					nearest = last;
			}

			if (Math.AbsInt(nearest) > RIS_ScreenButtons.COUNT / 2)
				continue;

			least = Math.AbsFloat(away);
			found = row * RIS_ScreenButtons.COUNT + RIS_ScreenButtons.COUNT / 2 + nearest;
		}

		if (found < 0 && Math.AbsFloat(x) < ROW_RIGHT - REACH_IN && Math.AbsFloat(y) < ROW_DOWN - REACH_IN)
			return RIS_ScreenButtons.PICTURE;

		return found;
	}
}
