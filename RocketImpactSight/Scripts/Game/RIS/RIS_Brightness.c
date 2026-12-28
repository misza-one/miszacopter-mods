//! Brightness of the sight, and of the screens in the cockpit, which has nothing to do with it. Both follow the daylight by
//! themselves, the sight gets darker behind night vision goggles, and the player can turn each of them up and down. The keys
//! change what the player looks at. The game remembers what the player has chosen.
class RIS_Brightness
{
	//! Keys of the pilot, and the context they work in
	protected static const string BRIGHTER_ACTION = "RIS_Brighter";
	protected static const string DARKER_ACTION = "RIS_Darker";
	protected static const string KNOB_ACTION = "RIS_BrightnessKnob";
	protected static const string SCREEN_KNOB_ACTION = "RIS_ScreenBrightnessKnob";
	protected static const string CONTEXT = "RIS_BrightnessContext";

	//! The goggles of WCS take the Shift key away from its own keys for the weapons. This context gives it back.
	protected static const string GOGGLES_CONTEXT = "RIS_GogglesKeysContext";

	//! Steps of the knob, the middle one leaves everything as it suits the daylight
	protected static const int STEPS = 10;
	protected static const int MIDDLE = 5;

	//! How much brighter one step is
	protected static const float STEP = 1.25;

	//! Goggles make everything brighter, so this part of the light is enough behind them
	protected static const float GOGGLES_PART = 0.5;

	//! A screen in the cockpit hides nothing outside, and beside the other screens it needs more there
	protected static const float GOGGLES_SCREEN = 1.8;

	//! Seconds between two looks whether the pilot looks through goggles
	protected static const float GOGGLES_INTERVAL = 0.2;

	//! Materials of the displays with the brightness they have in their files, in steps of the camera
	protected static const ref array<ResourceName> MATERIALS = {"{6469A303B934B004}Assets/RIS_Hud.emat", "{6469A303B934B001}Assets/RIS_Glass.emat"};
	protected static const ref array<float> MATERIAL_LIGHTS = {0.8, -1.5};
	protected static const string MATERIAL_LIGHT = "EmissiveLV";

	protected static const string FILE = "$profile:RIS_Settings.json";
	protected static const string FILE_VALUE = "brightness";
	protected static const string FILE_SCREENS = "screens";

	protected static int s_iKnob = -1;
	protected static int s_iScreenKnob = -1;
	protected static float s_fBoost = 1;

	//! True when the player has just turned it
	protected static bool s_bTurned;

	//! Those of a joystick
	protected ref RIS_Knob m_Knob = new RIS_Knob(KNOB_ACTION);
	protected ref RIS_Knob m_ScreenKnob = new RIS_Knob(SCREEN_KNOB_ACTION);

