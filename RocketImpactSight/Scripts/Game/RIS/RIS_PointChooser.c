//! Lets the crew of the AH-64D choose with a key where to fly, out of what their map shows: bases, squads, marks, tasks. Pressed it
//! takes the place they look at, then the next one, held it lets it go. The other way is the menu of the paper map
//! (RIS_SCR_MapRadialUI).
class RIS_PointChooser
{
	//! What the menu of the map calls it
	static const string NAME = "Fly-to point";

	protected static const string ACTION = "RIS_FlyPoint";
	protected static const string CONTEXT = "RIS_FlyPointContext";

	//! Seconds after which the key begins again with what the player looks at
	protected static const float PAUSE = 8;

	//! Metres: at what is nearer the helicopter is already, and what is nearer than this to another place is the same
	protected static const float LEAST = 150;
	protected static const float SAME = 30;

	//! Of two places in nearly the same direction the nearer one comes first: a kilometre counts as much as so many degrees
	protected static const float KILOMETRE = 1;

	//! Milliseconds for which the helmet tells the name of a new one in place of its distance, and the most letters of it
	protected static const int NEWS_TIME = 3000;
	protected static const int NEWS_LETTERS = 14;

	//! What the player reads when the map shows no place, and for how many seconds
	protected static const string NOTHING = "Nothing on the map to fly to. Right-click the map: Fly-to point";
	protected static const float MESSAGE_TIME = 5;

	//! What it tells, of which point, and until when
	protected static string s_sNews;
	protected static int s_iNewsPoint;
	protected static int s_iNewsEnd;

	protected IEntity m_Vehicle;
	protected SCR_HelicopterControllerComponent m_Crew;
	protected ref RIS_HeldKey m_Key = new RIS_HeldKey(ACTION, CONTEXT);
	protected ref RIS_MapPoints m_Points = new RIS_MapPoints();

	//! What had its turn, when the key was pressed last, and the time of the last frame, both in seconds
	protected ref array<vector> m_aPassed = {};
	protected float m_fPressed = -100;
	protected float m_fTime;

	//------------------------------------------------------------------------------------------------
	void RIS_PointChooser(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		m_Crew = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] number of the point the crew flies to, which the other one of them can have changed
	//! \return its name while it is new, empty most of the time
	static string GetNews(int number)
	{
		if (number != s_iNewsPoint || System.GetTickCount() >= s_iNewsEnd)
			return string.Empty;

		return s_sNews;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the player sits on one of the two seats
	//! \param[in] eye where they look from
	//! \param[in] look direction in which they look
	//! \param[in] now world time in seconds
	void Update(vector eye, vector look, float now)
	{
		if (!m_Crew)
			return;

		m_Key.Update(Math.Clamp(now - m_fTime, 0, 1));
		m_fTime = now;
		if (m_Key.m_bHeld)
		{
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_OFF);
			m_aPassed.Clear();
			m_Crew.RIS_DropPoint();
		}
		else if (m_Key.m_bTapped)
		{
			Choose(eye, look, now);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! For the time in which nobody can use it
	void Rest()
	{
		m_Key.Reset();
	}

	//------------------------------------------------------------------------------------------------
	protected void Choose(vector eye, vector look, float now)
	{
		if (now > m_fPressed + PAUSE || now < m_fPressed)
		{
			// The key always takes another one
			m_aPassed.Clear();
			vector place, from;
			if (m_Crew.RIS_GetPoint(place, from) > 0)
				m_aPassed.Insert(place);
		}

		m_fPressed = now;
		array<ref RIS_MapPoint> points = m_Points.Get(m_Vehicle, now);
		RIS_MapPoint next = FindNext(points, eye, look);
		if (!next && !m_aPassed.IsEmpty())
		{
			// All had their turn
			m_aPassed.Clear();
			next = FindNext(points, eye, look);
		}

		if (!next)
		{
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK_FAIL);
			if (points.IsEmpty() && SCR_PopUpNotification.GetInstance())
				SCR_PopUpNotification.GetInstance().PopupMsg(NOTHING, MESSAGE_TIME);

			return;
		}

		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		m_aPassed.Insert(next.m_vPosition);
		Take(m_Crew, next.m_vPosition, next.m_sText);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place on the map, its height does not matter
	//! \param[in] name what the map calls it
	//! \param[in] moved number of the point that goes there, 0 for another one
	static void Take(notnull SCR_HelicopterControllerComponent crew, vector place, string name = string.Empty, int moved = 0)
	{
		place[1] = RIS_Obstacles.GetGround(crew.GetOwner().GetWorld(), place);
		crew.RIS_TakePoint(place, moved);

		// The helmet has only the letters of the real one
		name.ToUpper();
		if (name.Length() > NEWS_LETTERS)
			name = name.Substring(0, NEWS_LETTERS);

		if (!RIS_LatinStrokes.CanWrite(name))
			name = string.Empty;

		vector from;
		s_sNews = name;
		s_iNewsPoint = crew.RIS_GetPoint(place, from);
		s_iNewsEnd = System.GetTickCount() + NEWS_TIME;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what lies next to where the player looks and had no turn yet, null when there is nothing left
	protected RIS_MapPoint FindNext(notnull array<ref RIS_MapPoint> points, vector eye, vector look)
	{
		RIS_MapPoint best;
		float least;
		float heading = look.ToYaw();
		foreach (RIS_MapPoint point : points)
		{
			vector way = point.m_vPosition - eye;
			way[1] = 0;
			float metres = way.Length();
			if (metres < LEAST || HasPassed(point.m_vPosition))
				continue;

			float turn = Math.AbsFloat(Math.Repeat(way.ToYaw() - heading + 180, 360) - 180) + metres * 0.001 * KILOMETRE;
			if (best && turn >= least)
				continue;

			best = point;
			least = turn;
		}

		return best;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasPassed(vector place)
	{
		foreach (vector one : m_aPassed)
		{
			if (vector.DistanceXZ(one, place) < SAME)
				return true;
		}

		return false;
	}
}
