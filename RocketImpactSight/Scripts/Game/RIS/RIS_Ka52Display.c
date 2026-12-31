//! The head-up display of the Ka-52, after the ILS-31 that its real pilot has. The symbols are those of its
//! sister, the Ka-50: heading, speed, height, climb, load, pitch and bank, and for aiming a circle that lies
//! where the shot hits, with the distance on an arc inside it. The letter С allows to fire, a big X forbids it.
class RIS_Ka52Display : RIS_GlassDisplay
{
	//! Key that leaves only what is needed for aiming, and the context it works in
	protected static const ResourceName PLATE_MATERIAL = "{6469A303B934B005}Assets/RIS_Plate.emat";
	protected static const string SWITCH_ACTION = "RIS_HudFilter";
	protected static const string SWITCH_CONTEXT = "RIS_HudContext";

	//! Usual place of the pilot's eye, in the coordinates of the glass
	protected static const vector PILOT_EYE = "-0.4121 2.1912 2.4643";

	//! The knob with the word for brightness is on the left of the one that WCS uses for the helmet
	protected static const string KNOB_BONE = "HUDBrightness";
	protected static const vector KNOB = "-0.065 0 0";

	//! Middle of the instruments, straight ahead of the pilot: metres to the right of the middle of the glass,
	//! and up from its lower edge
	protected static const vector MIDDLE = "0.0177 0.215 0";

	//! Degrees for one unit of the drawing
	protected static const float SIZE = 1.5;

	//! Seconds between two pictures of the instruments
	protected static const float INTERVAL = 0.05;

	//! Metres to the impact below which the weapon is too close: rockets, and guns
	protected static const float MIN_ROCKETS = 300;
	protected static const float MIN_GUN = 200;

	//! Degrees below the middle at which the target can still be seen on the glass
	protected static const float LARGEST_DROP = 4;

	// Colour of the symbols by day and by night, and the brightness that is left at night
	protected static const vector DAY = "44 255 104";
	protected static const vector NIGHT = "255 150 40";
	protected static const float DUSK = 0.5;
	protected static const float NIGHT_PART = 0.35;

	// The drawing of the instruments, in its own units to the right of their middle and up from it
	protected static const float LETTER = 0.55;
	protected static const float SMALL_LETTER = 0.42;
	protected static const float CARET = 0.22;

	// Heading: a number in a box above a scale with a mark every 5 degrees, and the direction of the target
	protected static const float TAPE_HEIGHT = 4.2;
	protected static const float TAPE_HALF = 3.5;
	protected static const float TAPE_DEGREE = 0.07;
	protected static const float TAPE_NUMBERS = 3.38;
	protected static const float BOX_BOTTOM = 4.63;
	protected static const float BOX_TOP = 5.29;
	protected static const float BOX_HALF = 0.85;
	protected static const float TARGET_HEIGHT = 3.12;
	protected static const float TARGET_RING = 0.15;

	// Speed and height
	protected static const float NUMBER_HEIGHT = 2.2;
	protected static const float RADAR_RANGE = 300;
	protected static const float SLOW = 50;

	// Pitch: a scale at the left with a mark every 10 degrees. It moves past the outer marks of the bank.
	protected static const float PITCH_SIDE = -3.15;
	protected static const float PITCH_DEGREE = 0.055;
	protected static const float PITCH_ROOM = 1.8;
	protected static const float PITCH_HOOK = 0.12;

	// Bank: marks that stand still, and the wings of the small aircraft with their depth
	protected static const float BANK_INNER = 2.25;
	protected static const float BANK_OUTER = 2.88;
	protected static const float BANK_SHORT = 2.58;
	protected static const string WING = "0.4|0.83|1|1.17|2";
	protected static ref array<float> s_aWing;
	protected static const string WING_DEPTH = "0|0|0.2|0|0";
	protected static ref array<float> s_aWingDepth;

	// Climb: a number in a box, and a triangle above or below it
	protected static const float CLIMB_LEFT = 3.05;
	protected static const float CLIMB_RIGHT = 4.85;
	protected static const float CLIMB_BOTTOM = -0.1;
	protected static const float CLIMB_TOP = 0.56;

	// Automatic hover
	protected static const float DRIFT_KMH = 0.04;
	protected static const float HOVER_RING = 0.4;
	protected static const float HOVER_METRE = 0.15;
	protected static const float HOVER_ROOM = 2;

	// Distance, target, weapon and fire
	protected static const float WORD_HEIGHT = 2.1;
	protected static const float WORD_LETTER = 0.5;
	protected static const float KNOB_HEIGHT = 1.45;
	protected static const float PERMIT_HEIGHT = -3.2;
	protected static const float RANGE_HEIGHT = -3.95;
	protected static const float TRACK_SIDE = -2.95;
	protected static const float TRACK_HEIGHT = 1.5;
	protected static const float WEAPON_SIDE = 1.5;
	protected static const float MODE_HEIGHT = -3.3;
	protected static const float WORD_ASIDE = -0.95;
	protected static const float FORBIDDEN = 1.55;
	protected static const float DIRECTOR_ROOM = 2.1;

