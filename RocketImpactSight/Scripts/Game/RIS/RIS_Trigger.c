//! Fire lock for the trigger of the WCS armament addon: while the pilot or the gunner holds it, rockets, guns and
//! missiles wait until they would hit, and otherwise they do not fire at all. Pressing it twice fires at once, and the
//! lock can be switched off.
class RIS_Trigger
{
	//! Milliseconds between two presses that count as one double press
	protected static const int DOUBLE_PRESS = 350;

	//! The trigger of WCS. While the context below is active, the same key works this class instead.
	protected static const string PILOT_FIRE = "VehicleFire";
	protected static const string PILOT_HELD = "RIS_HeldFire";
	protected static const string PILOT_CONTEXT = "RIS_FireLockContext";

	//! The same for the gunner, who may have another key
	protected static const string GUNNER_FIRE = "TurretFire";
	protected static const string GUNNER_HELD = "RIS_HeldTurretFire";
	protected static const string GUNNER_CONTEXT = "RIS_TurretLockContext";

	//! Key that switches the lock on and off, and the context it works in
	protected static const string SWITCH_ACTION = "RIS_FireLock";
	protected static const string SWITCH_CONTEXT = "RIS_SightContext";

	//! The player's choice, it stays the same in the next helicopter and on the other seat
	protected static bool s_bLocked = false;

	protected static RIS_ETrigger s_eState = RIS_ETrigger.FREE;

	//! When a button in the cockpit has switched the lock, in milliseconds, and for how long that is news to the sight
	protected static int s_iAsked = -1;
	protected static const int ASKED_TIME = 500;

	protected string m_sFire = PILOT_FIRE;
	protected string m_sHeld = PILOT_HELD;
	protected string m_sContext = PILOT_CONTEXT;

	protected GenericComponent m_Loadout;
	protected bool m_bListening;
	protected bool m_bHeld;
	protected bool m_bFree;
	protected bool m_bSeriesFree;

	//! The lock was switched while the trigger was held, so this press fires nothing any more
	protected bool m_bSpent;
	protected int m_iPressed = -DOUBLE_PRESS;

	//! Missiles that are left, and how many there were when the trigger was pressed. Below zero they do not count.
	protected int m_iLeft = -1;
	protected int m_iLeftBefore = -1;

