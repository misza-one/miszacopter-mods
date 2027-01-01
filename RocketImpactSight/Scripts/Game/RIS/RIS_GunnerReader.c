//! Fills RIS_IhadssData for the gunner of the AH-64D, whose screens show most of it already. What is left is what lies outside: where
//! the sight (TADS) looks, the point the crew flies to, and the side to which the pilot looks.
class RIS_GunnerReader : RIS_IhadssReader
{
	//! Metres the sight can see, and seconds between two measurements how far away the place is that it looks at. Only near places
	//! need that, because the sight is in the nose and not where the gunner sits.
	protected static const float REACH = 5000;
	protected static const float MEASURE_STEP = 0.2;

	//! Seconds after which the last frame is too long ago to tell anything
	protected static const float LONGEST_FRAME = 0.2;

	//! Milliseconds between two looks at what seldom changes
	protected static const int SEAT_STEP = 500;

	//! The bone that turns with a head. Its owner looks to where its third axis comes from.
	protected static const string HEAD = "Head";

	//! A corner of a screen beside or behind the eye counts as this many metres ahead of it, far outside of the picture
	protected static const float LEAST_AHEAD = 0.01;

	protected RIS_Screens m_Screens;
	protected ref RIS_Obstacles m_Obstacles;
	protected ref array<vector> m_aCorners = {};

	protected float m_fRange = REACH;
	protected float m_fMeasured = -1;

	//! How the helicopter stood in the last frame, and when that was
	protected vector m_mBefore[4];
	protected float m_fBefore = -1;

	protected bool m_bBlank;
	protected bool m_bPilotReady;

