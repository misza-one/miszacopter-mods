//! The eyes of the pilot, and of a gunner whose seat is no turret. RIS_ScreenView turns them to the screens.
modded class CharacterCamera1stPersonVehicle
{
	//------------------------------------------------------------------------------------------------
	override void OnUpdate(float pDt, out ScriptedCameraItemResult pOutResult)
	{
		super.OnUpdate(pDt, pOutResult);
		RIS_ScreenView view = RIS_ScreenView.Get(m_OwnerCharacter);
		if (view)
			pOutResult.m_fFOV = view.GetView(pOutResult.m_fFOV);
	}

	//------------------------------------------------------------------------------------------------
	override void OnAfterCameraUpdate(float pDt, bool pIsKeyframe, inout vector transformMS[4])
	{
		super.OnAfterCameraUpdate(pDt, pIsKeyframe, transformMS);
		RIS_TurnToScreens(m_OwnerVehicle, pDt, transformMS);
	}
}

modded class CharacterCamera1stPersonTurret
{
	//------------------------------------------------------------------------------------------------
	override void OnUpdate(float pDt, out ScriptedCameraItemResult pOutResult)
	{
		super.OnUpdate(pDt, pOutResult);
		RIS_ScreenView view = RIS_ScreenView.Get(m_OwnerCharacter);
		if (view)
			pOutResult.m_fFOV = view.GetView(pOutResult.m_fFOV);
	}

	//------------------------------------------------------------------------------------------------
	override void OnAfterCameraUpdate(float pDt, bool pIsKeyframe, inout vector transformMS[4])
	{
		super.OnAfterCameraUpdate(pDt, pIsKeyframe, transformMS);
		RIS_TurnToScreens(m_OwnerVehicle, pDt, transformMS);
	}
}

modded class CharacterCamera1stPerson
{
	//------------------------------------------------------------------------------------------------
	protected void RIS_TurnToScreens(IEntity vehicle, float passed, inout vector transformMS[4])
	{
		RIS_ScreenView view = RIS_ScreenView.Get(m_OwnerCharacter);
		if (!view || !vehicle || m_bCameraTransition)
			return;

		CharacterControllerComponent controller = m_OwnerCharacter.GetCharacterController();
		TurretControllerComponent turret;
		if (m_pCompartmentAccess && m_pCompartmentAccess.GetCompartment())
			turret = TurretControllerComponent.Cast(m_pCompartmentAccess.GetCompartment().GetController());

		bool isFree = controller.IsFreeLookEnabled() || controller.IsTrackIREnabled() || turret && turret.GetCanAimOnlyInADS();
		vector space[4];
		m_OwnerCharacter.GetWorldTransform(space);
		view.Turn(vehicle.GetRootParent(), space, m_CharacterHeadAimingComponent.GetLookAngles(), isFree, false, passed, transformMS);
	}
}
