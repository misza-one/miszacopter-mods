//! Adds the rocket target to the right-click menu of the map while the player flies a helicopter
//! with unguided rockets.
modded class SCR_MapRadialUI
{
	//------------------------------------------------------------------------------------------------
	override protected void OnControllerTakeControl(SCR_RadialMenuController controller)
	{
		super.OnControllerTakeControl(controller);

		if (!SCR_HelicopterControllerComponent.RIS_IsSightInUse())
			return;

		ResourceName imageset;
		string image;
		RIS_Target.FindIcon(imageset, image);
		SCR_SelectionMenuEntry entry = AddRadialEntry(RIS_Target.NAME);
		entry.SetIcon(imageset, image);
		entry.GetOnPerform().Insert(RIS_SetTarget);
	}

	//------------------------------------------------------------------------------------------------
	protected void RIS_SetTarget(SCR_SelectionMenuEntry entry)
	{
		RIS_Target.Set(GetMenuWorldPosition());
	}
}
