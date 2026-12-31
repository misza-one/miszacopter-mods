//! A vehicle or helicopter that the radar has found.
class RIS_RadarContact : Managed
{
	//! Seconds between two looks at which the way it has moved tells its speed
	protected static const float SPEED_TIME = 0.2;

	//! Metres per second, a contact that is faster has been put to another place
	protected static const float MAX_SPEED = 150;

	//! What fires the missiles of a battery, in the addon of the air defence. It is only known by its name here.
	protected static const string LAUNCHER = "ADP_RailLauncherComponent";

	IEntity m_Entity;
	RplId m_Id;
	bool m_bIsHelicopter;
	RIS_ETargetKind m_eKind;

	//! Where it was when the radar saw it last, how fast it moved, and when that was
	vector m_vPosition;
	vector m_vVelocity;
	float m_fSeen;

	//------------------------------------------------------------------------------------------------
	void RIS_RadarContact(notnull IEntity entity, vector position, float time)
	{
		m_Entity = entity;
		m_Id = RIS_NetworkNumber.Get(entity);
		m_eKind = FindKind(entity);
		m_bIsHelicopter = m_eKind == RIS_ETargetKind.HELICOPTER;
		m_vPosition = position;
		m_fSeen = time;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for the launcher of a battery, false for its radar and for all others
	static bool IsLauncher(IEntity entity)
	{
		typename launcher = LAUNCHER.ToType();
		return entity && launcher && entity.FindComponent(launcher);
	}

	//------------------------------------------------------------------------------------------------
	protected static RIS_ETargetKind FindKind(notnull IEntity entity)
	{
		if (entity.FindComponent(SCR_HelicopterControllerComponent))
			return RIS_ETargetKind.HELICOPTER;

		if (!Vehicle.Cast(entity))
			return RIS_ETargetKind.DEFENCE;

		if (entity.FindComponent(TrackedControllerComponent) || entity.FindComponent(VehicleTrackedSimulation))
			return RIS_ETargetKind.TRACKS;

		if (entity.FindComponent(CarControllerComponent) || entity.FindComponent(VehicleWheeledSimulation))
			return RIS_ETargetKind.WHEELS;

		return RIS_ETargetKind.UNKNOWN;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] time time of the radar in seconds
	void See(vector position, float time)
	{
		float passed = time - m_fSeen;
		if (passed < SPEED_TIME)
			return;

		m_vVelocity = (position - m_vPosition) / passed;
		if (m_vVelocity.Length() > MAX_SPEED)
			m_vVelocity = vector.Zero;

		m_vPosition = position;
		m_fSeen = time;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where it should be now if it has gone on like before
	vector Guess(float time)
	{
		return m_vPosition + m_vVelocity * (time - m_fSeen);
	}
}
