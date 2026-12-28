//! Adds to the head-up display of the AH-1 what the real AH-1F has on it for aiming: the fire control
//! reticle, which its computer keeps on the point where the shot hits, the distance to there in metres with an
//! F for the computer, and the mark for the target. The helicopter's own display stays as it is.
class RIS_Ah1Display : RIS_GlassDisplay
{
	//! The picture lies 1.4 m from the eye instead of 72 cm, still behind the gunner in front
	protected static const float PICTURE_FAR = 2;

	//! Usual place of the pilot's eye, in the coordinates of the glass
	protected static const vector PILOT_EYE = "0.0037 0.0007 -0.7185";

	//! Places of the distance and of the words on the glass: metres to the right of its middle, and up from its lower edge
	protected static const vector RANGE_PLACE = "0.045 0.1124 0";
	protected static const vector WORD_PLACE = "0 0.008 0";

	//! Metres between two steps of the distance
	protected static const float RANGE_STEP = 10;

	//! Seconds a flashing symbol takes to go out and come back
	protected static const float FLASH = 0.3;

	// Colour of the symbols, and the part of the brightness that is left at night
	protected static const float RED = 64;
	protected static const float GREEN = 255;
	protected static const float BLUE = 112;
	protected static const float NIGHT_PART = 0.7;

	// Sizes in degrees, as the pilot sees them
	protected static const float LETTER = 0.6;
	protected static const float BOX = 0.27;
	protected static const float ARM = 1.8;
	protected static const float NEAR_TICK = 0.7;
	protected static const float FAR_TICK = 1.45;
	protected static const float TICK = 0.12;
	protected static const float TARGET_BOX = 0.2;
	protected static const float TARGET_ARM = 0.5;
	protected static const float EDGE_MARGIN = 0.6;
	protected static const float LEAD_SIZE = 0.4;
	protected static const float SMALLEST_LEAD = 0.4;

	//------------------------------------------------------------------------------------------------
	void RIS_Ah1Display(notnull IEntity vehicle)
	{
		RIS_GlassShape shape = new RIS_GlassShape();
		shape.m_sPrefab = "VehPart_AH1S_Collimator";

		// Below this the casing of the display covers the glass
		shape.m_vBottom = "-0.0006 -0.0617 0";
		shape.m_vUp = vector.Up;
		shape.m_fHalfWidth = 0.0793;
		shape.m_fSides = 0.141;
		shape.m_fHeight = 0.141;
		m_sMaterial = HUD_MATERIAL;
		m_fFar = PICTURE_FAR;
		Attach(shape);
	}

	//------------------------------------------------------------------------------------------------
	override void Show(vector eye, notnull RIS_SightState state)
	{
		if (!state.m_Weapon && (!state.m_Seeker || !state.m_Seeker.m_bRuns))
		{
			Hide();
			return;
		}

		if (!Begin())
			return;

		m_iColor = MixColor(RED, GREEN, BLUE, state.m_fLight);
		if (!state.m_Weapon)
		{
			AddSeeker(eye, state.m_Seeker, true, true);
			Finish();
			return;
		}

		bool flash = Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5;
		RIS_FireCue cue = state.m_Cue;
		if (cue)
			AddTarget(eye, cue, state.m_Steering);

		RIS_FlightResult result = state.m_Result;
		if (result && Place(ToGlass(result.m_vImpact - eye)) && (!state.m_bWaiting || flash))
			AddReticle(cue && cue.m_bFire);

		// Without ground ahead the computer has no distance, then the real one says F0
		if (result)
		{
			int range;
			if (result.m_bHit)
				range = Math.Round(vector.DistanceXZ(eye, result.m_vImpact) / RANGE_STEP) * RANGE_STEP;

			AddWord("F" + range.ToString(), RANGE_PLACE, false);
		}

		if (state.IsOverridden())
		{
			if (state.IsOverrideLit())
				AddWord("OVERRIDE", WORD_PLACE, true);
		}
		else if (state.IsLockNews())
		{
			string word = "LOCK OFF";
			if (state.m_bLocked)
				word = "LOCK ON";

			AddWord(word, WORD_PLACE, true);
		}
		else if (state.m_bWaiting && !cue && flash)
		{
			AddWord("LOCK", WORD_PLACE, true);
		}
		else if (state.IsKnobNews())
		{
			AddWord("BRT " + state.m_iKnob.ToString(), WORD_PLACE, true);
		}

		Finish();
	}

