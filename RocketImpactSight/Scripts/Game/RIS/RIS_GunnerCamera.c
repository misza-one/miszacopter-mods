//! The gunner's camera in a helicopter of WCS. That addon turns it and asks the server for it, here it is only told
//! where to. Everything is called by name, because the sight also has to work without WCS.
class RIS_GunnerCamera
{
	protected static const string STABILIZER = "WCS_Armament_TurretStabilizationComponent";
	protected static const string MODES = "WCS_EStabilizationMode";
	protected static const string FOLLOWED_PLACE = "m_vTrackPosition";
	protected static const string DAMAGE = "WCS_Armament_TurretDamageComponent";

	protected GenericComponent m_Stabilizer;
	protected TurretControllerComponent m_Turret;

	//! Null when nothing can break the drives of the turret
	protected GenericComponent m_Damage;

	//! Numbers of the modes: it holds its direction, it follows a vehicle, it follows a place on the ground
	protected int m_iSteady;
	protected int m_iOnEntity;
	protected int m_iOnPlace;

	//! True while it follows something
	protected bool m_bFollowed;

	//! True when this has told it what to follow, and not the gunner with the key of WCS
	protected bool m_bIsTold;

	//! Milliseconds between two requests to let go what it follows, while the player moves it
	protected static const int RELEASE_STEP = 250;
	protected int m_iNextRelease;

