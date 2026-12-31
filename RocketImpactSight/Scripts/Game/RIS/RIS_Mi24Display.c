//! The sight of the Mi-24, after the ASP-17V of the real helicopter: its fixed net, the cross that moves to
//! where the shot hits, the arc of the distance, the lamps beside the glass and the windows below it.
class RIS_Mi24Display : RIS_GlassDisplay
{
	//! The picture lies 2.5 m from the eye instead of 63 cm
	protected static const float PICTURE_FAR = 4;

	// The knob on the sight and its keys used to raise the helicopter's own reticle. This is what they set
	// when nobody has touched them, and the metres of range for every step from there.
	protected static const float KNOB_MIDDLE = 350;
	protected static const float KNOB_METRES = 5;
	protected static const float KNOB_NEAREST = 200;

	//! True while the player looks through the glass, then it takes the place of icons on the screen
	protected static bool s_bInUse;

	protected static const ResourceName YELLOW_LAMP = "{6469A303B934B002}Assets/RIS_LampYellow.emat";
	protected static const ResourceName GREEN_LAMP = "{6469A303B934B003}Assets/RIS_LampGreen.emat";

	//! Middle of the lamp on the right side, the one on the left is its mirror image
	protected static const vector LAMP = "0.0953 -0.0405 -0.081";

	//! Two of the knobs on the sight do nothing in the game. The right one, beside that for the range, is the brightness.
	protected static const string KNOB_BONE = "knob_2";
	protected static const vector KNOB = "0 0 0";

	//! Degrees below the middle of the net at which the cross can still be seen on the glass
	protected static const float LARGEST_DROP = 5;

	// The scale of the real sight, in metres: the arc ends at 3.5 km and is thick where the weapons are effective
	protected static const float SCALE_END = 3500;
	protected static const float NEAREST_RANGE = 500;
	protected static const float FARTHEST_RANGE = 2000;
	protected static const float SCALE_MARK = 500;

	//! Degrees around the reticle for one metre of distance, clockwise from the top
	protected static const float SCALE_TURN = 0.03;

	// Sizes in degrees, as the pilot sees them
	protected static const float SCALE_RADIUS = 2.75;
	protected static const float MARK_LENGTH = 0.2;
	protected static const float CROSS_GAP = 0.6;
	protected static const float CROSS_SIZE = 1.7;
	protected static const float DOT_RADIUS = 0.13;
	protected static const float AIM_SIZE = 0.5;
	protected static const float TARGET_SIZE = 0.3;
	protected static const float ARROW_LENGTH = 1.2;
	protected static const float ARROW_WING = 0.42;
	protected static const float ARROW_NOTCH = 0.85;
	protected static const float SLIP_RADIUS = 1.78;
	protected static const float SLIP_HEIGHT = 0.52;
	protected static const float SLIP_WING = 0.18;
	protected static const float EDGE_MARGIN = 0.4;
	protected static const float LETTER_WIDTH = 0.55;
	protected static const float LETTER_HEIGHT = 1;
	protected static const float LETTER_STEP = 0.8;

	// How far the cross of the fixed net reaches, in thousandths
	protected static const float NET_GAP = 10;
	protected static const float NET_ASIDE = 80;
	protected static const float NET_UP = 50;
	protected static const float NET_DOWN = 100;

	//! Brightness of the net: it stays behind the moving reticle, but by hand the pilot may aim with it
	protected static const float NET_LIGHT = 0.4;
	protected static const float NET_LIGHT_BY_HAND = 0.7;

	//! Degrees around the reticle that the mark for the slip can move to each side, as in the real sight
	protected static const float MAX_SLIP = 30;

	//! Place of the text: part of the half width from the middle, and metres above the lower edge
	protected static const float TEXT_SIDE = 0.86;
	protected static const float TEXT_HEIGHT = 0.012;

	//! Seconds a flashing symbol takes to go out and come back
	protected static const float FLASH = 0.3;

	//! The lamp of the sight: red, green and blue by day, and the part of it that is left at night
	protected static const float LAMP_RED = 255;
	protected static const float LAMP_GREEN = 106;
	protected static const float LAMP_BLUE = 32;
	protected static const float NIGHT_PART = 0.75;

