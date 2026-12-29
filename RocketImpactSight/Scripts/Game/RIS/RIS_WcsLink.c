//! Connection to helicopters of the WCS armament addon: the target of the gunner, and the weapons of
//! the pilot. Everything is looked up by name, because the sight also has to work without that addon.
class RIS_WcsLink
{
	protected static const string SETTINGS = "m_WCS_Armament_Settings";
	protected static const string NO_HEAT = "m_bDisableThermalImaging";
	protected static const string LOADOUT = "WCS_Armament_LoadoutComponent";
	protected static const string STABILIZER = "WCS_Armament_TurretStabilizationComponent";
	protected static const string STABILIZER_MODES = "WCS_EStabilizationMode";
	protected static const string LOCKED_POSITION = "m_vTrackPosition";
	protected static const string GUN_QUEUE = "WCS_Armament_SlotWeaponQueue";

	// Ways to fire rockets, in the order of RIS_EFireMode, and members for them
	protected static const ref array<string> FIRE_MODES = {
		string.Empty, "WCS_Armament_WeaponSingleFireMode", "WCS_Armament_WeaponSalvoFireMode",
		"WCS_Armament_WeaponRippleFireMode", "WCS_Armament_WeaponFullRippleFireMode"
	};
	protected static const string QUEUE_MODES = "m_FireModes";
	protected static const string QUEUE_PODS = "m_aWeapons";
	protected static const string RIPPLE_SHOTS = "m_iNumShots";
	protected static const string RIPPLE_RUNS = "m_bIsFiring";

	//! Numbers of members that were looked up before, by type and name
	protected static ref map<string, int> s_mFields = new map<string, int>();

	//! The pilot's weapons, null in other helicopters
	protected GenericComponent m_Loadout;

	//! The gunners' turrets
	protected ref array<GenericComponent> m_aStabilizers = {};

