//! What the seeker of the selected infrared missile does.
class RIS_Seeker
{
	//! True after the pilot has switched the seeker on
	bool m_bRuns;

	//! True when it has found something warm, and true when it has locked that
	bool m_bSees;
	bool m_bLocked;

	//! True while it waits for the pilot to confirm what it has found. On a server the place of that is not known (m_bSees).
	bool m_bWaits;

	//! Direction it looks in before it has locked anything
	vector m_vAxis;

	//! Where the warm thing is
	vector m_vTarget;
}
