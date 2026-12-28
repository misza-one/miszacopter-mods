//! The list of keys at the edge of the picture would hide the screens the player wants to see.
modded class SCR_AvailableActionsDisplay
{
	//------------------------------------------------------------------------------------------------
	override protected bool CanBeShown(IEntity controlledEntity)
	{
		RIS_ScreenView view = RIS_ScreenView.Get(controlledEntity);
		if (view && view.IsWanted())
			return false;

		return super.CanBeShown(controlledEntity);
	}
}
