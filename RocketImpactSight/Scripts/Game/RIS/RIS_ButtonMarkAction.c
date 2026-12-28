//! Lets the game mark one button of a screen. It does nothing itself.
class RIS_ButtonMarkAction : ScriptedUserAction
{
	[Attribute("0", desc: "Number of the button in RIS_ScreenButtons")]
	protected int m_iButton;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		RIS_ButtonMarks marks = RIS_ButtonMarks.Cast(GetOwner());
		return marks && marks.IsMarked(m_iButton);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}
