//! Lays the gun of a turret for its gunner: high enough for the distance, and as far ahead of a target as that moves
//! while the shells fly. The gunner only keeps the sight on the target, RIS_CharacterCameraADSVehicle takes out of the
//! picture what the turret turns further.
//! A missile that flies along the line of sight comes a little late when that moves. For it the turret leads the target
//! by as much.
//! For WCS this is the same as the hand of the gunner, so its stabilizer keeps it while it follows a target.
class RIS_GunLayer
{
	//! Metres that the laser measures, and seconds between two measurements
	protected static const float LASER_REACH = 5000;
	protected static const float LASER_INTERVAL = 0.1;

	//! Seconds that the last distance is good for when the laser gets no answer
	protected static const float LASER_MEMORY = 1.5;

	//! Metres before a place on the ground that count as this place
	protected static const float NEAR_GROUND = 15;

	//! Metres between two places on the ground that the camera follows as the same one
	protected static const float SAME_PLACE = 0.5;

	//! Seconds between two looks at the gun and its shells
	protected static const float SCAN_INTERVAL = 0.5;

	//! Seconds that a guest on a server sees everything that moves late, measured with a server on the same computer. The
	//! server decides what a shot hits, so the target is farther already.
	protected static const float GUEST_LATE = 0.27;

	//! Degrees between the gun and the line of sight, no shot needs more
	protected static const float MOST = 12;

	//! Degrees in a second that the gun is laid at most, and the seconds it needs for the last bit
	protected static const float SPEED = 20;
	protected static const float SETTLE = 0.08;

	//! Degrees that the barrel can point beside the turret because of how it is built in, more means that it has come to
	//! the end of its way. And the seconds this is an average of.
	protected static const float MOST_CROOKED = 1;
	protected static const float CROOKED_AVERAGE = 0.4;

	//! Degrees that are not worth a movement
	protected static const float STEP = 0.004;

	//! Degrees the barrel may point beside the right direction. Near targets are larger: so many metres are a hit, too.
	protected static const float TOLERANCE = 0.12;
	protected static const float NEAR_MISS = 1.5;

	//! The layer of the player's own turret
	protected static RIS_GunLayer s_Own;

	protected IEntity m_Vehicle;
	protected TurretControllerComponent m_Turret;
	protected RIS_GunnerCamera m_Camera;
	protected ref RIS_GunFinder m_Gun = new RIS_GunFinder();
	protected ref RIS_GuidedMissile m_Missile;
	protected ref RIS_Obstacles m_Obstacles;
	protected ref RIS_Steering m_Steering = new RIS_Steering();
	protected ref RIS_TargetMotion m_Motion = new RIS_TargetMotion();

	//! Degrees to the right and up that the turret has been turned by this
	protected vector m_vLaid;

	//! Where the gunner has looked in the last frame, unit vector in the world
	protected vector m_vCross;

	//! The correction of WCS that this has made room for
	protected vector m_vWcs;

	//! Degrees to the right and up that the barrel points beside the turret
	protected vector m_vCrooked;

	//! What the camera has followed the last time
	protected IEntity m_Followed;
	protected vector m_vFollowed;
	protected bool m_bFollowed;

	protected IEntity m_Hit;
	protected float m_fRange = -1;
	protected float m_fMeasured;
	protected float m_fNextLaser;
	protected float m_fNextScan;
	protected float m_fTime;
	protected float m_fNextLook;
	protected bool m_bIsWorking;
	protected bool m_bHasGun;
	protected bool m_bHasMissile;
	protected bool m_bIsWayFree;
	protected bool m_bReady;

