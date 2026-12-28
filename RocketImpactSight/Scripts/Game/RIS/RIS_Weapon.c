//! A weapon of the pilot: where it is on the helicopter, and what it fires.
class RIS_Weapon
{
	//! Average launch point and direction, in the vehicle's own coordinates
	vector m_vLocalPosition;
	vector m_vLocalDirection;
	ref RIS_RocketParams m_Params;

	//! Prefab of the gun, empty for rockets
	ResourceName m_sPrefab;

	//! Shells that are left in a gun
	int m_iRounds;

	//! False when everything is fired. The sight goes on with the last values then.
	bool m_bLoaded;

	//------------------------------------------------------------------------------------------------
	//! Look at the whole vehicle again
	//! \return false when the weapon is not there, or has had nothing to fire since the pilot sat down
	bool Scan(notnull IEntity vehicle)
	{
		return false;
	}
}