	protected bool m_bGoggles;
	protected float m_fNextLook;

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the player can see a display
	//! \param[in] isAtScreens true while they look at the screens in the cockpit
	//! \return true when they have just changed the brightness of the sight
	bool UpdateKnob(bool isAtScreens)
	{
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(CONTEXT);
		if (m_bGoggles)
			input.ActivateContext(GOGGLES_CONTEXT);

		int step;
		if (input.GetActionTriggered(BRIGHTER_ACTION))
			step = 1;
		else if (input.GetActionTriggered(DARKER_ACTION))
			step = -1;

		if (step != 0 && isAtScreens)
			TurnScreens(step);
		else if (step != 0)
			Turn(step);

		if (m_Knob.Update())
			TurnTo(m_Knob.GetStep(STEPS + 1, GetKnob()));

		if (m_ScreenKnob.Update())
			TurnScreensTo(m_ScreenKnob.GetStep(STEPS + 1, GetScreenKnob()));

		bool isTurned = s_bTurned;
		s_bTurned = false;
		return isTurned;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] step 1 for brighter, -1 for darker
	static void Turn(int step)
	{
		TurnTo(GetKnob() + step);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] knob from 0 to 10
	protected static void TurnTo(int knob)
	{
		s_bTurned = true;
		knob = Math.ClampInt(knob, 0, STEPS);
		if (knob == GetKnob())
			return;

		s_iKnob = knob;
		Save();
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the pilot has chosen, from 0 to 10
	static int GetKnob()
	{
		if (s_iKnob < 0)
			Load();

		return s_iKnob;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the same from 0 to 1
	static float GetTurned()
	{
		return GetKnob() * 1.0 / STEPS;
	}

	//------------------------------------------------------------------------------------------------
	//! The same for the screens in the cockpit
	static void TurnScreens(int step)
	{
		TurnScreensTo(GetScreenKnob() + step);
	}

	//------------------------------------------------------------------------------------------------
	protected static void TurnScreensTo(int knob)
	{
		knob = Math.ClampInt(knob, 0, STEPS);
		if (knob == GetScreenKnob())
			return;

		s_iScreenKnob = knob;
		Save();
	}

	//------------------------------------------------------------------------------------------------
	static int GetScreenKnob()
	{
		if (s_iScreenKnob < 0)
			Load();

		return s_iScreenKnob;
	}

	//------------------------------------------------------------------------------------------------
	static float GetScreenTurned()
	{
		return GetScreenKnob() * 1.0 / STEPS;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] light brightness that suits the daylight, from 0 to 1
	//! \param[in] now world time in seconds
	//! \return brightness for the lamps, from 0 to 1
	float Get(float light, float now)
	{
		if (now >= m_fNextLook || m_fNextLook > now + GOGGLES_INTERVAL)
		{
			m_fNextLook = now + GOGGLES_INTERVAL;
			m_bGoggles = AreGogglesOn();
		}

		if (m_bGoggles)
			light *= GOGGLES_PART;

		light *= Math.Pow(STEP, GetKnob() - MIDDLE);

		// Colours end at their full brightness, by day the material itself has to do the rest
		SetBoost(Math.Max(light, 1));
		return Math.Min(light, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] light brightness that suits the daylight, from 0 to 1
	//! \return brightness for a screen in the cockpit, more than 1 when its full colours are not enough
	float GetForScreen(float light)
	{
		if (m_bGoggles)
			light *= GOGGLES_SCREEN;

		return light * Math.Pow(STEP, GetScreenKnob() - MIDDLE);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks through night vision goggles, whatever addon they come from
	static bool AreGogglesOn()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return false;

		SCR_GadgetManagerComponent manager = SCR_GadgetManagerComponent.GetGadgetManager(player);
		array<SCR_GadgetComponent> goggles;
		if (manager)
			goggles = manager.GetGadgetsByType(EGadgetType.NIGHT_VISION);

		if (goggles)
		{
			foreach (SCR_GadgetComponent pair : goggles)
			{
				if (pair && pair.IsToggledOn())
					return true;
			}
		}

		// The game does not list goggles that came together with their helmet
		return HasGogglesOn(player);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] item the player, or something on them
	protected static bool HasGogglesOn(notnull IEntity item)
	{
		SCR_GadgetComponent gadget = SCR_GadgetComponent.Cast(item.FindComponent(SCR_GadgetComponent));
		if (gadget && gadget.GetType() == EGadgetType.NIGHT_VISION && gadget.IsToggledOn())
			return true;

		IEntity child = item.GetChildren();
		while (child)
		{
			if (HasGogglesOn(child))
				return true;

			child = child.GetSibling();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetBoost(float boost)
	{
		if (Math.AbsFloat(boost - s_fBoost) < 0.01)
			return;

		s_fBoost = boost;
		foreach (int i, ResourceName name : MATERIALS)
		{
			Material material = Material.GetOrLoadMaterial(name, 0);
			if (material)
				material.SetParam(MATERIAL_LIGHT, MATERIAL_LIGHTS[i] + Math.Log2(boost));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Load()
	{
		s_iKnob = MIDDLE;
		s_iScreenKnob = MIDDLE;
		int knob;
		JsonLoadContext file = new JsonLoadContext();
		if (!FileIO.FileExists(FILE) || !file.LoadFromFile(FILE))
			return;

		if (file.ReadValue(FILE_VALUE, knob))
			s_iKnob = Math.ClampInt(knob, 0, STEPS);

		if (file.ReadValue(FILE_SCREENS, knob))
			s_iScreenKnob = Math.ClampInt(knob, 0, STEPS);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Save()
	{
		JsonSaveContext file = new JsonSaveContext();
		file.WriteValue(FILE_VALUE, GetKnob());
		file.WriteValue(FILE_SCREENS, GetScreenKnob());
		file.SaveToFile(FILE);
	}
}
