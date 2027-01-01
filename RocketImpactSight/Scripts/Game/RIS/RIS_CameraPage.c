//! The picture of the camera in the nose, with what the real page of the optical sight shows in its places: where it points
//! to the sides above, up and down on the right, the distance below, and around it speed, height, climb, pitch, bank and
//! heading of the helicopter and the selected weapon.
class RIS_CameraPage : RIS_ScreenPage
{
	//! Numbers of its buttons
	protected static const int CHANNEL_BUTTON = 14;
	protected static const int NEARER_BUTTON = 15;
	protected static const int FARTHER_BUTTON = 16;
	protected static const int AHEAD_BUTTON = 10;
	protected static const int TRACK_BUTTON = 11;
	protected static const int OBSERVE_BUTTON = 12;

	//! The other words below the real picture, which do nothing in the game
	protected static const string IDLE = "OncI|CKAH|CKlO||||TEXH";
	protected static ref array<string> s_aIdle;

	//! Degrees from the lower to the upper edge of the picture, at the wide and at the narrow end of the zoom. In between
	//! every part of the way magnifies as much as the others. And parts of the way in a second, as the lens needs its time.
	protected static const float WIDEST = 16;
	protected static const float NARROWEST = 0.4;
	protected static const float LENS_SPEED = 1.2;

	//! Pictures per second, and those on a console
	protected static const int MAX_RATE = 30;
	protected static const int CONSOLE_RATE = 15;

	//! Seconds for one flash of the gate while something hides the target
	protected static const float FLASH = 0.6;

	//! Degrees at the marks of the scale for up and down, which are all equally far from each other
	protected static const string STEPS = "20|10|5|0|-5|-10|-20|-40|-60|-80";
	protected static ref array<float> s_aSteps;

	// Sizes and places as parts of the width of the screen: the scale to the sides, the one for up and down, that for the
	// pitch of the helicopter with the width of one degree, the frame in the middle and the gate in it
	protected static const float NUMBER = 0.019;
	protected static const float LARGE = 0.034;
	protected static const float AZIMUTH_Y = 0.074;
	protected static const float AZIMUTH_HALF = 0.42;
	protected static const float ELEVATION_X = 0.944;
	protected static const float ELEVATION_Y = 0.14;
	protected static const float ELEVATION_STEP = 0.045;
	protected static const float PITCH_X = 0.092;
	protected static const float PITCH_DEGREE = 0.0045;
	protected static const float FRAME_RIGHT = 0.27;
	protected static const float FRAME_UP = 0.175;
	protected static const float GATE_RIGHT = 0.075;
	protected static const float GATE_UP = 0.052;

	//! Metres above the ground up to which its height is that above the ground
	protected static const float LOW = 300;

	//! Half the size of the square around the middle while it shows a place that is the target, as a part of the width of
	//! the screen
	protected static const float HELD = 0.012;

	//! Width of the marks in the middle with their dark edges, in widths of a line
	protected static const float EDGES = 2.6;

	//! The same for the green ones in the heat picture, which is light nearly everywhere
	protected static const float HEAT_EDGES = 4;

	//! How black the layer between the heat and the lines is. White vehicles stand out from grey ground only.
	protected static const float HEAT_SHADE = 0.7;

	//! How far below the middle stands how old the place is that it shows
	protected static const float MEMORY_PLACE = 0.135;

	//! The same for what the crew has marked it as
	protected static const float MARK_PLACE = 0.178;

	//! Height of the letters of the weapon
	protected static const float WEAPON = 0.028;

	// Edges of the picture as parts of the width of the screen
	protected static const float LEFT_EDGE = 0.045;
	protected static const float TOP_EDGE = 0.053;

	//! How far from the cross it catches a vehicle, as a part of half the height of the picture. And how far from the
	//! middle something may be to count as in the picture, as a part of the way to its edge.
	protected static const float CATCH = 0.3;
	protected static const float INSIDE = 0.95;

	//! Pictures in a second by which the cross moves at first, and how much faster it gets in a second, up to the last
	protected static const float MOVE_SLOW = 0.1;
	protected static const float MOVE_GAIN = 0.4;
	protected static const float MOVE_FAST = 0.6;

	//! What the player has chosen, for the next helicopter, too
	protected static bool s_bHeat;
	protected static int s_iWay = RIS_NoseCamera.TRACK;

