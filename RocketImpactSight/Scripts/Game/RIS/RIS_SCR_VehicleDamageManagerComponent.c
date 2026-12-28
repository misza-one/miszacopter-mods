//! Tells the radar which vehicles there are.
modded class SCR_VehicleDamageManagerComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!System.IsConsoleApp() && !SCR_Global.IsEditMode(owner) && Vehicle.Cast(owner))
			RIS_Radar.Register(owner);
	}
}
