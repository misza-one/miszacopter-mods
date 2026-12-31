//! A radar on the page that warns of them, also for some seconds after it has gone.
class RIS_AseSign : Managed
{
	vector m_vPlace;

	//! What the warner calls it: 3 for the S-125, HK for the HAWK, S for a radar alone
	string m_sCode;

	//! World time in seconds
	float m_fBegun;
	float m_fHeard;
	bool m_bMissile;
}