	//! Bars of the letters, one bit each: top, upper right, lower right, bottom, lower left, upper left,
	//! middle, and from the middle up and down. The letters stand for Russian ones: P for П, R for Р,
	//! A for А, B for В, T for Т, Y for У, H for Ч.
	protected static const string LETTERS = "0123456789PRABTYH";
	protected static const string LETTER_BARS = "63|6|91|79|102|109|125|7|127|111|55|115|119|127|385|110|102";
	protected static ref array<int> s_aLetterBars;

	protected BaseCollimatorSightsComponent m_Sight;
	protected ref RIS_WeaponWindows m_Windows;
	protected ref RIS_GlassLamp m_RangeLamp;
	protected ref RIS_GlassLamp m_PowerLamp;

	//------------------------------------------------------------------------------------------------
	protected static array<int> GetLetterBars()
	{
		if (!s_aLetterBars)
			s_aLetterBars = RIS_Table.SplitInts(LETTER_BARS);

		return s_aLetterBars;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_Mi24Display(notnull IEntity vehicle)
	{
		RIS_GlassShape shape = new RIS_GlassShape();
		shape.m_sPrefab = "Mi24V_Sight";
		shape.m_vBottom = vector.Zero;
		shape.m_vUp = Vector(0, 0.772, -0.635).Normalized();
		shape.m_fHalfWidth = 0.0846;
		shape.m_fSides = 0.11;
		shape.m_fHeight = 0.18;
		m_fFar = PICTURE_FAR;
		Attach(shape);
		if (m_Part)
			m_Sight = BaseCollimatorSightsComponent.Cast(m_Part.FindComponent(BaseCollimatorSightsComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! IsInFrontOf has to be asked first
	//! \param[in] eye where the player looks from
	override void Show(vector eye, notnull RIS_SightState state)
	{
		if (!Begin())
			return;

		m_Windows.Show(eye, state);
		bool flash = Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5;
		bool hasCross = !state.m_bWaiting || flash;
		bool isGun = state.m_Weapon && state.m_Weapon.m_Params.IsShell();
		AddNet(eye, state, isGun);
		m_iColor = GetColor(state.m_fLight);
		if (state.m_Weapon)
			AddSolution(eye, state, isGun, hasCross, flash);
		else
			m_RangeLamp.SetLit(false);

		// The pilot of the real one brings the middle of the net to the target
		if (state.m_Seeker && state.m_Seeker.m_bRuns)
		{
			AddSeeker(eye, state.m_Seeker, false, true);
			if (state.m_Seeker.m_bLocked)
				AddText("PR", false);
		}

		Finish();
	}

	//------------------------------------------------------------------------------------------------
	//! Everything the sight has calculated for the selected weapon
	//! \param[in] hasCross false while the cross is out because it flashes
	//! \param[in] flash true in one half of the time, for what flashes
	protected void AddSolution(vector eye, notnull RIS_SightState state, bool isGun, bool hasCross, bool flash)
	{
		RIS_FlightResult result = state.m_Result;
		RIS_FireCue cue = state.m_Cue;
		RIS_Steering steering = state.m_Steering;

		// As in the real sight the cross lies where the shot hits, and the distance is the one to that place,
		// whether there is a target or not
		float distance;
		vector cross = result.m_vImpact - eye;
		vector mark = steering.m_vAim - eye;
		if (result.m_bHit)
			distance = vector.DistanceXZ(eye, result.m_vImpact);

		// In a high arc the target and the cross are below the glass when the rockets hit. Then the mark shows
		// where the middle of the net has to be.
		if (cue && !isGun && steering.m_bFound && GetDrop(mark, steering.m_vDirection) > LARGEST_DROP)
			mark = steering.m_vDirection;

		if (cue)
			AddTarget(cue.m_vTarget - eye, mark, steering);

		// With nothing but air ahead there is no distance, then only the net is left
		if (distance > 0 && Place(ToGlass(cross)))
			AddReticle(state, distance, hasCross);

		// Without a target the lock lets nothing out, then the word flashes while the trigger is held
		if (state.IsOverridden())
		{
			if (state.IsOverrideLit())
				AddText(GetTriggerName(false), false);
		}
		else if (state.IsLockNews() || (state.m_bWaiting && !cue && flash))
			AddText(GetTriggerName(state.m_bLocked), false);
		else if (cue && cue.m_bFire)
			AddText("PR", false);

		m_RangeLamp.SetLit(distance >= NEAREST_RANGE && distance <= FARTHEST_RANGE);

		if (isGun && state.IsRangeNews())
			AddText((state.m_fNetRange * 0.001).ToString(-1, 2), true);
		else if (distance > 0)
			AddText((distance * 0.001).ToString(-1, 1), true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return brightness that suits the daylight, from 0 to 1
	override float GetLight()
	{
		float light = Math.Lerp(NIGHT_PART, 1, RIS_Daylight.Get(m_Vehicle.GetWorld()));
		if (!m_Sight)
			return light;

		// The game has its own knob on this sight
		return light * Math.Lerp(NIGHT_PART, 1, Math.Clamp(m_Sight.GetNormalizedLightIntensity(), 0, 1));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] middle metres when nobody has touched the knob, or when there is none
	//! \return metres the pilot has set with the knob on the sight
	override float GetKnobRange(float middle)
	{
		if (!m_Sight)
			return middle;

		return GetRange(m_Sight, middle);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] middle metres when nobody has touched the knob
	static float GetRange(notnull BaseCollimatorSightsComponent sight, float middle)
	{
		return Math.Max(middle + (sight.GetVerticalAngularCorrection() - KNOB_MIDDLE) * KNOB_METRES, KNOB_NEAREST);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks through the glass of the sight
	static bool IsInUse()
	{
		return s_bInUse;
	}

	//------------------------------------------------------------------------------------------------
	//! Give the helicopter its own reticle back
	override void Release()
	{
		Hide();
		if (m_Sight)
			m_Sight.SetSightForcedOff(false);
	}

	//------------------------------------------------------------------------------------------------
	//! The helicopter's own reticle goes out, and stays out until the pilot leaves the seat
	override protected void SetVisible(bool visible)
	{
		super.SetVisible(visible);
		s_bInUse = visible;
		if (m_Sight && visible)
			m_Sight.SetSightForcedOff(true);

		m_Windows.SetVisible(visible);
		m_PowerLamp.SetLit(visible);
		if (!visible)
			m_RangeLamp.SetLit(false);
	}

	//------------------------------------------------------------------------------------------------
	//! \return automatic when the weapon waits for the target, by hand when it fires at once
	protected string GetTriggerName(bool locked)
	{
		if (locked)
			return "ABT";

		return "RYH";
	}

	//------------------------------------------------------------------------------------------------
	//! Square around the target, the mark the weapon has to point at, and a line between them
	//! \param[in] mark direction of the mark
	protected void AddTarget(vector toTarget, vector mark, notnull RIS_Steering steering)
	{
		vector target;
		bool isTargetSeen = Place(ToGlass(toTarget));
		if (isTargetSeen)
		{
			target = m_vPlace;
			AddLines({-TARGET_SIZE, -TARGET_SIZE, -TARGET_SIZE, TARGET_SIZE, TARGET_SIZE, TARGET_SIZE, TARGET_SIZE, -TARGET_SIZE}, true, 1);
		}

		// Out of reach there is no mark, then only the way to the target can be shown
		if (!steering.m_bFound)
		{
			if (Place(ToFront(ToGlass(toTarget))))
				AddArrow();

			return;
		}

		if (!Place(ToFront(ToGlass(mark))))
			return;

		// From the edge of the square to the edge of the mark
		vector way = ToDegrees(target - m_vPlace);
		float length = way.NormalizeSize();
		if (isTargetSeen && length > AIM_SIZE + TARGET_SIZE)
		{
			vector end = way * (length - TARGET_SIZE);
			AddLines({way[0] * AIM_SIZE, way[1] * AIM_SIZE, end[0], end[1]}, false, 0.8);
		}

		if (AddArrow())
			return;

		AddAimMark(steering, AIM_SIZE);
	}

	//------------------------------------------------------------------------------------------------
	//! The fixed net of the real sight: two rings, and a cross with marks. It always lies where the weapon
	//! points, for aiming by hand and at what flies.
	protected void AddNet(vector eye, notnull RIS_SightState state, bool isGun)
	{
		vector axis = state.m_vDirection;
		if (isGun)
			axis = state.m_vZero - eye;

		if (!Place(ToGlass(axis)))
			return;

		float light = NET_LIGHT;
		if (state.m_bHasLock && !state.m_bLocked)
			light = NET_LIGHT_BY_HAND;

		m_iColor = GetColor(state.m_fLight * light);
		AddNetMesh(NET_GAP, NET_ASIDE, NET_UP, NET_DOWN, true);
	}

	//------------------------------------------------------------------------------------------------
	//! The moving reticle of the real sight: a cross with a dot, the distance on an arc around it, and
	//! a small triangle between them that moves to where the helicopter slips
	//! \param[in] distance metres to where the shot hits or to the target, 0 when it is not known
	//! \param[in] hasCross false while the cross is out because it flashes
	protected void AddReticle(notnull RIS_SightState state, float distance, bool hasCross)
	{
		if (distance > 0)
			AddScale(Math.Min(distance, SCALE_END));

		if (state.m_bSlips)
			AddSlip(Math.Clamp(state.m_fSlip, -MAX_SLIP, MAX_SLIP));

		if (!hasCross)
			return;

		// Thick when it is time to fire
		float width = 1;
		if (state.m_Cue && state.m_Cue.m_bFire)
			width = 2.5;

		AddLines({CROSS_GAP, 0, CROSS_SIZE, 0}, false, width);
		AddLines({-CROSS_GAP, 0, -CROSS_SIZE, 0}, false, width);
		AddLines({0, CROSS_GAP, 0, CROSS_SIZE}, false, width);
		AddLines({0, -CROSS_GAP, 0, -CROSS_SIZE}, false, width);

		array<float> dot = {};
		for (int i = 0; i < 10; i++)
		{
			AddPoint(dot, i * 36, DOT_RADIUS);
		}

		AddArea(ToPicture(dot));
	}

	//------------------------------------------------------------------------------------------------
	//! The arc gets shorter with the distance
	protected void AddScale(float distance)
	{
		AddArc(0, distance, 1);
		if (distance > NEAREST_RANGE)
			AddArc(NEAREST_RANGE, Math.Min(distance, FARTHEST_RANGE), 2.5);

		for (float mark = 0; mark <= distance; mark += SCALE_MARK)
		{
			array<float> line = {};
			AddPoint(line, mark * SCALE_TURN, SCALE_RADIUS);
			AddPoint(line, mark * SCALE_TURN, SCALE_RADIUS - MARK_LENGTH);
			AddLines(line, false, 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Part of the scale between two distances
	protected void AddArc(float from, float to, float width)
	{
		array<float> arc = {};
		int steps = Math.Ceil((to - from) / 100);
		for (int i = 0; i <= steps; i++)
		{
			AddPoint(arc, Math.Lerp(from, to, i / (float)steps) * SCALE_TURN, SCALE_RADIUS);
		}

		AddLines(arc, false, width);
	}

	//------------------------------------------------------------------------------------------------
	//! Triangle that points away from the middle of the reticle. It is longer than wide, because with
	//! three equal sides it seems to point aside as soon as it is turned.
	//! \param[in] turn degrees clockwise from the top
	protected void AddSlip(float turn)
	{
		vector away = Vector(Math.Sin(turn * Math.DEG2RAD), Math.Cos(turn * Math.DEG2RAD), 0);
		vector wing = Vector(away[1], -away[0], 0) * SLIP_WING;
		vector foot = away * SLIP_RADIUS;
		vector tip = away * (SLIP_RADIUS + SLIP_HEIGHT);
		vector right = foot + wing;
		vector left = foot - wing;
		AddArea(ToPicture({tip[0], tip[1], right[0], right[1], left[0], left[1]}));
	}

	//------------------------------------------------------------------------------------------------
	//! Point to the symbol from the edge of the glass when it lies outside
	//! \return false when the symbol is on the glass
	protected bool AddArrow()
	{
		vector middle = Vector(m_fPicture * 0.5, m_fPicture * 0.5, 0);
		vector side = m_vPlace - middle;
		float distance = side.NormalizeSize();
		float reach = float.MAX;
		foreach (int i, vector corner : m_aOutline)
		{
			// Where the way from the middle to the symbol crosses this edge of the glass
			vector from = ToPixels(corner) - middle;
			vector edge = ToPixels(m_aOutline[(i + 1) % m_aOutline.Count()]) - middle - from;
			float across = side[0] * edge[1] - side[1] * edge[0];
			if (Math.AbsFloat(across) < 0.001)
				continue;

			float along = (from[0] * edge[1] - from[1] * edge[0]) / across;
			float part = (from[0] * side[1] - from[1] * side[0]) / across;
			if (along > 0 && part >= 0 && part <= 1)
				reach = Math.Min(reach, along);
		}

		if (distance + m_vUp.Length() * EDGE_MARGIN <= reach)
			return false;

		// The texts in the lower corners need their room
		vector text = ToPixels(Vector(0, TEXT_HEIGHT, 0));
		if (side[1] > 0)
			reach = Math.Min(reach, (text[1] - m_vUp.Length() * LETTER_HEIGHT - middle[1]) / side[1]);

		if (!Place(GetDirection(middle + side * reach)))
			return true;

		// Long and with a notch, because a plain triangle that lies askew can be read in three ways
		vector ahead = ToDegrees(side).Normalized();
		vector wing = Vector(-ahead[1], ahead[0], 0) * ARROW_WING;
		vector tip = ahead * -EDGE_MARGIN;
		vector notch = tip - ahead * ARROW_NOTCH;
		vector left = tip - ahead * ARROW_LENGTH + wing;
		vector right = tip - ahead * ARROW_LENGTH - wing;
		AddArea(ToPicture({tip[0], tip[1], left[0], left[1], notch[0], notch[1]}));
		AddArea(ToPicture({tip[0], tip[1], notch[0], notch[1], right[0], right[1]}));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] onLeft lower left corner of the glass, otherwise the lower right one
	protected void AddText(string text, bool onLeft)
	{
		float side = m_Shape.m_fHalfWidth * TEXT_SIDE;
		if (onLeft)
			side = -side;

		vector place = m_vBottom + vector.Right * side + m_Shape.m_vUp * TEXT_HEIGHT;
		if (!Place((place - m_vEye).Normalized()))
			return;

		float x;
		if (!onLeft)
			x = LETTER_STEP - LETTER_WIDTH - text.Length() * LETTER_STEP;

		// The arc of the reticle can lie there, too
		int color = m_iColor;
		float gap = LETTER_STEP - LETTER_WIDTH;
		float end = x + text.Length() * LETTER_STEP;
		m_iColor = COLOR_NONE;
		AddArea(ToPicture({x - gap, -gap, x - gap, LETTER_HEIGHT + gap, end, LETTER_HEIGHT + gap, end, -gap}));
		m_iColor = color;

		for (int i = 0; i < text.Length(); i++)
		{
			int letter = LETTERS.IndexOf(text[i]);
			if (letter < 0)
			{
				// The decimal point takes only half of the room
				float middle = x - (LETTER_STEP - LETTER_WIDTH) * 0.5 + 0.1;
				AddArea(ToPicture({middle - 0.1, -0.1, middle - 0.1, 0.1, middle + 0.1, 0.1, middle + 0.1, -0.1}));
				x += LETTER_STEP * 0.4;
				continue;
			}

			AddLetter(x, GetLetterBars()[letter]);
			x += LETTER_STEP;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddLetter(float x, int bars)
	{
		float right = x + LETTER_WIDTH;
		float middle = x + LETTER_WIDTH * 0.5;
		float half = LETTER_HEIGHT * 0.5;
		array<float> ends = {
			x, LETTER_HEIGHT, right, LETTER_HEIGHT,
			right, LETTER_HEIGHT, right, half,
			right, half, right, 0,
			x, 0, right, 0,
			x, half, x, 0,
			x, LETTER_HEIGHT, x, half,
			x, half, right, half,
			middle, half, middle, LETTER_HEIGHT,
			middle, 0, middle, half
		};

		array<float> lit = {};
		for (int i = 0, count = ends.Count(); i < count; i++)
		{
			if (bars & (1 << (i / 4)))
				lit.Insert(ends[i]);
		}

		AddSeparateLines(lit, 1.2);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] light brightness of the lamp, from 0 to 1
	protected int GetColor(float light)
	{
		return MixColor(LAMP_RED, LAMP_GREEN, LAMP_BLUE, light);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool CreatePane()
	{
		if (m_wCanvas)
			return true;

		if (!super.CreatePane())
			return false;

		m_RangeLamp = new RIS_GlassLamp(m_Part, LAMP, YELLOW_LAMP);
		m_PowerLamp = new RIS_GlassLamp(m_Part, Vector(-LAMP[0], LAMP[1], LAMP[2]), GREEN_LAMP);
		m_Windows = new RIS_WeaponWindows(m_Part);
		m_Knob = RIS_BrightnessKnob.Create(m_Part, KNOB_BONE, KNOB);
		return true;
	}
}
