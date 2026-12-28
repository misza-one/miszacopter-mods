//! What the seeker of the selected infrared missile does.
class RIS_Seeker
{
	//! True after the pilot has switched the seeker on
	bool m_bRuns;

	//! True when it has found something warm, and true when it has locked that
	bool m_bSees;
	bool m_bLocked;

	//! Direction it looks in before it has locked anything
	vector m_vAxis;

	//! Where the warm thing is
	vector m_vTarget;
}
