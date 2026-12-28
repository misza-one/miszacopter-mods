//! Presses the switch that the player looks at. It works only for the player who does it.
class RIS_ScreenButtonAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	//! \return true when this action turns dials instead
	protected bool IsForDials()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		RIS_Switch pressed = RIS_Switch.Cast(GetOwner());
		if (pressed)
			outName = pressed.GetHint();

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		RIS_Switch pressed = RIS_Switch.Cast(GetOwner());
		return pressed && pressed.IsDial() == IsForDials() && !pressed.GetHint().IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RIS_Switch pressed = RIS_Switch.Cast(pOwnerEntity);
		if (pressed)
			pressed.Press();
	}
}