	//------------------------------------------------------------------------------------------------
	void RIS_GunnerReader(notnull IEntity vehicle)
	{
		m_Obstacles = new RIS_Obstacles(vehicle.GetWorld(), vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called once before everything else
	//! \param[in] sight null when WCS cannot turn that turret
	//! \param[in] screens those of this helicopter, null when it has none
	void Setup(RIS_GunnerCamera sight, RIS_Screens screens)
	{
		m_Camera = sight;
		m_Screens = screens;
		m_Data.m_bLineOfSight = true;

		// There are no words and no lower window
		m_Data.m_bLess = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called at the end of every frame, before ReadOutside
	void ReadSeat()
	{
		int tick = System.GetTickCount();
		if (tick >= m_iNextLook)
		{
			m_iNextLook = tick + SEAT_STEP;
			LookAround();
		}

		vector nose = m_Vehicle.GetWorldTransformAxis(2);
		m_Data.m_fHeading = Math.Repeat(Math.Atan2(nose[0], nose[2]) * Math.RAD2DEG, 360);
		ReadPilot();

		vector from;
		m_Data.m_sPoint = string.Empty;
		if (m_Crew && m_Crew.RIS_GetPoint(m_vPoint, from) > 0)
			m_Data.m_sPoint = "W";
	}

	//------------------------------------------------------------------------------------------------
	//! Everything that lies on the world, and where the screens are in the picture
	//! \param[in] camera of the picture that comes next
	//! \param[in] view degrees from the lower to the upper edge of the screen
	//! \param[in] width,height pixels of the screen
	//! \param[in] now world time in seconds
	void ReadOutside(vector camera[4], float view, float width, float height, float now)
	{
		m_fHalfWidth = width / height * HALF_HEIGHT;
		m_fFocus = HALF_HEIGHT / Math.Tan(view * 0.5 * Math.DEG2RAD);
		m_Data.m_bPointInView = !m_Data.m_sPoint.IsEmpty() && See(camera, m_vPoint, m_Data.m_vPoint);
		ReadSight(camera, now);
		ReadScreens(camera);
	}

	//------------------------------------------------------------------------------------------------
	protected void LookAround()
	{
		m_bBlank = !m_Camera || m_Camera.IsBlank();
		m_bPilotReady = RIS_Ah64Display.HasHelmet(GetPilot());
		m_aCorners.Clear();
		if (m_Screens)
			m_Screens.AddSeatCorners(m_aCorners);
	}

	//------------------------------------------------------------------------------------------------
	//! \return null while nobody sits there who is alive
	protected ChimeraCharacter GetPilot()
	{
		if (!m_Crew || !m_Crew.GetPilotCompartmentSlot())
			return null;

		ChimeraCharacter pilot = ChimeraCharacter.Cast(m_Crew.GetPilotCompartmentSlot().GetOccupant());
		if (!pilot || !pilot.GetCharacterController() || pilot.GetCharacterController().IsDead())
			return null;

		return pilot;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the pilot's own game knows the angles of that head. Everybody else sees its bone turn, a third of a second later but as evenly.
	protected void ReadPilot()
	{
		m_Data.m_bPilot = false;
		ChimeraCharacter pilot;
		if (m_bPilotReady)
			pilot = GetPilot();

		vector bone[4];
		if (!pilot || !pilot.GetAnimation() || !pilot.GetAnimation().GetBoneMatrix(pilot.GetAnimation().GetBoneIndex(HEAD), bone))
			return;

		float up;
		m_Data.m_bPilot = true;
		Beside(pilot.VectorToParent(-bone[2]), m_Data.m_fPilot, up);
	}

	//------------------------------------------------------------------------------------------------
	//! In a game of one's own WCS steadies the sight before the helicopter moves, so its angles belong to where that stood in the last
	//! frame. Together with the place of now the mark would swim beside the target by one frame while the helicopter turns. For a guest of
	//! a server the helicopter has moved before that, and the direction is right.
	//! \param[in] line direction of the sight in the world
	//! \return where WCS has pointed it
	protected vector Steady(vector line, float now)
	{
		if (RplSession.Mode() == RplMode.Client)
			return line;

		vector hull[4];
		m_Vehicle.GetWorldTransform(hull);
		if (m_fBefore >= 0 && now > m_fBefore && now < m_fBefore + LONGEST_FRAME)
			line = line.InvMultiply3(hull).Multiply3(m_mBefore);

		m_fBefore = now;
		for (int i = 0; i < 4; i++)
		{
			m_mBefore[i] = hull[i];
		}

		return line;
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadSight(vector camera[4], float now)
	{
		vector line[4];
		m_Data.m_bTarget = !m_bBlank && m_Camera.GetLine(line);
		if (!m_Data.m_bTarget)
			return;

		line[2] = Steady(line[2], now);
		if (now >= m_fMeasured + MEASURE_STEP || now < m_fMeasured)
		{
			m_fMeasured = now;
			m_fRange = m_Obstacles.MeasureView(line[3], line[2], REACH);
			if (m_fRange < 0)
				m_fRange = REACH;
		}

		vector place = line[3] + line[2] * m_fRange;
		m_Data.m_bTargetInView = See(camera, place, m_Data.m_vTarget);
		if (!m_Data.m_bTargetInView)
			m_Data.m_vTarget = GetSide(place - camera[3], camera, m_Data.m_vTarget);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadScreens(vector camera[4])
	{
		m_Data.m_aScreens.Clear();
		for (int i = 0, count = m_aCorners.Count(); i + 3 < count; i += 4)
		{
			float left = float.MAX;
			float top = float.MAX;
			float right = -float.MAX;
			float bottom = -float.MAX;
			bool isAhead;
			for (int k = 0; k < 4; k++)
			{
				vector way = m_Vehicle.CoordToParent(m_aCorners[i + k]) - camera[3];
				float ahead = vector.Dot(way, camera[2]);
				isAhead = isAhead || ahead > LEAST_AHEAD;
				float size = m_fFocus / Math.Max(ahead, LEAST_AHEAD);
				float x = vector.Dot(way, camera[0]) * size;
				float y = -vector.Dot(way, camera[1]) * size;
				left = Math.Min(left, x);
				right = Math.Max(right, x);
				top = Math.Min(top, y);
				bottom = Math.Max(bottom, y);
			}

			if (!isAhead)
				continue;

			m_Data.m_aScreens.Insert(left);
			m_Data.m_aScreens.Insert(top);
			m_Data.m_aScreens.Insert(right);
			m_Data.m_aScreens.Insert(bottom);
		}
	}
}
