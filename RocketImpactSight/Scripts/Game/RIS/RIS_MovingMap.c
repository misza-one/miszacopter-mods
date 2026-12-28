//! The moving map of the real helicopter, in the map case that is empty in the game. A sheet of the
//! map lies still, and two lines cross where the helicopter is. Near the edge the next sheet comes.
class RIS_MovingMap
{
	protected static const ResourceName MATERIAL = "{6469A303B934B001}Assets/RIS_Glass.emat";
	protected static const ResourceName LAYOUT = "{0651202E9F2646DE}UI/layouts/Map/Map.layout";
	protected static const string MAP_WIDGET = "MapWidget";

	//! Key that switches the map on and off, and the context it works in
	protected static const string SWITCH_ACTION = "RIS_MovingMap";
	protected static const string SWITCH_CONTEXT = "RIS_MovingMapContext";

	//! Part of the prefab name of the map case. The map in it, in its own coordinates.
	protected static const string CASE = "Mi24V_Screen";
	protected static const float WIDTH = 0.262;
	protected static const float HEIGHT = 0.198;

	//! Metres of ground from the left to the right edge
	protected static const float GROUND = 6500;

	//! Part of the sheet between its middle and the helicopter at which the next sheet comes
	protected static const float TURN_OVER = 0.4;

	//! Pictures per second, the helicopter crosses a sheet slowly
	protected static const int MAX_RATE = 10;

	//! Frames until the widgets know their size
	protected static const int WARM_UP = 3;

	// Sizes as parts of the width of the sheet
	protected static const float LINE_WIDTH = 0.005;
	protected static const float LINE_GAP = 0.05;
	protected static const float ARROW_LENGTH = 0.07;
	protected static const float ARROW_WING = 0.024;
	protected static const float ARROW_NOTCH = 0.045;
	protected static const float TARGET_SIZE = 0.02;
	protected static const float TARGET_LINE = 0.009;

	protected static const int COLOR_HELICOPTER = 0xFFC81414;
	protected static const int COLOR_TARGET = 0xFF1428C8;

	//! Old paper under a lamp: its colour, and how much of it covers the map
	protected static const int PAPER_RED = 92;
	protected static const int PAPER_GREEN = 74;
	protected static const int PAPER_BLUE = 40;
	protected static const float NIGHT_PART = 0.6;
	protected static const float SMALLEST_PART = 0.45;
	protected static const float PAPER_PART = 0.22;

	//! The pilot's choice, it stays the same in the next helicopter
	protected static bool s_bOn;

	protected IEntity m_Case;
	protected vector m_vMiddle = "-0.001 0.0008 -0.003";
	protected ref RIS_Pane m_Pane;
	protected Widget m_wSheet;
	protected CanvasWidget m_wMap;
	protected CanvasWidget m_wMarks;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected int m_iFrames;
	protected bool m_bVisible;

	//! Middle of the sheet in the world
	protected vector m_vSheet;
	protected bool m_bHasSheet;

