//! What one of the crew has chosen, as the player's own game follows it: a vehicle, or a place on the ground. The pilot has
//! one and the gunner has one, and neither changes that of the other.
class RIS_CrewTarget : Managed
{
	//! Seconds without a look after which it counts as hidden
	static const float HIDDEN_TIME = 0.6;

	RIS_ESeat m_eSeat;

	//! Null for a place, and without a target
	ref RIS_RadarContact m_Contact;

	//! The place on the ground that is the target instead
	vector m_vPlace;
	bool m_bHasPlace;

	//! Where that is now, because the gunner's camera can follow somebody who walks
	vector m_vPlaceNow;

	//! What it was chosen with, and a number that is higher for every new target, whoever has taken it
	RIS_ETargetSource m_eSource;
	int m_iNumber;

	//! When the gunner's camera has last followed the place, and when the camera in the nose has last seen the vehicle, in
	//! the time of the radar
	float m_fFollowed;
	float m_fWatched;

	//------------------------------------------------------------------------------------------------
	void RIS_CrewTarget(RIS_ESeat seat)
	{
		m_eSeat = seat;
	}

	//------------------------------------------------------------------------------------------------
	bool IsEmpty()
	{
		return !m_Contact && !m_bHasPlace;
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		m_Contact = null;
		m_bHasPlace = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when both are the same vehicle or the same place
	bool IsSame(notnull RIS_CrewTarget other)
	{
		if (m_Contact || other.m_Contact)
			return m_Contact == other.m_Contact;

		return m_bHasPlace && other.m_bHasPlace && other.IsPlace(m_vPlace);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that place is the target
	bool IsPlace(vector place)
	{
		return m_bHasPlace && vector.DistanceXZ(place, m_vPlace) < RIS_Radar.SAME_PLACE;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] time time of the radar in seconds
	//! \return true while the radar only guesses where it is
	bool IsHidden(float time)
	{
		return m_Contact && time - m_Contact.m_fSeen > HIDDEN_TIME;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] time time of the radar in seconds
	//! \param[out] position middle of the vehicle, or where it should be while something hides it
	//! \return the vehicle, null when it is none
	RIS_RadarContact GetVehicle(float time, out vector position)
	{
		if (!m_Contact || !m_Contact.m_Entity)
			return null;

		if (IsHidden(time))
			position = m_Contact.Guess(time);
		else
			position = RIS_Radar.GetMiddle(m_Contact.m_Entity);

		return m_Contact;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] time time of the radar in seconds
	//! \param[out] position the vehicle or, while something hides it, where it should be, or the place
	//! \return false without a target
	bool GetAim(float time, out vector position)
	{
		if (GetVehicle(time, position))
			return true;

		position = m_vPlaceNow;
		return m_bHasPlace;
	}
}
