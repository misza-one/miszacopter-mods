//! What the helmet display of the AH-64D shows, in the units the real one has. RIS_IhadssReader fills it out of the game, and
//! RIS_IhadssSymbols draws it. Places are pixels on a 1080p screen from its middle, to the right and down.
class RIS_IhadssData
{
	//! Which of the pictures of the real one it is
	RIS_EIhadssPicture m_ePicture;

	//! Degrees; the bank is positive to the right
	float m_fHeading;
	float m_fPitch;
	float m_fBank;

	//! Knots through the air, and over the ground: to the right and ahead of the nose
	float m_fSpeed;
	float m_fRight;
	float m_fAhead;

	//! Feet above the ground and above the sea, and feet a minute
	float m_fHeight;
	float m_fSea;
	float m_fClimb;

	//! Degrees from the nose to where the helicopter moves through the air, positive to the right. Not known when it is slow.
	bool m_bSlips;
	float m_fSlip;

	//! Where the helmet and the camera of the gunner look: degrees to the right of the nose and above it
	float m_fHeadRight;
	float m_fHeadUp;
	bool m_bCamera;
	float m_fCameraRight;
	float m_fCameraUp;

	//! What lies on the world. Without the first one of each it is not to be drawn.
	bool m_bNose;
	vector m_vNose;
	bool m_bPath;
	vector m_vPath;

	//! Where the rockets come down, whole when they may leave
	bool m_bImpact;
	vector m_vImpact;
	bool m_bWhole;

	//! The target of the crew. When it is out of view its place only tells to which side the head has to turn.
	bool m_bTarget;
	bool m_bTargetInView;
	vector m_vTarget;

	//! Where to put the cursor for a target that moves
	bool m_bAim;
	vector m_vAim;

	//! Not in the view of the screens, where it would only lie between them
	bool m_bLineOfSight;

	//! True while left Shift + H has taken away what belongs only to flying
	bool m_bLess;

	//! True while the automatic hover holds speed and height: a frame around both numbers
	bool m_bHolds;

	//! A heading marked below the scale: that with which the hover began, or that to the point to fly to
	bool m_bWanted;
	float m_fWanted;

	//! Knots that the speed over the ground gains in a second, to the right and ahead of the nose
	bool m_bPush;
	float m_fPushRight;
	float m_fPushAhead;

	//! Feet to where the automatic hover began, to the right and ahead of the nose
	bool m_bBegan;
	float m_fBeganRight;
	float m_fBeganAhead;

	//! The point of the map the pilot flies to: its number, empty without one, how far it is, or its name while it is new, the time
	//! to there, empty while the helicopter is too slow to tell, and the place of it while that is in view
	string m_sPoint;
	string m_sPointRange;
	string m_sPointTime;
	bool m_bPointInView;
	vector m_vPoint;

	//! Only for the gunner: where the pilot looks, degrees to the right of the nose. And the screens before the seat, on which nothing
	//! may be drawn: left, top, right and bottom of each.
	bool m_bPilot;
	float m_fPilot;
	ref array<float> m_aScreens = {};

	//! What the head of an infrared missile does: 0 it is off, 1 it searches, 2 it has found something and waits for the key, 3 it
	//! holds that. And where it looks.
	int m_iSeeker;
	vector m_vSeeker;

	//! The words of the lower window, empty ones are not drawn: the sight, what is wrong with it, the distance, the weapon of the
	//! gunner, what the target was chosen with, the own weapon, and why it does not fire
	string m_sSight;
	string m_sStatus;
	string m_sRange;
	string m_sOther;
	string m_sSource;
	string m_sWeapon;
	string m_sReason;
}
