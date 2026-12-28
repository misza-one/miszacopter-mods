//! The fire lock on the gunner's seat: gun and missiles wait until the gun layer says that they hit. It has the same key
//! and the same rules as the pilot's, and works only while the gunner looks through the camera.
class RIS_GunnerLock
{
	//! Seconds for one flash while the weapon waits
	protected static const float FLASH = 0.6;

	protected ref RIS_Trigger m_Trigger = new RIS_Trigger(true);
	protected ref RIS_SightState m_State = new RIS_SightState();

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame, after the layer has been updated
	//! \param[in] now world time in seconds
	void Update(notnull RIS_GunLayer layer, float now)
	{
		m_State.m_fTime = now;
		m_State.m_bHasLock = true;
		if (m_Trigger.UpdateSwitch())
		{
			m_State.m_fSwitched = now;
			SCR_UISoundEntity.SoundEvent(RIS_ImpactSight.SWITCH_SOUND);
		}

		GenericComponent loadout;
		int left = -1;
		RIS_GuidedMissile missile = layer.GetMissile();
		if (missile)
		{
			loadout = missile.GetLoadout();
			left = missile.GetRounds();
		}

		m_Trigger.Update(layer.HasWeapon(), loadout, layer.IsReady(), left);
		m_State.m_bLocked = m_Trigger.IsLocked();
		m_State.m_bWaiting = m_Trigger.IsWaiting() && !layer.IsReady();
		if (m_Trigger.IsOverridden())
			m_State.m_fOverridden = now;
	}

	//------------------------------------------------------------------------------------------------
	//! Gives the trigger back
	void Release()
	{
		m_Trigger.Update(false, null, false);
		m_State.m_bWaiting = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the gunner holds the trigger and the weapon waits
	bool IsWaiting()
	{
		return m_State.m_bWaiting;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the sight has to tell about the lock at this moment, mostly nothing
	string GetWord(string locked, string open, string waiting, string overridden)
	{
		if (m_State.IsOverridden())
		{
			if (m_State.IsOverrideLit())
				return overridden;

			return string.Empty;
		}

		if (m_State.IsLockNews())
		{
			if (m_State.m_bLocked)
				return locked;

			return open;
		}

		if (m_State.m_bWaiting && Math.Mod(m_State.m_fTime, FLASH) < FLASH * 0.5)
			return waiting;

		return string.Empty;
	}
}