	// What lies on the outside world, in degrees as the pilot sees it
	protected static const float AIM_RADIUS = 0.9;
	protected static const float TARGET_RADIUS = 0.45;
	protected static const float LEAD_SIZE = 0.5;
	protected static const float SMALLEST_LEAD = 0.4;

	//! Parts of the prefab names of what the pilot can fire, and their names in the letters of RIS_Strokes
	protected static const string WEAPONS = "UPK23|Rocket_S8|9K39|9M127|9M120|2A42";
	protected static ref array<string> s_aWeapons;
	protected static const string WEAPON_NAMES = "ynK-23|C-8|iglA|9K127|9M120|2A42";
	protected static ref array<string> s_aWeaponNames;

	//! The words for how many rockets one pull of the trigger fires, and the same in the letters of RIS_Strokes
	protected static const string MODES = "КОР|СР|ДЛ";
	protected static ref array<string> s_aModes;
	protected static const string MODE_NAMES = "KOP|CP|dl";
	protected static ref array<string> s_aModeNames;

	// The two plates of the glass, one behind the other: how far their tops end below that of the frame, their
	// widths as a part of it, how much light they and their edges take away, from 0 to 255, and metres
	protected static const float FRONT_DROP = 0.028;
	protected static const float BACK_DROP = 0.045;
	protected static const float BACK_WIDTH = 0.93;
	protected static const int PLATE_SHADE = 10;
	protected static const int BOTH_SHADE = 18;
	protected static const int EDGE_SHADE = 225;
	protected static const float EDGE_WIDTH = 0.0016;

	// In the view for aiming the eye is nearer to the glass. The glass gets larger, but what is drawn on it seems to
	// be far away and does not. So there the drawing is larger and moves apart: its middle, what stands around
	// that, and the line at the bottom, which has to stay above the casing.
	protected static const float AIM_NEAR = 0.04;
	protected static const float AIM_FULL = 0.13;
	protected static const float AIM_MIDDLE = 1.3;
	protected static const float AIM_AROUND = 1.5;
	protected static const float AIM_BOTTOM = 1.35;
	protected static const float AIM_BOTTOM_UP = 0.8;
	protected static const float AIM_WEAPON = 1.25;
	protected static const float AIM_WEAPON_ASIDE = 0.5;
	protected static const float AIM_WEAPON_UP = 0.4;
	protected static const float AIM_MARKS = 1.3;

	//! Change of the way to the view for aiming that is worth a new drawing
	protected static const float AIM_STEP = 0.02;

	// What the pilot has chosen to see
	protected static const int VIEW_ALL = 0;
	protected static const int VIEW_AIMING = 1;
	protected static const int VIEW_NET = 2;

	// The cross of the fixed net, in thousandths from its middle
	protected static const float NET_GAP = 15;
	protected static const float NET_REACH = 95;

	//! Part of the height of the screen from which on the glass counts as large
	protected static const float LARGE_GLASS = 0.4;

	//! The picture lies nearly 3 m from the eye instead of 24 cm
	protected static const float PICTURE_FAR = 12;

	//! The pilot's choice from the seat and in the view for aiming, it stays the same in the next helicopter
	protected static int s_iSeatView;
	protected static int s_iAimView;

	//! The one of them that counts now
	protected int m_iView;

	//! From 0 in the seat to 1 in the view for aiming, now and in the last drawing
	protected float m_fAim;
	protected float m_fDrawnAim;

	protected ref RIS_FlightData m_Flight = new RIS_FlightData();
	protected ref RIS_Ka52Helmet m_Helmet;

	//! The glass itself. It has its own pane, because that of the picture moves with the pilot's head.
	protected ref RIS_Pane m_Glass;
	protected CanvasWidget m_wGlass;
	protected ref array<ref CanvasWidgetCommand> m_aGlass;

	//! The instruments as they were drawn last, for what size of the picture and what place of the eye, and
	//! when their numbers and lines are made again
	protected ref array<ref TriMeshDrawCommand> m_aInstruments = {};
	protected float m_fDrawnPicture;
	protected vector m_vDrawnEye;
	protected float m_fNextDrawing;

