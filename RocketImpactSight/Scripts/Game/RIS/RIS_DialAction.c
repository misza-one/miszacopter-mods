//! Turns a dial: the player holds the key and turns the mouse wheel, as with the game's own knobs. Buttons that change
//! something by one step do that at once, too.
class RIS_DialAction : RIS_ScreenButtonAction
{
	protected static const string WHEEL_ACTION = "SelectAction";

	//------------------------------------------------------------------------------------------------
	override protected bool IsForDials()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void OnActionStart(IEntity pUserEntity)
	{
		RIS_Switch dial = RIS_Switch.Cast(GetOwner());
		if (!dial || pUserEntity != SCR_PlayerController.GetLocalControlledEntity())
			return;

		dial.SetHeld(true);
		dial.Press();
		GetGame().GetInputManager().AddActionListener(WHEEL_ACTION, EActionTrigger.VALUE, OnWheel);
	}

	//------------------------------------------------------------------------------------------------
	override void OnActionCanceled(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GetGame().GetInputManager().RemoveActionListener(WHEEL_ACTION, EActionTrigger.VALUE, OnWheel);
		RIS_Switch dial = RIS_Switch.Cast(pOwnerEntity);
		if (dial)
			dial.SetHeld(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnWheel(float value)
	{
		RIS_Switch dial = RIS_Switch.Cast(GetOwner());
		if (value == 0 || !dial)
			return;

		if (value > 0)
			dial.Turn(1);
		else
			dial.Turn(-1);
	}

	//------------------------------------------------------------------------------------------------
	override float GetActionProgressScript(float fProgress, float timeSlice)
	{
		RIS_Switch dial = RIS_Switch.Cast(GetOwner());
		if (!dial)
			return 0;

		return dial.GetTurned();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
	}
}
