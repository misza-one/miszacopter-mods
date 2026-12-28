//! Place and shape of a glass in the cockpit, in the coordinates of the part of the cockpit it is on. It has
//! straight sides, and its top can be round.
class RIS_GlassShape
{
	//! Points along the round top
	protected static const int TOP_POINTS = 14;

	//! Part of the prefab name of that part of the cockpit
	string m_sPrefab;

	//! Middle of the lower edge
	vector m_vBottom;

	//! Unit vector from there along the glass
	vector m_vUp;

	float m_fHalfWidth;

	//! Height where the sides end and the top begins, and the whole height
	float m_fSides;
	float m_fHeight;

	//! How the top comes down to the sides: 1 like half a circle, 2 flat with corners
	float m_fTopCurve = 1;

	//------------------------------------------------------------------------------------------------
	//! \return null when the helicopter has no such glass
	IEntity FindPart(notnull IEntity vehicle)
	{
		IEntity part = vehicle.GetChildren();
		while (part)
		{
			if (part.GetPrefabData() && part.GetPrefabData().GetPrefabName().Contains(m_sPrefab))
				return part;

			part = part.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return points around the glass: to the right of the middle, and up from the lower edge
	array<vector> GetOutline()
	{
		array<vector> outline = {};
		outline.Insert(Vector(-m_fHalfWidth, 0, 0));
		for (int i = 0; i <= TOP_POINTS; i++)
		{
			float angle = Math.PI * i / TOP_POINTS;
			float raised = Math.Pow(Math.Max(Math.Sin(angle), 0), m_fTopCurve);
			outline.Insert(Vector(-m_fHalfWidth * Math.Cos(angle), m_fSides + (m_fHeight - m_fSides) * raised, 0));
		}

		outline.Insert(Vector(m_fHalfWidth, 0, 0));
		return outline;
	}
}
