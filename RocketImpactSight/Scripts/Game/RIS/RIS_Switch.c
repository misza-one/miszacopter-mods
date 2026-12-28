class RIS_SwitchClass : GenericEntityClass
{
}

//! Something in the cockpit that the player looks at and uses with the key of the game's own switches: pressed, or, when
//! it is a dial, held while the mouse wheel turns it. It exists only for the player who uses it.
class RIS_Switch : GenericEntity
{
	protected static const string USE_ACTION = "PerformAction";

	//! All there are for this player
	protected static ref array<RIS_Switch> s_aSwitches = {};

	//! True while the player holds it
	protected bool m_bHeld;

	//------------------------------------------------------------------------------------------------
	void RIS_Switch(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.FRAME);
		SetFlags(EntityFlags.ACTIVE, false);
		s_aSwitches.Insert(this);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_Switch()
	{
		if (s_aSwitches)
			s_aSwitches.RemoveItem(this);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the one the player looks at, null when there is none
	static RIS_Switch GetLookedAt()
	{
		foreach (RIS_Switch one : s_aSwitches)
		{
			if (one && one.IsLookedAt() && !one.GetHint().IsEmpty())
				return one;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the game must not offer its own switches
	static bool IsAnyAlone()
	{
		foreach (RIS_Switch one : s_aSwitches)
		{
			if (one && one.IsAlone())
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! While the player looks around, the game marks the switches that work. It has to know which there are.
	static void AddMarked(notnull array<IEntity> entities)
	{
		foreach (RIS_Switch one : s_aSwitches)
		{
			if (one)
				one.AddMarks(entities);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Adds what the game marks for this switch
	protected void AddMarks(notnull array<IEntity> entities);

	//------------------------------------------------------------------------------------------------
	bool IsLookedAt()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the game must not offer its own switches, because the player looks at something of this one
	bool IsAlone()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the player reads there, empty when it does nothing now
	string GetHint()
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the wheel turns it
	bool IsDial()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return how far the dial is turned, from 0 to 1
	float GetTurned()
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	void Press();

	//------------------------------------------------------------------------------------------------
	//! \param[in] step 1 or -1
	void Turn(int step);

	//------------------------------------------------------------------------------------------------
	void SetHeld(bool isHeld)
	{
		m_bHeld = isHeld;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player holds it, even if they look elsewhere in the meantime
	protected bool IsHeld()
	{
		// Without a player on the seat nobody tells that the key is up
		if (m_bHeld && GetGame().GetInputManager().GetActionValue(USE_ACTION) == 0)
			m_bHeld = false;

		return m_bHeld;
	}
}