	//! Where the zoom should be, from 0 for wide to 1 for narrow
	protected static float s_fZoom = 0.33;

	//! Where the zoom is now, and what the camera shows with it, in degrees from edge to edge
	protected float m_fZoom = s_fZoom;
	protected float m_fView = WIDEST;

	//! False where the server allows no thermal cameras
	protected bool m_bHasHeat;

	//! True while the player looks at its screen or the frame of it
	protected bool m_bLookedAt;

	//! True while the player has a target
	protected bool m_bHasTarget;

	//! True when the player has pressed the button to catch something
	protected bool m_bAsked;

	//! Seconds since the player has begun to move the cross
	protected float m_fMoving;

	protected ref RIS_NoseCamera m_Camera;

	//! The game may crash when it is taken out of its picture, so it is only hidden
	protected RenderTargetWidget m_wView;

	//! True while the page is on a screen
	protected bool m_bShown;

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetSteps()
	{
		if (!s_aSteps)
			s_aSteps = RIS_Table.SplitFloats(STEPS);

		return s_aSteps;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetIdle()
	{
		if (!s_aIdle)
			s_aIdle = RIS_Table.Split(IDLE);

		return s_aIdle;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_CameraPage(notnull IEntity vehicle)
	{
		m_Camera = new RIS_NoseCamera(vehicle);
		m_bHasHeat = !RIS_WcsLink.IsHeatForbidden();
	}

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return CAMERA;
	}

	//------------------------------------------------------------------------------------------------
	override protected string GetLabel(int button)
	{
		switch (button)
		{
			case CHANNEL_BUTTON:
				if (HasHeat())
					return "TnB";
				return "TB";
			case NEARER_BUTTON: return "TP+";
			case FARTHER_BUTTON: return "TP-";
			case AHEAD_BUTTON: return "KyPC";
			case OBSERVE_BUTTON: return "HAbl";
			case TRACK_BUTTON: return "AC";
		}

		if (button >= RIS_ScreenButtons.LOWER && button < RIS_ScreenButtons.LEFT)
			return GetIdle()[button - RIS_ScreenButtons.LOWER];

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		switch (button)
		{
			case CHANNEL_BUTTON:
				if (!m_bHasHeat)
					return string.Empty;
				if (IsHeatChosen())
					return "Camera: Television";
				return "Camera: Thermal";
			case RIS_ScreenButtons.PICTURE: return "Camera: Zoom x" + GetTenths(WIDEST / GetView(GetTurned()));
			case NEARER_BUTTON: return "Camera: Zoom In";
			case FARTHER_BUTTON: return "Camera: Zoom Out";
			case AHEAD_BUTTON: return "Camera: Look Ahead";
			case OBSERVE_BUTTON: return "Camera: Follow My Head";
			case TRACK_BUTTON:
				if (IsTrackToCatch())
					return "Camera: Catch Target";
				return "Camera: Follow Target";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Over the picture a frame would be hard to see, so the real one fills the word of this page
	override protected bool IsFilled(int button)
	{
		return button < RIS_ScreenButtons.LOWER;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsChosen(int button)
	{
		switch (button)
		{
			case AHEAD_BUTTON: return s_iWay == RIS_NoseCamera.AHEAD;
			case OBSERVE_BUTTON: return s_iWay == RIS_NoseCamera.OBSERVE;
			case TRACK_BUTTON: return s_iWay == RIS_NoseCamera.TRACK;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		switch (button)
		{
			case CHANNEL_BUTTON: ChangeChannel(); break;
			case NEARER_BUTTON: Zoom(PRESS); break;
			case FARTHER_BUTTON: Zoom(-PRESS); break;
			case AHEAD_BUTTON: SetWay(RIS_NoseCamera.AHEAD); break;
			case OBSERVE_BUTTON: SetWay(RIS_NoseCamera.OBSERVE); break;
			case TRACK_BUTTON: PressTrack(); break;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Where the player has chosen what the camera shows, and without a target, the button catches what is under the cross. At a
	//! place that is the target it catches what is in the picture. Otherwise the camera goes back to the target.
	protected bool IsTrackToCatch()
	{
		if (s_iWay == RIS_NoseCamera.OBSERVE || s_iWay == RIS_NoseCamera.TRACK && m_Camera.m_bOnPlace)
			return true;

		return !m_bHasTarget && !(s_iWay == RIS_NoseCamera.TRACK && m_Camera.IsHeldByPlayer());
	}

	//------------------------------------------------------------------------------------------------
	protected void PressTrack()
	{
		if (IsTrackToCatch())
			m_bAsked = true;
		else
			SetWay(RIS_NoseCamera.TRACK);
	}

	//------------------------------------------------------------------------------------------------
	//! What was held before does not count any more
	protected void SetWay(int way)
	{
		s_iWay = way;
		m_Camera.Leave();
	}

	//------------------------------------------------------------------------------------------------
	void SetLookedAt(bool isLookedAt)
	{
		m_bLookedAt = isLookedAt;
	}

	//------------------------------------------------------------------------------------------------
	bool IsLookedAt()
	{
		return m_bLookedAt && m_bShown;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what a target was chosen with that is caught in this picture
	RIS_ETargetSource GetSource()
	{
		return RIS_ETargetSource.CAMERA;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once after the button to catch something
	bool IsAsked()
	{
		bool isAsked = m_bAsked && m_bShown;
		m_bAsked = false;
		return isAsked;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the camera shows the target
	bool IsOnTarget()
	{
		return m_bShown && s_iWay == RIS_NoseCamera.TRACK && (m_Camera.m_bTracks || m_Camera.m_bOnPlace);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the camera shows the target or turns to it, as long as the player has not moved the cross
	bool IsAtTarget()
	{
		return m_bShown && s_iWay == RIS_NoseCamera.TRACK && !m_Camera.IsHeldByPlayer();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] passed what does not count
	//! \param[in] isAnywhere true for the whole picture, false for what is near the cross
	//! \return the vehicle nearest to the cross, null when there is none
	IEntity FindVehicle(notnull array<IEntity> passed, bool isAnywhere)
	{
		if (m_fPixels <= 0)
			return null;

		float up = 1;
		float right = (1 - 2 * LEFT_EDGE) / (m_fHeight / m_fPixels - 2 * TOP_EDGE);
		if (isAnywhere)
			return m_Camera.FindVehicle(passed, right * INSIDE, up * INSIDE);

		return m_Camera.FindVehicle(passed, CATCH, CATCH);
	}

	//------------------------------------------------------------------------------------------------
	//! From now on it follows the target. The player has taken one, here or with the radar.
	void Follow()
	{
		SetWay(RIS_NoseCamera.TRACK);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] place the place under the cross
	//! \return false when there is only the sky
	bool GetPlace(out vector place)
	{
		return m_bShown && m_Camera.GetPlace(place);
	}

	//------------------------------------------------------------------------------------------------
	//! Lets go what it has caught. It goes on looking there until the player looks out of the cockpit.
	//! \param[in] isCaught true when that is the target of the player
	void Release(bool isCaught)
	{
		if (s_iWay != RIS_NoseCamera.TRACK || !m_Camera.m_bHolds && !isCaught)
			return;

		m_Camera.Watch();
		SetWay(RIS_NoseCamera.OBSERVE);
	}

	//------------------------------------------------------------------------------------------------
	//! Move the cross. The camera stays on the new place then.
	//! \param[in] right,up -1 to 1
	void Move(float right, float up, float passed)
	{
		if (!m_bShown || right == 0 && up == 0)
		{
			m_fMoving = 0;
			return;
		}

		m_fMoving += passed;
		float step = Math.Min(MOVE_SLOW + MOVE_GAIN * m_fMoving, MOVE_FAST) * m_fView * passed;
		m_Camera.Move(right * step, up * step, s_iWay == RIS_NoseCamera.OBSERVE);
		if (s_iWay != RIS_NoseCamera.OBSERVE)
			s_iWay = RIS_NoseCamera.TRACK;
	}

	//------------------------------------------------------------------------------------------------
	//! From television to heat and back
	//! \return false where only one of them is allowed
	bool ChangeChannel()
	{
		if (!m_bHasHeat)
			return false;

		ChooseHeat(!IsHeatChosen());
		m_Camera.SetHeat(IsHeatChosen());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsHeatChosen()
	{
		return s_bHeat;
	}

	//------------------------------------------------------------------------------------------------
	protected void ChooseHeat(bool isHeat)
	{
		s_bHeat = isHeat;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasHeat()
	{
		return IsHeatChosen() && m_bHasHeat;
	}

	//------------------------------------------------------------------------------------------------
	//! The next one of the target, the player's head and ahead
	void ChangeWay()
	{
		SetWay((s_iWay + 1) % 3);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial(int button)
	{
		return button == NEARER_BUTTON || button == FARTHER_BUTTON || button == RIS_ScreenButtons.PICTURE;
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		return s_fZoom;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] part from 0 for wide to 1 for narrow
	override void ZoomTo(float part)
	{
		s_fZoom = Math.Clamp(part, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasZoom()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool Zoom(float part)
	{
		ZoomTo(GetTurned() + part);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from the lower to the upper edge of the picture
	protected static float GetView(float zoom)
	{
		return WIDEST * Math.Pow(NARROWEST / WIDEST, zoom);
	}

	//------------------------------------------------------------------------------------------------
	override void Attach(notnull Widget picture, float edge)
	{
		m_bShown = true;
		m_Camera.SetHeat(HasHeat());
		if (m_wView)
		{
			m_wView.SetVisible(true);
			return;
		}

		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wView = RenderTargetWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.RenderTargetWidgetTypeID, flags, Color.White, 0, picture));
		if (!m_wView)
			return;

		PlaceView(edge);
		FrameSlot.SetOffsets(m_wView, 0, 0, 0, 0);
		m_wView.SetWorld(GetGame().GetWorld(), RIS_NoseCamera.NUMBER);
		if (RIS_Settings.IsConsole())
			m_wView.SetMaxFPS(CONSOLE_RATE);
		else
			m_wView.SetMaxFPS(MAX_RATE);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] edge part of the picture that stays free above and below the screen
	protected void PlaceView(float edge)
	{
		FrameSlot.SetAnchorMin(m_wView, LEFT_EDGE, edge + TOP_EDGE);
		FrameSlot.SetAnchorMax(m_wView, 1 - LEFT_EDGE, 1 - edge - TOP_EDGE);
	}

	//------------------------------------------------------------------------------------------------
	override void Detach()
	{
		m_bShown = false;
		if (m_wView)
			m_wView.SetVisible(false);

		// Until the page comes back there can be other targets
		if (!m_Camera.m_bHolds)
			m_Camera.Leave();
	}

	//------------------------------------------------------------------------------------------------
	override void Update(notnull RIS_ScreenState state)
	{
		if (!m_wView)
			return;

		vector unused;
		m_bHasTarget = state.m_Radar && state.m_Radar.GetAim(unused);
		float light = state.m_fLight;
		m_wView.SetColor(new Color(light, light, light, 1));
		float step = LENS_SPEED * state.m_fPassed;
		m_fZoom += Math.Clamp(GetTurned() - m_fZoom, -step, step);
		m_fView = GetView(m_fZoom);
		m_Camera.Update(state, s_iWay, m_fView);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		if (HasHeat())
			AddShade(HEAT_SHADE);

		DrawAzimuth();
		DrawElevation();
		DrawFlight(state.m_Flight);
		DrawCircle(state.m_Flight);
		DrawFrameCorners();
		bool isHidden = m_Camera.m_bHidden;
		if (state.m_Radar && state.m_Radar.IsCaught())
			isHidden = state.m_Radar.IsHiddenFromCamera();

		DrawGate(state.m_fTime, isHidden);

		// What is there now may be something else than what the radar has seen
		if (state.m_Radar && state.m_Radar.GetRecalled() && m_Camera.m_bOnPlace)
			WriteEdged(state.m_Radar.GetSource() + " " + state.m_Radar.GetAimAge(), 0.5 * m_fPixels, m_fHeight * 0.5 + MEMORY_PLACE * m_fPixels, WEAPON, YELLOW, 0);

		if (state.m_Radar && state.m_Radar.HasTarget() && IsAtTarget())
		{
			RIS_EMark mark = state.m_Radar.GetOwnMark();
			WriteEdged(GetMarkWord(mark), 0.5 * m_fPixels, m_fHeight * 0.5 + MARK_PLACE * m_fPixels, WEAPON, GetMarkColor(mark, WHITE), 0);
		}

		// The box stays empty while the laser measures nothing
		float s = m_fPixels;
		float bottom = m_fHeight - 0.075 * s;
		string range;
		if (m_Camera.m_fRange >= 0)
			range = GetHundredths(m_Camera.m_fRange);

		AddNumber(range, 0.5 * s, bottom, LETTER, 0.075 * s, WHITE);
		WriteEdged("n " + GetTenths(m_fView), 0.865 * s, (AZIMUTH_Y + 0.075) * s, NUMBER, YELLOW, 1);
		WriteEdged(state.m_sWeapon, 0.945 * s, bottom - 0.023 * s, WEAPON, GREEN, 1);
		WriteEdged(state.m_sFireMode, 0.945 * s, bottom + 0.015 * s, WEAPON, GREEN, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! A thick bar grows from the middle to where the camera points
	protected void DrawAzimuth()
	{
		float s = m_fPixels;
		float y = AZIMUTH_Y * s;
		float half = AZIMUTH_HALF * s;
		float mark = 0.5 * s + m_Camera.m_fAzimuth / RIS_NoseCamera.SIDE * half;
		AddBox(Math.Min(mark, 0.5 * s), y - 0.013 * s, Math.Max(mark, 0.5 * s), y, GREEN);
		AddEdged({0.5 * s - half, y, 0.5 * s + half, y});
		for (int angle = -120; angle <= 120; angle += 30)
		{
			float x = 0.5 * s + angle / RIS_NoseCamera.SIDE * half;
			AddEdged({x, y, x, y + 0.017 * s});
			if (angle != 0)
				WriteEdged(angle.ToString(), x - 0.005 * s, y + 0.026 * s, NUMBER, GREEN, 1);
		}

		int whole = Math.Round(m_Camera.m_fAzimuth);
		AddNumber(whole.ToString(), 0.5 * s, y + 0.045 * s, 0.026, 0.04 * s, GREEN);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawElevation()
	{
		float s = m_fPixels;
		float x = ELEVATION_X * s;
		foreach (float angle : GetSteps())
		{
			float y = GetElevationPlace(angle);
			AddEdged({x - 0.012 * s, y, x, y});
			if (angle != 0)
				WriteEdged(Math.Round(angle).ToString(), x - 0.017 * s, y + NUMBER * 0.5 * s, NUMBER, GREEN, 1);
		}

		AddEdged({x, GetElevationPlace(GetSteps()[0]), x, GetElevationPlace(GetSteps()[GetSteps().Count() - 1])});
		int whole = Math.Round(m_Camera.m_fElevation);
		float mark = GetElevationPlace(m_Camera.m_fElevation);
		AddEdged({x - 0.02 * s, mark, x + 0.006 * s, mark});
		AddNumber(whole.ToString(), x - 0.05 * s, mark + 0.013 * s, 0.026, 0.032 * s, GREEN);
	}

	//------------------------------------------------------------------------------------------------
	//! Near the level of the nose the scale is wide, far below it is narrow
	protected float GetElevationPlace(float angle)
	{
		int last = GetSteps().Count() - 1;
		for (int i = 0; i < last; i++)
		{
			if (angle < GetSteps()[i + 1] && i + 1 < last)
				continue;

			float part = Math.Clamp((GetSteps()[i] - angle) / (GetSteps()[i] - GetSteps()[i + 1]), 0, 1);
			return m_fPixels * (ELEVATION_Y + (i + part) * ELEVATION_STEP);
		}

		return m_fPixels * ELEVATION_Y;
	}

	//------------------------------------------------------------------------------------------------
	//! Speed over the ground, height, climb, and pitch and bank with the marks of the horizon on both sides
	protected void DrawFlight(notnull RIS_FlightData flight)
	{
		float s = m_fPixels;
		float y = AZIMUTH_Y * s + 0.075 * s;
		int speed = Math.Round(flight.m_fGroundSpeed);
		WriteEdged(speed.ToString(), 0.37 * s, y, LARGE, GREEN, 1);
		WriteEdged("KM/q", 0.38 * s, y, NUMBER, GREEN, -1);
		int height = Math.Round(flight.m_fHeight);
		string kind = "g";
		if (flight.m_fHeight > LOW)
		{
			height = Math.Round(flight.m_fAltitude);
			kind = string.Empty;
		}

		WriteEdged(height.ToString(), 0.7 * s, y, LARGE, GREEN, 1);
		WriteEdged(kind, 0.71 * s, y, NUMBER, GREEN, -1);

		float x = PITCH_X * s;
		float middle = m_fHeight * 0.5;
		for (int angle = -20; angle <= 20; angle += 5)
		{
			float place = middle - angle * PITCH_DEGREE * s;
			float length = 0.008;
			if (angle % 10 == 0)
			{
				length = 0.014;
				WriteEdged(Math.AbsInt(angle).ToString(), x - 0.019 * s, place + NUMBER * 0.5 * s, NUMBER, GREEN, 1);
			}

			AddEdged({x - length * s, place, x, place});
		}

		float pitch = Math.Clamp(flight.m_fPitch, -22, 22) * PITCH_DEGREE * s;
		int whole = Math.Round(flight.m_fPitch);
		AddNumber(whole.ToString(), x + 0.043 * s, middle - Math.Clamp(pitch, -17 * PITCH_DEGREE * s, 17 * PITCH_DEGREE * s) + 0.013 * s, 0.026, 0.03 * s, GREEN);
		DrawHorizon(flight.m_fBank, middle + pitch);
		DrawClimb(flight.m_fClimb, 0.808 * s, middle + 0.013 * s);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] y height of its middle in the picture
	protected void DrawHorizon(float bank, float y)
	{
		float s = m_fPixels;
		vector across = Vector(Math.Cos(bank * Math.DEG2RAD), -Math.Sin(bank * Math.DEG2RAD), 0);
		vector down = Vector(-across[1], across[0], 0) * 0.016 * s;
		vector middle = Vector(0.5 * s, y, 0);
		for (int side = -1; side <= 1; side += 2)
		{
			vector inner = middle + across * (side * 0.19 * s);
			vector outer = middle + across * (side * 0.26 * s);
			AddEdged({inner[0] + down[0], inner[1] + down[1], inner[0], inner[1], outer[0], outer[1]});
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Metres per second in a box, and an arrow on it that points to where the helicopter goes
	protected void DrawClimb(float climb, float x, float y)
	{
		float s = m_fPixels;
		float half = 0.036 * s;
		AddNumber(GetTenths(Math.AbsFloat(climb)), x, y, 0.026, half, GREEN);
		if (Math.AbsFloat(climb) < 0.05)
			return;

		float edge = y - 0.04 * s;
		float tip = edge - 0.028 * s;
		if (climb < 0)
		{
			edge = y + 0.014 * s;
			tip = edge + 0.028 * s;
		}

		AddArea({x - half, edge, x, tip, x + half, edge}, BLACK);
		AddLine({x - half, edge, x, tip, x + half, edge}, GREEN, true);
	}

	//------------------------------------------------------------------------------------------------
	//! The four corners that the real page has around the gate
	protected void DrawFrameCorners()
	{
		float s = m_fPixels;
		float x = FRAME_RIGHT * s;
		float y = FRAME_UP * s;
		float middle = m_fHeight * 0.5;
		for (int right = -1; right <= 1; right += 2)
		{
			for (int down = -1; down <= 1; down += 2)
			{
				float corner = 0.5 * s + right * x;
				float level = middle + down * y;
				AddMark({corner - right * 0.11 * s, level, corner, level, corner, level - down * 0.08 * s});
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The helicopter from above with its heading, and the part of the circle the camera sees
	protected void DrawCircle(notnull RIS_FlightData flight)
	{
		float s = m_fPixels;
		float x = 0.145 * s;
		float y = m_fHeight - 0.15 * s;
		float radius = 0.08 * s;
		float half = Math.Max(m_fView * 0.5, 4) * Math.DEG2RAD;
		float middle = m_Camera.m_fAzimuth * Math.DEG2RAD;
		AddArea({x, y, x + Math.Sin(middle - half) * radius, y - Math.Cos(middle - half) * radius, x + Math.Sin(middle + half) * radius, y - Math.Cos(middle + half) * radius}, WHITE);
		float line = m_fLine;
		m_fLine = line * GetEdges();
		AddCompass(x, y, radius, BLACK);
		m_fLine = line;
		AddCompass(x, y, radius, GREEN);
		int heading = Math.Round(flight.m_fHeading);
		AddNumber((heading % 360).ToString(), x, y - radius - 0.013 * s, 0.026, 0.036 * s, GREEN);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddCompass(float x, float y, float radius, vector color)
	{
		AddArc(x, y, radius, 0, 360, color);
		AddRay(x, y, -RIS_NoseCamera.SIDE, 0, radius, color);
		AddRay(x, y, RIS_NoseCamera.SIDE, 0, radius, color);
	}

	//------------------------------------------------------------------------------------------------
	//! \return width of a green line with its dark edges, in widths of a line
	protected float GetEdges()
	{
		if (HasHeat())
			return HEAT_EDGES;

		return EDGES;
	}

	//------------------------------------------------------------------------------------------------
	//! The gate with its broken edges around what it follows, otherwise a cross
	protected void DrawGate(float now, bool isHidden)
	{
		float s = m_fPixels;
		float x = 0.5 * s;
		float y = m_fHeight * 0.5;
		if (!m_Camera.m_bTracks)
		{
			AddMark({x - 0.07 * s, y, x - 0.02 * s, y});
			AddMark({x + 0.02 * s, y, x + 0.07 * s, y});
			AddMark({x, y - 0.07 * s, x, y - 0.02 * s});
			AddMark({x, y + 0.02 * s, x, y + 0.07 * s});

			// This place is the target
			if (m_Camera.m_bOnPlace)
				AddMark({x - HELD * s, y - HELD * s, x + HELD * s, y - HELD * s, x + HELD * s, y + HELD * s, x - HELD * s, y + HELD * s}, true);

			return;
		}

		if (isHidden && Math.Mod(now, FLASH) > FLASH * 0.5)
			return;

		float right = GATE_RIGHT * s;
		float up = GATE_UP * s;
		float dash = right * 2 / 11;
		for (int side = -1; side <= 1; side += 2)
		{
			AddMark({x + side * right, y - up, x + side * right, y + up});
			AddMark({x + side * right, y, x + side * right * 0.45, y});
			for (int i = 0; i < 11; i += 2)
			{
				AddMark({x - right + i * dash, y + side * up, x - right + (i + 1) * dash, y + side * up});
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! White with dark edges, because the picture behind it can be light
	protected void AddMark(notnull array<float> corners, bool closed = false)
	{
		float line = m_fLine;
		m_fLine = line * EDGES;
		AddLine(corners, BLACK, closed);
		m_fLine = line;
		AddLine(corners, WHITE, closed);
	}

	//------------------------------------------------------------------------------------------------
	//! A line of the scales with dark edges
	protected void AddEdged(notnull array<float> corners)
	{
		float line = m_fLine;
		m_fLine = line * GetEdges();
		AddLine(corners, BLACK);
		m_fLine = line;
		AddLine(corners, GREEN);
	}

	//------------------------------------------------------------------------------------------------
	//! Letters with dark edges, because what lies behind them can be as green as they are
	protected void WriteEdged(string word, float x, float y, float size, vector color, int align)
	{
		if (word.IsEmpty())
			return;

		float line = m_fLine;
		m_fLine = line * GetEdges();
		Write(word, x, y, size, BLACK, align);
		m_fLine = line;
		Write(word, x, y, size, color, align);
	}

	//------------------------------------------------------------------------------------------------
	//! A number in a black box
	//! \param[in] x,y middle and foot of the number
	//! \param[in] half half the width of the box
	//! \param[in] frame colour of its edge
	protected void AddNumber(string number, float x, float y, float size, float half, vector frame)
	{
		float room = 0.4 * size * m_fPixels;
		float top = y - size * m_fPixels - room;
		AddBox(x - half, top, x + half, y + room, BLACK);
		AddLine({x - half, top, x + half, top, x + half, y + room, x - half, y + room}, frame, true);
		if (!number.IsEmpty())
			Write(number, x, y, size, GREEN, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \return for example 2.4 for 2.38
	protected static string GetTenths(float number)
	{
		int tenths = Math.Round(number * 10);
		return (tenths / 10).ToString() + "." + (tenths % 10).ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! \return for example 3.05 for 3050 metres
	protected static string GetHundredths(float metres)
	{
		int hundredths = Math.Round(metres * 0.1);
		int part = hundredths % 100;
		string rest = part.ToString();
		if (part < 10)
			rest = "0" + rest;

		string whole = (hundredths / 100).ToString();
		return whole + "." + rest;
	}
}
