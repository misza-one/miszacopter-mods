//! The difference between where the gun of a turret points and where its gunner looks: the correction that WCS makes
//! after a measurement, and that of this sight. The turret turns by both together, the picture must not.
class RIS_SightLine
{
	protected static const string WCS_SIGHT = "WCS_Armament_VehicleSightsComponent";

	//------------------------------------------------------------------------------------------------
	//! \return degrees to the right and up that the turret points beside the line of sight
	static vector GetCorrection(TurretControllerComponent turret)
	{
		return GetWcsCorrection(turret) + RIS_GunLayer.GetLaid(turret);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the part of it that WCS has made
	static vector GetWcsCorrection(TurretControllerComponent turret)
	{
		typename type = WCS_SIGHT.ToType();
		if (!turret || !type)
			return vector.Zero;

		BaseSightsComponent sights = turret.GetCurrentSights();
		if (!sights || !sights.IsInherited(type))
			return vector.Zero;

		float right, up;
		ScriptModule script = GetGame().GetScriptModule();
		script.Call(sights, "GetFireControlTraverse", false, right);
		script.Call(sights, "GetFireControlElevation", false, up);
		return Vector(right, up, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the entity that the angles of the turret are measured from
	static IEntity GetMount(notnull TurretControllerComponent turret)
	{
		IEntity mount = turret.GetOwner();
		TurretComponent aim = turret.GetTurretComponent();
		if (aim && aim.HasRootRotation() && mount.GetParent())
			return mount.GetParent();

		return mount;
	}

	//------------------------------------------------------------------------------------------------
	//! Turns a camera that looks where the turret points to where the gunner looks
	//! \param[in,out] camera its axes and its place, in any coordinates
	static void TakeOut(inout vector camera[4], notnull TurretControllerComponent turret, vector correction)
	{
		// The turret turns around an axis that stands upright, also while the camera looks down
		float pitch = turret.GetTurretComponent().GetAimingRotation()[1] * Math.DEG2RAD;
		vector up = camera[1] * Math.Cos(pitch) + camera[2] * Math.Sin(pitch);
		for (int i = 0; i < 3; i++)
			camera[i] = Turn(camera[i], up, -correction[0]);

		vector right = camera[0];
		for (int i = 1; i < 3; i++)
			camera[i] = Turn(camera[i], right, correction[1]);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] axis unit vector. Around the one that points up, positive degrees turn to the right, around the one
	//! that points to the right they turn down.
	static vector Turn(vector way, vector axis, float degrees)
	{
		float angle = degrees * Math.DEG2RAD;
		return way * Math.Cos(angle) + SCR_Math3D.Cross(axis, way) * Math.Sin(angle) + axis * (vector.Dot(axis, way) * (1 - Math.Cos(angle)));
	}
}