	//------------------------------------------------------------------------------------------------
	void RIS_Trigger(bool isGunner = false)
	{
		if (!isGunner)
			return;

		m_sFire = GUNNER_FIRE;
		m_sHeld = GUNNER_HELD;
		m_sContext = GUNNER_CONTEXT;
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_Trigger()
	{
		Listen(false);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame, also when nothing has to be held back
	//! \param[in] holdBack false to let the trigger work as usual
	//! \param[in] loadout what fires the selected rockets, null for a gun and for weapons of the game itself
	//! \param[in] onTarget true when the weapon would hit
	//! \param[in] left how many of them are left when only one may leave with every press of the trigger
	void Update(bool holdBack, GenericComponent loadout, bool onTarget, int left = -1)
	{
		// The sight of the other seat may run, too, and must not clear what this seat has set
		if (m_bListening)
			s_eState = RIS_ETrigger.FREE;

		m_iLeft = left;

		// The release of the key gets lost when a menu opens in the meantime
		if (m_bHeld && GetGame().GetInputManager().GetActionValue(m_sHeld) == 0)
			m_bHeld = false;

		// A key that is still down would fire at once if it was given back now
		if (!m_bHeld && (!holdBack || !s_bLocked))
		{
			Listen(false);
			return;
		}

		Listen(true);
		GetGame().GetInputManager().ActivateContext(m_sContext);
		m_Loadout = loadout;
		if (!loadout)
			s_eState = RIS_ETrigger.HELD_BACK;

		if (holdBack && m_bHeld && !m_bSpent && (onTarget || m_bFree || !s_bLocked))
			Fire();
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the pilot may switch the lock
	//! \return true when the pilot has just switched it
	bool UpdateSwitch()
	{
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(SWITCH_CONTEXT);
		bool isAsked = s_iAsked >= 0 && System.GetTickCount() - s_iAsked < ASKED_TIME;
		s_iAsked = -1;
		if (input.GetActionTriggered(SWITCH_ACTION))
			s_bLocked = !s_bLocked;
		else if (!isAsked)
			return false;

		m_bSpent = m_bHeld;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The same as the key for the lock, for a button in the cockpit. It counts at once, also while there is nothing to hold back.
	static void SwitchLock()
	{
		s_bLocked = !s_bLocked;
		s_iAsked = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the player has chosen, also while there is nothing to hold back
	static bool IsLockChosen()
	{
		return s_bLocked;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the pilot has switched the lock off
	bool IsLocked()
	{
		return s_bLocked;
	}

	//------------------------------------------------------------------------------------------------
	static RIS_ETrigger GetState()
	{
		return s_eState;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the pilot holds the trigger and the weapon waits for the target
	bool IsWaiting()
	{
		return m_bHeld && !m_bFree && !m_bSpent && s_bLocked && !HasLeft();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the pilot fires past the lock with a double press
	bool IsOverridden()
	{
		return m_bHeld && m_bFree && !m_bSpent && s_bLocked;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when a series of rockets has to end as soon as it would miss. One that the pilot has started
	//! past the lock goes on to its end.
	bool HoldsSeries()
	{
		return s_bLocked && !m_bSeriesFree;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the one missile for this press of the trigger is gone
	protected bool HasLeft()
	{
		return m_iLeft >= 0 && m_iLeft < m_iLeftBefore;
	}

	//------------------------------------------------------------------------------------------------
	protected void Listen(bool listen)
	{
		if (listen == m_bListening || !GetGame() || !GetGame().GetInputManager())
			return;

		m_bListening = listen;
		m_bHeld = false;
		s_eState = RIS_ETrigger.FREE;
		InputManager input = GetGame().GetInputManager();
		if (listen)
		{
			CopyKeys(input);
			input.AddActionListener(m_sHeld, EActionTrigger.DOWN, OnPressed);
			input.AddActionListener(m_sHeld, EActionTrigger.UP, OnReleased);
		}
		else
		{
			input.RemoveActionListener(m_sHeld, EActionTrigger.DOWN, OnPressed);
			input.RemoveActionListener(m_sHeld, EActionTrigger.UP, OnReleased);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPressed(float value, EActionTrigger reason)
	{
		int now = System.GetTickCount();
		m_bFree = now - m_iPressed < DOUBLE_PRESS;
		m_iPressed = now;
		m_bHeld = true;
		m_bSpent = false;
		m_iLeftBefore = m_iLeft;
		if (m_bFree)
			Fire();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnReleased(float value, EActionTrigger reason)
	{
		m_bHeld = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called again in every frame in which the weapon shall fire. WCS keeps to the pace of its
	//! rockets itself.
	protected void Fire()
	{
		if (!m_Loadout)
		{
			s_eState = RIS_ETrigger.PRESSED;
			return;
		}

		if (HasLeft())
			return;

		m_bSeriesFree = m_bFree;
		int result;
		GetGame().GetScriptModule().Call(m_Loadout, "OnFirePressed", false, result, 1.0, EActionTrigger.DOWN);
	}

	//------------------------------------------------------------------------------------------------
	//! The player may have put the trigger on another key
	protected void CopyKeys(notnull InputManager input)
	{
		InputBinding binding = input.CreateUserBinding();
		if (!binding)
			return;

		bool changed = CopyKeysOf(binding, EInputDeviceType.KEYBOARD, "hold");
		changed = CopyKeysOf(binding, EInputDeviceType.MOUSE, "hold") || changed;
		changed = CopyKeysOf(binding, EInputDeviceType.GAMEPAD, "gamepad:hold") || changed;
		if (changed)
			binding.Save();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when something had to be changed
	protected bool CopyKeysOf(notnull InputBinding binding, EInputDeviceType device, string preset)
	{
		array<string> wanted = {};
		array<string> old = {};
		binding.GetBindings(m_sFire, wanted, device, preset, false);
		binding.GetBindings(m_sHeld, old, device, preset, false);
		bool same = wanted.Count() == old.Count();
		foreach (string key : wanted)
		{
			same = same && old.Contains(key);
		}

		if (same)
			return false;

		if (binding.IsDefault(m_sHeld, device, preset))
			binding.CreateUserBinding(m_sHeld, device, preset);

		for (int i = old.Count() - 1; i >= 0; i--)
		{
			binding.RemoveBinding(m_sHeld, device, preset, i);
		}

		foreach (int n, string key : wanted)
		{
			binding.AddBinding(m_sHeld, preset, key, binding.GetFilter(m_sFire, device, preset, n));
		}

		return true;
	}
}