	//------------------------------------------------------------------------------------------------
	void RIS_GunLayer(notnull IEntity vehicle, notnull TurretControllerComponent turret, notnull RIS_GunnerCamera camera)
	{
		m_Vehicle = vehicle;
		m_Turret = turret;
		m_Camera = camera;
		m_Missile = new RIS_GuidedMissile(turret.GetOwner());
		m_Obstacles = new RIS_Obstacles(vehicle.GetWorld(), vehicle);
		s_Own = this;
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_GunLayer()
	{
		if (s_Own == this)
			s_Own = null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees to the right and up that a turret points beside the line of sight because of this
	static vector GetLaid(TurretControllerComponent turret)
	{
		if (s_Own && s_Own.m_Turret == turret)
			return s_Own.m_vLaid;

		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the gunner looks through the camera
	bool IsWorking()
	{
		return m_bIsWorking;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the selected weapon is one that this can tell a hit of
	bool HasWeapon()
	{
		return m_bIsWorking && (m_bHasGun || m_Missile.IsSelected());
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the gunner has selected, also while the camera is closed
	RIS_SightState GetSelection()
	{
		RIS_SightState selection = m_Missile.ReadSelection();
		selection.m_Weapon = null;
		if (selection.m_sProjectile.IsEmpty() && m_Gun.Scan(m_Turret.GetOwner()))
			selection.m_Weapon = m_Gun;

		return selection;
	}

	//------------------------------------------------------------------------------------------------
	//! \return null while a gun is selected
	RIS_GuidedMissile GetMissile()
	{
		if (m_Missile.IsSelected())
			return m_Missile;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres to what the gunner looks at, -1 when the laser gets no answer
	float GetRange()
	{
		return m_fRange;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when shells or a missile fired at this moment hit
	bool IsReady()
	{
		return m_bReady;
	}

	//------------------------------------------------------------------------------------------------
	//! The key of WCS designates what the turret points at, and the picture shows something else as soon as the gun is laid.
	//! The camera has to follow what was under the cross. Has to be called in every frame, before anybody asks the camera
	//! what it follows.
	void FollowCross()
	{
		IEntity target, hit;
		vector place, eye[4];
		float view;
		bool isTold = m_Camera.WasTold();
		if (isTold || !m_bIsWorking || m_vLaid == vector.Zero || m_vCross == vector.Zero)
			return;

		if (!m_Camera.GetFollowed(target, place) || !IsNew(target, place) || !m_Turret.GetCurrentSightsCameraTransform(eye, view))
			return;

		float range = m_Obstacles.Measure(eye[3], m_vCross, LASER_REACH, hit);
		if (range <= 0 || hit && hit == target)
			return;

		if (hit && (Vehicle.Cast(hit) || ChimeraCharacter.Cast(hit)))
			m_Camera.TurnTo(hit, RIS_Radar.GetMiddle(hit));
		else
			m_Camera.TurnToPlace(eye[3] + m_vCross * range);

		m_Camera.WasTold();
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame
	//! \param[in] now world time in seconds
	void Update(float now)
	{
		float passed = Math.Clamp(now - m_fTime, 0, 0.1);
		m_fTime = now;
		m_bReady = false;
		m_bIsWorking = m_Camera.IsOpen() && m_Turret.GetTurretComponent();
		if (!m_bIsWorking)
		{
			m_fRange = -1;
			m_vCross = vector.Zero;
			m_fNextScan = now;
			m_vWcs = RIS_SightLine.GetWcsCorrection(m_Turret);
			Lay(-m_vLaid);
			return;
		}

		FindWeapon(now);
		TurretComponent turret = m_Turret.GetTurretComponent();
		vector mount[4], eye[4];
		float view;
		RIS_SightLine.GetMount(m_Turret).GetWorldTransform(mount);
		if (!m_Turret.GetCurrentSightsCameraTransform(eye, view))
			return;

		KeepLaid();

		// When WCS corrects something by itself, both together stay the same
		vector wcs = RIS_SightLine.GetWcsCorrection(m_Turret);
		Lay(m_vWcs - wcs);
		m_vWcs = wcs;

		vector line = turret.GetAimingRotation() - m_vLaid - wcs;
		line[2] = 0;
		vector way = line.AnglesToVector().Multiply3(mount);
		m_vCross = way;
		FindRange(eye[3], way, now);

		vector wanted;
		if (m_bHasMissile)
		{
			vector place = eye[3] + way * m_fRange;
			if (m_fRange > 0)
				wanted = GetDifference((place + m_Motion.m_vVelocity * (m_Missile.m_fLate + GetLate()) - eye[3]).InvMultiply3(mount).VectorToAngles(), line + wcs);

			m_bReady = m_bFollowed && m_Missile.IsSelected() && m_Missile.IsInReach(m_fRange) && IsWayFree(eye[3], place, now);
		}
		else if (m_bHasGun && Solve(eye[3] + way * m_fRange, now))
		{
			FindCrooked(mount, passed);
			wanted = GetDifference(m_Steering.m_vDirection.InvMultiply3(mount).VectorToAngles(), line + wcs + m_vCrooked);
			m_bReady = IsBarrelRight();
		}

		// What WCS adds after its own measurement is taken back, only both together count
		if ((wanted + wcs).Length() > MOST)
		{
			wanted = m_vLaid;
			m_bReady = false;
		}

		vector step = wanted - m_vLaid;
		float size = step.Length();
		if (size < STEP)
			return;

		float most = Math.Min(SPEED * passed, size * Math.Clamp(passed / SETTLE, 0, 1));
		Lay(step * (most / size));
	}

	//------------------------------------------------------------------------------------------------
	protected void FindWeapon(float now)
	{
		m_bHasMissile = m_Missile.Update(m_fRange, now);
		if (now < m_fNextScan && m_fNextScan < now + SCAN_INTERVAL * 2 && !m_Gun.IsSwitched())
			return;

		m_fNextScan = now + SCAN_INTERVAL;
		m_bHasGun = m_Gun.Scan(m_Turret.GetOwner()) && m_Gun.m_bLoaded;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the ground, a tree or a building would stop the missile
	protected bool IsWayFree(vector eye, vector place, float now)
	{
		if (now < m_fNextLook && m_fNextLook < now + LASER_INTERVAL * 2)
			return m_bIsWayFree;

		m_fNextLook = now + LASER_INTERVAL;
		vector way = (place - eye).Normalized();
		if (m_Hit)
			m_bIsWayFree = m_Obstacles.CanSee(eye, m_Hit, place);
		else
			m_bIsWayFree = m_Obstacles.Measure(eye, way, m_fRange - NEAR_GROUND) < 0;

		return m_bIsWayFree;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the camera has followed nothing or something else in the last frame
	protected bool IsNew(IEntity target, vector place)
	{
		return !m_bFollowed || target != m_Followed || !target && vector.Distance(place, m_vFollowed) > SAME_PLACE;
	}

	//------------------------------------------------------------------------------------------------
	//! When it begins to follow something else, the stabilizer forgets what the gunner's hand has done, and this too
	protected void KeepLaid()
	{
		IEntity target;
		vector place;
		bool follows = m_Camera.GetFollowed(target, place);
		bool isNew = follows && IsNew(target, place);
		m_bFollowed = follows;
		m_Followed = target;
		m_vFollowed = place;
		if (!isNew || m_vLaid == vector.Zero)
			return;

		// Back without the stabilizer, and again by hand: the turret stays where it is
		vector laid = m_vLaid;
		if (m_Camera.Turn(-laid))
		{
			m_vLaid = vector.Zero;
			Lay(laid);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! While the camera follows something the distance to that counts, otherwise what the laser finds
	protected void FindRange(vector eye, vector way, float now)
	{
		IEntity target;
		vector place;
		if (m_Camera.GetFollowed(target, place))
		{
			m_fRange = vector.Distance(eye, place);
			m_fMeasured = now;
			m_Motion.Update(place, m_Hit == target, now);
			m_Hit = target;
			return;
		}

		if (now >= m_fNextLaser || m_fNextLaser > now + LASER_INTERVAL * 2)
		{
			m_fNextLaser = now + LASER_INTERVAL;
			float range = m_Obstacles.Measure(eye, way, LASER_REACH, target);
			if (range > 0)
			{
				m_fRange = range;
				m_fMeasured = now;
			}

			// The ground does not move, but the light wanders over it with the camera
			if (target && Vehicle.Cast(target))
				m_Motion.Update(RIS_Radar.GetMiddle(target), m_Hit == target, now);
			else
				m_Motion.m_vVelocity = vector.Zero;

			m_Hit = target;
		}

		if (now > m_fMeasured + LASER_MEMORY || m_fMeasured > now)
			m_fRange = -1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when there is nothing to aim at, or it is out of reach
	protected bool Solve(vector target, float now)
	{
		vector muzzle[4];
		Physics physics = m_Vehicle.GetPhysics();
		if (m_fRange <= 0 || !physics || !m_Turret.GetWeaponManager().GetCurrentMuzzleTransform(muzzle))
			return false;

		m_Steering.Update(m_Obstacles, m_Gun.m_Params, muzzle[3], physics.GetVelocityAt(muzzle[3]), target + m_Motion.m_vVelocity * GetLate(), m_Motion.m_vVelocity, now);
		return m_Steering.m_bFound;
	}

	//------------------------------------------------------------------------------------------------
	//! \return seconds that the place of the target is old
	protected static float GetLate()
	{
		if (RplSession.Mode() == RplMode.Client)
			return GUEST_LATE;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The barrel does not point exactly where the turret does, and that changes while it turns
	protected void FindCrooked(vector mount[4], float passed)
	{
		vector muzzle[4];
		if (!m_Turret.GetWeaponManager().GetCurrentMuzzleTransform(muzzle))
			return;

		vector crooked = GetDifference(muzzle[2].InvMultiply3(mount).VectorToAngles(), m_Turret.GetTurretComponent().GetAimingRotation());
		if (crooked.Length() > MOST_CROOKED)
			crooked = vector.Zero;

		m_vCrooked = vector.Lerp(m_vCrooked, crooked, Math.Clamp(passed / CROOKED_AVERAGE, 0, 1));
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from the second direction to the first one
	protected static vector GetDifference(vector first, vector second)
	{
		return Vector(Math.MapAngle(first[0] - second[0]), Math.MapAngle(first[1] - second[1]), 0);
	}

	//------------------------------------------------------------------------------------------------
	//! The gun cannot follow the camera everywhere, so look at the barrel itself
	protected bool IsBarrelRight()
	{
		vector muzzle[4];
		if (m_Steering.m_bBlocked || !m_Turret.GetWeaponManager().GetCurrentMuzzleTransform(muzzle))
			return false;

		float off = vector.Distance(muzzle[2].Normalized(), m_Steering.m_vDirection) * Math.RAD2DEG;
		return off < Math.Max(TOLERANCE, NEAR_MISS / Math.Max(m_fRange, 1) * Math.RAD2DEG);
	}

	//------------------------------------------------------------------------------------------------
	//! Turns the turret like the gunner's hand does
	//! \param[in] step degrees to the right and up
	protected void Lay(vector step)
	{
		if (step == vector.Zero || !m_Turret || !m_Turret.GetTurretComponent())
			return;

		TurretComponent turret = m_Turret.GetTurretComponent();
		vector before = turret.GetAimingRotation();
		vector across, high;
		turret.GetAimingLimits(across, high);
		vector after = before + m_Camera.GetFree(step);
		if (across[1] > across[0])
			after[0] = Math.Clamp(Math.MapAngle(after[0]), across[0], across[1]);

		if (high[1] > high[0])
			after[1] = Math.Clamp(Math.MapAngle(after[1]), high[0], high[1]);

		vector wanted = turret.GetAimingRotationWanted();
		turret.SetAimingRotation(after * Math.DEG2RAD);

		// The game rounds the angles, so look what has become of it
		after = turret.GetAimingRotation();
		step = GetDifference(after, before);
		turret.SetAimingRotationWanted((wanted + step) * Math.DEG2RAD);
		m_vLaid += step;
	}
}
