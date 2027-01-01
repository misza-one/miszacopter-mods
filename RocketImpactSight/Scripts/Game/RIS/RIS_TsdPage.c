//! The tactical situation display (TSD): the map with the nose of the helicopter always above, and what the paper map of the
//! player shows, bases, tasks, squads and marks, the names upright. What the crew has marked is a target with a number, T01 and
//! so on. The launcher of a battery has a red ring for its reach, when the crew or another one of the side has marked it. Warnings
//! stand only on the page for them. The symbols of the game are an addition, the real one has its own.
class RIS_TsdPage : RIS_Ah64Page
{
	//! Kilometres of ground from the left to the right edge
	protected static const string SCALES = "10|5|2";
	protected static ref array<int> s_aScales;

	//! How far down the page the helicopter is
	protected static const float DOWN = 0.7;

	//! How much light of the map is left by day and at night, and of the symbols and the names on it
	protected static const float DAY_LIGHT = 0.08;
	protected static const float NIGHT_LIGHT = 0.03;
	protected static const float SYMBOLS = 0.5;
	protected static const float NAMES_LIGHT = 0.75;

	//! Height of a name as a part of the page. With more ground than this in metres only squads and symbols of this size have one.
	protected static const float NAME = 0.03;
	protected static const float ALL_NAMES = 6000;
	protected static const float IMPORTANT = 0.08;

	//! Places the names leave free: middle and half the width, in parts of the page
	protected static const string FREE = "0.5 0.05 0.48|0.5 0.942 0.48|0.266 0.79 0.125|0.266 0.835 0.125|0.763 0.788 0.095|0.763 0.836 0.095|0.95 0.25 0.05|0.95 0.3 0.05|0.95 0.35 0.05|"
		+ "0.5 0.685 0.03|0.5 0.725 0.03";
	protected static ref array<vector> s_aFree;

	//! Metres a battery reaches, corners of the ring for that, and metres within which launchers have one ring together
	protected static const float BATTERY_REACH = 6000;
	protected static const int RING_CORNERS = 120;
	protected static const float SAME_BATTERY = 800;

	//! Half the room the number of a target needs, in parts of the page. Where there is none, a target has only a small mark.
	protected static const float NUMBER_WIDE = 0.066;
	protected static const float NUMBER_HIGH = 0.034;

	//! The point to fly to: radius of its ring, how far from that or from the symbol of the map around it the number stands, and half the
	//! width of that, all as this page counts, that is in thousandth parts. Within so many metres it is the place of such a symbol.
	protected static const float POINT_RING = 9;
	protected static const float POINT_GAP = 7;
	protected static const float POINT_NUMBER = 18;
	protected static const float SAME_PLACE = 30;

	//! Between which parts of the page the way to it is drawn, the words around the map stay free
	protected static const float WAY_LEFT = 0.08;
	protected static const float WAY_RIGHT = 0.92;
	protected static const float WAY_TOP = 0.1;
	protected static const float WAY_BOTTOM = 0.9;

	//! Seconds over which the use of fuel is measured
	protected static const float FUEL_TIME = 15;

	//! From 0 for the most ground to 1 for the least: what the player has chosen as the pilot, and as the gunner, who begins with less
	protected static float s_fZoom;
	protected static float s_fGunnerZoom = 0.5;

	//! True while the player sits on the gunner's seat
	protected bool m_bIsGunner;

	//! Null when the helicopter was not recognised
	protected RIS_Radar m_Radar;

	//! What lies in the middle of the map, metres of ground on the page, and sine and cosine of the heading
	protected vector m_vHere;
	protected float m_fGround;
	protected float m_fSinus;
	protected float m_fCosinus;

	//! Where numbers of targets stand on the page now, and where the launchers are that have a ring already
	protected ref array<vector> m_aNumbers = {};
	protected ref array<vector> m_aLaunchers = {};

