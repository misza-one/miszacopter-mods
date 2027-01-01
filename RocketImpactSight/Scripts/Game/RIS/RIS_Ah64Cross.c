//! The line of sight as WCS shows it in the AH-64D: a glowing cross that is a part of the cockpit, always lit, and the
//! same mark once more in its helmet display when the pilot has switched that on. Both go out while the sight draws its
//! own one, so that there are never two and always one. With the whole helmet display of our own that of WCS goes out as a
//! whole, and the action in the cockpit that switches it on and off counts for ours (IsOn). The switch is only borrowed for
//! that: as soon as the helmet is off it stands again as before.
class RIS_Ah64Cross
{
	//! Part of the model name of the cross in the cockpit
	protected static const string PART = "AH64D_Reticle";

	//! The helmet display, and the mark in it
	protected static const string DISPLAY = "WCS_AH64D_HMDManagerComponent";
	protected static const string ROOT = "m_wRoot";
	protected static const string MARK = "LOSReticle";
	protected static const string POWER = "m_bIsOn";

	//! Milliseconds between two searches for the part, it can be missing or come later
	protected static const int SEARCH_INTERVAL = 1000;

	protected IEntity m_Vehicle;
	protected IEntity m_Part;
	protected GenericComponent m_Display;
	protected Widget m_wRoot;
	protected Widget m_wMark;
	protected bool m_bHidden;
	protected int m_iNextSearch;

	//! True after ours was switched on once. Who switches it off then wants it to stay off.
	protected bool m_bStarted;

	//! True while the switch is on only for ours
	protected bool m_bBorrowed;

	//------------------------------------------------------------------------------------------------
	void RIS_Ah64Cross(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		typename type = DISPLAY.ToType();
		if (type)
			m_Display = GenericComponent.Cast(vehicle.FindComponent(type));
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_Ah64Cross()
	{
		Show();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the pilot has the helmet display switched on
	bool IsOn()
	{
		bool isOn;
		if (!m_Display)
			return true;

		int field = RIS_WcsLink.FindField(m_Display.Type(), POWER);
		return field < 0 || !m_Display.Type().GetVariableValue(m_Display, field, isOn) || isOn;
	}

	//------------------------------------------------------------------------------------------------
	//! As the pilot does it with the action in the cockpit. It only counts for this player.
	void Toggle()
	{
		int result;
		if (m_Display && IsThere(m_Vehicle))
			GetGame().GetScriptModule().Call(m_Display, "TogglePower", false, result);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the player wears the helmet, before IsOn. The first time it switches the display on.
	void Borrow()
	{
		if (!m_bStarted)
		{
			m_bStarted = true;
			m_bBorrowed = !IsOn();
			if (m_bBorrowed)
				Toggle();
		}
		else if (m_bBorrowed && !IsOn())
		{
			// The player has used the switch, from now on it is theirs
			m_bBorrowed = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The switch goes back to where it was before the helmet, or stays where the player has put it
	protected void GiveBack()
	{
		if (!m_bStarted || !IsThere(m_Vehicle))
			return;

		if (IsOn())
		{
			m_bStarted = false;
			if (m_bBorrowed)
				Toggle();
		}

		m_bBorrowed = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame, because WCS makes a new helmet display whenever the pilot switches it on
	//! \param[in] isWhole true for everything in the helmet display of WCS, false only for its line of sight
	void Hide(bool isWhole = false)
	{
		m_bHidden = true;
		FindPart();
		if (IsThere(m_Part) && m_Part.GetFlags() & EntityFlags.VISIBLE)
			m_Part.ClearFlags(EntityFlags.VISIBLE, false);

		// WCS sets both visible itself, so they are made transparent
		Widget root = GetRoot();
		if (root != m_wRoot)
		{
			m_wRoot = root;
			m_wMark = root;
			if (root && !isWhole)
				m_wMark = root.FindAnyWidget(MARK);
		}

		if (m_wMark && m_wMark.GetOpacity() > 0)
			m_wMark.SetOpacity(0);
	}

	//------------------------------------------------------------------------------------------------
	//! Give both back, and the switch. When the player leaves the game this is also called for a helicopter that is just being deleted.
	void Show()
	{
		GiveBack();
		if (!m_bHidden)
			return;

		m_bHidden = false;
		if (IsThere(m_Part))
			m_Part.SetFlags(EntityFlags.VISIBLE, false);

		if (m_wMark && GetRoot() == m_wRoot)
			m_wMark.SetOpacity(1);

		m_wRoot = null;
		m_wMark = null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false also for one that is not empty yet, but only says "Entity is already deleted"
	protected bool IsThere(IEntity entity)
	{
		return entity && !entity.IsDeleted();
	}

	//------------------------------------------------------------------------------------------------
	protected void FindPart()
	{
		int now = System.GetTickCount();
		if (IsThere(m_Part) || !IsThere(m_Vehicle) || now < m_iNextSearch)
			return;

		m_Part = null;
		m_iNextSearch = now + SEARCH_INTERVAL;
		array<IEntity> parts = RIS_Screen.FindParts(m_Vehicle, {PART});
		if (!parts.IsEmpty())
			m_Part = parts[0];
	}

	//------------------------------------------------------------------------------------------------
	//! \return null while the helmet display of WCS is off
	protected Widget GetRoot()
	{
		if (!m_Display || !IsThere(m_Vehicle))
			return null;

		Widget root;
		int field = RIS_WcsLink.FindField(m_Display.Type(), ROOT);
		if (field < 0 || !m_Display.Type().GetVariableValue(m_Display, field, root))
			return null;

		return root;
	}
}
