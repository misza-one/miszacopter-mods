//! Connection to the helmet display of the Ka-52, which WCS draws over the whole screen: where the gunner looks,
//! how far the gun can turn, and the flight data once more. It makes room for the head-up display. What does
//! not move with the world goes out while the pilot looks through a glass that fills much of the view, and
//! without a gunner the marks for the gunner's direction go out, which then only point straight ahead.
class RIS_Ka52Helmet
{
	protected static const string DISPLAY = "WCS_KA52_HMDManagerComponent";
	protected static const string ROOT = "m_wRoot";
	protected static const string GUNNER = "m_GunnerSlot";

	//! Its widgets lie in these, and these of them show the gunner's direction
	protected static const string GROUPS = "HMDCanvas|Instruments|GunInstruments";
	protected static ref array<string> s_aGroups;
	protected static const string CUES = "OpticCue|GunCue|CueLeft|CueRight|CueUp|CueDown";
	protected static ref array<string> s_aCues;

	protected GenericComponent m_Display;
	protected Widget m_wRoot;
	protected bool m_bInstruments = true;
	protected bool m_bCues = true;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetGroups()
	{
		if (!s_aGroups)
			s_aGroups = RIS_Table.Split(GROUPS);

		return s_aGroups;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetCues()
	{
		if (!s_aCues)
			s_aCues = RIS_Table.Split(CUES);

		return s_aCues;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_Ka52Helmet(notnull IEntity vehicle)
	{
		typename type = DISPLAY.ToType();
		if (type)
			m_Display = GenericComponent.Cast(vehicle.FindComponent(type));
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the pilot has it switched on
	bool IsOn()
	{
		return GetRoot() != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] isCovered true while the pilot looks through a glass that fills much of the view
	void Update(bool isCovered)
	{
		Widget root = GetRoot();
		if (!root)
		{
			m_wRoot = null;
			return;
		}

		BaseCompartmentSlot gunner;
		int field = RIS_WcsLink.FindField(m_Display.Type(), GUNNER);
		if (field >= 0)
			m_Display.Type().GetVariableValue(m_Display, field, gunner);

		Set(root, !isCovered, gunner && gunner.GetOccupant());
	}

	//------------------------------------------------------------------------------------------------
	//! Give everything back
	void Release()
	{
		Widget root = GetRoot();
		if (root && root == m_wRoot)
			Set(root, true, true);

		m_wRoot = null;
	}

	//------------------------------------------------------------------------------------------------
	protected Widget GetRoot()
	{
		if (!m_Display)
			return null;

		Widget root;
		int field = RIS_WcsLink.FindField(m_Display.Type(), ROOT);
		if (field < 0 || !m_Display.Type().GetVariableValue(m_Display, field, root))
			return null;

		return root;
	}

	//------------------------------------------------------------------------------------------------
	protected void Set(notnull Widget root, bool instruments, bool cues)
	{
		if (root == m_wRoot && instruments == m_bInstruments && cues == m_bCues)
			return;

		m_wRoot = root;
		m_bInstruments = instruments;
		m_bCues = cues;
		foreach (string group : GetGroups())
		{
			Widget parent = root.FindAnyWidget(group);
			if (!parent)
				continue;

			Widget child = parent.GetChildren();
			while (child)
			{
				string name = child.GetName();
				if (GetCues().Contains(name))
					child.SetOpacity(GetOpacity(cues));
				else if (!GetGroups().Contains(name))
					child.SetOpacity(GetOpacity(instruments));

				child = child.GetSibling();
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected float GetOpacity(bool visible)
	{
		if (visible)
			return 1;

		return 0;
	}
}
