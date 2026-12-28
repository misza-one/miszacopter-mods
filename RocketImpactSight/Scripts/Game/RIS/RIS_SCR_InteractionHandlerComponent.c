//! In a vehicle the game offers and marks only the switches of the vehicle itself. While the player looks at one of this
//! mod's switches it offers only that one, and while they look around it marks these, too.
modded class SCR_InteractionHandlerComponent
{
	//------------------------------------------------------------------------------------------------
	override protected void HandleOverride(notnull ChimeraCharacter character)
	{
		super.HandleOverride(character);

		if (!character.IsInVehicle())
			return;

		RIS_Switch.AddMarked(m_aCollectedNearbyEntities);
		RIS_Switch looked = RIS_Switch.GetLookedAt();
		if (GetManualCollectionOverride() || !looked && !RIS_Switch.IsAnyAlone())
			return;

		if (looked)
			m_aCollectedEntities.Insert(looked);

		SetManualCollectionOverride(true);
	}
}
