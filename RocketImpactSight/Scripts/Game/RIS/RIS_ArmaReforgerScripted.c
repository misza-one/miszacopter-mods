//! Before a world goes away the picture has to be as the player has set it
modded class ArmaReforgerScripted
{
	//------------------------------------------------------------------------------------------------
	override void OnGameEnd()
	{
		RIS_ZoomRelief.End();
		super.OnGameEnd();
	}
}