	//------------------------------------------------------------------------------------------------
	//! \param[in] turret entity of the gunner's seat
	//! \return null when WCS cannot turn this turret
	static RIS_GunnerCamera Create(notnull IEntity turret)
	{
		typename stabilizer = STABILIZER.ToType();
		typename modes = MODES.ToType();
		if (!stabilizer || !modes)
			return null;

		RIS_GunnerCamera camera = new RIS_GunnerCamera();
		camera.m_Stabilizer = GenericComponent.Cast(turret.FindComponent(stabilizer));
		camera.m_Turret = TurretControllerComponent.Cast(turret.FindComponent(TurretControllerComponent));
		typename damage = DAMAGE.ToType();
		if (damage)
			camera.m_Damage = GenericComponent.Cast(turret.FindComponent(damage));

		camera.m_iSteady = typename.StringToEnum(modes, "STABILIZED");
		camera.m_iOnEntity = typename.StringToEnum(modes, "TRACK_ENTITY");
		camera.m_iOnPlace = typename.StringToEnum(modes, "TRACK_POSITION");
		if (camera.m_Stabilizer && camera.m_Turret)
			return camera;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the first camera in this vehicle, null when there is none
	static RIS_GunnerCamera Find(notnull IEntity vehicle)
	{
		IEntity child = vehicle.GetChildren();
		while (child)
		{
			RIS_GunnerCamera camera;
			if (!ChimeraCharacter.Cast(child))
				camera = Create(child);

			if (camera)
				return camera;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Works on the server: cameras of empty seats in this vehicle let go what they follow
	static void ReleaseUnused(notnull IEntity vehicle)
	{
		IEntity child = vehicle.GetChildren();
		while (child)
		{
			RIS_GunnerCamera camera;
			if (!ChimeraCharacter.Cast(child))
				camera = Create(child);

			if (camera && camera.m_Turret.GetCompartmentSlot() && !camera.m_Turret.GetCompartmentSlot().GetOccupant())
				camera.Release();

			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the gunner looks through it
	bool IsOpen()
	{
		return m_Turret && m_Turret.IsWeaponADS();
	}

	//------------------------------------------------------------------------------------------------
	//! Like the key of the game for it
	void Open(bool isOpen)
	{
		if (m_Turret)
			m_Turret.SetWeaponADSInput(isOpen);
	}

	//------------------------------------------------------------------------------------------------
	TurretControllerComponent GetTurret()
	{
		return m_Turret;
	}

	//------------------------------------------------------------------------------------------------
	//! The game sets its camera only after everything else, so at the end of a frame the turret already knows better
	//! \param[out] eye where the camera will be in the picture that comes next, and its axes
	//! \param[out] view degrees from the lower to the upper edge of the screen
	bool GetView(out vector eye[4], out float view)
	{
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (!camera || !GetLine(eye))
			return false;

		// The turret asks for a wider view than the game allows
		view = camera.GetVerticalFOV();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Works for the whole crew
	//! \param[out] eye where the camera is, and its axes
	bool GetLine(out vector eye[4])
	{
		float widest;
		if (!m_Turret || !m_Turret.GetTurretComponent() || !m_Turret.GetCurrentSightsCameraTransform(eye, widest))
			return false;

		// The gun points beside the line of sight, the picture does not
		RIS_SightLine.TakeOut(eye, m_Turret, RIS_SightLine.GetCorrection(m_Turret));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when it is destroyed and shows nothing any more
	bool IsBlank()
	{
		// Not a yes or no, but what WCS shows then instead of the picture
		Class blank;
		return m_Damage && GetGame().GetScriptModule().Call(m_Damage, "GetSightBlank", false, blank) && blank;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while somebody sits at it
	bool IsManned()
	{
		return m_Turret && m_Turret.GetCompartmentSlot() && m_Turret.GetCompartmentSlot().GetOccupant();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while a player sits at it
	bool IsMannedByPlayer()
	{
		return m_Turret && m_Turret.GetCompartmentSlot() && EntityUtils.IsPlayer(m_Turret.GetCompartmentSlot().GetOccupant());
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame
	//! \return true when it has begun to follow something since the last time
	bool HasLocked()
	{
		int mode = GetMode();
		bool follows = mode == m_iOnEntity || mode == m_iOnPlace;
		bool isNew = follows && !m_bFollowed;
		m_bFollowed = follows;
		return isNew;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the vehicle it follows, null when it follows none. For WCS a launcher or a radar that stands on the ground is
	//! only a place, but the crew has it as a target like a vehicle.
	IEntity GetLocked()
	{
		IEntity entity;
		vector place;
		if (GetMode() == m_iOnEntity)
			GetGame().GetScriptModule().Call(m_Stabilizer, "GetStabilizationTarget", false, entity);
		else if (GetPlace(place))
			entity = RIS_Radar.FindStanding(place);

		return entity;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while it follows a place, whether something stands there or not
	bool IsOnPlace()
	{
		return m_Stabilizer && GetMode() == m_iOnPlace;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] place the one it follows
	//! \return false when it follows none
	protected bool GetPlace(out vector place)
	{
		if (!IsOnPlace())
			return false;

		int field = RIS_WcsLink.FindField(m_Stabilizer.Type(), FOLLOWED_PLACE);
		return field >= 0 && m_Stabilizer.Type().GetVariableValue(m_Stabilizer, field, place);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] entity the vehicle it follows, or what stands there, null for a place on the ground
	//! \param[out] place where that is
	//! \return false when it follows nothing
	bool GetFollowed(out IEntity entity, out vector place)
	{
		entity = GetLocked();
		if (GetPlace(place))
			return true;

		if (!entity)
			return false;

		place = RIS_Radar.GetMiddle(entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] step degrees to the right and up
	//! \return what is left of it when a drive of the turret is broken
	vector GetFree(vector step)
	{
		bool isStuck;
		ScriptModule script = GetGame().GetScriptModule();
		if (m_Damage && script.Call(m_Damage, "IsTraverseJammed", false, isStuck) && isStuck)
			step[0] = 0;

		isStuck = false;
		if (m_Damage && script.Call(m_Damage, "IsElevationJammed", false, isStuck) && isStuck)
			step[1] = 0;

		return step;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while it only keeps its direction and follows nothing
	bool IsSteady()
	{
		return m_Stabilizer && GetMode() == m_iSteady;
	}

	//------------------------------------------------------------------------------------------------
	//! Follow what the turret points at, as the key of WCS does while the camera follows nothing
	void Designate()
	{
		int result;
		if (m_Stabilizer)
			GetGame().GetScriptModule().Call(m_Stabilizer, "Designate", false, result);
	}

	//------------------------------------------------------------------------------------------------
	//! Turns the turret so that the stabilizer does not take it for the hand of the gunner
	//! \param[in] step degrees to the right and up
	bool Turn(vector step)
	{
		vector done;
		return m_Stabilizer && GetGame().GetScriptModule().Call(m_Stabilizer, "ApplySightCorrectionChange", false, done, step);
	}

	//------------------------------------------------------------------------------------------------
	//! Moves the line of sight like the hand of the gunner. What it has followed it lets go before, and stays on the new place.
	//! \param[in] step degrees to the right and up
	void Push(vector step)
	{
		TurretComponent turret;
		if (m_Turret)
			turret = m_Turret.GetTurretComponent();

		if (!turret)
			return;

		// In a net the server only answers some frames later
		int now = System.GetTickCount();
		if (now >= m_iNextRelease)
		{
			m_iNextRelease = now + RELEASE_STEP;
			Release();
		}

		vector before = turret.GetAimingRotation();
		vector across, high;
		turret.GetAimingLimits(across, high);
		vector after = before + GetFree(step);
		if (across[1] > across[0])
			after[0] = Math.Clamp(Math.MapAngle(after[0]), across[0], across[1]);

		if (high[1] > high[0])
			after[1] = Math.Clamp(Math.MapAngle(after[1]), high[0], high[1]);

		vector wanted = turret.GetAimingRotationWanted();
		turret.SetAimingRotation(after * Math.DEG2RAD);
		after = turret.GetAimingRotation();
		wanted[0] = wanted[0] + Math.MapAngle(after[0] - before[0]);
		wanted[1] = wanted[1] + Math.MapAngle(after[1] - before[1]);
		turret.SetAimingRotationWanted(wanted * Math.DEG2RAD);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once after TurnTo or TurnToPlace
	bool WasTold()
	{
		bool isTold = m_bIsTold;
		m_bIsTold = false;
		return isTold;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] middle where to look at it, in the world
	//! \return false when it cannot, for example because it is damaged
	bool TurnTo(notnull IEntity entity, vector middle)
	{
		int result;
		m_bIsTold = true;
		RplId id = Replication.FindItemId(entity);
		if (!id.IsValid())
			TurnToPlace(middle);
		else if (m_Stabilizer)
			GetGame().GetScriptModule().Call(m_Stabilizer, "SetStabilizationTarget", false, result, id, entity.CoordToLocal(middle));

		return GetLocked() == entity;
	}

	//------------------------------------------------------------------------------------------------
	void TurnToPlace(vector place)
	{
		int result;
		m_bIsTold = true;
		if (m_Stabilizer)
			GetGame().GetScriptModule().Call(m_Stabilizer, "SetTrackPosition", false, result, place);
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		int result;
		int mode = GetMode();
		if (mode == m_iOnEntity || mode == m_iOnPlace)
			GetGame().GetScriptModule().Call(m_Stabilizer, "SetMode", false, result, m_iSteady);
	}

	//------------------------------------------------------------------------------------------------
	protected int GetMode()
	{
		int mode = -1;
		if (m_Stabilizer)
			GetGame().GetScriptModule().Call(m_Stabilizer, "GetMode", false, mode);

		return mode;
	}
}
