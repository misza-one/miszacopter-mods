//! Tells the shaking by hits from the shaking by the own weapons.
modded class BaseCompartmentSlot
{
	//------------------------------------------------------------------------------------------------
	override void ScreenShakeOccupant(float damage)
	{
		SCR_CameraShakeManagerComponent.s_bRIS_Hit = true;
		super.ScreenShakeOccupant(damage);
		SCR_CameraShakeManagerComponent.s_bRIS_Hit = false;
	}
}