	protected ref RIS_TurnedMap m_Turned;
	protected ref RIS_MapPoints m_Points = new RIS_MapPoints();
	protected ref RIS_MapSymbols m_Symbols;
	protected ref RIS_MapNames m_Names;

	//! Litres and time of the last look, and litres in a second, below zero while that is not known
	protected FuelManagerComponent m_Fuel;
	protected float m_fLitres;
	protected float m_fMeasured = -1;
	protected float m_fUse = -1;

	//------------------------------------------------------------------------------------------------
	protected static array<vector> GetFree()
	{
		if (!s_aFree)
			s_aFree = RIS_Table.SplitVectors(FREE);

		return s_aFree;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<int> GetScales()
	{
		if (!s_aScales)
			s_aScales = RIS_Table.SplitInts(SCALES);

		return s_aScales;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_TsdPage(RIS_Radar radar)
	{
		m_Radar = radar;
	}

	//------------------------------------------------------------------------------------------------
	void SetGunner(bool isGunner)
	{
		m_bIsGunner = isGunner;
	}

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return NAVIGATION;
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		if (button == RIS_ScreenButtons.PICTURE)
			return "Map: Width " + GetScales()[GetScale()].ToString() + " km";

		if (button == RIS_Ah64Frame.RIGHT + 1 && GetScale() > 0)
			return "Map: Zoom Out";

		if (button == RIS_Ah64Frame.RIGHT + 2 && GetScale() < GetScales().Count() - 1)
			return "Map: Zoom In";

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		if (button == RIS_Ah64Frame.RIGHT + 1)
			Turn(-1);
		else if (button == RIS_Ah64Frame.RIGHT + 2)
			Turn(1);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial(int button)
	{
		return button == RIS_ScreenButtons.PICTURE || button == RIS_Ah64Frame.RIGHT + 1 || button == RIS_Ah64Frame.RIGHT + 2;
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		if (m_bIsGunner)
			return s_fGunnerZoom;

		return s_fZoom;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasZoom()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void ZoomTo(float part)
	{
		if (m_bIsGunner)
			s_fGunnerZoom = Math.Clamp(part, 0, 1);
		else
			s_fZoom = Math.Clamp(part, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	override bool Zoom(float part)
	{
		ZoomTo(GetTurned() + part);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! One notch is one scale
	override bool Turn(int step)
	{
		ZoomTo((GetScale() + step) / (GetScales().Count() - 1.0));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected int GetScale()
	{
		return Math.Round(GetTurned() * (GetScales().Count() - 1));
	}

	//------------------------------------------------------------------------------------------------
	override void Attach(notnull Widget picture, float edge)
	{
		RTTextureWidget page = RTTextureWidget.Cast(picture);
		if (m_Turned || !page)
			return;

		m_Turned = new RIS_TurnedMap(page);
		m_Symbols = new RIS_MapSymbols(picture, 0, 0, edge);
		m_Names = new RIS_MapNames(picture, edge);
	}

	//------------------------------------------------------------------------------------------------
	override void Detach()
	{
		if (m_Turned)
			m_Turned.Hide();
	}

	//------------------------------------------------------------------------------------------------
	override void Update(notnull RIS_ScreenState state)
	{
		if (m_Turned)
			m_Turned.Rebind();

		MeasureFuel(state);
	}

	//------------------------------------------------------------------------------------------------
	protected void MeasureFuel(notnull RIS_ScreenState state)
	{
		if (state.m_fTime < m_fMeasured + FUEL_TIME && m_fMeasured >= 0 && state.m_fTime >= m_fMeasured)
			return;

		if (!m_Fuel)
			m_Fuel = FuelManagerComponent.Cast(state.m_Vehicle.FindComponent(FuelManagerComponent));

		if (!m_Fuel)
			return;

		float litres = m_Fuel.GetTotalFuel();
		float passed = state.m_fTime - m_fMeasured;
		m_fUse = -1;
		if (m_fMeasured >= 0 && passed < FUEL_TIME * 2 && litres < m_fLitres)
			m_fUse = (m_fLitres - litres) / passed;

		m_fLitres = litres;
		m_fMeasured = state.m_fTime;
	}

	//------------------------------------------------------------------------------------------------
	//! \return hours and minutes for which the fuel lasts, lines while that is not known
	protected string GetEndurance()
	{
		if (!m_Fuel || m_fUse <= 0)
			return "-:--";

		int minutes = Math.Floor(m_Fuel.GetTotalFuel() / m_fUse / 60);
		if (minutes > 599)
			return "-:--";

		int hours = minutes / 60;
		int rest = minutes % 60;
		return hours.ToString() + ":" + rest.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	//! \return where the wind comes from and its knots
	protected static string GetWind()
	{
		vector wind = RIS_RocketSimulator.GetWind();
		int knots = Math.Round(wind.Length() * KNOTS);
		if (knots == 0)
			return "CALM";

		return GetThree(Math.Atan2(-wind[0], -wind[2]) * Math.RAD2DEG) + "o/" + knots.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		int scale = GetScales()[GetScale()];
		float ground = scale * 1000;
		vector place = state.m_Vehicle.GetOrigin();
		float heading = state.m_Flight.m_fHeading;
		float light = Math.Lerp(NIGHT_LIGHT, DAY_LIGHT, state.m_fDay) * m_fLight;
		if (m_Turned && m_Turned.Show(place, heading, ground, DOWN, light, state.m_fTime))
			DrawPoints(state, place, heading, ground);
		else
			ClearPoints();

		OwnShip(500, DOWN * 1000, 1.15);
		DrawWords(state, scale);
		DrawAim(state);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawWords(notnull RIS_ScreenState state, int scale)
	{
		Leads("PAN", 292, UPPER, DIM);
		Leads("SHOW", 397, UPPER, DIM);
		Number(GetThree(state.m_Flight.m_fHeading), 500, UPPER, 92, 27);
		Text("PP", 575, UPPER, SMALL, DIM);
		Leads("COORD", 660, UPPER, DIM);
		Leads("UTIL", 768, UPPER, DIM);
		Number("1KM", 932, UPPER, 104, SMALL);
		Leads("INST", 26, 220, DIM, -1);
		Boxed("SA", 30, 763, DIM, -1);

		// Two arrows with the kilometres between them
		float x = 934;
		Stroke({x - 13, 208, x, 188, x + 13, 208, x + 6, 208, x + 6, 226, x - 6, 226, x - 6, 208}, BRIGHT, 3, true);
		Text(scale.ToString(), x, 256, SMALL, BRIGHT);
		Stroke({x - 13, 305, x, 325, x + 13, 305, x + 6, 305, x + 6, 287, x - 6, 287, x - 6, 305}, BRIGHT, 3, true);
		Text("CTR", 974, 417, SMALL, DIM, 1);
		Text("FRZ", 974, 526, SMALL, DIM, 1);
		Text("CAQ", 974, 634, SMALL, DIM, 1);
		Choice("ACQ", "TADS", 972, 743, DIM, 1);

		Window(686, 768, 852, 808, BRIGHT);
		Text("EN " + GetEndurance(), 769, 788, MIDDLE, BRIGHT);
		Window(674, 816, 852, 856, BRIGHT);
		Text(GetWind(), 763, 836, MIDDLE, BRIGHT);

		Boxed("TSD", 160, UNDER, BRIGHT);
		Choice("PHASE", "ATK", 283, UNDER - 10, DIM);
		Leads("BAM", 390, UNDER, DIM);
		Leads("MAP", 606, UNDER, DIM);
		Leads("RTE", 716, UNDER, DIM);
		Leads("POINT", 823, UNDER, DIM);
		Cursor();
	}

	//------------------------------------------------------------------------------------------------
	//! The names of what lies on the map are above the lines
	override protected void Darken()
	{
		ClearPoints();
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearPoints()
	{
		Box(0, 0, 1000, 1000, vector.Zero, true);
		if (!m_Symbols || !m_Names)
			return;

		m_Symbols.Begin(0);
		m_Symbols.End();
		m_Names.Begin(NAME * m_fPixels, 1);
		m_Names.End();
	}

	//------------------------------------------------------------------------------------------------
	//! What the paper map of the player has: only the map below turns, symbols and names stand upright
	protected void DrawPoints(notnull RIS_ScreenState state, vector place, float heading, float ground)
	{
		m_vHere = place;
		m_fGround = ground;
		m_fSinus = Math.Sin(heading * Math.DEG2RAD);
		m_fCosinus = Math.Cos(heading * Math.DEG2RAD);
		m_aLaunchers.Clear();
		m_aNumbers.Clear();
		m_Symbols.Begin(0);
		m_Names.Begin(NAME * m_fPixels, NAMES_LIGHT * m_fLight);
		array<vector> taken = {};
		taken.Copy(GetFree());
		DrawFlyPoint(state, taken);
		DrawTargets(state, taken);
		array<ref RIS_MapPoint> points = m_Points.Get(state.m_Vehicle, state.m_fTime);
		foreach (RIS_MapPoint point : points)
		{
			if (point.m_bIsHostile && RIS_RadarContact.IsLauncher(RIS_NetworkNumber.Find(point.m_Vehicle)))
				DrawReach(point.m_vPosition);

			float x, y;
			FindOnPage(point.m_vPosition, x, y);

			// A task lies on what it is about, so it stands beside that as on the paper map
			if (point.m_eLayer == RIS_EMapLayer.TASKS)
				x += point.m_fSize * 0.8;

			if (x < 0.05 || x > 0.95 || y < 0.1 || y > 0.9)
				continue;

			DrawPoint(point, x, y);
			if (ground <= ALL_NAMES || point.m_fSize >= IMPORTANT || point.m_eLayer == RIS_EMapLayer.GROUP)
				AddName(point, x, y, taken);
		}

		m_Symbols.End();
		m_Names.End();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] x,y parts of the page, also outside of it
	//! \return false for a place outside of what the page has room for
	protected bool FindOnPage(vector position, out float x, out float y)
	{
		float right = (position[0] - m_vHere[0]) / m_fGround;
		float below = (m_vHere[2] - position[2]) / m_fGround;
		x = 0.5 + right * m_fCosinus + below * m_fSinus;
		y = DOWN + below * m_fCosinus - right * m_fSinus;
		return x > 0.05 && x < 0.95 && y > 0.1 && y < 0.9;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the crew flies to, a ring with a dot and its number, and the straight way there from where they have chosen it. As in the
	//! real one that way stays where it is when the helicopter leaves it.
	//! \param[inout] taken places the names leave free, see FREE
	protected void DrawFlyPoint(notnull RIS_ScreenState state, notnull array<vector> taken)
	{
		vector place, from;
		int number;
		SCR_HelicopterControllerComponent crew = GetCrew(state);
		if (crew)
			number = crew.RIS_GetPoint(place, from);

		if (number == 0)
			return;

		float x, y, fromX, fromY;
		bool isShown = FindOnPage(place, x, y);
		FindOnPage(from, fromX, fromY);

		// The line ends at the ring
		float length = Math.Sqrt((x - fromX) * (x - fromX) + (y - fromY) * (y - fromY));
		if (length > POINT_RING * 0.002)
		{
			float part = 1 - POINT_RING * 0.001 / length;
			DrawPiece(fromX, fromY, fromX + (x - fromX) * part, fromY + (y - fromY) * part);
		}

		if (!isShown)
			return;

		// A task stands to the right of its place, so the number goes to the left then
		float room = POINT_RING;
		int side = 1;
		foreach (RIS_MapPoint point : m_Points.Get(state.m_Vehicle, state.m_fTime))
		{
			if (vector.DistanceXZ(point.m_vPosition, place) > SAME_PLACE)
				continue;

			if (point.m_eLayer == RIS_EMapLayer.TASKS)
				side = -1;
			else
				room = Math.Max(room, point.m_fSize * 500);
		}

		Circle(x * 1000, y * 1000, POINT_RING, BRIGHT);
		Circle(x * 1000, y * 1000, 2.5, BRIGHT, 0, 0, 360, true);
		Text(number.ToString(2), x * 1000 + (room + POINT_GAP) * side, y * 1000, MIDDLE, BRIGHT, -side, 4);
		taken.Insert(Vector(x + (room + POINT_GAP + POINT_NUMBER) * side * 0.001, y, POINT_NUMBER * 0.001));
		taken.Insert(Vector(x, y, POINT_RING * 0.001));
	}

	//------------------------------------------------------------------------------------------------
	//! Only what lies between the words at the edges of the page, all in parts of it
	protected void DrawPiece(float fromX, float fromY, float toX, float toY)
	{
		float begin = 0;
		float end = 1;
		if (!Cut(fromX, toX - fromX, WAY_LEFT, WAY_RIGHT, begin, end) || !Cut(fromY, toY - fromY, WAY_TOP, WAY_BOTTOM, begin, end))
			return;

		Stroke({(fromX + (toX - fromX) * begin) * 1000, (fromY + (toY - fromY) * begin) * 1000, (fromX + (toX - fromX) * end) * 1000, (fromY + (toY - fromY) * end) * 1000}, BRIGHT);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] from,way where a line begins and how far it goes, along one side of the page
	//! \param[inout] begin,end parts of the line that are left
	//! \return false when nothing is left
	protected bool Cut(float from, float way, float least, float most, inout float begin, inout float end)
	{
		if (Math.AbsFloat(way) < 0.0001)
			return from > least && from < most && begin < end;

		float one = (least - from) / way;
		float other = (most - from) / way;
		begin = Math.Max(begin, Math.Min(one, other));
		end = Math.Min(end, Math.Max(one, other));
		return begin < end;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[inout] taken places the names leave free, see FREE
	protected void DrawTargets(notnull RIS_ScreenState state, notnull array<vector> taken)
	{
		if (!m_Radar)
			return;

		// The number of the target of the player comes first, whatever stands around it
		float x, y;
		vector position;
		RIS_RadarContact target = m_Radar.GetTarget(position);
		if (target && m_Radar.GetMark(target.m_Id) != RIS_EMark.NONE && FindOnPage(position, x, y))
			m_aNumbers.Insert(Vector(x, y, 0));

		foreach (RIS_RadarTrace trace : m_Radar.GetMemory().GetTraces())
		{
			m_fFade = OLD;
			if (trace.m_bEmpty)
				m_fFade = EMPTY;

			DrawTarget(trace.m_vPosition, trace.m_Id, trace.m_eMark, trace.m_Entity, taken);
		}

		m_fFade = 1;
		foreach (RIS_RadarContact contact : m_Radar.GetContacts())
		{
			if (contact != target)
				DrawTarget(contact.m_vPosition, contact.m_Id, m_Radar.GetMark(contact.m_Id), contact.m_Entity, taken);
		}

		// The target of the player lies above the others
		if (target)
			DrawTarget(position, target.m_Id, m_Radar.GetMark(target.m_Id), target.m_Entity, taken, true);

		vector others;
		RIS_RadarContact other;
		if (m_Radar.GetOtherAim(others, other) && FindOnPage(others, x, y))
		{
			if (!other)
				DrawPlace(x * 1000, y * 1000);

			if (!m_Radar.IsOtherHidden() || Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5)
				DrawOther(state, x * 1000, y * 1000, other && other == target);

			taken.Insert(Vector(x, y, 0.06));
		}

		if (!m_Radar.GetAim(position))
			return;

		bool isShown = FindOnPage(position, x, y);
		if (isShown && !target)
			DrawPlace(x * 1000, y * 1000);

		// From the own helicopter to the target, or to the edge of the page
		float right = x - 0.5;
		float down = y - DOWN;
		float away = Math.Sqrt(right * right + down * down);
		float end = away - 0.024;
		if (!isShown)
			end = Math.Min(end, FindEdge(right / away, down / away));

		if (end > 0.04)
			Stroke({500 + right / away * 28, DOWN * 1000 + down / away * 28, 500 + right / away * end * 1000, (DOWN + down / away * end) * 1000}, BRIGHT);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] right,down unit vector from the own helicopter
	//! \return part of the page from there to where the words at its edge begin
	protected float FindEdge(float right, float down)
	{
		float end = 1;
		if (right > 0.001)
			end = Math.Min(end, 0.42 / right);
		else if (right < -0.001)
			end = Math.Min(end, -0.42 / right);

		if (down > 0.001)
			end = Math.Min(end, (0.9 - DOWN) / down);
		else if (down < -0.001)
			end = Math.Min(end, (0.1 - DOWN) / down);

		return end;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] entity null when the game has taken it away
	//! \param[in] isChosen true for the target of the player, that always has its number
	protected void DrawTarget(vector position, RplId id, RIS_EMark mark, IEntity entity, notnull array<vector> taken, bool isChosen = false)
	{
		float x, y;
		bool isLauncher = mark == RIS_EMark.HOSTILE && RIS_RadarContact.IsLauncher(entity);
		if (isLauncher)
			DrawReach(position);

		if (!FindOnPage(position, x, y))
			return;

		vector color = GetMarkColor(mark, AMBER);
		int number;
		if (mark != RIS_EMark.NONE)
			number = m_Radar.GetMarkNumber(id);

		if (number > 0 && !isChosen && !TakeNumber(x, y))
			number = 0;

		if (number == 0)
		{
			if (isLauncher)
				Fill({x * 1000, y * 1000 - 9, x * 1000 + 9, y * 1000 + 7, x * 1000 - 9, y * 1000 + 7}, color);
			else
				Circle(x * 1000, y * 1000, 7, color, 0, 0, 360, true);

			return;
		}

		string word = "T" + number.ToString(2);
		if (isLauncher)
			DrawLauncher(x * 1000, y * 1000, word);
		else
			Text(word, x * 1000, y * 1000, MIDDLE, color, 0, 4);

		taken.Insert(Vector(x, y, 0.045));
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when there is no room for a number
	protected bool TakeNumber(float x, float y)
	{
		foreach (vector other : m_aNumbers)
		{
			if (Math.AbsFloat(other[0] - x) < NUMBER_WIDE && Math.AbsFloat(other[1] - y) < NUMBER_HIGH)
				return false;
		}

		m_aNumbers.Insert(Vector(x, y, 0));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A launcher on its base, the number beside it
	protected void DrawLauncher(float x, float y, string word)
	{
		Stroke({x, y - 26, x, y + 12}, DANGER, 5);
		Stroke({x - 12, y + 12, x + 12, y + 12, x + 20, y + 22, x - 20, y + 22}, DANGER, 4, true);
		Text(word, x + 12, y - 12, MIDDLE, DANGER, -1, 4);
	}

	//------------------------------------------------------------------------------------------------
	//! The red ring, only the pieces of it that are on the page
	protected void DrawReach(vector position)
	{
		foreach (vector other : m_aLaunchers)
		{
			if (vector.DistanceXZ(other, position) < SAME_BATTERY)
				return;
		}

		m_aLaunchers.Insert(position);
		float x, y;
		FindOnPage(position, x, y);
		float radius = BATTERY_REACH / m_fGround;
		array<float> corners = {};
		bool wasInside;
		vector before;
		for (int i = 0; i <= RING_CORNERS; i++)
		{
			float angle = i * Math.PI2 / RING_CORNERS;
			vector corner = Vector(x + Math.Sin(angle) * radius, y - Math.Cos(angle) * radius, 0);
			bool isInside = corner[0] > 0 && corner[0] < 1 && corner[1] > 0 && corner[1] < 1;
			if (i > 0 && (isInside || wasInside))
				Stroke({before[0] * 1000, before[1] * 1000, corner[0] * 1000, corner[1] * 1000}, DANGER, 4);

			wasInside = isInside;
			before = corner;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! What the target is and how far, and below the map the way there
	protected void DrawAim(notnull RIS_ScreenState state)
	{
		vector way;
		if (!DrawWay(state, 148, 768, way))
			return;

		Number(GetThree(Math.Atan2(way[0], way[2]) * Math.RAD2DEG), 500, UNDER, 92, 27);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y parts of the page
	protected void DrawPoint(notnull RIS_MapPoint point, float x, float y)
	{
		ImageDrawCommand source;
		if (!point.m_sImage.IsEmpty())
			source = m_Turned.GetImage(point.m_sImages, point.m_sImage);

		if (source && source.m_pTexture)
		{
			ImageDrawCommand edge = m_Turned.GetImage(point.m_sEdges, point.m_sImage);
			if (edge && edge.m_pTexture)
				AddImage(edge, x, y, point, vector.Zero);

			AddImage(source, x, y, point, point.m_vColor);
			return;
		}

		if (point.m_iIdentity >= 0 && m_Symbols.Add(point, x, y, point.m_fSize, point.m_fSize, SYMBOLS * m_fLight))
			return;

		// A place to come back is an empty circle, a player a full one, a task a triangle
		float size = point.m_fSize * 500;
		m_fFade = SYMBOLS;
		if (point.m_eLayer == RIS_EMapLayer.TASKS)
			Stroke({x * 1000, y * 1000 - size, x * 1000 + size, y * 1000 + size * 0.8, x * 1000 - size, y * 1000 + size * 0.8}, point.m_vColor, 4, true);
		else if (point.m_eLayer == RIS_EMapLayer.GROUP)
			Circle(x * 1000, y * 1000, size * 0.6, point.m_vColor, 0, 0, 360, true);
		else
			Circle(x * 1000, y * 1000, size, point.m_vColor, 4);

		m_fFade = 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddImage(notnull ImageDrawCommand source, float x, float y, notnull RIS_MapPoint point, vector color)
	{
		vector size = Vector(1, point.m_fRatio, 0) * point.m_fSize * m_fPixels;
		ImageDrawCommand image = new ImageDrawCommand();
		image.m_pTexture = source.m_pTexture;
		for (int i = 0; i < 4; i++)
		{
			image.m_fUV[i] = source.m_fUV[i];
		}

		m_fFade = SYMBOLS;
		image.m_iColor = GetColor(color);
		m_fFade = 1;
		image.m_iFlags = source.m_iFlags | WidgetFlags.BLEND;
		image.m_Size = size;
		image.m_Position = Vector(x, y, 0) * m_fPixels - size * 0.5;
		image.m_Pivot = size * 0.5;
		image.m_fRotation = point.m_fTurn;
		m_aCommands.Insert(image);
	}

	//------------------------------------------------------------------------------------------------
	//! Above the symbol, or else below, wherever it hides nothing
	protected void AddName(notnull RIS_MapPoint point, float x, float y, notnull array<vector> taken)
	{
		if (point.m_sText.IsEmpty())
			return;

		float away = point.m_fSize * 0.38 + NAME * 0.6;
		float half = point.m_sText.Length() * NAME * 0.25;
		for (int i = -1; i < 2; i += 2)
		{
			bool isFree = x - half > 0.02 && x + half < 0.98;
			foreach (vector other : taken)
			{
				if (Math.AbsFloat(other[0] - x) < other[2] + half + NAME * 0.3 && Math.AbsFloat(other[1] - y - away * i) < NAME * 1.3)
					isFree = false;
			}

			if (!isFree)
				continue;

			taken.Insert(Vector(x, y + away * i, half));
			m_Names.Add(point.m_sText, x, y + away * i);
			return;
		}
	}
}
