//! The own weapons of a helicopter shake the view of its pilot so much that the sight cannot be read. While the
//! player flies with the sight only a part of that is left. Hits from outside shake as hard as ever.
modded class SCR_CameraShakeManagerComponent
{
	//! Part of the shaking by the own weapons that is left
	protected static const float RIS_SHAKE_PART = 0.25;

	//! True while a hit shakes the player
	static bool s_bRIS_Hit;

	//------------------------------------------------------------------------------------------------
	override void DoAddCameraShake(float linearMagnitude = 1.0, float angularMagnitude = 1.0, float inTime = 0.01, float sustainTime = 0.1, float outTime = 0.24)
	{
		if (!s_bRIS_Hit && RIS_ImpactSight.IsPilotServed())
		{
			linearMagnitude *= RIS_SHAKE_PART;
			angularMagnitude *= RIS_SHAKE_PART;
		}

		super.DoAddCameraShake(linearMagnitude, angularMagnitude, inTime, sustainTime, outTime);
	}
}
