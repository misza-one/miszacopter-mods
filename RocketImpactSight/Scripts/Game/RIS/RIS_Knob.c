//! A rotary knob or lever of a joystick. Its place counts, not a step: the left end is the least, the right one the most.
//! It only takes over when the player turns it, so the keys work as well, and nothing jumps when the game finds the joystick.
class RIS_Knob
{
	protected static const string CONTEXT = "RIS_KnobContext";

	//! It is turned when it has moved this far (from end to end it is 2) in one direction, in this many steps. A joystick
	//! that has just been found comes in a single one.
	protected static const float LEAST = 0.03;
	protected static const int MOVES = 3;

	//! Milliseconds in which it has to move that far, and after which it counts as let go
	protected static const int PAUSE = 1000;

	//! Part of a step it has to go beyond the edge, so that it does not flicker between two
	protected static const float EDGE = 0.15;

	protected string m_sAction;
	protected float m_fValue;
	protected float m_fChange;
	protected float m_fStart;
	protected int m_iStart;
	protected int m_iMoves;
	protected bool m_bTurned;

	//------------------------------------------------------------------------------------------------
	//! \param[in] action analog action of the knob
	void RIS_Knob(string action)
	{
		m_sAction = action;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the knob works
	//! \return true while the player turns it
	bool Update()
	{
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(CONTEXT);
		int now = System.GetTickCount();
		if (now - m_iStart > PAUSE)
			Begin(now, false);

		float value = input.GetActionValue(m_sAction);
		float change = value - m_fValue;
		if (change == 0)
			return false;

		// A worn knob trembles
		if (change * m_fChange < 0 && !m_bTurned)
			Begin(now, false);

		m_fChange = change;
		m_fValue = value;
		m_iMoves++;
		if (m_iMoves >= MOVES && Math.AbsFloat(value - m_fStart) > LEAST)
			Begin(now, true);

		return m_bTurned;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where the knob is, 0 at one end and 1 at the other
	float GetPart()
	{
		return Math.Clamp((m_fValue + 1) * 0.5, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] count number of steps from one end to the other
	//! \param[in] step the one that is set now
	//! \return the one where the knob is
	int GetStep(int count, int step)
	{
		float place = (m_fValue + 1) * 0.5 * count;
		if (Math.AbsFloat(place - step - 0.5) < 0.5 + EDGE)
			return step;

		return Math.ClampInt(Math.Floor(place), 0, count - 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Begin(int now, bool isTurned)
	{
		m_fStart = m_fValue;
		m_iStart = now;
		m_bTurned = isTurned;
		if (!isTurned)
			m_iMoves = 0;
	}
}
