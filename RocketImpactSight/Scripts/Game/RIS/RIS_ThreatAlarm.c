//! What a battery does to the helicopter
enum RIS_EThreat
{
	NONE,
	RADAR,
	MISSILE
}

//! The warning of a radar that follows the helicopter, and of its missile. Others tell of both
//! (SCR_HelicopterControllerComponent.RIS_SetThreat). The warner of WCS only counts missiles that are fired within its range,
//! 3 km as a rule, and never looks again: a battery that fires from 5 km away was not told of at all.
//! The real Ka-52 has the receiver L-150 for that, which tells from where a radar comes and which one it is, the AH-1F and
//! the AH-64 the AN/APR-39. Here two short signs when a radar has the helicopter, and the same sound all the time while a
//! missile comes. It is the one of the warner of WCS, so a helicopter without a warner stays silent. In the Ka-52 and the
//! AH-64D RIS_VoiceAlarm speaks instead, and this only knows of the radars.
class RIS_ThreatAlarm : Managed
{
	protected static const string WARNER = "WCS_Armament_MWSComponent";
	protected static const string SOUND = "m_sMissileDetectedSoundName";

	//! Milliseconds between two looks. The first one comes after that time, too, so that the warner of WCS goes first.
	protected static const int STEP = 250;

	//! Looks for which a sign for a radar lasts and those from one to the next, and how many there are
	protected static const int SIGN = 1;
	protected static const int SIGN_STEP = 3;
	protected static const int SIGNS = 2;

	protected IEntity m_Vehicle;
	protected SCR_HelicopterControllerComponent m_Crew;
	protected GenericComponent m_Warner;
	protected SoundComponent m_Sounds;
	protected string m_sSound;
	protected AudioHandle m_Playing = AudioHandle.Invalid;

	//! Where each radar stands, what it does and what it is called
	protected ref array<vector> m_aPlaces = {};
	protected ref array<int> m_aStates = {};
	protected ref array<string> m_aNames = {};

	//! How many radars have found the helicopter so far
	protected int m_iFound;

	//! Looks since a radar has found the helicopter, below zero when the signs for that are over
	protected int m_iSign = -1;

	//------------------------------------------------------------------------------------------------
	void RIS_ThreatAlarm(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		m_Crew = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
		m_Sounds = SoundComponent.Cast(vehicle.FindComponent(SoundComponent));
		typename type = WARNER.ToType();
		if (!type)
			return;

		m_Warner = GenericComponent.Cast(vehicle.FindComponent(type));
		if (!m_Warner)
			return;

		m_sSound = GetSound(m_Warner);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the name of the sound the warner of WCS has for a missile
	static string GetSound(notnull GenericComponent warner)
	{
		string sound;
		int field = RIS_WcsLink.FindField(warner.Type(), SOUND);
		if (field >= 0)
			warner.Type().GetVariableValue(warner, field, sound);

		return sound;
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_ThreatAlarm()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);

		Stop();
	}

	//------------------------------------------------------------------------------------------------
	//! All that threatens the helicopter now, one entry in each list for each radar
	//! \param[in] places where it stands
	//! \param[in] states what it does (RIS_EThreat)
	//! \param[in] names what it is called
	void Set(notnull array<vector> places, notnull array<int> states, notnull array<string> names)
	{
		bool wasOn = IsTracked();
		int before = m_aPlaces.Count();
		m_aPlaces.Copy(places);
		m_aStates.Copy(states);
		m_aNames.Copy(names);
		if (m_aPlaces.Count() > before)
		{
			m_iSign = 0;
			m_iFound++;
		}

		if (IsTracked() == wasOn)
			return;

		if (wasOn)
		{
			GetGame().GetCallqueue().Remove(Update);
			Stop();
			return;
		}

		GetGame().GetCallqueue().CallLater(Update, STEP, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while a radar has the helicopter, also when its missile is in the air
	bool IsTracked()
	{
		return !m_aPlaces.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while a missile comes
	bool IsOn()
	{
		return m_aStates.Contains(RIS_EThreat.MISSILE);
	}

	//------------------------------------------------------------------------------------------------
	//! \return a number that grows with every radar that finds the helicopter
	int GetFound()
	{
		return m_iFound;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where they stand, the one last in the list has changed last
	array<vector> GetPlaces()
	{
		return m_aPlaces;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when a missile comes from the radar with that number in GetPlaces
	bool IsMissile(int number)
	{
		return m_aStates.IsIndexValid(number) && m_aStates[number] == RIS_EThreat.MISSILE;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the radar with that number in GetPlaces is called
	string GetName(int number)
	{
		if (!m_aNames.IsIndexValid(number))
			return string.Empty;

		return m_aNames[number];
	}

	//------------------------------------------------------------------------------------------------
	//! \return what these radars are called, each only once
	array<string> GetNames()
	{
		array<string> names = {};
		foreach (string name : m_aNames)
		{
			if (!name.IsEmpty() && !names.Contains(name))
				names.Insert(name);
		}

		return names;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while something shall be heard
	protected bool IsSounding()
	{
		if (IsOn())
			return true;

		if (m_iSign < 0)
			return false;

		bool isSounding = m_iSign % SIGN_STEP < SIGN;
		m_iSign++;
		if (m_iSign > SIGN_STEP * (SIGNS - 1) + SIGN)
			m_iSign = -1;

		return isSounding;
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		if (!m_Vehicle || !m_Warner || !m_Sounds || m_sSound.IsEmpty())
			return;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		bool isInside = player && player != m_Vehicle && player.GetRootParent() == m_Vehicle;
		bool isSpoken = m_Crew && m_Crew.RIS_IsAlarmSpoken();
		if (!IsSounding() || !isInside || isSpoken || RIS_MissileWatch.IsSounding(m_Warner, m_Vehicle.GetWorld().GetWorldTime() * 0.001))
			Stop();
		else if (m_Playing == AudioHandle.Invalid || AudioSystem.IsSoundPlayed(m_Playing))
			// It ends by itself after one and a half seconds, a missile flies longer
			m_Playing = m_Sounds.SoundEvent(m_sSound);
	}

	//------------------------------------------------------------------------------------------------
	protected void Stop()
	{
		if (m_Sounds && m_Playing != AudioHandle.Invalid)
			m_Sounds.Terminate(m_Playing);

		m_Playing = AudioHandle.Invalid;
	}
}
