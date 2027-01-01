//! Adds two things to the right-click menu of the map: the rocket target while the player flies a helicopter with unguided
//! rockets, and the point to fly to for both of the crew of an AH-64D.
modded class SCR_MapRadialUI
{
	//------------------------------------------------------------------------------------------------
	override protected void OnControllerTakeControl(SCR_RadialMenuController controller)
	{
		super.OnControllerTakeControl(controller);
		ResourceName imageset;
		string image;
		if (SCR_HelicopterControllerComponent.RIS_FindWithPoints())
		{
			RIS_Target.FindIcon(imageset, image, RIS_PointMarker.ICON);
			SCR_SelectionMenuEntry point = AddRadialEntry(RIS_PointChooser.NAME);
			point.SetIcon(imageset, image);
			point.GetOnPerform().Insert(RIS_SetPoint);
		}

		if (!SCR_HelicopterControllerComponent.RIS_IsSightInUse())
			return;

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

	//------------------------------------------------------------------------------------------------
	protected void RIS_SetPoint(SCR_SelectionMenuEntry entry)
	{
		SCR_HelicopterControllerComponent crew = SCR_HelicopterControllerComponent.RIS_FindWithPoints();
		if (crew)
			RIS_PointChooser.Take(crew, GetMenuWorldPosition());
	}
}
