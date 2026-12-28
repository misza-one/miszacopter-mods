//! The distance in the gunner's sights of WCS. They only know what was measured with their key, here the laser measures
//! all the time.
class RIS_RangeText
{
	//! What became of the last measurement, every sight has it, and the distance itself
	protected static const string STATUS = "RangeStatus";
	protected static const string KILOMETRES = "KA52Range";
	protected static const string METRES = "Range";
	protected static const string TADS = "TADSRange";

	//! Text of WCS for metres, in the language of the player
	protected static const string METRES_FORMAT = "#WCS_Armament-Sight_ValueMetres";
	protected static const string NO_KILOMETRES = "--.--";
	protected static const string NO_METRES = "—";
	protected static const string NO_TADS = "----";

	protected TextWidget m_wStatus;
	protected TextWidget m_wKilometres;
	protected TextWidget m_wMetres;
	protected TextWidget m_wTads;

	//------------------------------------------------------------------------------------------------
	//! \param[in] range metres, -1 when there is none
	void Show(float range)
	{
		// WCS makes a new picture every time the gunner looks through the camera
		if (!m_wStatus)
			Find();

		if (m_wStatus)
			m_wStatus.SetText(string.Empty);

		if (m_wKilometres && range > 0)
			m_wKilometres.SetText((range * 0.001).ToString(-1, 2));
		else if (m_wKilometres)
			m_wKilometres.SetText(NO_KILOMETRES);

		string number;
		if (range > 0)
		{
			int metres = Math.Round(range);
			number = metres.ToString();
		}

		if (m_wTads && range > 0)
			m_wTads.SetText(number);
		else if (m_wTads)
			m_wTads.SetText(NO_TADS);

		if (m_wMetres && range > 0)
			m_wMetres.SetTextFormat(METRES_FORMAT, number);
		else if (m_wMetres)
			m_wMetres.SetTextFormat(METRES_FORMAT, NO_METRES);
	}

	//------------------------------------------------------------------------------------------------
	protected void Find()
	{
		m_wKilometres = null;
		m_wMetres = null;
		m_wTads = null;
		m_wStatus = TextWidget.Cast(GetGame().GetWorkspace().FindAnyWidget(STATUS));
		Widget part = m_wStatus;
		while (part && !m_wKilometres && !m_wMetres && !m_wTads)
		{
			m_wKilometres = TextWidget.Cast(part.FindAnyWidget(KILOMETRES));
			m_wMetres = TextWidget.Cast(part.FindAnyWidget(METRES));
			m_wTads = TextWidget.Cast(part.FindAnyWidget(TADS));
			part = part.GetParent();
		}
	}
}