	//------------------------------------------------------------------------------------------------
	override float GetLight()
	{
		return Math.Lerp(NIGHT_PART, 1, RIS_Daylight.Get(m_Vehicle.GetWorld()));
	}

	//------------------------------------------------------------------------------------------------
	//! A box with a cross through marks four ways, thick when it is time to fire
	protected void AddReticle(bool isFire)
	{
		float width = 1;
		if (isFire)
			width = 2.5;

		AddLines({-BOX, -BOX, -BOX, BOX, BOX, BOX, BOX, -BOX}, true, width);
		array<float> ends = {};
		array<float> ways = {1, 0, -1, 0, 0, 1, 0, -1};
		for (int i = 0; i < 8; i += 2)
		{
			float x = ways[i];
			float y = ways[i + 1];
			array<float> arm = {
				x * BOX, y * BOX, x * ARM, y * ARM,
				x * NEAR_TICK - y * TICK, y * NEAR_TICK - x * TICK, x * NEAR_TICK + y * TICK, y * NEAR_TICK + x * TICK,
				x * FAR_TICK - y * TICK, y * FAR_TICK - x * TICK, x * FAR_TICK + y * TICK, y * FAR_TICK + x * TICK
			};
			ends.InsertAll(arm);
		}

		AddSeparateLines(ends, width);
	}

	//------------------------------------------------------------------------------------------------
	//! A box with a cross on the target, like the mark for where the gunner looks. Past the edge of the glass it
	//! stays there and gets an X.
	protected void AddTarget(vector eye, notnull RIS_FireCue cue, notnull RIS_Steering steering)
	{
		if (!Place(ToFront(ToGlass(cue.m_vTarget - eye))))
			return;

		bool isBeyond = !IsOnGlass(0);
		if (isBeyond)
			MoveToEdge(EDGE_MARGIN);

		array<float> ends = {-TARGET_ARM, 0, TARGET_ARM, 0, 0, -TARGET_ARM, 0, TARGET_ARM};
		Connect({-TARGET_BOX, -TARGET_BOX, -TARGET_BOX, TARGET_BOX, TARGET_BOX, TARGET_BOX, TARGET_BOX, -TARGET_BOX}, true, ends);
		if (isBeyond)
		{
			array<float> cross = {-TARGET_ARM, -TARGET_ARM, TARGET_ARM, TARGET_ARM, -TARGET_ARM, TARGET_ARM, TARGET_ARM, -TARGET_ARM};
			ends.InsertAll(cross);
		}

		AddSeparateLines(ends, 1);
		if (!steering.m_bFound)
			return;

		// The reticle has to go to another place than the target when that moves, or something is in the way
		vector target = (cue.m_vTarget - eye).Normalized();
		vector lead = (steering.m_vAim - eye).Normalized();
		bool isApart = vector.Distance(target, lead) * Math.RAD2DEG > SMALLEST_LEAD;
		if ((isApart || steering.m_bBlocked) && Place(ToGlass(lead)))
			AddAimMark(steering, LEAD_SIZE);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] onGlass metres to the right of the middle, and up from the lower edge
	//! \param[in] isCentred true when that is the middle of the word, false for its left end
	protected void AddWord(string word, vector onGlass, bool isCentred)
	{
		if (!PlaceOnGlass(PILOT_EYE, onGlass))
			return;

		float x;
		if (isCentred)
			x = -RIS_Strokes.GetWidth(word, LETTER) * 0.5;

		array<float> ends = {};
		RIS_Strokes.Write(word, x, 0, LETTER, ends);
		AddSeparateLines(ends, 1);
	}
}
