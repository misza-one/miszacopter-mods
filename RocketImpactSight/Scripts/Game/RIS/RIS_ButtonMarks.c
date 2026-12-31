class RIS_ButtonMarksClass : GenericEntityClass
{
}

//! One switch for each button of a screen, only to be marked by the game while the player looks around. They are used
//! through RIS_ScreenButtons. Their places in the prefab are those of RIS_ScreenFrame.GetMiddle.
class RIS_ButtonMarks : GenericEntity
{
	protected RIS_ScreenButtons m_Buttons;

	//------------------------------------------------------------------------------------------------
	//! \param[in] place middle and axes of the screen in the coordinates of the part
	//! \param[in] name prefab with their places
	static RIS_ButtonMarks Create(notnull IEntity part, vector place[4], notnull RIS_ScreenButtons buttons, ResourceName name)
	{
		Resource prefab = Resource.Load(name);
		if (!prefab || !prefab.IsValid())
			return null;

		RIS_ButtonMarks marks = RIS_ButtonMarks.Cast(GetGame().SpawnEntityPrefabLocal(prefab, part.GetWorld()));
		if (!marks)
			return null;

		part.AddChild(marks, -1);
		marks.SetLocalTransform(place);
		marks.m_Buttons = buttons;
		return marks;
	}

	//------------------------------------------------------------------------------------------------
	bool IsMarked(int button)
	{
		return m_Buttons && m_Buttons.IsUsable(button);
	}
}
