//! State of the machine, laid out like the page OBO of the real screens: above what is broken, on the left the engines and
//! the rotors on round scales and the pitch of the blades on an upright one, on the right the fuel in its tanks.
class RIS_SystemsPage : RIS_ScreenPage
{
	//! Health of a part, from 0 to 1, below which it is damaged, and below which it has failed
	protected static const float WHOLE = 0.95;
	protected static const float FAILED = 0.25;

	//! What the collective lever has set, from -1 to 1. While the helicopter hovers by itself, that is its work, too.
	protected static const string LEVER_SIGNAL = "MainRotorCollective";

	//! What turns the instruments in the cockpit, in turns per minute, and how many of them are normal for an engine
	protected static const string TURN_SIGNAL = "MainRotorRPM";
	protected static const ref array<string> ENGINE_SIGNALS = {"EngineRPM", "EngineRPM1"};
	protected static const float ENGINE_TURN = 6600;

	//! End of the round scales in percent, how far apart their marks are, and where a value is too low
	protected static const float FULL_TURN = 140;
	protected static const float MARK = 10;
	protected static const float LOW_TURN = 85;

	//! Parts of the fuel below which it is little, and very little
	protected static const float LITTLE = 0.25;
	protected static const float VERY_LITTLE = 0.1;

	// Sizes and places as parts of the width of the screen
	protected static const float SMALL = 0.024;
	protected static const float LINE_Y = 0.172;
	protected static const float DIVIDER_X = 0.57;
	protected static const float DIAL_X = 0.305;
	protected static const float DIAL = 0.125;
	protected static const float ENGINES_Y = 0.327;
	protected static const float ROTORS_Y = 0.53;
	protected static const float ASIDE = 0.187;

	protected ref array<HitZone> m_aEngines = {};
	protected ref array<HitZone> m_aGearboxes = {};
	protected ref array<HitZone> m_aRotors = {};
	protected ref array<HitZone> m_aTanks = {};
	protected IEntity m_Known;

	//! How many words stand above
	protected int m_iWarnings;

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return SYSTEMS;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		if (state.m_Vehicle != m_Known)
			FindParts(state.m_Vehicle);

		float s = m_fPixels;
		float bottom = m_fHeight - UPPER_EDGE * s;
		AddLine({EDGE * s, LINE_Y * s, s - EDGE * s, LINE_Y * s}, WHITE);
		AddLine({DIVIDER_X * s, LINE_Y * s, DIVIDER_X * s, bottom}, WHITE);
		m_iWarnings = 0;
		DrawEngines(state.m_Vehicle);
		DrawRotors(state.m_Vehicle);
		DrawLever(state.m_Vehicle);
		DrawFuel(state.m_Vehicle);
		foreach (HitZone gearbox : m_aGearboxes)
		{
			Warn("PEdyKTOP", gearbox);
		}

