class RIS_ButtonMarksClass : GenericEntityClass
{
}

//! One switch for each button of a screen, only to be marked by the game while the player looks around. They are used
//! through RIS_ScreenButtons. Their places in the prefab are those of RIS_ScreenButtons.GetMiddle.
class RIS_ButtonMarks : GenericEntity
{
	protected static const ResourceName PREFAB = "{6469A303B934B00D}Prefabs/RIS_ButtonMarks.et";

	protected RIS_ScreenButtons m_Buttons;

	//------------------------------------------------------------------------------------------------
	//! \param[in] place middle and axes of the screen in the coordinates of the part
	static RIS_ButtonMarks Create(notnull IEntity part, vector place[4], notnull RIS_ScreenButtons buttons)
	{
		Resource prefab = Resource.Load(PREFAB);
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
