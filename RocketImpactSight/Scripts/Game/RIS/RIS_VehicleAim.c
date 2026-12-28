//! The place close behind the pane that WCS offers the pilot, "Toggle Vehicle Aim" with left Shift and Z. It is a camera of
//! its own, so the view of the screens can only be seen while it is closed.
class RIS_VehicleAim
{
	protected static const string CAMERA = "WCS_Armament_VehicleAimCameraComponent";
	protected static const string OPEN = "m_bAimActive";

	//------------------------------------------------------------------------------------------------
	protected static Managed Find(IEntity vehicle)
	{
		typename type = CAMERA.ToType();
		if (!type || !vehicle)
			return null;

		return vehicle.FindComponent(type);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks from there
	static bool IsOpen(IEntity vehicle)
	{
		Managed camera = Find(vehicle);
		if (!camera)
			return false;

		bool isOpen;
		int field = RIS_WcsLink.FindField(camera.Type(), OPEN);
		return field >= 0 && camera.Type().GetVariableValue(camera, field, isOpen) && isOpen;
	}

	//------------------------------------------------------------------------------------------------
	//! Does what its key does: opens it, or closes it when it is open
	static void Switch(IEntity vehicle)
	{
		Managed camera = Find(vehicle);
		Managed nothing;
		if (camera)
			GetGame().GetScriptModule().Call(camera, "OnToggleIsAimingInVehicle", false, nothing);
	}
}
