//! A light around a button in the frame of a screen: four thin bright lines. They belong to the switch of the screen and
//! move with it.
class RIS_ButtonMark
{
	//! Flat square of one metre from the game, and the name of its material. It lies this far in front of its middle,
	//! as a part of its size.
	protected static const ResourceName SQUARE = "{1FA59B6C4ED25DE6}system/wbdata/MaterialEditor/MaterialPlane.xob";
	protected static const string SQUARE_MATERIAL = "DummyMaterial";
	protected static const float SQUARE_LIFT = 0.01;

	//! Width of a line in metres
	protected static const float LINE = 0.0016;

	protected ref array<IEntity> m_aLines = {};

	//------------------------------------------------------------------------------------------------
	//! \param[in] owner its axes point to the right, up and into the screen
	//! \param[in] size metres from edge to edge
	//! \param[in] material light of the mark
	void RIS_ButtonMark(notnull IEntity owner, float size, ResourceName material)
	{
		Resource mesh = Resource.Load(SQUARE);
		if (!mesh || !mesh.IsValid())
			return;

		for (int i = 0; i < 4; i++)
		{
			IEntity line = GetGame().SpawnEntity(GenericEntity, owner.GetWorld());
			if (!line)
				return;

			line.SetObject(mesh.GetResource().ToVObject(), string.Format("$remap '%1' '%2';", SQUARE_MATERIAL, material));
			line.ClearFlags(EntityFlags.VISIBLE, false);
			owner.AddChild(line, -1);
			m_aLines.Insert(line);

			// Above, below, on the left and on the right. The square looks up, and the light to the player. It is always
			// its first side that is made narrow: with a narrow third one the game does not draw it.
			vector side = vector.Up;
			vector along = -vector.Right;
			if (i > 1)
			{
				side = vector.Right;
				along = vector.Up;
			}

			vector narrow = side * LINE;

			if (i % 2 == 1)
				side = -side;

			vector place[4];
			place[0] = narrow;
			place[1] = -vector.Forward * size;
			place[2] = along * size;
			place[3] = vector.Forward * (SQUARE_LIFT * size) + side * ((size - LINE) * 0.5);
			line.SetLocalTransform(place);
		}
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_ButtonMark()
	{
		foreach (IEntity line : m_aLines)
		{
			if (line)
				SCR_EntityHelper.DeleteEntityAndChildren(line);
		}
	}

	//------------------------------------------------------------------------------------------------
	void SetLit(bool isLit)
	{
		foreach (IEntity line : m_aLines)
		{
			if (!line)
				continue;

			if (isLit)
				line.SetFlags(EntityFlags.VISIBLE, false);
			else
				line.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}
}
