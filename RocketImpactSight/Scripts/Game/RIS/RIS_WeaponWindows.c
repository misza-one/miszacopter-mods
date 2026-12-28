//! The six windows below the glass of the sight. As in the real helicopter one of them lights up and
//! tells the selected weapon, and flashes when nothing is left to fire. The others tell what the trigger
//! does, and what the game shows as icons on the screen: automatic hover and the brakes.
class RIS_WeaponWindows
{
	protected static const ResourceName MATERIAL = "{6469A303B934B001}Assets/RIS_Glass.emat";
	protected static const ResourceName FONT = "{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt";

	protected static const int COLUMNS = 3;
	protected static const int ROWS = 2;

	// Numbers of the windows, counted from the upper left one
	protected static const int HOVER = 0;
	protected static const int BRAKE = 3;
	protected static const int GUN_POD = 1;
	protected static const int TRIGGER = 2;
	protected static const int CANNON = 4;
	protected static const int ROCKETS = 5;

	//! The guns: part of the prefab name, the window, and what it says
	protected static const ref array<string> GUNS = {"GSh302K", "UPK23", "GUV8700"};
	protected static const ref array<int> GUN_WINDOWS = {CANNON, CANNON, GUN_POD};
	protected static const ref array<string> GUN_NAMES = {"30", "23", "ГУВ"};

	//! Size of all six together in metres
	protected static const float WIDTH = 0.0885;
	protected static const float HEIGHT = 0.0485;

	//! Metres between the windows and the picture on them
	protected static const float GAP = 0.001;

	//! Height of the letters as a part of the height of a window
	protected static const float LETTER_HEIGHT = 0.5;

	//! Seconds for one flash of the weapon's window when everything is fired
	protected static const float FLASH = 1;

	//! Pictures per second, what the windows tell changes only now and then
	protected static const int MAX_RATE = 10;

	//! The lamps behind the windows: red, green and blue
	protected static const float LAMP_RED = 1;
	protected static const float LAMP_GREEN = 0.72;
	protected static const float LAMP_BLUE = 0.3;

	//! Change of the brightness that is worth a new picture
	protected static const float LIGHT_STEP = 0.02;

	protected ref RIS_Pane m_Pane;
	protected ref array<TextWidget> m_aTexts = {};
	protected ref array<string> m_aShown = {};
	protected float m_fLight = -1;
	protected IEntity m_Part;

	//! Middle of the six windows, and unit vector to their upper edge
	protected vector m_vMiddle = "0.0159 -0.0673 -0.2874";
	protected vector m_vUp = Vector(0, 0.978, 0.207).Normalized();

	//! Height of the letters as a part of the height of the picture
	protected float m_fLetters;

	//------------------------------------------------------------------------------------------------
	//! \param[in] part part of the cockpit with the windows
	void RIS_WeaponWindows(notnull IEntity part)
	{
		vector backward = SCR_Math3D.Cross(m_vUp, vector.Right);
		m_Pane = new RIS_Pane(part, m_vMiddle + backward * GAP, m_vUp, WIDTH, MATERIAL);
		RTTextureWidget picture = m_Pane.GetPicture();
		if (!picture)
			return;

		m_Part = part;
		picture.SetMaxFPS(MAX_RATE);

		// The picture is a square, the windows lie across its middle
		float height = HEIGHT / WIDTH / ROWS;
		m_fLetters = height * LETTER_HEIGHT;
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		for (int row = 0; row < ROWS; row++)
		{
			for (int column = 0; column < COLUMNS; column++)
			{
				TextWidget text = TextWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.TextWidgetTypeID, flags, Color.White, 0, picture));
				text.SetFont(FONT);
				float x = (column + 0.5) / COLUMNS;
				float y = 0.5 + (row + 0.5 - ROWS * 0.5) * height;
				FrameSlot.SetAnchorMin(text, x, y);
				FrameSlot.SetAnchorMax(text, x, y);
				FrameSlot.SetAlignment(text, 0.5, 0.5);
				FrameSlot.SetSizeToContent(text, true);
				m_aTexts.Insert(text);
				m_aShown.Insert(string.Empty);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] eye where the player looks from
	void Show(vector eye, notnull RIS_SightState state)
	{
		array<string> texts = {};
		texts.Resize(m_aTexts.Count());
		if (texts.IsEmpty())
			return;

		RIS_Weapon weapon = state.m_Weapon;
		if (weapon && (weapon.m_bLoaded || Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5))
		{
			if (!weapon.m_Params.IsShell())
				texts[ROCKETS] = "НРС";

			foreach (int gun, string prefab : GUNS)
			{
				if (weapon.m_sPrefab.Contains(prefab))
					texts[GUN_WINDOWS[gun]] = GUN_NAMES[gun];
			}
		}

		// Short, medium or long as on the switch of the real one, and how many rockets that are
		string mode = state.GetFireModeName();
		if (!mode.IsEmpty())
			texts[GUN_POD] = mode + " " + state.m_iShots.ToString();

		if (state.IsKnobNews())
			texts[GUN_POD] = "ЯРК " + state.m_iKnob.ToString();

		if (state.m_bHovers)
			texts[HOVER] = "ВИС";

		if (state.m_bBrakes)
			texts[BRAKE] = "ТОРМ";

		// The words on the mode switch of the real sight: automatic when the weapon waits for the target. While
		// a double press fires past the lock the other word flashes.
		if (state.IsOverridden())
		{
			if (state.IsOverrideLit())
				texts[TRIGGER] = "РУЧН";
		}
		else if (state.m_bLocked)
			texts[TRIGGER] = "АВТ";
		else if (state.m_bHasLock)
			texts[TRIGGER] = "РУЧН";

		foreach (int i, TextWidget widget : m_aTexts)
		{
			if (texts[i] == m_aShown[i])
				continue;

			m_aShown[i] = texts[i];
			widget.SetText(texts[i]);
		}

		if (m_Pane.FitPicture(vector.Distance(eye, m_Part.CoordToParent(m_vMiddle))))
		{
			int size = GetGame().GetWorkspace().DPIUnscale(m_Pane.GetPictureSize() * m_fLetters);
			foreach (TextWidget text : m_aTexts)
			{
				text.SetExactFontSize(size);
			}
		}

		if (Math.AbsFloat(state.m_fLight - m_fLight) < LIGHT_STEP)
			return;

		m_fLight = state.m_fLight;
		Color color = new Color(LAMP_RED * m_fLight, LAMP_GREEN * m_fLight, LAMP_BLUE * m_fLight, 1);
		foreach (TextWidget widget : m_aTexts)
		{
			widget.SetColor(color);
		}
	}

	//------------------------------------------------------------------------------------------------
	void SetVisible(bool visible)
	{
		m_Pane.SetVisible(visible);
	}
}
