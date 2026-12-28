//! The flares of a WCS helicopter. Everything is called by name, like in RIS_WcsDefence.
class RIS_Flares : Managed
{
	protected static const string DISPENSERS = "WCS_Armament_DispenserManagerComponent";
	protected static const string FLARES = "WCS_Armament_FlareDispenserComponent";

	//! Null without them
	protected GenericComponent m_Dispensers;
	protected typename m_Type;

	//------------------------------------------------------------------------------------------------
	void RIS_Flares(notnull IEntity vehicle)
	{
		m_Type = FLARES.ToType();
		typename dispensers = DISPENSERS.ToType();
		if (dispensers)
			m_Dispensers = GenericComponent.Cast(vehicle.FindComponent(dispensers));
	}

	//------------------------------------------------------------------------------------------------
	//! \return flares that are left, -1 when nobody knows
	int Count()
	{
		int count = -1;
		if (m_Dispensers && m_Type)
			GetGame().GetScriptModule().Call(m_Dispensers, "GetCurrentProjectileAmount", false, count, m_Type);

		return count;
	}
}
