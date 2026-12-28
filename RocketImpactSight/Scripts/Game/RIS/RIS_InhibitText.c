//! What the fire lock tells in the gunner's sight of the AH-64D and the AH-1. It stands where the real sight says why the
//! weapon does not fire, and so does WCS when the gun cannot turn far enough. That goes first.
class RIS_InhibitText
{
	protected static const string FIELD = "WeaponInhibit";

	protected TextWidget m_wField;
	protected string m_sShown;

	//------------------------------------------------------------------------------------------------
	void Show(string word)
	{
		if (!m_wField)
		{
			m_sShown = string.Empty;
			m_wField = TextWidget.Cast(GetGame().GetWorkspace().FindAnyWidget(FIELD));
		}

		if (!m_wField || (word == m_sShown && word.IsEmpty()))
			return;

		// WCS writes only when its own words change, they stay until then
		string found = m_wField.GetText();
		if (m_wField.IsVisible() && !found.IsEmpty() && found != m_sShown)
		{
			m_sShown = string.Empty;
			return;
		}

		m_sShown = word;
		m_wField.SetText(word);
		m_wField.SetVisible(!word.IsEmpty());
	}
}