		if (m_iWarnings == 0)
			Write("HOPMA", 0.07 * s, 0.092 * s, SMALL, GREEN, -1);
	}

	//------------------------------------------------------------------------------------------------
	//! One needle for each engine
	protected void DrawEngines(notnull IEntity vehicle)
	{
		float s = m_fPixels;
		DrawDial(ENGINES_Y, "dBig");
		foreach (int i, string signal : ENGINE_SIGNALS)
		{
			float percent = GetSignal(vehicle, signal, 0) / ENGINE_TURN * 100;
			HitZone engine;
			if (i < m_aEngines.Count())
				engine = m_aEngines[i];

			string name = "dBig " + (i + 1).ToString();
			Warn(name, engine);
			vector color = GetColor(engine);
			if (color == GREEN && percent < LOW_TURN)
				color = YELLOW;

			int side = i * 2 - 1;
			DrawNeedle(ENGINES_Y, percent, color, side * 0.006);
			DrawValue(percent, DIAL_X + side * 0.057, ENGINES_Y + 0.045, color);
			Write(name, (DIAL_X + side * ASIDE) * s, (ENGINES_Y - 0.075) * s, SMALL, WHITE, 0);
			Write(GetWord(engine), (DIAL_X + side * ASIDE) * s, (ENGINES_Y - 0.035) * s, SMALL, GetColor(engine), 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Both rotors turn together
	protected void DrawRotors(notnull IEntity vehicle)
	{
		float s = m_fPixels;
		float percent = GetTurn(vehicle);
		vector color = GREEN;
		if (percent < LOW_TURN)
			color = YELLOW;

		DrawDial(ROTORS_Y, "HB");
		DrawNeedle(ROTORS_Y, percent, color, 0);
		DrawValue(percent, DIAL_X, ROTORS_Y + 0.045, color);
		foreach (int i, HitZone rotor : m_aRotors)
		{
			if (i > 1)
				break;

			string name = "BiHT " + (i + 1).ToString();
			Warn(name, rotor);
			int side = i * 2 - 1;
			Write(name, (DIAL_X + side * ASIDE) * s, (ROTORS_Y - 0.075) * s, SMALL, WHITE, 0);
			Write(GetWord(rotor), (DIAL_X + side * ASIDE) * s, (ROTORS_Y - 0.035) * s, SMALL, GetColor(rotor), 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The pitch of the rotor blades, on the real instrument in degrees, which the game does not have
	protected void DrawLever(notnull IEntity vehicle)
	{
		float part = Math.Clamp((GetSignal(vehicle, LEVER_SIGNAL, -1) + 1) * 0.5, 0, 1);
		float s = m_fPixels;
		float x = DIAL_X * s;
		float top = (ROTORS_Y + 0.072) * s;
		float bottom = m_fHeight - 0.066 * s;
		float half = 0.014 * s;
		float level = bottom - (bottom - top) * part;
		AddBox(x - half, level, x + half, bottom, GREEN);
		AddLine({x - half, top, x + half, top, x + half, bottom, x - half, bottom}, WHITE, true);
		for (int mark = 0; mark <= 10; mark++)
		{
			float y = bottom - (bottom - top) * mark * 0.1;
			float length = 0.01 * s;
			if (mark % 5 == 0)
				length = 0.018 * s;

			AddLine({x - half - length, y, x - half, y}, WHITE);
			AddLine({x + half, y, x + half + length, y}, WHITE);
		}

		int whole = Math.Round(part * 100);
		float foot = (top + bottom) * 0.5 + 0.024 * s;
		Write("wAg", x - 0.055 * s, foot, 0.042, WHITE, 1);
		Write(whole.ToString() + "%", x + 0.055 * s, foot, 0.048, GREEN, -1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] y its middle, as a part of the width of the screen
	protected void DrawDial(float y, string name)
	{
		float s = m_fPixels;
		AddArc(DIAL_X * s, y * s, DIAL * s, -90, 90, WHITE);
		for (float mark = 0; mark <= FULL_TURN; mark += MARK)
		{
			float inner = DIAL - 0.012;
			if (Math.Mod(mark, MARK * 5) == 0)
				inner = DIAL - 0.022;

			AddRay(DIAL_X * s, y * s, mark / FULL_TURN * 180 - 90, inner * s, DIAL * s, WHITE);
		}

		Write(name, DIAL_X * s, (y - 0.008) * s, SMALL, WHITE, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] aside how far it stands beside the middle, so that two that show the same can be seen
	protected void DrawNeedle(float y, float percent, vector color, float aside)
	{
		float s = m_fPixels;
		float line = m_fLine;
		m_fLine = line * 1.5;
		AddRay((DIAL_X + aside) * s, y * s, Math.Clamp(percent / FULL_TURN, 0, 1) * 180 - 90, 0.05 * s, (DIAL - 0.012) * s, color);
		m_fLine = line;
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawValue(float percent, float x, float y, vector color)
	{
		float s = m_fPixels;
		float half = 0.052 * s;
		int whole = Math.Round(percent);
		AddLine({x * s - half, (y - 0.036) * s, x * s + half, (y - 0.036) * s, x * s + half, (y + 0.008) * s, x * s - half, (y + 0.008) * s}, WHITE, true);
		Write(whole.ToString() + "%", x * s, y * s, 0.028, color, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Above the total, and every tank with what is in it. Two stand one above the other as in the fuselage, others beside.
	protected void DrawFuel(notnull IEntity vehicle)
	{
		FuelManagerComponent fuel = FuelManagerComponent.Cast(vehicle.FindComponent(FuelManagerComponent));
		if (!fuel || fuel.GetTotalMaxFuel() <= 0)
			return;

		float s = m_fPixels;
		float left = DIVIDER_X * s;
		float part = Math.Clamp(fuel.GetTotalFuel() / fuel.GetTotalMaxFuel(), 0, 1);
		vector color = GetFuelColor(part);
		int litres = Math.Round(fuel.GetTotalFuel());
		Write("TOnl", left + 0.03 * s, 0.225 * s, 0.032, WHITE, -1);
		AddLine({left + 0.15 * s, 0.182 * s, left + 0.3 * s, 0.182 * s, left + 0.3 * s, 0.236 * s, left + 0.15 * s, 0.236 * s}, WHITE, true);
		Write(litres.ToString(), left + 0.225 * s, 0.226 * s, 0.034, color, 0);
		if (part < LITTLE)
			AddWarning("TOnlnBO MAlO", color);

		array<BaseFuelNode> tanks = {};
		fuel.GetFuelNodesList(tanks);
		int count = Math.Max(tanks.Count(), 1);
		float top = 0.31 * s;
		float bottom = m_fHeight - 0.115 * s;
		float width = Math.Min(0.3 * s / count, 0.13 * s);
		float middle = left + 0.195 * s;

		// The lines to the engines
		AddLine({middle - 0.12 * s, 0.27 * s, middle - 0.12 * s, 0.29 * s, middle + 0.12 * s, 0.29 * s, middle + 0.12 * s, 0.27 * s}, WHITE);
		Write("1", middle - 0.12 * s, 0.262 * s, SMALL, WHITE, 0);
		Write("2", middle + 0.12 * s, 0.262 * s, SMALL, WHITE, 0);
		for (int i = 0; i < count; i++)
		{
			float level = part;
			if (i < tanks.Count() && tanks[i] && tanks[i].GetMaxFuel() > 0)
				level = Math.Clamp(tanks[i].GetFuel() / tanks[i].GetMaxFuel(), 0, 1);

			float x = middle + (i - (count - 1) * 0.5) * width * 1.15;
			float half = width * 0.5 - 0.008 * s;
			AddBox(x - half, bottom - (bottom - top) * level, x + half, bottom, GetFuelColor(level));
			AddLine({x - half, top, x + half, top, x + half, bottom, x - half, bottom}, WHITE, true);
			AddLine({x, 0.29 * s, x, top}, WHITE);
		}

		foreach (int number, HitZone tank : m_aTanks)
		{
			Warn("bAK " + (number + 1).ToString(), tank);
		}

		Write("bAKi", left + 0.03 * s, m_fHeight - 0.07 * s, SMALL, WHITE, -1);
		Write(GetWorst(m_aTanks), s - 0.07 * s, m_fHeight - 0.07 * s, SMALL, GetWorstColor(m_aTanks), 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static vector GetFuelColor(float part)
	{
		if (part < VERY_LITTLE)
			return RED;
		if (part < LITTLE)
			return YELLOW;

		return GREEN;
	}

	//------------------------------------------------------------------------------------------------
	//! \return value of a signal of the vehicle
	protected float GetSignal(notnull IEntity vehicle, string name, float missing)
	{
		SignalsManagerComponent signals = SignalsManagerComponent.Cast(vehicle.FindComponent(SignalsManagerComponent));
		if (!signals)
			return missing;

		int signal = signals.FindSignal(name);
		if (signal < 0)
			return missing;

		return signals.GetSignalValue(signal);
	}

	//------------------------------------------------------------------------------------------------
	//! \return speed of the rotors in percent of the normal one
	protected float GetTurn(notnull IEntity vehicle)
	{
		VehicleHelicopterSimulation simulation = VehicleHelicopterSimulation.Cast(vehicle.FindComponent(VehicleHelicopterSimulation));
		if (!simulation || simulation.RotorGetRPMTarget(0) <= 0)
			return 0;

		// For a guest on the gunner's seat the simulation stands still, but the instruments get the speed
		float turn = GetSignal(vehicle, TURN_SIGNAL, simulation.RotorGetRPM(0));
		return turn / simulation.RotorGetRPMTarget(0) * 100;
	}

	//------------------------------------------------------------------------------------------------
	//! The words above, in three lines and as many columns
	protected void AddWarning(string text, vector color)
	{
		float s = m_fPixels;
		int column = m_iWarnings / 3;
		int row = m_iWarnings - column * 3;
		float x = (0.07 + column * 0.3) * s;
		float y = (0.092 + row * 0.033) * s;
		m_iWarnings++;
		if (m_iWarnings <= 9)
			Write(text, x, y, SMALL, color, -1);
	}

	//------------------------------------------------------------------------------------------------
	//! Tells above when this part is broken
	protected void Warn(string name, HitZone part)
	{
		if (part && part.GetHealthScaled() < WHOLE)
			AddWarning(name + " " + GetWord(part), GetColor(part));
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetWord(HitZone part)
	{
		if (!part || part.GetHealthScaled() >= WHOLE)
			return "HOPMA";
		if (part.GetHealthScaled() < FAILED)
			return "OTKA3";

		return "nOBP";
	}

	//------------------------------------------------------------------------------------------------
	protected static vector GetColor(HitZone part)
	{
		if (!part || part.GetHealthScaled() >= WHOLE)
			return GREEN;
		if (part.GetHealthScaled() < FAILED)
			return RED;

		return YELLOW;
	}

	//------------------------------------------------------------------------------------------------
	protected static HitZone FindWorst(notnull array<HitZone> parts)
	{
		HitZone worst;
		foreach (HitZone part : parts)
		{
			if (part && (!worst || part.GetHealthScaled() < worst.GetHealthScaled()))
				worst = part;
		}

		return worst;
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetWorst(notnull array<HitZone> parts)
	{
		return GetWord(FindWorst(parts));
	}

	//------------------------------------------------------------------------------------------------
	protected static vector GetWorstColor(notnull array<HitZone> parts)
	{
		return GetColor(FindWorst(parts));
	}

	//------------------------------------------------------------------------------------------------
	protected void FindParts(notnull IEntity vehicle)
	{
		m_Known = vehicle;
		array<HitZone> zones = {};
		HitZoneContainerComponent damage = HitZoneContainerComponent.Cast(vehicle.FindComponent(HitZoneContainerComponent));
		if (damage)
			damage.GetAllHitZones(zones);

		FindKind(zones, SCR_EngineHitZone, m_aEngines);
		FindKind(zones, SCR_GearboxHitZone, m_aGearboxes);
		FindKind(zones, SCR_RotorHitZone, m_aRotors);
		FindKind(zones, SCR_FuelHitZone, m_aTanks);
	}

	//------------------------------------------------------------------------------------------------
	protected void FindKind(notnull array<HitZone> zones, typename type, notnull array<HitZone> found)
	{
		found.Clear();
		foreach (HitZone zone : zones)
		{
			if (zone && zone.IsInherited(type))
				found.Insert(zone);
		}
	}
}
