//! The number by which all games of a server know a target. That of a vehicle is its own. Anything else that stands on the
//! ground has none, but its network component does.
class RIS_NetworkNumber
{
	//------------------------------------------------------------------------------------------------
	//! \return the same number in every game, an invalid one when the others do not know the entity
	static RplId Get(IEntity entity)
	{
		RplId id = RplId.Invalid();
		if (!entity)
			return id;

		id = Replication.FindItemId(entity);
		if (id.IsValid())
			return id;

		RplComponent network = RplComponent.Cast(entity.FindComponent(RplComponent));
		if (network)
			id = network.Id();

		return id;
	}

	//------------------------------------------------------------------------------------------------
	//! \return null when the entity is not in this game
	static IEntity Find(RplId id)
	{
		if (!id.IsValid())
			return null;

		Managed item = Replication.FindItem(id);
		IEntity entity = IEntity.Cast(item);
		if (entity)
			return entity;

		RplComponent network = RplComponent.Cast(item);
		if (network)
			return network.GetEntity();

		return null;
	}
}
