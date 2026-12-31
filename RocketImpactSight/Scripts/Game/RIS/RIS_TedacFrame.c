//! Where the buttons are in the frame of the display between the hands of the gunner of the AH-64D (TEDAC). It has other ones than
//! the displays beside it, and as in the real one TAR calls the picture of the sight, FCR the radar, and BRT is for the brightness.
//! The pages were made for the others, so here the player looks at the words of a page themselves and not at a button beside them.
class RIS_TedacFrame : RIS_Ah64Frame
{
	//! Numbers of its own buttons, after those of the others
	static const int SIGHT = 132;
	static const int SIGHT_RADAR = 133;

	//! Metres from the middle of the screen to them, to the right and up, and how far beside them the player may look
	protected static const vector SIGHT_PLACE = "-0.0526 0.0788 0";
	protected static const vector RADAR_PLACE = "-0.0258 0.0788 0";
	protected static const vector BRIGHTNESS_PLACE = "0.0825 0.0159 0";
	protected static const float OWN_REACH = 0.0115;

	//! Half the screen, and its size as part of that of the others
	protected static const float HALF = 0.066;
	protected static const float SMALLER = 0.819;

	//! Metres from the middle to the words at the edges of a page
	protected static const float WORDS = 0.0595;

	protected static const ResourceName NEAR_BUTTONS = "{6469A303B93E0007}Prefabs/RIS_TedacButtons.et";

	//! Its buttons stand so far out of the screen, and the words lie on the screen itself, so much deeper
	protected static const float OUT = 0.013;
	protected static const float DEEPER = 0.008;

	//! Metres from the middle of the screen to the edges of the frame
	protected static const float FRAME_WIDE = 0.0895;
	protected static const float FRAME_HIGH = 0.0875;

	//------------------------------------------------------------------------------------------------
	override float GetMarkLift()
	{
		return OUT;
	}

	//------------------------------------------------------------------------------------------------
	//! The game finds a switch where the line from the head enters the ball around it. This display is so near that the head would
	//! be inside of the ball of the others, and then it offers nothing.
	override ResourceName GetButtons()
	{
		return NEAR_BUTTONS;
	}

	//------------------------------------------------------------------------------------------------
	override ResourceName GetMarks()
	{
		return "{6469A303B93E0004}Prefabs/RIS_TedacMarks.et";
	}

	//------------------------------------------------------------------------------------------------
	override bool IsNear(vector place)
	{
		return Math.AbsFloat(place[0]) < FRAME_WIDE + OWN_REACH && Math.AbsFloat(place[1]) < FRAME_HIGH + OWN_REACH;
	}

	//------------------------------------------------------------------------------------------------
	override array<vector> GetCorners()
	{
		return {Vector(-FRAME_WIDE, FRAME_HIGH, 0), Vector(FRAME_WIDE, FRAME_HIGH, 0), Vector(-FRAME_WIDE, -FRAME_HIGH, 0), Vector(FRAME_WIDE, -FRAME_HIGH, 0)};
	}

	//------------------------------------------------------------------------------------------------
	override vector GetMiddle(int button)
	{
		if (button == SIGHT)
			return SIGHT_PLACE;

		if (button == SIGHT_RADAR)
			return RADAR_PLACE;

		if (button == RIS_ScreenPage.BRIGHTNESS)
			return BRIGHTNESS_PLACE;

		if (button < UPPER || button >= END)
			return Vector(0, -FRAME_HIGH, 0);

		vector place = super.GetMiddle(button) * SMALLER;
		return Vector(Math.Clamp(place[0], -WORDS, WORDS), Math.Clamp(place[1], -WORDS, WORDS), DEEPER);
	}

	//------------------------------------------------------------------------------------------------
	override int FindButton(float x, float y, int before)
	{
		vector place = Vector(x, y, 0);
		array<int> own = {SIGHT, SIGHT_RADAR, RIS_ScreenPage.BRIGHTNESS};
		foreach (int button : own)
		{
			float reach = OWN_REACH;
			if (button == before)
				reach += REACH_STICKY * 0.5;

			if (vector.Distance(place, GetMiddle(button)) < reach)
				return button;
		}

		if (Math.AbsFloat(x) > HALF || Math.AbsFloat(y) > HALF)
			return -1;

		return super.FindButton(x / SMALLER, y / SMALLER, before);
	}
}
