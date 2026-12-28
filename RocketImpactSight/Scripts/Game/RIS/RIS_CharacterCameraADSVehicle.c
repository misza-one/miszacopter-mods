//! The gunner's camera. It sits on the turret, but the gun of the turret has to point higher than the gunner looks,
//! and beside a target that drives. This takes the difference out of the picture again.
//! WCS does that for its own correction in OnUpdate, but the game calls it only for every second picture or so: while
//! the turret moves, all the others jump. OnAfterCameraUpdate belongs to every picture.
modded class CharacterCameraADSVehicle
{
	//! Correction of WCS that the last OnUpdate has taken out, degrees to the right and up
	protected vector m_vRIS_Known;

	//------------------------------------------------------------------------------------------------
	override void OnUpdate(float pDt, out ScriptedCameraItemResult pOutResult)
	{
		super.OnUpdate(pDt, pOutResult);
		m_vRIS_Known = RIS_SightLine.GetWcsCorrection(m_TurretController);
		RIS_ScreenView view = RIS_ScreenView.Get(m_OwnerCharacter);
		if (view)
			pOutResult.m_fFOV = view.GetView(pOutResult.m_fFOV);
	}

	//------------------------------------------------------------------------------------------------
	override void OnAfterCameraUpdate(float pDt, bool pIsKeyframe, inout vector transformMS[4])
	{
		super.OnAfterCameraUpdate(pDt, pIsKeyframe, transformMS);
		RIS_ScreenView view = RIS_ScreenView.Get(m_OwnerCharacter);
		if (view && m_OwnerVehicle)
		{
			vector space[4];
			if (m_CameraSlot)
				m_CameraSlot.GetWorldTransform(space);
			else
				m_OwnerCharacter.GetWorldTransform(space);

			bool isFree = m_OwnerCharacter.GetCharacterController().IsFreeLookEnabled();
			view.Turn(m_OwnerVehicle.GetRootParent(), space, m_CharacterHeadAimingComponent.GetLookAngles(), isFree, true, pDt, transformMS);
		}

		if (!m_TurretController || !m_TurretController.GetTurretComponent())
			return;

		vector correction = RIS_SightLine.GetCorrection(m_TurretController);
		if (correction == vector.Zero && m_vRIS_Known == vector.Zero)
			return;

		// Back to where the turret points, and from there to where the gunner looks
		vector known[3], turret[3], back[3];
		Math3D.AnglesToMatrix(Vector(-m_vRIS_Known[0], -m_vRIS_Known[1], 0), known);
		Math3D.MatrixGetInverse3(known, back);
		for (int i = 0; i < 3; i++)
			turret[i] = transformMS[i];

		vector camera[3];
		Math3D.MatrixMultiply3(turret, back, camera);
		for (int i = 0; i < 3; i++)
			transformMS[i] = camera[i];

		RIS_SightLine.TakeOut(transformMS, m_TurretController, correction);
	}
}
