class RIS_BrightnessKnobClass : RIS_SwitchClass
{
}

//! The knob for the brightness on the sight of the helicopter, where the real one has it
class RIS_BrightnessKnob : RIS_Switch
{
	protected static const ResourceName PREFAB = "{6469A303B934B00E}Prefabs/RIS_BrightnessKnob.et";

	//! Metres from which a hand can reach it, and how far beside it the player may look
	protected static const float REACH = 1.5;
	protected static const float BESIDE = 0.018;

	protected bool m_bLookedAt;

	//------------------------------------------------------------------------------------------------
	//! \param[in] part where it is, with the name of a bone near it
	//! \param[in] offset metres from the bone in the coordinates of the part
	static RIS_BrightnessKnob Create(notnull IEntity part, string bone, vector offset)
	{
		vector place[4];
		Animation animation = part.GetAnimation();
		if (!animation || !animation.GetBoneMatrix(animation.GetBoneIndex(bone), place))
			return null;

		Resource prefab = Resource.Load(PREFAB);
		if (!prefab || !prefab.IsValid())
			return null;

		RIS_BrightnessKnob knob = RIS_BrightnessKnob.Cast(GetGame().SpawnEntityPrefabLocal(prefab, part.GetWorld()));
		if (!knob)
			return null;

		offset = offset + place[3];
		Math3D.MatrixIdentity4(place);
		place[3] = offset;
		part.AddChild(knob, -1);
		knob.SetLocalTransform(place);
		return knob;
	}

	//------------------------------------------------------------------------------------------------
	//! Only at the beginning of a frame the camera still fits the helicopter
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (IsHeld())
			return;

		vector camera[4];
		GetWorld().GetCurrentCamera(camera);
		vector way = GetOrigin() - camera[3];
		float far = vector.Dot(way, camera[2]);
		m_bLookedAt = far > 0 && far < REACH && vector.Distance(way, camera[2] * far) < BESIDE;
	}

	//------------------------------------------------------------------------------------------------
	//! The sight itself may have knobs, too, and the game marks those of the helicopter only
	override protected void AddMarks(notnull array<IEntity> entities)
	{
		entities.Insert(this);
		IEntity part = GetParent();
		if (part && !entities.Contains(part))
			entities.Insert(part);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsLookedAt()
	{
		return m_bLookedAt;
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint()
	{
		return string.Format("Sight brightness %1", RIS_Brightness.GetKnob());
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		return RIS_Brightness.GetTurned();
	}

	//------------------------------------------------------------------------------------------------
	override void Turn(int step)
	{
		RIS_Brightness.Turn(step);
	}
}
