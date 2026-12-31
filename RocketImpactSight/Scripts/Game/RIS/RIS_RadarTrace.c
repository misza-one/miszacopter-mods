//! Where the radar has seen a vehicle or helicopter last that it does not see any more.
class RIS_RadarTrace : Managed
{
	//! Null when the game has taken it away in the meantime, as a server does with what is far away
	IEntity m_Entity;
	RplId m_Id;
	bool m_bIsHelicopter;
	RIS_ETargetKind m_eKind;
	vector m_vPosition;

	//! World time in seconds at which that was
	float m_fSeen;

	//! Time of the radar at which it could look at that place last, and true when it has not looked there for a while
	float m_fLooked;
	bool m_bLeft;

	//! True when the radar has come back to that place and found nothing there
	bool m_bEmpty;

	//! What the crew takes it for
	RIS_EMark m_eMark;

	//------------------------------------------------------------------------------------------------
	//! \param[in] age seconds since the radar has seen it
	//! \param[in] now world time in seconds
	//! \param[in] time time of the radar in seconds
	void RIS_RadarTrace(notnull RIS_RadarContact contact, float age, float now, float time)
	{
		m_Entity = contact.m_Entity;
		m_Id = contact.m_Id;
		m_bIsHelicopter = contact.m_bIsHelicopter;
		m_eKind = contact.m_eKind;
		m_vPosition = contact.m_vPosition;
		m_fSeen = now - age;
		m_fLooked = time - age;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the contact is the same vehicle
	bool IsSame(notnull RIS_RadarContact contact)
	{
		if (m_Entity)
			return m_Entity == contact.m_Entity;

		return m_Id.IsValid() && m_Id == contact.m_Id;
	}
}
