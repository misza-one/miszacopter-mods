//! The picture behind the symbols in the helmet of the AH-64D, as the night vision sensor of its pilot (PNVS) gives it: a thermal
//! camera before the nose that turns with the head. It is as large as the world behind it, so a tree lies on the tree. It costs
//! frames, so it is off until the pilot wants it, and it is never seen together with night vision goggles.
//! Not as in the real one: that stays at the end of its way when the head turns further, here the picture goes out.
class RIS_HelmetNight
{
	//! Number of the camera in the world. The scopes have 8, RIS_NoseCamera 9, a device of RHS 12, and its vehicles 13 and more.
	protected static const int NUMBER = 11;

	//! The key: pressed it switches the picture on and off, held it makes cold things bright instead of warm ones, or back
	protected static const string ACTION = "RIS_HelmetNight";
	protected static const string CONTEXT = "RIS_HelmetNightContext";

	//! What a pilot with goggles reads, and for how many seconds
	protected static const string GOGGLES = "Raise the night vision goggles for the helmet picture";
	protected static const float MESSAGE_TIME = 4;

	//! Seconds between two looks for the goggles
	protected static const float GOGGLES_INTERVAL = 0.2;

	//! Degrees the real one shows from edge to edge, as the tangents of half of them (40 and 30)
	protected static const float WIDE = 0.36397;
	protected static const float HIGH = 0.26795;

	//! Degrees the real one turns: to each side of the nose, up and down
	protected static const float MOST_SIDE = 90;
	protected static const float MOST_UP = 20;
	protected static const float MOST_DOWN = -45;

	//! Where the camera stands in the coordinates of the helicopter, before the nose, and metres from there to where its picture
	//! begins and ends
	protected static const vector PLACE = "0 2 5.3";
	protected static const float BEGIN = 0.3;
	protected static const float END = 10000;

	//! The blades of the main rotor turn above the camera and beside it, and would flash in the picture. How high above it they are
	//! at the lowest and how far from the mast they reach, and where a picture begins that would show them, all in metres.
	protected static const float BLADES_ABOVE = 1.7;
	protected static const float BLADES_REACH = 7.6;
	protected static const float BLADES_END = 7.5;

	//! The effect has a fixed range of temperatures and a weather of its own, or it would flash. Its scale has a row for each step in
	//! which the sun warms the ground, from none to noon, all of them for each step of the knob, and all that first with warm things
	//! bright, then with cold ones. Each row has some in the colour of the sky before it (sources/ah64/hud/skala.py).
	protected static const ResourceName HEAT = "{6469A303B93E0B01}Assets/RIS_HelmetHeat.emat";
	protected static const int HEAT_PRIORITY = 9;
	protected static const string ROW = "TempConversionTexRowIndex";
	protected static const int ROWS_BEFORE = 3;
	protected static const int STEPS = 11;
	protected static const int WARMTHS = 40;

	//! So much of the way from a day without sun to noon lies the scale for clouds with gaps, which shows the ground in the shadow of a
	//! cloud and beside it (SOME_SUN of sources/ah64/hud/skala.py)
	protected static const float GAPS = 0.25;

	//! The symbols lie one layer higher. Below 0 it would lie behind the world and nobody would see it.
	static const int LAYER = 0;

	//! Daylight above which a new helicopter begins without it
	protected static const float DAY = 0.3;

	//! What the pilot has chosen, also for the next helicopter
	protected static bool s_bOn;
	protected static bool s_bCold;

	protected IEntity m_Vehicle;
	protected BaseWorld m_World;
	protected ref RIS_HeldKey m_Key = new RIS_HeldKey(ACTION, CONTEXT);

	//! False where the server allows no thermal cameras
	protected bool m_bAllowed;
	protected bool m_bGoggles;
	protected float m_fNextLook;

	//! World time of the last frame in seconds
	protected float m_fTime;

	//! True in a frame in which the pilot can see the helmet display and wants the picture
	protected bool m_bWanted;
	protected bool m_bVisible;
	protected RenderTargetWidget m_wPicture;
	protected ref Material m_Heat;
	protected ref RIS_HeatLevel m_Level = new RIS_HeatLevel(GAPS);
	protected int m_iRow = -1;