	//! Both ends of every line of the instruments, and the areas they are drawn as
	protected ref array<float> m_aEnds = {};
	protected ref array<float> m_aEdges = {};
	protected ref array<int> m_aTriangles = {};

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetWeapons()
	{
		if (!s_aWeapons)
			s_aWeapons = RIS_Table.Split(WEAPONS);

		return s_aWeapons;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetWeaponNames()
	{
		if (!s_aWeaponNames)
			s_aWeaponNames = RIS_Table.Split(WEAPON_NAMES);

		return s_aWeaponNames;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetWing()
	{
		if (!s_aWing)
			s_aWing = RIS_Table.SplitFloats(WING);

		return s_aWing;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetWingDepth()
	{
		if (!s_aWingDepth)
			s_aWingDepth = RIS_Table.SplitFloats(WING_DEPTH);

		return s_aWingDepth;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetModes()
	{
		if (!s_aModes)
			s_aModes = RIS_Table.Split(MODES);

		return s_aModes;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetModeNames()
	{
		if (!s_aModeNames)
			s_aModeNames = RIS_Table.Split(MODE_NAMES);

		return s_aModeNames;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_Ka52Display(notnull IEntity vehicle)
	{
		RIS_GlassShape shape = new RIS_GlassShape();
		shape.m_sPrefab = "VehPart_KA52_HUD";
		shape.m_vBottom = "-0.4298 2.0321 3.0666";
		shape.m_vUp = Vector(0, 0.6021, -0.7985).Normalized();
		shape.m_fHalfWidth = 0.0956;
		shape.m_fSides = 0.3272;
		shape.m_fHeight = 0.3556;
		shape.m_fTopCurve = 2;
		m_sMaterial = HUD_MATERIAL;
		m_fFar = PICTURE_FAR;
		Attach(shape);
		m_Helmet = new RIS_Ka52Helmet(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool CreatePane()
	{
		if (m_wCanvas)
			return true;

		if (!super.CreatePane())
			return false;

		m_Knob = RIS_BrightnessKnob.Create(m_Vehicle, KNOB_BONE, KNOB);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Show(vector eye, notnull RIS_SightState state)
	{
		m_Flight.Update(m_Vehicle, state.m_bHovers, state.m_fTime);
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(SWITCH_CONTEXT);
		if (input.GetActionTriggered(SWITCH_ACTION))
		{
			m_iView++;
			if (m_iView > VIEW_NET)
				m_iView = VIEW_ALL;

			if (m_fAim > 0.5)
				s_iAimView = m_iView;
			else
				s_iSeatView = m_iView;

			m_fNextDrawing = 0;
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		}

		if (!Begin())
			return;

		DrawGlass();
		m_fAim = Math.Clamp((m_vEye[2] - PILOT_EYE[2] - AIM_NEAR) / (AIM_FULL - AIM_NEAR), 0, 1);
		m_iView = s_iSeatView;
		if (m_fAim > 0.5)
			m_iView = s_iAimView;

		vector lamp = DAY;
		if (RIS_Daylight.Get(m_Vehicle.GetWorld()) < DUSK)
			lamp = NIGHT;

		m_iColor = MixColor(lamp[0], lamp[1], lamp[2], state.m_fLight);
		bool isNew = state.m_fTime >= m_fNextDrawing || m_fNextDrawing > state.m_fTime + INTERVAL;
		isNew = isNew || Math.AbsFloat(m_fAim - m_fDrawnAim) > AIM_STEP;
		if (isNew)
			DrawInstruments(state);

		if (isNew || m_fDrawnPicture != m_fPicture || m_vDrawnEye != m_vEye)
			PlaceInstruments();

		foreach (TriMeshDrawCommand instruments : m_aInstruments)
		{
			instruments.m_iColor = m_iColor;
			m_aCommands.Insert(instruments);
		}

		if (m_iView == VIEW_NET)
			AddNet(eye, state);
		else if (state.m_Weapon)
			AddAim(eye, state);
		else if (state.m_bCrewTarget)
			AddTarget(eye, state.m_vCrewTarget);

		// What lies beyond the glass the helmet display can show, when it is on
		m_Helmet.Update(IsGlassLarge());
		if (state.m_Seeker)
			AddSeeker(eye, state.m_Seeker, true, !m_Helmet.IsOn());

		Finish();
	}

	//------------------------------------------------------------------------------------------------
	//! The helicopter's own glass goes out together with its display, so here is a new one, after the real one:
	//! two clear plates with dark edges
	protected void DrawGlass()
	{
		if (!m_Glass)
		{
			vector middle = m_vBottom + m_Shape.m_vUp * (m_fSize * 0.5 - BORDER) + m_vForward * GAP;
			m_Glass = new RIS_Pane(m_Part, middle, m_Shape.m_vUp, m_fSize, PLATE_MATERIAL);
			if (m_Glass.GetPicture())
				m_wGlass = CreateCanvas(m_Glass);
		}

		if (!m_wGlass || !m_Glass.FitPicture(m_fDepth))
			return;

		m_aGlass = {};
		AddPlate(FRONT_DROP, 1, PLATE_SHADE);
		AddPlate(BACK_DROP, BACK_WIDTH, BOTH_SHADE);
		m_wGlass.SetDrawCommands(m_aGlass);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] drop metres its top ends below that of the frame
	//! \param[in] width part of the width of the frame
	//! \param[in] shade light it takes away, from 0 to 255
	protected void AddPlate(float drop, float width, int shade)
	{
		float pixels = m_Glass.GetPictureSize();
		float scale = pixels / m_fSize;
		array<float> corners = {};
		foreach (vector corner : m_aOutline)
		{
			corners.Insert(pixels * 0.5 + corner[0] * width * scale);
			if (corner[1] > 0)
				corners.Insert(pixels - (corner[1] - drop + BORDER) * scale);
			else
				corners.Insert(pixels - BORDER * scale);
		}

		PolygonDrawCommand area = new PolygonDrawCommand();
		area.m_iColor = MixColor(shade, shade, shade, 1);
		area.m_Vertices = corners;
		m_aGlass.Insert(area);

		LineDrawCommand edge = new LineDrawCommand();
		edge.m_iColor = MixColor(EDGE_SHADE, EDGE_SHADE, EDGE_SHADE, 1);
		edge.m_fWidth = EDGE_WIDTH * scale;
		edge.m_bShouldEnclose = true;
		edge.m_Vertices = corners;
		m_aGlass.Insert(edge);
	}

	//------------------------------------------------------------------------------------------------
	//! The standby reticle of the real one. It is fixed to where the weapon points and needs no computer.
	protected void AddNet(vector eye, notnull RIS_SightState state)
	{
		vector axis = m_Vehicle.GetWorldTransformAxis(2);
		if (state.m_Weapon)
		{
			axis = state.m_vDirection;
			if (state.m_Weapon.m_Params.IsShell())
				axis = state.m_vZero - eye;
		}

		if (Place(ToGlass(axis)))
			AddNetMesh(NET_GAP, NET_REACH, NET_REACH, NET_REACH, false);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the glass is in the view and fills much of it: near to it, or with zoom
	protected bool IsGlassLarge()
	{
		vector camera[4];
		m_Vehicle.GetWorld().GetCurrentCamera(camera);
		vector top = (m_vBottom + m_Shape.m_vUp * m_Shape.m_fHeight - m_vEye).Normalized();
		vector bottom = (m_vBottom - m_vEye).Normalized();
		float height = Math.Acos(Math.Clamp(vector.Dot(top, bottom), -1, 1)) * Math.RAD2DEG * RIS_Pane.GetPixelsPerDegree();
		float screen = GetGame().GetWorkspace().GetHeight();
		if (height < screen * LARGE_GLASS)
			return false;

		// Its middle has to be in the view
		vector middle = m_Vehicle.VectorToParent((top + bottom).Normalized().Multiply3(m_mPart));
		float away = Math.Acos(Math.Clamp(vector.Dot(middle, camera[2]), -1, 1)) * Math.RAD2DEG * RIS_Pane.GetPixelsPerDegree();
		return away < Math.Max(height, screen) * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	override void Hide()
	{
		super.Hide();
		m_Helmet.Release();
	}

	//------------------------------------------------------------------------------------------------
	override float GetLight()
	{
		return GetCockpitLight(m_Vehicle.GetWorld());
	}

	//------------------------------------------------------------------------------------------------
	//! \return brightness that suits the daylight in this cockpit, from 0 to 1
	static float GetCockpitLight(notnull BaseWorld world)
	{
		return Math.Lerp(NIGHT_PART, 1, RIS_Daylight.Get(world));
	}

	//------------------------------------------------------------------------------------------------
	override float GetMinRange(bool isGun)
	{
		if (isGun)
			return MIN_GUN;

		return MIN_ROCKETS;
	}

	//------------------------------------------------------------------------------------------------
	//! The gunner beside the pilot goes on seeing the helicopter's own display
	override void Release()
	{
		super.Release();
		if (m_Part)
			m_Part.SetFlags(EntityFlags.VISIBLE, false);
	}

	//------------------------------------------------------------------------------------------------
	//! The helicopter's own display goes out, and stays out until the pilot leaves the seat
	override protected void SetVisible(bool visible)
	{
		super.SetVisible(visible);
		if (m_Glass)
			m_Glass.SetVisible(visible);

		if (visible)
			m_Part.ClearFlags(EntityFlags.VISIBLE, false);
	}

	//------------------------------------------------------------------------------------------------
	//! What lies on the outside world: the circle where the shot hits, and the target
	protected void AddAim(vector eye, notnull RIS_SightState state)
	{
		RIS_FireCue cue = state.m_Cue;
		RIS_Steering steering = state.m_Steering;
		float size = Math.Lerp(1, AIM_MARKS, m_fAim);
		if (cue)
			AddTarget(eye, cue.m_vTarget);

		// The circle has to go to another place than the target when that moves, or something is in the way
		if (cue && steering.m_bFound)
		{
			vector target = (cue.m_vTarget - eye).Normalized();
			vector lead = (steering.m_vAim - eye).Normalized();
			bool isApart = vector.Distance(target, lead) * Math.RAD2DEG > SMALLEST_LEAD;
			if ((isApart || steering.m_bBlocked) && Place(ToGlass(lead)))
				AddAimMark(steering, LEAD_SIZE * size);
		}

		RIS_FlightResult result = state.m_Result;
		if (!result || !Place(ToGlass(result.m_vImpact - eye)))
			return;

		AddCircle(AIM_RADIUS * size, 1);
		AddLines({-0.02, 0, 0.02, 0}, false, 1.8);
	}

	//------------------------------------------------------------------------------------------------
	//! A circle with a cross
	protected void AddTarget(vector eye, vector target)
	{
		if (!Place(ToGlass(target - eye)))
			return;

		float radius = TARGET_RADIUS * Math.Lerp(1, AIM_MARKS, m_fAim);
		AddCircle(radius, 1);
		AddLines({-radius, 0, radius, 0}, false, 1);
		AddLines({0, -radius, 0, radius}, false, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawInstruments(notnull RIS_SightState state)
	{
		m_fNextDrawing = state.m_fTime + INTERVAL;
		m_fDrawnAim = m_fAim;
		m_aEnds.Clear();

		// Around the middle
		if (m_iView != VIEW_NET)
		{
			DrawHeading();
			DrawNumbers();
			if (state.m_Cue)
				DrawTarget(state.m_Cue.m_vTarget);
			else if (state.m_bCrewTarget)
				DrawTarget(state.m_vCrewTarget);
		}

		if (m_iView == VIEW_ALL)
		{
			DrawClimb();
			DrawPitch();
		}

		int drawn = Spread(0, AIM_AROUND, 0, 0);

		// The middle
		if (m_iView == VIEW_ALL)
		{
			DrawBank();
			DrawMotion(state.m_bHovers);
		}

		// Where the target comes from: the camera in the nose, the radar, the map, or the turret of the gunner
		if (state.m_bCrewTarget)
			Write(state.m_sSource, TRACK_SIDE, TRACK_HEIGHT, SMALL_LETTER, -1);
		else if (state.m_Weapon && state.m_bTracked)
			Write("TA", TRACK_SIDE, TRACK_HEIGHT, SMALL_LETTER, -1);

		if (state.m_Weapon)
			DrawCues(state);

		// The word beside the knob below the glass
		if (state.IsKnobNews())
			Write("zPK " + state.m_iKnob.ToString(), 0, KNOB_HEIGHT, WORD_LETTER, 0);

		drawn = Spread(drawn, AIM_MIDDLE, 0, 0);

		// The bottom
		if (m_iView != VIEW_NET)
			DrawWeapon(state);

		drawn = Spread(drawn, AIM_WEAPON, AIM_WEAPON_ASIDE, AIM_WEAPON_UP);
		if (state.m_Weapon)
			DrawShot(state);

		if (state.m_Seeker)
			DrawMissiles(state.m_Seeker);

		Spread(drawn, AIM_BOTTOM, 0, AIM_BOTTOM_UP);

		m_aEdges.Clear();
		m_aTriangles = {};
		Widen(m_aEnds, 1 / SIZE, m_aEdges, m_aTriangles);
	}

	//------------------------------------------------------------------------------------------------
	//! Makes what was drawn last larger on the way to the view for aiming
	//! \param[in] first number of the first end that belongs to it
	//! \param[in] scale how much larger it is there
	//! \param[in] aside,up how much farther to the right and how much higher
	//! \return number of the next end
	protected int Spread(int first, float scale, float aside, float up)
	{
		int count = m_aEnds.Count();
		if (m_fAim == 0)
			return count;

		scale = Math.Lerp(1, scale, m_fAim);
		aside *= m_fAim;
		up *= m_fAim;
		for (int i = first; i < count; i += 2)
		{
			m_aEnds[i] = m_aEnds[i] * scale + aside;
			m_aEnds[i + 1] = m_aEnds[i + 1] * scale + up;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! They seem to be far away like everything on the glass, so they are drawn again when the head moves
	protected void PlaceInstruments()
	{
		m_fDrawnPicture = m_fPicture;
		m_vDrawnEye = m_vEye;
		m_aInstruments.Clear();
		if (PlaceOnGlass(PILOT_EYE, MIDDLE, SIZE))
			CutMesh(ToPicture(m_aEdges), m_aTriangles, m_aInstruments);
	}

	//------------------------------------------------------------------------------------------------
	//! The words of the real one: switch the power of the missile on, ready, and ПР when it may be fired
	protected void DrawMissiles(notnull RIS_Seeker seeker)
	{
		// In the view for aiming the marks of the bank reach farther down. The longest word needs room beside the
		// name of the weapon.
		float height = Math.Lerp(PERMIT_HEIGHT, RANGE_HEIGHT, m_fAim);
		if (!seeker.m_bRuns)
			Write("HAKOli Hin", WORD_ASIDE, height, SMALL_LETTER, 0);
		else if (!seeker.m_bLocked)
			Write("gOTOB", 0, height, SMALL_LETTER, 0);
		else
			Write("nP", 0, PERMIT_HEIGHT, LETTER, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawHeading()
	{
		int heading = Math.Round(m_Flight.m_fHeading);
		if (heading == 360)
			heading = 0;

		Write(GetDigits(heading, 3), 0, (BOX_BOTTOM + BOX_TOP - WORD_LETTER) * 0.5, WORD_LETTER, 0);
		Connect({-BOX_HALF, BOX_BOTTOM, -BOX_HALF, BOX_TOP, BOX_HALF, BOX_TOP, BOX_HALF, BOX_BOTTOM}, true, m_aEnds);
		DrawCaret(0, TAPE_HEIGHT + 0.08, 0, -1);

		Draw(-TAPE_HALF, TAPE_HEIGHT, TAPE_HALF, TAPE_HEIGHT);
		float reach = TAPE_HALF / TAPE_DEGREE;
		int first = Math.Ceil((m_Flight.m_fHeading - reach) / 5);
		int last = Math.Floor((m_Flight.m_fHeading + reach) / 5);
		for (int mark = first; mark <= last; mark++)
		{
			float x = (mark * 5 - m_Flight.m_fHeading) * TAPE_DEGREE;
			int tens = mark / 2;
			float size = 0.3;
			if (tens * 2 != mark)
				size = 0.15;

			Draw(x, TAPE_HEIGHT, x, TAPE_HEIGHT - size);
			if (mark / 6 * 6 == mark && Math.AbsFloat(x) < TAPE_HALF - 0.2)
				Write(GetDigits((tens + 36) - (tens + 36) / 36 * 36, 2), x, TAPE_NUMBERS, SMALL_LETTER, 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A small ring below the scale of the heading tells the direction of the target
	protected void DrawTarget(vector target)
	{
		vector way = m_Vehicle.VectorToLocal(target - m_Vehicle.GetOrigin());
		float turn = Math.Atan2(way[0], way[2]) * Math.RAD2DEG;
		float place = Math.Clamp(turn * TAPE_DEGREE, -TAPE_HALF, TAPE_HALF);
		DrawRing(place, TARGET_HEIGHT, TARGET_RING, 45);
		Draw(place - 0.02, TARGET_HEIGHT, place + 0.02, TARGET_HEIGHT);
	}

	//------------------------------------------------------------------------------------------------
	//! Speed over the ground, and height. Low above the ground that comes from the radar, which the small р tells.
	protected void DrawNumbers()
	{
		int speed = Math.Round(m_Flight.m_fGroundSpeed);
		Write(speed.ToString(), -TAPE_HALF, NUMBER_HEIGHT, LETTER, -1);
		string height;
		if (m_Flight.m_fHeight <= RADAR_RANGE)
			height = Math.Round(m_Flight.m_fHeight).ToString() + "p";
		else
			height = Math.Round(m_Flight.m_fAltitude).ToString();

		Write(height, TAPE_HALF, NUMBER_HEIGHT, LETTER, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! What the pilot has selected, and how much of it is left
	protected void DrawWeapon(notnull RIS_SightState state)
	{
		Write(GetWeaponName(state), WEAPON_SIDE, RANGE_HEIGHT, SMALL_LETTER, -1);
		Write(GetModeName(state), WEAPON_SIDE, MODE_HEIGHT, SMALL_LETTER, -1);
	}

	//------------------------------------------------------------------------------------------------
	//! \return name and number of what is selected, in the letters of RIS_Strokes, empty when it is nothing known
	static string GetWeaponName(notnull RIS_SightState state)
	{
		string prefab = state.m_sProjectile;
		int rounds = state.m_iRounds;
		if (state.m_Weapon && state.m_Weapon.m_Params.IsShell())
		{
			prefab = state.m_Weapon.m_sPrefab;
			rounds = state.m_Weapon.m_iRounds;
		}

		foreach (int i, string part : GetWeapons())
		{
			if (prefab.Contains(part))
				return GetWeaponNames()[i] + " " + rounds.ToString();
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! \return short, medium or long as on the switch in the cockpit, and how many rockets that are
	static string GetModeName(notnull RIS_SightState state)
	{
		string mode = state.GetFireModeName();
		if (mode.IsEmpty())
			return string.Empty;

		return GetModeNames()[GetModes().Find(mode)] + " " + state.m_iShots.ToString();
	}	//------------------------------------------------------------------------------------------------
	protected void DrawClimb()
	{
		int tenths = Math.Round(Math.AbsFloat(m_Flight.m_fClimb) * 10);
		string number = GetTenths(tenths);
		if (m_Flight.m_fClimb < 0 && tenths > 0)
			number = "-" + number;

		Write(number, CLIMB_RIGHT - 0.12, (CLIMB_BOTTOM + CLIMB_TOP - SMALL_LETTER) * 0.5, SMALL_LETTER, 1);
		Connect({CLIMB_LEFT, CLIMB_BOTTOM, CLIMB_LEFT, CLIMB_TOP, CLIMB_RIGHT, CLIMB_TOP, CLIMB_RIGHT, CLIMB_BOTTOM}, true, m_aEnds);
		if (tenths == 0)
			return;

		float foot = CLIMB_TOP + 0.1;
		float tip = foot + 0.25;
		if (m_Flight.m_fClimb < 0)
		{
			foot = CLIMB_BOTTOM - 0.1;
			tip = foot - 0.25;
		}

		float middle = (CLIMB_LEFT + CLIMB_RIGHT) * 0.5;
		Connect({middle - 0.4, foot, middle, tip, middle + 0.4, foot}, true, m_aEnds);
	}

	//------------------------------------------------------------------------------------------------
	//! Every second mark has a number and is longer. Above the horizon they are dashed, and the hook at the end
	//! of a mark points to the horizon.
	protected void DrawPitch()
	{
		float reach = PITCH_ROOM / PITCH_DEGREE;
		int first = Math.Ceil((m_Flight.m_fPitch - reach) / 10);
		int last = Math.Floor((m_Flight.m_fPitch + reach) / 10);
		for (int mark = first; mark <= last; mark++)
		{
			float y = (mark * 10 - m_Flight.m_fPitch) * PITCH_DEGREE;
			int dashes = 2;
			if (mark / 2 * 2 == mark)
			{
				dashes = 3;
				Write((mark * 10).ToString(), PITCH_SIDE - 0.9, y - SMALL_LETTER * 0.5, SMALL_LETTER, 1);
			}

			float x = PITCH_SIDE - dashes * 0.27 + 0.09;
			if (mark > 0)
			{
				for (int dash = 0; dash < dashes; dash++)
				{
					Draw(x + dash * 0.27, y, x + dash * 0.27 + 0.15, y);
				}

				Draw(x, y, x, y - PITCH_HOOK);
				continue;
			}

			Draw(x, y, PITCH_SIDE, y);
			if (mark < 0)
				Draw(x, y, x, y + PITCH_HOOK);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The marks stand still, and the small aircraft between them banks
	protected void DrawBank()
	{
		for (int turn = 0; turn <= 60; turn += 15)
		{
			float along = Math.Cos(turn * Math.DEG2RAD);
			float down = -Math.Sin(turn * Math.DEG2RAD);
			float outer = BANK_OUTER;
			if (turn / 30 * 30 != turn)
				outer = BANK_SHORT;

			Draw(along * BANK_INNER, down * BANK_INNER, along * outer, down * outer);
			Draw(-along * BANK_INNER, down * BANK_INNER, -along * outer, down * outer);
		}

		float right = Math.Cos(m_Flight.m_fBank * Math.DEG2RAD);
		float up = -Math.Sin(m_Flight.m_fBank * Math.DEG2RAD);
		for (int side = -1; side <= 1; side += 2)
		{
			array<float> wing = {};
			foreach (int i, float place : GetWing())
			{
				wing.Insert(place * side * right + GetWingDepth()[i] * up);
				wing.Insert(place * side * up - GetWingDepth()[i] * right);
			}

			Connect(wing, false, m_aEnds);
		}

		Draw(-0.03, 0, 0.03, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Slowly over the ground a line tells where to, and in the automatic hover a square where it began
	protected void DrawMotion(bool hovers)
	{
		float speed = Math.AbsFloat(m_Flight.m_fGroundSpeed);
		if (speed > 1 && speed < SLOW)
			Draw(0, 0, m_Flight.m_fRight * DRIFT_KMH, m_Flight.m_fAhead * DRIFT_KMH);

		if (!hovers)
			return;

		DrawRing(0, 0, HOVER_RING, 30);
		float x = Math.Clamp(m_Flight.m_fHoverRight * HOVER_METRE, -HOVER_ROOM, HOVER_ROOM);
		float y = Math.Clamp(m_Flight.m_fHoverAhead * HOVER_METRE, -HOVER_ROOM, HOVER_ROOM);
		Connect({x - 0.14, y - 0.14, x - 0.14, y + 0.14, x + 0.14, y + 0.14, x + 0.14, y - 0.14}, true, m_aEnds);
	}

	//------------------------------------------------------------------------------------------------
	//! Distance to where the shot hits, and that it may be fired
	protected void DrawShot(notnull RIS_SightState state)
	{
		RIS_FlightResult result = state.m_Result;
		if (result && result.m_bHit && m_iView != VIEW_NET)
		{
			int tenths = Math.Round(vector.DistanceXZ(m_Vehicle.GetOrigin(), result.m_vImpact) * 0.01);
			Write(GetTenths(tenths), 0, RANGE_HEIGHT, LETTER, 0);
		}

		if (state.m_Cue && state.m_Cue.m_bFire && !IsForbidden(state))
			Write("nP", 0, PERMIT_HEIGHT, LETTER, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when it is too close, or the weapon waits for the target
	protected bool IsForbidden(notnull RIS_SightState state)
	{
		return state.m_bTooClose || state.m_bWaiting;
	}

	//------------------------------------------------------------------------------------------------
	//! Target and trigger
	protected void DrawCues(notnull RIS_SightState state)
	{
		RIS_FireCue cue = state.m_Cue;
		if (IsForbidden(state))
		{
			Draw(-FORBIDDEN, -FORBIDDEN, FORBIDDEN, FORBIDDEN);
			Draw(-FORBIDDEN, FORBIDDEN, FORBIDDEN, -FORBIDDEN);
		}

		// The words on the switch in the cockpit: automatic when the weapon waits for the target
		if (state.IsOverridden())
		{
			if (state.IsOverrideLit())
				Write("PyqH", 0, WORD_HEIGHT, WORD_LETTER, 0);
		}
		else if (state.IsLockNews())
		{
			string word = "PyqH";
			if (state.m_bLocked)
				word = "ABT";

			Write(word, 0, WORD_HEIGHT, WORD_LETTER, 0);
		}

		if (cue && m_iView != VIEW_NET)
			DrawDirector(state);
	}

	//------------------------------------------------------------------------------------------------
	//! While the target is not on the glass, two double lines show where the nose has to go: the small
	//! aircraft has to come between them. In a high arc that is far above the target.
	protected void DrawDirector(notnull RIS_SightState state)
	{
		if (!state.m_Steering.m_bFound)
			return;

		vector way = m_Vehicle.VectorToLocal((state.m_Cue.m_vTarget - m_Vehicle.GetOrigin()).Normalized());
		vector weapon = m_Vehicle.VectorToLocal(state.m_Steering.m_vDirection);
		float drop = (Math.Asin(weapon[1]) - Math.Asin(way[1])) * Math.RAD2DEG;
		bool isSeen = drop < LARGEST_DROP && Math.AbsFloat(way[0]) < 0.1 && way[2] > 0 && way[1] < 0.07 && way[1] > -0.07;
		if (isSeen)
			return;

		float x = Math.Clamp(state.m_Cue.m_fTurn, -DIRECTOR_ROOM, DIRECTOR_ROOM);
		float y = Math.Clamp(state.m_Cue.m_fRaise, -DIRECTOR_ROOM, DIRECTOR_ROOM);
		for (int side = -1; side <= 1; side += 2)
		{
			Draw(x + side * 0.55, y + 0.1, x + side * 1.05, y + 0.1);
			Draw(x + side * 0.55, y - 0.1, x + side * 1.05, y - 0.1);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(float fromX, float fromY, float toX, float toY)
	{
		m_aEnds.Insert(fromX);
		m_aEnds.Insert(fromY);
		m_aEnds.Insert(toX);
		m_aEnds.Insert(toY);
	}

	//------------------------------------------------------------------------------------------------
	//! Small triangle
	//! \param[in] x,y its tip
	//! \param[in] aside,up where it points
	protected void DrawCaret(float x, float y, float aside, float up)
	{
		float footX = x - aside * CARET * 1.3;
		float footY = y - up * CARET * 1.3;
		float halfX = up * CARET * 0.6;
		float halfY = aside * CARET * 0.6;
		Connect({x, y, footX + halfX, footY + halfY, footX - halfX, footY - halfY}, true, m_aEnds);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] align -1 when x is the left end of the word, 0 its middle, 1 its right end
	protected void Write(string word, float x, float y, float height, int align)
	{
		if (align >= 0)
			x -= RIS_Strokes.GetWidth(word, height) * (align + 1) * 0.5;

		RIS_Strokes.Write(word, x, y, height, m_aEnds);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawRing(float x, float y, float radius, int step)
	{
		array<float> ring = {};
		for (int angle = 0; angle < 360; angle += step)
		{
			ring.Insert(x + Math.Sin(angle * Math.DEG2RAD) * radius);
			ring.Insert(y + Math.Cos(angle * Math.DEG2RAD) * radius);
		}

		Connect(ring, true, m_aEnds);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the number with one digit after its dot
	protected string GetTenths(int tenths)
	{
		string whole = (tenths / 10).ToString();
		return whole + "." + (tenths - tenths / 10 * 10).ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! \return the number with zeros in front
	protected string GetDigits(int number, int digits)
	{
		string text = number.ToString();
		while (text.Length() < digits)
		{
			text = "0" + text;
		}

		return text;
	}
}
