//! Tells the helmet displays of the AH-64D where the camera of the coming picture is. At the end of a frame the game still gives the
//! camera of the last picture, and everything that lies on the world would be one frame behind as soon as the head or the
//! helicopter turns.
modded class SCR_CharacterCameraHandlerComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnAfterCameraUpdate(float pDt, bool pIsKeyframe, inout vector transformMS[4], inout vector transformWS[4])
	{
		super.OnAfterCameraUpdate(pDt, pIsKeyframe, transformMS, transformWS);

		// The call for a key frame is about a later moment, not about the picture that comes now
		bool isPilot = RIS_Ah64Display.IsWaiting();
		if (pIsKeyframe || !isPilot && !RIS_GunnerHelmet.IsWaiting() || GetOwner() != SCR_PlayerController.GetLocalControlledEntity())
			return;

		// What stands in transformWS has none of the changes that were made to transformMS
		vector body[4], camera[4];
		GetOwner().GetWorldTransform(body);
		Math3D.MatrixMultiply4(body, transformMS, camera);
		if (isPilot)
			RIS_Ah64Display.DrawBefore(camera);
		else
			RIS_GunnerHelmet.DrawBefore(camera);
	}
}