	//! Edges of the picture, as parts of half the screen, the view and the shape of the screen they were made for, and the view in
	//! the last frame
	protected float m_fWide;
	protected float m_fHigh;
	protected float m_fWidest;
	protected float m_fShape;
	protected float m_fLastView;

	//! Metres from the camera to where the picture begins now
	protected float m_fBegin = BEGIN;

	//------------------------------------------------------------------------------------------------
	void RIS_HelmetNight(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		m_World = vehicle.GetWorld();
		m_bAllowed = !RIS_WcsLink.IsHeatForbidden();
		if (RIS_Daylight.Get(m_World) > DAY)
			s_bOn = false;
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_HelmetNight()
	{
		if (m_wPicture)
			m_wPicture.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the pilot can see the helmet display. Place comes after it.
	void Update(notnull RIS_SightState state)
	{
		if (!m_bAllowed)
			return;

		m_Key.Update(Math.Max(state.m_fTime - m_fTime, 0));
		m_fTime = state.m_fTime;
		if (state.m_fTime >= m_fNextLook || m_fNextLook > state.m_fTime + GOGGLES_INTERVAL)
		{
			m_fNextLook = state.m_fTime + GOGGLES_INTERVAL;
			m_bGoggles = (s_bOn || m_Key.m_bPressed) && RIS_Brightness.AreGogglesOn();
		}

		if (m_Key.m_bTapped)
			TurnOnOrOff();
		else if (m_Key.m_bHeld && s_bOn)
			s_bCold = !s_bCold;

		m_bWanted = s_bOn && !m_bGoggles && Create();
		if (m_bWanted)
			SetRow(state.m_iKnob, state.m_fTime);
		else
			SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	//! A pilot with goggles cannot see whether it is on. Who presses the key then wants it.
	protected void TurnOnOrOff()
	{
		m_bGoggles = RIS_Brightness.AreGogglesOn();
		s_bOn = !s_bOn || m_bGoggles;
		if (!s_bOn)
		{
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_OFF);
			return;
		}

		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		if (m_bGoggles && SCR_PopUpNotification.GetInstance())
			SCR_PopUpNotification.GetInstance().PopupMsg(GOGGLES, MESSAGE_TIME);
	}

	//------------------------------------------------------------------------------------------------
	//! For the time in which the pilot cannot see the helmet display
	void Hide()
	{
		m_bWanted = false;
		m_Key.Reset();
		SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] camera of the coming picture
	//! \param[in] fov its view in degrees from the lower to the upper edge
	//! \param[in] width,height of the screen in pixels
	void Place(vector camera[4], float fov, float width, float height)
	{
		if (!m_bWanted)
			return;

		vector look = m_Vehicle.VectorToLocal(camera[2]);
		float side = Math.AbsFloat(Math.Atan2(look[0], look[2])) * Math.RAD2DEG;
		float up = Math.Asin(Math.Clamp(look[1], -1, 1)) * Math.RAD2DEG;
		if (side > MOST_SIDE || up > MOST_UP || up < MOST_DOWN)
		{
			SetVisible(false);
			return;
		}

		SetSize(fov, width, height);
		float half = Math.Tan(fov * 0.5 * Math.DEG2RAD);
		float begin = BEGIN;
		if (HasBlades(camera, m_fWide * half * m_fShape, m_fHigh * half))
			begin = BLADES_END;

		if (begin != m_fBegin)
		{
			m_fBegin = begin;
			m_World.SetCameraNearPlane(NUMBER, begin);
		}

		vector place[4];
		Math3D.MatrixCopy(camera, place);
		place[3] = m_Vehicle.CoordToParent(PLACE);
		m_World.SetCameraVerticalFOV(NUMBER, Math.Atan2(m_fHigh * half, 1) * 2 * Math.RAD2DEG);
		m_World.SetCameraEx(NUMBER, place);
		SetVisible(true);
	}

	//------------------------------------------------------------------------------------------------
	//! The picture keeps its size while the pilot zooms, only the camera zooms with them. A picture with a camera that gets another
	//! size in many frames one after the other has made the game stop before (RIS_PagePicture). So it gets one at the beginning,
	//! and another only when the view stands still and is wider than any before it, or when the screen has another shape.
	protected void SetSize(float fov, float width, float height)
	{
		bool isStill = Math.AbsFloat(fov - m_fLastView) < 0.05;
		m_fLastView = fov;
		float shape = width / height;
		bool isOther = Math.AbsFloat(shape - m_fShape) > 0.01;
		if (m_fWidest > 0 && !isOther && (!isStill || fov < m_fWidest + 0.5))
			return;

		m_fWidest = fov;
		m_fShape = shape;
		float half = Math.Tan(fov * 0.5 * Math.DEG2RAD);
		m_fHigh = Math.Min(HIGH / half, 1);
		m_fWide = Math.Min(WIDE / (half * shape), 1);
		FrameSlot.SetAnchorMin(m_wPicture, 0.5 - m_fWide * 0.5, 0.5 - m_fHigh * 0.5);
		FrameSlot.SetAnchorMax(m_wPicture, 0.5 + m_fWide * 0.5, 0.5 + m_fHigh * 0.5);
		FrameSlot.SetOffsets(m_wPicture, 0, 0, 0, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] wide,high tangents of half the picture
	//! \return true when the blades of the main rotor can be in it. They come in at the upper edge first.
	protected bool HasBlades(vector camera[4], float wide, float high)
	{
		vector stand = PLACE;
		for (int i = -1; i <= 1; i++)
		{
			vector line = m_Vehicle.VectorToLocal(camera[2] + camera[1] * high + camera[0] * (wide * i));
			if (line[1] <= 0)
				continue;

			// Where that line goes through the plane in which the blades turn
			float way = BLADES_ABOVE / line[1];
			float side = line[0] * way;
			float ahead = stand[2] + line[2] * way;
			if (side * side + ahead * ahead < BLADES_REACH * BLADES_REACH)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! It is made when the pilot wants it for the first time, and then only hidden
	protected bool Create()
	{
		if (m_wPicture)
			return true;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return false;

		WidgetFlags flags = WidgetFlags.BLEND | WidgetFlags.ADDITIVE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wPicture = RenderTargetWidget.Cast(workspace.CreateWidget(WidgetType.RenderTargetWidgetTypeID, flags, Color.White, LAYER, workspace));
		if (!m_wPicture)
			return false;

		m_World.SetCameraType(NUMBER, CameraType.PERSPECTIVE);
		m_World.SetCameraNearPlane(NUMBER, m_fBegin);
		m_World.SetCameraFarPlane(NUMBER, END);
		m_World.SetCameraPostProcessEffect(NUMBER, HEAT_PRIORITY, PostProcessEffectType.ThermalImaging, HEAT);
		m_wPicture.SetBlendMode(RenderTargetWidgetBlendMode.ADDITIVE);
		m_wPicture.SetWorld(m_World, NUMBER);
		m_wPicture.SetVisible(false);
		m_Heat = Material.GetOrLoadMaterial(HEAT, 0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] knob brightness the pilot has chosen, from 0 to 10
	//! \param[in] now world time in seconds
	protected void SetRow(int knob, float now)
	{
		int step = Math.ClampInt(knob, 0, STEPS - 1);
		if (s_bCold)
			step += STEPS;

		// Up to 1 the day only gets lighter, the ground stays as cool as at night
		int warmth = Math.Round(Math.Clamp(m_Level.Get(m_Vehicle, now) - 1, 0, 1) * WARMTHS);
		int row = ROWS_BEFORE + (ROWS_BEFORE + 1) * (warmth + (WARMTHS + 1) * step);
		if (row == m_iRow || !m_Heat)
			return;

		m_iRow = row;
		m_Heat.SetParam(ROW, row);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetVisible(bool isVisible)
	{
		if (m_bVisible == isVisible)
			return;

		m_bVisible = isVisible;
		if (m_wPicture)
			m_wPicture.SetVisible(isVisible);
	}
}
