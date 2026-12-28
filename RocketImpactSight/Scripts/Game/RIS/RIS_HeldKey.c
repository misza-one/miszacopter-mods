//! A key of the crew that does one thing when it is pressed, and another when it is held.
class RIS_HeldKey
{
	//! Seconds after which a key counts as held
	protected static const float HOLD_TIME = 0.5;

	protected string m_sAction;
	protected string m_sContext;
	protected bool m_bDown;
	protected float m_fDown;

	//! True in the frame in which the player has pressed the key, in the one in which they have let it go, in that one
	//! too when it was too early for holding, and in the one in which it counts as held
	bool m_bPressed;
	bool m_bReleased;
	bool m_bTapped;
	bool m_bHeld;

	//------------------------------------------------------------------------------------------------
	//! \param[in] action action of the key, and the context it works in
	void RIS_HeldKey(string action, string context)
	{
		m_sAction = action;
		m_sContext = context;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the key works
	//! \param[in] passed seconds since the last frame
	void Update(float passed)
	{
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(m_sContext);
		bool isDown = input.GetActionValue(m_sAction) > 0;
		m_bPressed = isDown && !m_bDown;
		m_bReleased = !isDown && m_bDown;
		m_bTapped = m_bReleased && m_fDown < HOLD_TIME;
		m_bDown = isDown;

		float before = m_fDown;
		if (m_bPressed || !isDown)
			m_fDown = 0;
		else
			m_fDown += passed;

		m_bHeld = before < HOLD_TIME && m_fDown >= HOLD_TIME;
	}

	//------------------------------------------------------------------------------------------------
	//! For the time in which the key does not work, so that a press from before does not count later
	void Reset()
	{
		m_bDown = false;
		m_bPressed = false;
		m_bReleased = false;
		m_bTapped = false;
		m_bHeld = false;
	}
}
