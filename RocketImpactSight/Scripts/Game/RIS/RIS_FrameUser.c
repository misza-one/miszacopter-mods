//! Draws something for the player in every frame.
class RIS_FrameUser : Managed
{
	//! Calls Look and Draw
	protected RIS_FrameEntity m_Frame;

	//------------------------------------------------------------------------------------------------
	void ~RIS_FrameUser()
	{
		if (m_Frame)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Frame);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called once before the first picture, more often does no harm
	protected void StartFrames(notnull BaseWorld world)
	{
		if (m_Frame)
			return;

		m_Frame = RIS_FrameEntity.Cast(GetGame().SpawnEntity(RIS_FrameEntity, world));
		if (m_Frame)
			m_Frame.m_User = this;
	}

	//------------------------------------------------------------------------------------------------
	//! At the beginning of the frame, while the camera still fits the helicopter
	void Look();

	//------------------------------------------------------------------------------------------------
	//! At the end of the frame, with the helicopter where the player will see it
	void Draw();
}
