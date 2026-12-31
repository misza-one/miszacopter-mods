//! What the displays of the sight have to show.
class RIS_SightState
{
	//! Seconds for which the displays tell what the trigger does after the pilot has changed that
	protected static const float NEWS = 2;

	//! The same after the pilot has fired past the lock, and seconds for one flash of that
	protected static const float OVERRIDE_NEWS = 1;
	protected static const float OVERRIDE_FLASH = 0.4;

	//! World time in seconds
	float m_fTime;

	//! Brightness of the lamps, from 0 to 1: what suits the daylight, and what the pilot has made of that
	float m_fLight = 1;

	//! What the pilot has chosen for that, from 0 to 10, and when
	int m_iKnob;
	float m_fKnobTurned = -NEWS;

	//! Null when the pilot has selected something the sight cannot aim
	RIS_Weapon m_Weapon;

	//! Prefab of what the pilot has selected in WCS, empty without it, and how much of that is left
	ResourceName m_sProjectile;
	int m_iRounds;

	//! How the pilot has chosen to fire that, and how many leave the pods with one pull of the trigger
	RIS_EFireMode m_eFireMode;
	int m_iShots;

	//! True while WCS fires the rest of a series by itself. Only the server knows that.
	bool m_bSeries;

	//! Null when the pilot has not selected infrared missiles
	RIS_Seeker m_Seeker;

	//! Direction of the weapon
	vector m_vDirection;

	//! Where a gun hits from the straight and level helicopter at a usual distance, always the same place
	//! ahead of it
	vector m_vZero;

	//! Impact of a shot fired now, or where it passes a target that flies
	RIS_FlightResult m_Result;

	//! Comparison with the target, null without a target
	RIS_FireCue m_Cue;

	//! Direction that hits the target
	RIS_Steering m_Steering;

	//! True when the target comes from a gunner who keeps the turret on it
	bool m_bTracked;

	//! True when the crew of a helicopter with a radar has a target, where it is, and the word for what it was chosen with.
	//! Missiles have it, too.
	bool m_bCrewTarget;
	vector m_vCrewTarget;
	string m_sSource;

	//! For the helmet of the AH-64D: the number of the target on the map or the word for what it was chosen with, and whether the
	//! radar sees it
	string m_sTargetWord;
	bool m_bRadarRange;

	//! True when a shot fired now would hit too near to the helicopter
	bool m_bTooClose;

	//! True while the trigger is held back
	bool m_bWaiting;

	//! True when there is a fire lock, and true while the lock is on
	bool m_bHasLock;
	bool m_bLocked;

	//! When the pilot has switched the lock on or off
	float m_fSwitched = -NEWS;

	//! When the pilot has last fired past the lock with a double press
	float m_fOverridden = -OVERRIDE_NEWS;

	//! Metres at which the shells of a gun pass through the middle of the fixed net, and when the pilot
	//! has changed that
	float m_fNetRange;
	float m_fNetChanged = -NEWS;

	//! True while the pilot has the screens of the cockpit straight before the eyes
	bool m_bAtScreens;

	//! What the helicopter itself does: hover on its own, and brake its wheels
	bool m_bHovers;
	bool m_bBrakes;

	//! False when the helicopter is too slow to tell where it slips
	bool m_bSlips;

	//! Degrees from the nose to where the helicopter moves through the air, positive to the right
	float m_fSlip;

	//------------------------------------------------------------------------------------------------
	//! \return true for some time after the pilot has switched the lock on or off
	bool IsLockNews()
	{
		return m_bHasLock && m_fTime - m_fSwitched < NEWS;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the pilot fires past the lock, and long enough to see it after a short press
	bool IsOverridden()
	{
		return m_bLocked && m_fTime - m_fOverridden < OVERRIDE_NEWS;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true in one half of the time, for what flashes meanwhile
	bool IsOverrideLit()
	{
		return Math.Mod(m_fTime, OVERRIDE_FLASH) < OVERRIDE_FLASH * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for some time after the pilot has changed the brightness
	bool IsKnobNews()
	{
		return m_fTime - m_fKnobTurned < NEWS;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the word on the switch of the real helicopters for so many rockets: short, medium or long, in
	//! real Russian letters, empty when the pilot has nothing to choose. WCS has the same choice for missiles.
	string GetFireModeName()
	{
		if (m_Weapon && m_Weapon.m_Params.IsShell())
			return string.Empty;

		switch (m_eFireMode)
		{
			case RIS_EFireMode.SINGLE:
			case RIS_EFireMode.SALVO:
				return "КОР";
			case RIS_EFireMode.RIPPLE:
				return "СР";
			case RIS_EFireMode.ALL:
				return "ДЛ";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for some time after the pilot has turned the knob for the range of the net
	bool IsRangeNews()
	{
		return m_fTime - m_fNetChanged < NEWS;
	}
}
