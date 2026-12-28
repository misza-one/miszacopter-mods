class RIS_FrameEntityClass : GenericEntityClass
{
}

//! Tells somebody when a frame begins and when it is ready. The game moves the helicopter in between, and the
//! camera only after both. So the camera fits the cockpit at the beginning, and the helicopter stands where the
//! player will see it at the end.
class RIS_FrameEntity : GenericEntity
{
	RIS_FrameUser m_User;

	//------------------------------------------------------------------------------------------------
	void RIS_FrameEntity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.FRAME | EntityEvent.POSTFRAME);
		SetFlags(EntityFlags.ACTIVE, false);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (m_User)
			m_User.Look();
	}

	//------------------------------------------------------------------------------------------------
	override void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (m_User)
			m_User.Draw();
	}
}
