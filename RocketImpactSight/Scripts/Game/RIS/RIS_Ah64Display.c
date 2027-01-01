//! The helmet display of the AH-64D. Its symbols appear in front of the pilot's eye, wherever the pilot
//! looks, but only with a pilot's helmet on. The cross in the middle is the line of sight, that is where the helmet
//! points. The rocket steering cursor of the real helicopter, a tall I, lies where the rockets hit: whole while the
//! weapon may fire, broken while the fire lock holds it back.
class RIS_Ah64Display : RIS_Display
{
	//! Every helicopter with this part has a helmet display
	protected static const string HELMET_DISPLAY = "WCS_AH64D_HMDManagerComponent";

	//! Parts of the prefab names of helmets that can carry the display
	protected static const string HELMETS = "SPH4|SPH_4|HGU56|HGU_56|IHADSS";
	protected static ref array<string> s_aHelmets;
	protected static const string MISSING = "Pilot helmet required for the sight";

	//! Milliseconds between two looks at the helmet
	protected static const int HELMET_INTERVAL = 500;

	//! Seconds a flashing symbol takes to go out and come back
	protected static const float FLASH = 0.3;

	// Sizes in pixels on a 1080p screen. The arms of the line of sight are longer than those of the cursor of a gun.
	protected static const float SIGHT_GAP = 11;
	protected static const float SIGHT_ARM = 38;
	protected static const float CURSOR_HALF_HEIGHT = 34;
	protected static const float CURSOR_HALF_WIDTH = 13;
	protected static const float CURSOR_GAP = 7;
	protected static const float GUN_GAP = 8;
	protected static const float GUN_ARM = 26;
	protected static const float SQUARE_SIZE = 12;
	protected static const float LEAD_SIZE = 10;
	protected static const float SMALLEST_LEAD = 12;
	protected static const float LINE_WIDTH = 2.5;
	protected static const float SHADOW_WIDTH = 5;
	protected static const float TEXT_SIZE = 24;
	protected static const float EDGE_MARGIN = 80;
	protected static const float ARROW_LENGTH = 24;
	protected static const float ARROW_WING = 8.5;
	protected static const float ARROW_NOTCH = 17;

	// Places of the distance and of the words, from the middle of the screen
	protected static const float RANGE_HEIGHT = 190;
	protected static const float WORD_HEIGHT = 220;
	protected static const float KNOB_HEIGHT = 255;

	//! Brightness that is left at night, and the least the pilot can choose
	protected static const float NIGHT_PART = 0.7;
	protected static const float SMALLEST_LIGHT = 0.15;

	//! Width of a letter in the system font, as a part of its size
	protected static const float LETTER_WIDTH = 0.6;

	protected static const int COLOR = 0xFF50FF78;
	protected static const int COLOR_SHADOW = 0xA0000000;

	protected bool m_bFitted;
	protected bool m_bHelmet;
	protected float m_fLight = 1;
	protected int m_iNextLook;
	protected ref RIS_Ah64Cross m_Cross;

	//! The whole helmet display. The start parameter -risOldHelmet 1 gives back the few symbols that were there before.
	protected static const string OLD_HELMET = "risOldHelmet";
	protected ref RIS_IhadssReader m_Reader;
	protected ref RIS_IhadssPen m_Pen;
	protected ref RIS_IhadssSymbols m_Symbols;

	//! The thermal picture behind them
	protected ref RIS_HelmetNight m_Night;

	//! Key that leaves only what is needed for a shot, the same as in the Ka-52, and the context it works in
	protected static const string FILTER_ACTION = "RIS_HudFilter";
	protected static const string FILTER_CONTEXT = "RIS_HudContext";

	//! The display of this player that is seen now, whether it was drawn since the end of the last frame, and out of what
	protected static RIS_Ah64Display s_Waiting;
	protected bool m_bDrawn;
	protected RIS_SightState m_State;

	//! The choice of the pilot stays the same in the next helicopter
	protected static bool s_bLess;

