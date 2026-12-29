//! One vehicle that the crew of a helicopter has marked, as the paper maps of its side show it. Only the server has these.
class RIS_TeamMark
{
	RplId m_Vehicle;

	//! Whose crew has told of it last
	RplId m_Helicopter;

	//! Number of the side that sees it, -1 for everybody in a game without sides
	int m_iSide;

	RIS_EMark m_eMark;

	//! Where the crew has seen it last, when that was in seconds of the world, and what the clock showed
	vector m_vPlace;
	float m_fSeen;
	string m_sClock;

	//! True when it was destroyed and nobody of the crew has seen that
	bool m_bIsWreck;

	//! What the maps show now, null at first
	ref SCR_MapMarkerBase m_Shown;
	vector m_vShown;
	float m_fShown;
}
