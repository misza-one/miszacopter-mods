//! What the pages of the screens in the cockpit can show, the same for all of them.
class RIS_ScreenState : Managed
{
	IEntity m_Vehicle;

	//! Null without a radar
	RIS_Radar m_Radar;

	//! Null without a gunner's camera
	ref RIS_GunnerCamera m_Gunner;
	ref RIS_WcsDefence m_Defence;
	ref RIS_FlightData m_Flight = new RIS_FlightData();

	//! What the player has selected to fire and how much of it is left, and how it is fired, in the letters of RIS_Strokes
	string m_sWeapon;
	string m_sFireMode;

	//! All that is known of it, null for the gunner of a Ka-52 and while there is no sight
	RIS_SightState m_Selected;

	//! True on the seat of a gunner who has screens of their own, as in the AH-64D
	bool m_bIsGunner;

	//! Time of day
	string m_sClock;

	//! Where the player looks from, and the unit vector to where they look
	vector m_vEye;
	vector m_vLook;

	//! True while the player has chosen to look at the screens
	bool m_bAtScreens;

	//! World time, and what has passed since the last frame, in seconds
	float m_fTime;
	float m_fPassed;

	//! Brightness the screens should have, and 1 by day, 0 at night
	float m_fLight;
	float m_fDay;

	//! What the player has chosen for the brightness, from 0 to 10, and when they have changed it
	int m_iKnob = -1;
	float m_fKnobTurned = -100;
}
