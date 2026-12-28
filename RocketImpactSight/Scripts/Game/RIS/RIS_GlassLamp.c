//! A signal lamp beside the glass of the sight.
class RIS_GlassLamp
{
	//! Ball from the game, its radius in metres and the name of its material
	protected static const ResourceName BALL = "{FF35BE9795BA3797}system/wbdata/Gizmo3D/sphere.xob";
	protected static const float BALL_RADIUS = 0.08;
	protected static const string BALL_MATERIAL = "system/wbdata/gizmo3D/gizmo3D";

	//! Metres
	protected static const float RADIUS = 0.0035;

	protected IEntity m_Ball;
	protected bool m_bLit;

	//------------------------------------------------------------------------------------------------
	//! \param[in] part part of the cockpit with the lamp
	//! \param[in] place middle of the lamp in the coordinates of that part
	//! \param[in] material light of the lamp
	void RIS_GlassLamp(notnull IEntity part, vector place, ResourceName material)
	{
		Resource mesh = Resource.Load(BALL);
		if (!mesh || !mesh.IsValid())
			return;

		EntitySpawnParams spawn = new EntitySpawnParams();
		spawn.TransformMode = ETransformMode.WORLD;
		part.GetWorldTransform(spawn.Transform);
		spawn.Transform[3] = part.CoordToParent(place);
		m_Ball = GetGame().SpawnEntity(GenericEntity, part.GetWorld(), spawn);
		if (!m_Ball)
			return;

		m_Ball.SetObject(mesh.GetResource().ToVObject(), string.Format("$remap '%1' '%2';", BALL_MATERIAL, material));
		m_Ball.SetScale(RADIUS / BALL_RADIUS);
		m_Ball.ClearFlags(EntityFlags.VISIBLE, false);
		part.AddChild(m_Ball, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_GlassLamp()
	{
		if (m_Ball)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Ball);
	}

	//------------------------------------------------------------------------------------------------
	void SetLit(bool lit)
	{
		if (lit == m_bLit || !m_Ball)
			return;

		m_bLit = lit;
		if (lit)
			m_Ball.SetFlags(EntityFlags.VISIBLE, false);
		else
			m_Ball.ClearFlags(EntityFlags.VISIBLE, false);
	}
}
