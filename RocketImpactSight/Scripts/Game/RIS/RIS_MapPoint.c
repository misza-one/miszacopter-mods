//! One thing from the paper map of the player, for the map of the screens.
class RIS_MapPoint
{
	RIS_EMapLayer m_eLayer;
	vector m_vPosition;

	//! The picture the paper map shows, both empty when it has none
	ResourceName m_sImages;
	string m_sImage;

	//! The same pictures as a dark edge, empty without one
	ResourceName m_sEdges;

	//! Degrees by which that is turned, clockwise
	float m_fTurn;

	//! Height of that picture as a part of its width
	float m_fRatio = 1;

	//! What a military symbol is made of (EMilitarySymbolIdentity and so on), the first -1 when it is none, and its colour
	int m_iIdentity = -1;
	int m_iDimension;
	int m_iIcons;
	ref Color m_Tint;

	//! Parts of the width of the screen
	float m_fSize;

	vector m_vColor;
	string m_sText;

	//! The vehicle that the crew of another helicopter has marked, not valid for any other mark, and true when it is hostile to them
	RplId m_Vehicle = RplId.Invalid();
	bool m_bIsHostile;
}