	//------------------------------------------------------------------------------------------------
	void Scan(notnull IEntity vehicle)
	{
		m_Loadout = null;
		typename loadout = LOADOUT.ToType();
		if (loadout)
			m_Loadout = GenericComponent.Cast(vehicle.FindComponent(loadout));

		m_aStabilizers.Clear();
		typename stabilizer = STABILIZER.ToType();
		if (stabilizer)
			CollectStabilizers(vehicle, stabilizer);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] position point or vehicle that a gunner has locked
	//! \return false when no gunner has locked anything
	bool GetGunnerTarget(out vector position)
	{
		foreach (GenericComponent stabilizer : m_aStabilizers)
		{
			if (stabilizer && GetLock(stabilizer, position))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The turret can tell the position itself, but only in a parameter, and a function that is called
	//! by its name does not give parameters back
	protected bool GetLock(notnull GenericComponent stabilizer, out vector position)
	{
		int mode;
		typename modes = STABILIZER_MODES.ToType();
		ScriptModule script = GetGame().GetScriptModule();
		if (!modes || !script.Call(stabilizer, "GetMode", false, mode))
			return false;

		if (mode == typename.StringToEnum(modes, "TRACK_ENTITY"))
		{
			IEntity vehicle;
			if (!script.Call(stabilizer, "GetStabilizationTarget", false, vehicle) || !vehicle)
				return false;

			position = vehicle.GetOrigin();
			return true;
		}

		if (mode != typename.StringToEnum(modes, "TRACK_POSITION"))
			return false;

		int field = FindField(stabilizer.Type(), LOCKED_POSITION);
		return field >= 0 && stabilizer.Type().GetVariableValue(stabilizer, field, position);
	}

	//------------------------------------------------------------------------------------------------
	//! It reads the setting where WCS has it, in the header of the mission. The class of WCS that answers this question is not
	//! Managed, so a script cannot hold an object of it, and without one its methods cannot be called by name.
	//! \return true when the server takes the thermal cameras away from the vehicles of WCS
	static bool IsHeatForbidden()
	{
		// A game that was started with a world instead of a mission only has it as a start parameter
		string path;
		MissionHeader header = GetGame().GetMissionHeader();
		if (!header && System.GetCLIParam("MissionHeader", path) && !path.IsEmpty())
			header = MissionHeader.ReadMissionHeader(path);

		if (!header)
			return false;

		Managed settings;
		int field = FindField(header.Type(), SETTINGS);
		if (field < 0 || !header.Type().GetVariableValue(header, field, settings) || !settings)
			return false;

		bool isForbidden;
		field = FindField(settings.Type(), NO_HEAT);
		return field >= 0 && settings.Type().GetVariableValue(settings, field, isForbidden) && isForbidden;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] name of a member of a class of WCS
	//! \return its number for GetVariableValue, -1 when there is none
	static int FindField(typename type, string name)
	{
		string key = type.ToString() + "." + name;
		int field = -1;
		if (s_mFields.Find(key, field))
			return field;

		field = -1;
		for (int i = 0, count = type.GetVariableCount(); i < count; i++)
		{
			if (type.GetVariableName(i) == name)
				field = i;
		}

		s_mFields.Set(key, field);
		return field;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the pilot has selected something else than unguided rockets
	bool AreRocketsSelected()
	{
		ScriptModule script = GetGame().GetScriptModule();
		Managed queue, weapon;
		ResourceName projectile;
		if (!m_Loadout || !script.Call(m_Loadout, "GetCurrentWeaponQueue", false, queue) || !queue)
			return true;

		typename guns = GUN_QUEUE.ToType();
		if (guns && queue.IsInherited(guns))
			return false;

		if (!script.Call(queue, "GetWeapon", false, weapon) || !weapon || !script.Call(weapon, "GetDefaultProjectile", false, projectile))
			return true;

		return RIS_RocketParams.Get(projectile) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the pilot has selected guided missiles, and not just nothing for a moment
	bool AreMissilesSelected()
	{
		ScriptModule script = GetGame().GetScriptModule();
		Managed queue, weapon;
		ResourceName projectile;
		if (!m_Loadout || !script.Call(m_Loadout, "GetCurrentWeaponQueue", false, queue) || !queue)
			return false;

		typename guns = GUN_QUEUE.ToType();
		if (guns && queue.IsInherited(guns))
			return false;

		if (!script.Call(queue, "GetWeapon", false, weapon) || !weapon || !script.Call(weapon, "GetDefaultProjectile", false, projectile))
			return false;

		return !projectile.IsEmpty() && !RIS_RocketParams.Get(projectile);
	}

	//------------------------------------------------------------------------------------------------
	//! What the pilot has selected, how much of it is left, and how much of it one pull of the trigger fires
	void ReadSelection(notnull RIS_SightState state)
	{
		state.m_sProjectile = ResourceName.Empty;
		state.m_iRounds = 0;
		state.m_eFireMode = RIS_EFireMode.NONE;
		state.m_iShots = 0;
		state.m_bSeries = false;
		ScriptModule script = GetGame().GetScriptModule();
		Managed queue, weapon;
		if (!m_Loadout || !script.Call(m_Loadout, "GetCurrentWeaponQueue", false, queue) || !queue)
			return;

		script.Call(queue, "GetCurrentProjectileAmount", false, state.m_iRounds);
		if (script.Call(queue, "GetWeapon", false, weapon) && weapon)
			script.Call(weapon, "GetDefaultProjectile", false, state.m_sProjectile);

		ReadFireMode(script, queue, state);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadFireMode(notnull ScriptModule script, notnull Managed queue, notnull RIS_SightState state)
	{
		int number, field;
		script.Call(queue, "GetFireModeIndex", false, number);
		Managed mode = GetItem(script, queue, QUEUE_MODES, number);
		if (!mode)
			return;

		int kind = FIRE_MODES.Find(mode.Type().ToString());
		if (kind == RIS_EFireMode.SINGLE)
		{
			state.m_iShots = 1;
		}
		else if (kind == RIS_EFireMode.SALVO)
		{
			state.m_iShots = CountPods(script, queue);
		}
		else if (kind == RIS_EFireMode.RIPPLE)
		{
			field = FindField(mode.Type(), RIPPLE_SHOTS);
			if (field >= 0)
				mode.Type().GetVariableValue(mode, field, state.m_iShots);
		}
		else if (kind == RIS_EFireMode.ALL)
		{
			state.m_iShots = state.m_iRounds;
		}
		else
		{
			return;
		}

		field = FindField(mode.Type(), RIPPLE_RUNS);
		if (field >= 0)
			mode.Type().GetVariableValue(mode, field, state.m_bSeries);

		// The last ones are often fewer
		state.m_iShots = Math.Min(state.m_iShots, state.m_iRounds);
		state.m_eFireMode = kind;
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the rockets of the running series that have not left yet
	void StopSeries()
	{
		ScriptModule script = GetGame().GetScriptModule();
		Managed queue;
		int result;
		if (m_Loadout && script.Call(m_Loadout, "GetCurrentWeaponQueue", false, queue) && queue)
			script.Call(queue, "CancelPendingFires", false, result);
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of pods that still have a rocket
	protected int CountPods(notnull ScriptModule script, notnull Managed queue)
	{
		int count;
		int number;
		Managed pod = GetItem(script, queue, QUEUE_PODS, number);
		while (pod)
		{
			int left;
			if (script.Call(pod, "GetCurrentProjectileAmount", false, left) && left > 0)
				count++;

			number++;
			pod = GetItem(script, queue, QUEUE_PODS, number);
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! The game does not hand an array of a class it does not know here over as such, but it can be asked
	//! \param[in] name member of the owner that is an array
	//! \return null when there is no such array or no such item in it
	protected Managed GetItem(notnull ScriptModule script, notnull Managed owner, string name, int number)
	{
		Managed items, item;
		int count;
		int field = FindField(owner.Type(), name);
		if (field < 0 || !owner.Type().GetVariableValue(owner, field, items) || !items)
			return null;

		if (!script.Call(items, "Count", false, count) || number < 0 || number >= count)
			return null;

		script.Call(items, "Get", false, item, number);
		return item;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when WCS is loaded: then its trigger works the weapons of every helicopter
	bool HasTrigger()
	{
		typename loadout = LOADOUT.ToType();
		if (loadout)
			return true;

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return null when the pilot has no weapons of WCS
	GenericComponent GetLoadout()
	{
		return m_Loadout;
	}

	//------------------------------------------------------------------------------------------------
	protected void CollectStabilizers(notnull IEntity parent, typename type)
	{
		IEntity child = parent.GetChildren();
		while (child)
		{
			if (!ChimeraCharacter.Cast(child))
			{
				GenericComponent stabilizer = GenericComponent.Cast(child.FindComponent(type));
				if (stabilizer)
					m_aStabilizers.Insert(stabilizer);

				CollectStabilizers(child, type);
			}

			child = child.GetSibling();
		}
	}
}