	//------------------------------------------------------------------------------------------------
	void RIS_MovingMap(notnull IEntity vehicle)
	{
		IEntity part = vehicle.GetChildren();
		while (part && !m_Case)
		{
			if (part.GetPrefabData() && part.GetPrefabData().GetPrefabName().Contains(CASE))
				m_Case = part;

			part = part.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_MovingMap()
	{
		Hide();
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the pilot can see the cockpit
	//! \param[in] eye where the player looks from
	//! \param[in] helicopter place of the helicopter
	//! \param[in] ahead direction of its nose
	//! \param[in] cue the target, null without one
	//! \param[in] light brightness that suits the daylight, from 0 to 1
	void Update(vector eye, vector helicopter, vector ahead, RIS_FireCue cue, float light)
	{
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (!m_Case || !mapEntity)
			return;

		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(SWITCH_CONTEXT);
		if (input.GetActionTriggered(SWITCH_ACTION))
		{
			s_bOn = !s_bOn;
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		}

		if (!s_bOn)
		{
			Hide();
			return;
		}

		if (!CreateSheet())
			return;

		if (!m_bVisible)
		{
			m_iFrames = 0;
			m_bVisible = mapEntity.RIS_Prepare(m_wMap);
			m_Pane.SetVisible(m_bVisible);
		}

		m_Pane.FitPicture(vector.Distance(eye, m_Case.CoordToParent(m_vMiddle)));
		m_iFrames++;
		if (m_iFrames <= WARM_UP)
			return;

		float width, height;
		m_wMarks.GetScreenSize(width, height);
		if (width <= 0)
			return;

		float scale = width / GROUND;
		float groundHeight = height / scale;
		vector way = helicopter - m_vSheet;
		if (!m_bHasSheet || Math.AbsFloat(way[0]) > GROUND * TURN_OVER || Math.AbsFloat(way[2]) > groundHeight * TURN_OVER)
		{
			m_bHasSheet = true;
			m_vSheet = mapEntity.RIS_GetSheet(helicopter, GROUND, groundHeight);
		}

		if (!mapEntity.RIS_Show(m_wMap, m_vSheet, width, height, scale))
			return;

		m_wMarks.SetSizeInUnits(Vector(width, height, 0));
		m_aCommands.Clear();
		vector place = ToSheet(helicopter, width, height, scale);
		if (cue)
			AddTarget(ToSheet(cue.m_vTarget, width, height, scale), width);

		AddLines(place, width, height);
		AddArrow(place, Vector(ahead[0], -ahead[2], 0).Normalized(), width);
		AddPaper(width, height, light);
		m_wMarks.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		if (!m_bVisible)
			return;

		m_bVisible = false;
		m_Pane.SetVisible(false);
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (mapEntity)
			mapEntity.RIS_Hide();
	}

	//------------------------------------------------------------------------------------------------
	//! \return place on the sheet in pixels from its upper left corner
	protected vector ToSheet(vector place, float width, float height, float scale)
	{
		return Vector(width * 0.5 + (place[0] - m_vSheet[0]) * scale, height * 0.5 - (place[2] - m_vSheet[2]) * scale, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! The two lines of the real map, with a gap around the helicopter
	protected void AddLines(vector place, float width, float height)
	{
		float gap = LINE_GAP * width;
		float x = place[0];
		float y = place[1];
		AddLine({x, 0, x, y - gap}, COLOR_HELICOPTER, LINE_WIDTH * width);
		AddLine({x, y + gap, x, height}, COLOR_HELICOPTER, LINE_WIDTH * width);
		AddLine({0, y, x - gap, y}, COLOR_HELICOPTER, LINE_WIDTH * width);
		AddLine({x + gap, y, width, y}, COLOR_HELICOPTER, LINE_WIDTH * width);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] side direction of the nose on the sheet
	protected void AddArrow(vector place, vector side, float width)
	{
		vector tip = place + side * (ARROW_LENGTH * 0.5 * width);
		vector end = place - side * (ARROW_LENGTH * 0.5 * width);
		vector wing = Vector(-side[1], side[0], 0) * (ARROW_WING * width);
		vector left = end + wing;
		vector right = end - wing;
		vector notch = tip - side * (ARROW_NOTCH * width);
		AddArea({tip[0], tip[1], left[0], left[1], notch[0], notch[1]}, COLOR_HELICOPTER);
		AddArea({tip[0], tip[1], notch[0], notch[1], right[0], right[1]}, COLOR_HELICOPTER);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddTarget(vector place, float width)
	{
		float left = place[0] - TARGET_SIZE * width;
		float right = place[0] + TARGET_SIZE * width;
		float top = place[1] - TARGET_SIZE * width;
		float bottom = place[1] + TARGET_SIZE * width;
		AddLine({left, top, right, top, right, bottom, left, bottom}, COLOR_TARGET, TARGET_LINE * width, true);
	}

	//------------------------------------------------------------------------------------------------
	//! The game's map is bright and colourful. A thin layer of colour turns it into paper, and makes
	//! it darker at night.
	protected void AddPaper(float width, float height, float light)
	{
		// So large an area would be blinding at night with the full light of the small lamps
		light = light * Math.Lerp(NIGHT_PART, 1, RIS_Daylight.Get(GetGame().GetWorld()));
		light = Math.Max(light * light, light * SMALLEST_PART);
		int red = PAPER_RED * light;
		int green = PAPER_GREEN * light;
		int blue = PAPER_BLUE * light;
		int part = 255 * (1 - (1 - PAPER_PART) * light);
		AddArea({0, 0, width, 0, width, height, 0, height}, part << 24 | red << 16 | green << 8 | blue);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddLine(notnull array<float> corners, int color, float width, bool closed = false)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_Vertices = corners;
		line.m_iColor = color;
		line.m_fWidth = width;
		line.m_bShouldEnclose = closed;
		m_aCommands.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddArea(notnull array<float> corners, int color)
	{
		PolygonDrawCommand area = new PolygonDrawCommand();
		area.m_Vertices = corners;
		area.m_iColor = color;
		m_aCommands.Insert(area);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CreateSheet()
	{
		if (m_wMarks)
			return true;

		if (m_Pane)
			return false;

		vector up = "0 0.9919 0.1271";
		m_Pane = new RIS_Pane(m_Case, m_vMiddle, up, WIDTH, MATERIAL);
		RTTextureWidget picture = m_Pane.GetPicture();
		if (!picture)
			return false;

		picture.SetMaxFPS(MAX_RATE);
		m_wSheet = GetGame().GetWorkspace().CreateWidgets(LAYOUT, picture);
		if (!m_wSheet)
			return false;

		// Of the game's map screen only the map itself is needed
		m_wMap = CanvasWidget.Cast(m_wSheet.FindAnyWidget(MAP_WIDGET));
		Widget child = m_wSheet.GetChildren();
		while (child)
		{
			Widget next = child.GetSibling();
			if (child != m_wMap)
				child.RemoveFromHierarchy();

			child = next;
		}

		if (!m_wMap)
			return false;

		// The pane is a square, the map lies across its middle
		float edge = (1 - HEIGHT / WIDTH) * 0.5;
		Fill(m_wSheet, edge);
		Fill(m_wMap, 0);
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wMarks = CanvasWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.White, 1, m_wSheet));
		Fill(m_wMarks, 0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] edge part of the height that stays free above and below
	protected void Fill(notnull Widget widget, float edge)
	{
		FrameSlot.SetAnchorMin(widget, 0, edge);
		FrameSlot.SetAnchorMax(widget, 1, 1 - edge);
		FrameSlot.SetOffsets(widget, 0, 0, 0, 0);
	}
}