	protected CanvasWidget m_wCanvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected bool m_bVisible;
	protected float m_fWidth;
	protected float m_fHeight;
	protected float m_fScale;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetHelmets()
	{
		if (!s_aHelmets)
			s_aHelmets = RIS_Table.Split(HELMETS);

		return s_aHelmets;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_Ah64Display(notnull IEntity vehicle)
	{
		m_bFitted = IsIn(vehicle);
		if (!m_bFitted)
			return;

		m_Cross = new RIS_Ah64Cross(vehicle);
		if (IsOld())
			return;

		m_Reader = new RIS_IhadssReader(vehicle);
		m_Pen = new RIS_IhadssPen();
		m_Symbols = new RIS_IhadssSymbols();
		m_Night = new RIS_HelmetNight(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_Ah64Display()
	{
		if (s_Waiting == this)
			s_Waiting = null;

		if (m_wCanvas)
			m_wCanvas.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for a helicopter whose crew has this display
	static bool IsIn(notnull IEntity vehicle)
	{
		typename type = HELMET_DISPLAY.ToType();
		return type && vehicle.FindComponent(type) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while only the few symbols from before are wanted (OLD_HELMET)
	static bool IsOld()
	{
		return System.IsCLIParam(OLD_HELMET);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsFitted()
	{
		return m_bFitted;
	}

	//------------------------------------------------------------------------------------------------
	override bool IsReady(out string missing)
	{
		missing = MISSING;
		int now = System.GetTickCount();
		if (now < m_iNextLook)
			return m_bHelmet;

		m_iNextLook = now + HELMET_INTERVAL;
		m_bHelmet = HasHelmet(SCR_PlayerController.GetLocalControlledEntity());
		return m_bHelmet;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while this person wears a helmet that can carry the display
	static bool HasHelmet(IEntity person)
	{
		EquipedLoadoutStorageComponent clothes;
		if (person)
			clothes = EquipedLoadoutStorageComponent.Cast(person.FindComponent(EquipedLoadoutStorageComponent));

		if (!clothes)
			return false;

		return IsHelmet(clothes.GetClothFromArea(LoadoutHeadCoverArea));
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for a helmet that can carry the display
	static bool IsHelmet(IEntity thing)
	{
		if (!thing || !thing.GetPrefabData())
			return false;

		// A helmet with another paint has a prefab of its own, that comes from the one with the known name
		BaseContainer prefab = thing.GetPrefabData().GetPrefab();
		while (prefab)
		{
			foreach (string name : GetHelmets())
			{
				if (prefab.GetResourceName().Contains(name))
					return true;
			}

			prefab = prefab.GetAncestor();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override float GetLight()
	{
		return Math.Lerp(NIGHT_PART, 1, RIS_Daylight.Get(m_Vehicle.GetWorld()));
	}

	//------------------------------------------------------------------------------------------------
	override bool IsInFrontOf(vector eye)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Show(vector eye, notnull RIS_SightState state)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace || !CreateCanvas(workspace))
		{
			Hide();
			return;
		}

		m_fWidth = workspace.GetWidth();
		m_fHeight = workspace.GetHeight();
		m_fScale = m_fHeight / 1080;
		m_wCanvas.SetSizeInUnits(Vector(m_fWidth, m_fHeight, 0));
		m_fLight = Math.Max(state.m_fLight, SMALLEST_LIGHT);
		if (m_Reader)
		{
			ShowHelmet(workspace, eye, state);
			return;
		}

		m_Cross.Hide();
		m_aCommands.Clear();

		// Straight before the screens it would only lie between them
		if (!state.m_bAtScreens)
			AddCross(Vector(m_fWidth * 0.5, m_fHeight * 0.5, 0), SIGHT_GAP, SIGHT_ARM);

		if (state.m_Weapon)
		{
			AddAim(workspace, state);
			AddWords(eye, state);
		}

		if (state.IsKnobNews())
			AddWord("BRT " + state.m_iKnob.ToString(), KNOB_HEIGHT);

		m_wCanvas.SetDrawCommands(m_aCommands);
		SetVisible(true);
	}

	//------------------------------------------------------------------------------------------------
	//! The whole helmet display
	protected void ShowHelmet(notnull WorkspaceWidget workspace, vector eye, notnull RIS_SightState state)
	{
		// The user wants the cross of WCS never to come back while the pilot wears the helmet, also when that is switched off
		m_Cross.Borrow();
		m_Cross.Hide(true);

		// Straight before the screens it would lie on what the pilot wants to read there
		if (!m_Cross.IsOn() || state.m_bAtScreens)
		{
			SetVisible(false);
			return;
		}

		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(FILTER_CONTEXT);
		if (input.GetActionTriggered(FILTER_ACTION))
		{
			s_bLess = !s_bLess;
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		}

		m_Night.Update(state);
		m_Reader.Read(eye, state);
		m_Reader.m_Data.m_bLess = s_bLess;
		m_State = state;
		s_Waiting = this;
		SetVisible(true);

		// The camera of the coming picture is known a little later (DrawBefore). Without that the last one has to do.
		if (!m_bDrawn)
		{
			vector camera[4];
			m_Vehicle.GetWorld().GetCurrentCamera(camera);
			Draw(camera);
		}

		m_bDrawn = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the helmet display of this player waits for the camera of the coming picture
	static bool IsWaiting()
	{
		return s_Waiting && s_Waiting.m_bVisible;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] camera of the coming picture
	static void DrawBefore(vector camera[4])
	{
		s_Waiting.Draw(camera);
		s_Waiting.m_bDrawn = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(vector camera[4])
	{
		CameraManager manager = GetGame().GetCameraManager();
		if (!m_Vehicle || m_Vehicle.IsDeleted() || !m_State || !m_wCanvas || !manager || !manager.CurrentCamera())
			return;

		float fov = Math.Clamp(manager.CurrentCamera().GetVerticalFOV(), 1, 175);
		m_Night.Place(camera, fov, m_fWidth, m_fHeight);
		m_Reader.ReadPlaces(camera, fov, m_fWidth, m_fHeight, m_State);
		m_Pen.Begin(m_fWidth, m_fHeight, m_fLight);
		m_Symbols.Draw(m_Reader.m_Data, m_Pen);
		m_Pen.End();
		m_wCanvas.SetDrawCommands(m_Pen.m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the helmet shows what the seeker does, then the marks of WCS go out
	override bool HasSeeker()
	{
		return m_Reader && m_bVisible;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetVisible(bool isVisible)
	{
		if (m_Night && !isVisible)
			m_Night.Hide();

		if (m_bVisible == isVisible)
			return;

		m_bVisible = isVisible;
		if (m_wCanvas)
			m_wCanvas.SetVisible(isVisible);
	}

	//------------------------------------------------------------------------------------------------
	//! The target, where to aim, and where the shots go now
	protected void AddAim(notnull WorkspaceWidget workspace, notnull RIS_SightState state)
	{
		BaseWorld world = m_Vehicle.GetWorld();
		RIS_FireCue cue = state.m_Cue;
		vector target, screen;
		if (cue)
		{
			if (Project(workspace, world, cue.m_vTarget, target))
				AddSquare(target, COLOR);
			else
				AddArrow(target, COLOR);

			// The cursor has to go to another place than the target when that moves, or something is in the way
			RIS_Steering steering = state.m_Steering;
			if (steering.m_bFound && Project(workspace, world, steering.m_vAim, screen))
			{
				if (steering.m_bBlocked || vector.Distance(screen, target) > SMALLEST_LEAD * m_fScale)
					AddAimMark(screen, steering.m_bBlocked);
			}
		}

		if (!Project(workspace, world, state.m_Result.m_vImpact, screen))
			return;

		bool mayFire = !state.m_bLocked || (cue && cue.m_bOnTarget);
		if (state.m_Weapon.m_Params.IsShell())
			AddGunCursor(screen, mayFire);
		else
			AddRocketCursor(screen, mayFire);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddWords(vector eye, notnull RIS_SightState state)
	{
		// The real one puts an A in front of a distance that it works out by itself
		if (state.m_Result.m_bHit)
			AddWord("A" + (vector.DistanceXZ(eye, state.m_Result.m_vImpact) * 0.001).ToString(-1, 1), RANGE_HEIGHT);

		bool flash = Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5;
		if (state.IsOverridden())
		{
			if (state.IsOverrideLit())
				AddWord("OVERRIDE", WORD_HEIGHT);
		}
		else if (state.IsLockNews())
		{
			string word = "LOCK OFF";
			if (state.m_bLocked)
				word = "LOCK ON";

			AddWord(word, WORD_HEIGHT);
		}
		else if (state.m_Cue && state.m_Cue.m_bFire)
		{
			AddWord("FIRE", WORD_HEIGHT);
		}
		else if (state.m_bWaiting && flash)
		{
			AddWord("LOCK", WORD_HEIGHT);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Hide()
	{
		// Behind a menu that of WCS must not come back for so long
		if (m_Cross && !(m_Reader && m_bHelmet))
			m_Cross.Show();

		SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	override void Release()
	{
		if (s_Waiting == this)
			s_Waiting = null;

		Hide();
		if (m_Cross)
			m_Cross.Show();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] isWhole false for a broken cursor
	protected void AddRocketCursor(vector screen, bool isWhole)
	{
		float height = CURSOR_HALF_HEIGHT;
		float width = CURSOR_HALF_WIDTH;
		AddStroke(screen, -width, -height, width, -height);
		AddStroke(screen, -width, height, width, height);
		if (isWhole)
		{
			AddStroke(screen, 0, -height, 0, height);
			return;
		}

		AddStroke(screen, 0, -height, 0, -height * 0.5 - CURSOR_GAP * 0.5);
		AddStroke(screen, 0, -height * 0.5 + CURSOR_GAP * 0.5, 0, height * 0.5 - CURSOR_GAP * 0.5);
		AddStroke(screen, 0, height * 0.5 + CURSOR_GAP * 0.5, 0, height);
	}

	//------------------------------------------------------------------------------------------------
	//! A cross with an open middle
	protected void AddGunCursor(vector screen, bool isWhole)
	{
		float inner = GUN_GAP;
		if (!isWhole)
			inner = (GUN_GAP + GUN_ARM) * 0.5;

		AddCross(screen, inner, GUN_ARM);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] inner,outer where each of the four arms begins and ends, in pixels on a 1080p screen
	protected void AddCross(vector screen, float inner, float outer)
	{
		AddStroke(screen, inner, 0, outer, 0);
		AddStroke(screen, -inner, 0, -outer, 0);
		AddStroke(screen, 0, inner, 0, outer);
		AddStroke(screen, 0, -inner, 0, -outer);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the shot has to go: a diamond, or a cross when something is in the way
	protected void AddAimMark(vector screen, bool isBlocked)
	{
		float size = LEAD_SIZE;
		if (isBlocked)
		{
			AddStroke(screen, -size, -size, size, size);
			AddStroke(screen, -size, size, size, -size);
			return;
		}

		size = size * m_fScale;
		AddOutline({screen[0], screen[1] - size, screen[0] + size, screen[1], screen[0], screen[1] + size, screen[0] - size, screen[1]}, COLOR);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] screen where the position is on the screen, or the place at the edge that points to it
	//! \return true when the position is on the screen
	protected bool Project(notnull WorkspaceWidget workspace, notnull BaseWorld world, vector position, out vector screen)
	{
		screen = workspace.ProjWorldToScreenNative(position, world);
		float halfWidth = m_fWidth * 0.5 - EDGE_MARGIN * m_fScale;
		float halfHeight = m_fHeight * 0.5 - EDGE_MARGIN * m_fScale;
		vector middle = Vector(m_fWidth * 0.5, m_fHeight * 0.5, 0);
		if (screen[2] > 0 && Math.AbsFloat(screen[0] - middle[0]) < halfWidth && Math.AbsFloat(screen[1] - middle[1]) < halfHeight)
			return true;

		vector camera[4];
		world.GetCurrentCamera(camera);
		vector toPosition = position - camera[3];
		vector side = Vector(vector.Dot(toPosition, camera[0]), -vector.Dot(toPosition, camera[1]), 0);
		if (side.Length() < 0.001)
			side = "0 1 0";

		side.Normalize();
		float reach = Math.Min(halfWidth / Math.Max(Math.AbsFloat(side[0]), 0.001), halfHeight / Math.Max(Math.AbsFloat(side[1]), 0.001));
		screen = middle + side * reach;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddSquare(vector screen, int color)
	{
		float size = SQUARE_SIZE * m_fScale;
		float left = screen[0] - size;
		float right = screen[0] + size;
		float top = screen[1] - size;
		float bottom = screen[1] + size;
		array<float> outline = {left, top, right, top, right, bottom, left, bottom};
		AddOutline(outline, color);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] tip place at the edge of the screen, the arrow points there from the middle
	protected void AddArrow(vector tip, int color)
	{
		vector side = tip - Vector(m_fWidth * 0.5, m_fHeight * 0.5, 0);
		side.Normalize();
		side = side * m_fScale;

		// Long and with a notch, because a plain triangle that lies askew can be read in three ways
		vector wing = Vector(-side[1], side[0], 0) * ARROW_WING;
		vector notch = tip - side * ARROW_NOTCH;
		vector left = tip - side * ARROW_LENGTH + wing;
		vector right = tip - side * ARROW_LENGTH - wing;
		AddOutline({tip[0], tip[1], left[0], left[1], notch[0], notch[1], right[0], right[1]}, color);
		AddArea({tip[0], tip[1], left[0], left[1], notch[0], notch[1]}, color);
		AddArea({tip[0], tip[1], notch[0], notch[1], right[0], right[1]}, color);
	}

	//------------------------------------------------------------------------------------------------
	//! Line between two places beside the symbol, in pixels on a 1080p screen
	protected void AddStroke(vector screen, float fromX, float fromY, float toX, float toY)
	{
		AddOutline({screen[0] + fromX * m_fScale, screen[1] + fromY * m_fScale, screen[0] + toX * m_fScale, screen[1] + toY * m_fScale}, COLOR);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] height pixels on a 1080p screen below the middle of the screen
	protected void AddWord(string word, float height)
	{
		float width = word.Length() * LETTER_WIDTH * TEXT_SIZE;
		vector place = Vector(m_fWidth * 0.5, m_fHeight * 0.5, 0) + Vector(-width * 0.5, height, 0) * m_fScale;
		AddText(place, word, TEXT_SIZE, COLOR);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] position top left corner of the text
	protected void AddText(vector position, string text, float size, int color)
	{
		TextDrawCommand shadow = new TextDrawCommand();
		shadow.m_sText = text;
		shadow.m_fSize = size * m_fScale;
		shadow.m_Position = position + Vector(1.5, 1.5, 0) * m_fScale;
		shadow.m_iColor = Dim(COLOR_SHADOW);
		m_aCommands.Insert(shadow);

		TextDrawCommand letters = new TextDrawCommand();
		letters.m_sText = text;
		letters.m_fSize = size * m_fScale;
		letters.m_Position = position;
		letters.m_iColor = Dim(color);
		m_aCommands.Insert(letters);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the colour as much clearer as the light of the display is weaker
	protected int Dim(int color)
	{
		int alpha = (color >> 24 & 0xFF) * m_fLight;
		return alpha << 24 | (color & 0x00FFFFFF);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddOutline(notnull array<float> corners, int color)
	{
		AddLine(corners, COLOR_SHADOW, SHADOW_WIDTH);
		AddLine(corners, color, LINE_WIDTH);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddLine(notnull array<float> corners, int color, float width)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_Vertices = corners;
		line.m_iColor = Dim(color);
		line.m_fWidth = width * m_fScale;

		// A line with only two ends cannot be closed, the game would not draw it
		line.m_bShouldEnclose = corners.Count() > 4;
		m_aCommands.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddArea(notnull array<float> corners, int color)
	{
		PolygonDrawCommand area = new PolygonDrawCommand();
		area.m_Vertices = corners;
		area.m_iColor = Dim(color);
		m_aCommands.Insert(area);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CreateCanvas(notnull WorkspaceWidget workspace)
	{
		if (!m_wCanvas)
			m_wCanvas = CreateLayer(workspace);

		return m_wCanvas != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return a canvas over the whole screen, right above the thermal picture
	static CanvasWidget CreateLayer(notnull WorkspaceWidget workspace)
	{
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		CanvasWidget canvas = CanvasWidget.Cast(workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.White, RIS_HelmetNight.LAYER + 1, workspace));
		if (!canvas)
			return null;

		FrameSlot.SetAnchorMin(canvas, 0, 0);
		FrameSlot.SetAnchorMax(canvas, 1, 1);
		FrameSlot.SetOffsets(canvas, 0, 0, 0, 0);
		return canvas;
	}
}
