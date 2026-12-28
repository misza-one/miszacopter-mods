//! What stands for one vehicle or helicopter on a page with targets.
class RIS_TargetSymbol : Managed
{
	//! The contact or the trace it stands for
	Managed m_Source;
	bool m_bIsHelicopter;

	//! False for what the radar does not see any more, and for how many minutes
	bool m_bIsLive;
	int m_iAge;
	vector m_vColor;

	//! Where the vehicle is in the picture and where its symbol is drawn, in pixels from the upper left corner
	float m_fRealX;
	float m_fRealY;
	float m_fX;
	float m_fY;

	//! Pixels around it that have to stay free
	float m_fRoom;
}
