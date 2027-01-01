//! Shows the pilot where the unguided rockets or the shells of the gun would land if they were fired
//! now, how to point them at the target from the map or from the gunner, and when to fire.
class RIS_ImpactSight : RIS_FrameUser
{
	//! Seconds between searches for loaded weapons and for the target on the map
	protected static const float SCAN_INTERVAL = 0.5;

	//! While the pilot changes the weapon there is none for a moment. The sight keeps the last one for so
	//! many seconds instead of going dark, and looks for the next one in shorter intervals.
	protected static const float CHANGE_TIME = 1;
	protected static const float CHANGE_INTERVAL = 0.05;

	//! Seconds over which the turning speed is averaged, because autohover moves in sudden jerks
	protected static const float TURN_AVERAGE = 0.1;

	//! Metres to where a gun is aimed when there is only air ahead of it. There the shells also pass through
	//! the middle of the fixed net. In a sight with a knob the pilot can change that.
	protected static const float AIR_RANGE = 600;

	//! Metres by which the marker on the map has to be moved to count as a new target
	protected static const float MOVED = 1;

	//! A target this many metres above the ground flies
	protected static const float FLYING_HEIGHT = 10;

	//! Metres per second through the air at which the sight begins and stops to tell where the helicopter slips
	protected static const float SLIP_START = 10;
	protected static const float SLIP_END = 7;

	//! Times to look for the display of the helicopter, its cockpit may not be complete at once
	protected static const int MAX_LOOKS = 10;

	//! Seconds for which the pilot is told what is missing for the sight
	protected static const float MESSAGE_TIME = 5;

	//! Set this to true to draw the helmet display in the view from outside, too
	protected static const bool SHOWN_FROM_OUTSIDE = false;

	protected static const ResourceName FIRE_SOUND = "{6469A303B933F12E}Sounds/RIS_Fire.wav";
	static const string SWITCH_SOUND = SCR_SoundEvent.TOGGLE_ON;

	protected IEntity m_Vehicle;
	protected SCR_HelicopterControllerComponent m_Controller;
	protected ref RIS_RocketFinder m_Rockets = new RIS_RocketFinder();
	protected ref RIS_GunFinder m_Gun = new RIS_GunFinder();
	protected ref RIS_WcsLink m_Wcs = new RIS_WcsLink();
	protected ref RIS_WcsSeeker m_WcsSeeker = new RIS_WcsSeeker();
	protected ref RIS_Seeker m_Seeker = new RIS_Seeker();

	//! The player's eye, in the vehicle's own coordinates
	protected vector m_vEye;
	protected ref RIS_Obstacles m_Obstacles;
	protected ref RIS_FlightResult m_Result = new RIS_FlightResult();
	protected ref RIS_FlightResult m_Passing = new RIS_FlightResult();
	protected ref RIS_FlightPass m_Pass = new RIS_FlightPass();
	protected ref RIS_Steering m_Steering = new RIS_Steering();
	protected ref RIS_FireCue m_Cue = new RIS_FireCue();
	protected ref RIS_Trigger m_Trigger = new RIS_Trigger();
	protected ref RIS_SightState m_State = new RIS_SightState();
	protected ref RIS_MovingMap m_Map;

	//! Null in a helicopter without a radar, otherwise it belongs to the helicopter
	protected RIS_Radar m_Radar;

	//! Null in a helicopter without them, otherwise they belong to the helicopter, too
	protected RIS_Screens m_Screens;
	protected ref RIS_Brightness m_Brightness = new RIS_Brightness();

	//! The sight of the helicopter that the player flies
	protected static RIS_ImpactSight s_Own;

	//! Null in a helicopter without a display for the sight
	protected ref RIS_Display m_Display;

	//! True while there is something to draw
	protected bool m_bDrawn;
	protected int m_iLooks;
	protected bool m_bTold;

	//! What the pilot can still read of that, empty afterwards
	protected string m_sTold;

	protected vector m_vTurn;
	protected vector m_vMapTarget;
	protected ref RIS_TargetMotion m_Motion = new RIS_TargetMotion();
	protected float m_fUpdated;
	protected float m_fNextScan;
	protected float m_fWeaponSeen;
	protected float m_fAirRange = AIR_RANGE;

	//! Middle of the fixed net for the selected gun, in the vehicle's own coordinates
	protected vector m_vZero;

	//! What the pilot has selected, null when it is something the sight cannot aim
	protected RIS_Weapon m_Weapon;
	protected bool m_bMapTarget;
	protected bool m_bTargeted;

	//! What the camera of a gunner has locked, in a helicopter where the crew does not share its target
	protected bool m_bLocked;
	protected vector m_vLocked;

	//! Number of the crew's target in the last frame, -1 without one
	protected int m_iFollowed = -1;

	//------------------------------------------------------------------------------------------------
	//! \param[in] radar,screens null in a helicopter without them
	void RIS_ImpactSight(notnull IEntity vehicle, SCR_HelicopterControllerComponent controller, RIS_Radar radar, RIS_Screens screens)
	{
		m_Vehicle = vehicle;
		m_Controller = controller;
		m_Obstacles = new RIS_Obstacles(vehicle.GetWorld(), vehicle);
		m_Map = new RIS_MovingMap(vehicle);
		m_Radar = radar;
		m_Screens = screens;
		m_State.m_Steering = m_Steering;
		GetGame().GetCallqueue().CallLater(Update, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_ImpactSight()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);
	}

	//------------------------------------------------------------------------------------------------
	//! The radar and the screens go on without the sight, like in the AH-64D for a pilot without the helmet
	protected void UpdateScreens(notnull BaseWorld world, float now)
	{
		if (!m_Screens)
			return;

		vector camera[4];
		world.GetCurrentCamera(camera);
		if (m_Radar)
		{
			m_Radar.Update(camera[3], camera[2], now);
			if (now >= m_fNextScan || m_fNextScan > now + SCAN_INTERVAL)
			{
				m_fNextScan = now + SCAN_INTERVAL;
				ShareMarker(world);
			}
		}

		m_Brightness.UpdateKnob(m_Screens.AreLookedAt());
		m_Brightness.Get(m_Display.GetLight(), now);
		m_Screens.SetWeapon(null);
		m_Screens.Update(camera[3], camera[2], now, m_Display.GetLight(), m_Brightness);
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres the pilot has set with the knob on that sight
	static float GetKnobRange(notnull BaseCollimatorSightsComponent sight)
	{
		return RIS_Mi24Display.GetRange(sight, AIR_RANGE);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the local player flies a helicopter in which the crew shares its target
	static bool IsTargetShared()
	{
		return s_Own && s_Own.m_Radar;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the local player flies a helicopter with this sight
	static bool IsPilotServed()
	{
		return s_Own != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the last calculated flight
	RIS_FlightResult GetResult()
	{
		return m_Result;
	}

	//------------------------------------------------------------------------------------------------
	RIS_Weapon GetWeapon()
	{
		return m_Weapon;
	}

	//------------------------------------------------------------------------------------------------
	RIS_FireCue GetCue()
	{
		return m_Cue;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the local player flies this helicopter and has selected a weapon to aim
	bool IsInUse()
	{
		return m_Weapon && IsLocalPilot();
	}

	//------------------------------------------------------------------------------------------------
	//! Helicopters that have nothing to show the sight on stay as they are
	//! \return false as long as there is no display
	protected bool FindDisplay(float now)
	{
		if (m_Display)
			return true;

		if (now < m_fNextScan && m_fNextScan < now + SCAN_INTERVAL)
			return false;

		m_fNextScan = now + SCAN_INTERVAL;
		m_Display = RIS_Display.Create(m_Vehicle);
		m_iLooks++;
		if (!m_Display && m_iLooks >= MAX_LOOKS)
			GetGame().GetCallqueue().Remove(Update);

		return m_Display != null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world || !m_Vehicle)
			return;

		float now = world.GetWorldTime() * 0.001;
		if (!FindDisplay(now))
			return;

		bool isPilot = IsLocalPilot();
		if (isPilot)
			s_Own = this;
		else if (s_Own == this)
			s_Own = null;

		// The inventory is a menu, too, and there the pilot changes the helmet
		string missing;
		bool isReady = isPilot && m_Display.IsReady(missing);
		if (isReady)
			StopTelling();

		if (!isPilot || IsViewCovered())
		{
			Hide();
			m_Map.Hide();
			if (!isPilot)
				m_Display.Release();
			else if (m_Screens)
				m_Screens.Hide();

			return;
		}

		if (!isReady)
		{
			Hide();
			m_Weapon = null;
			Tell(missing);
			UpdateScreens(world, now);
			return;
		}

		vector camera[4];
		world.GetCurrentCamera(camera);
		RIS_FireCue target;
		if (m_bTargeted)
			target = m_Cue;

		if (m_Brightness.UpdateKnob(m_Screens && m_Screens.AreLookedAt()))
			m_State.m_fKnobTurned = now;

		m_State.m_iKnob = RIS_Brightness.GetKnob();
		m_State.m_fLight = m_Brightness.Get(m_Display.GetLight(), now);
		m_Map.Update(camera[3], m_Vehicle.GetOrigin(), m_Vehicle.GetTransformAxis(2), target, m_State.m_fLight);
		m_State.m_bCrewTarget = false;
		if (m_Radar)
		{
			m_Radar.Update(camera[3], camera[2], now);
			m_State.m_bCrewTarget = m_Radar.GetAim(m_State.m_vCrewTarget);
			m_State.m_sSource = m_Radar.GetSource();
			m_State.m_sTargetWord = m_Radar.GetTargetWord(m_State.m_bRadarRange);
		}

		m_State.m_bAtScreens = m_Screens && m_Screens.IsViewed();
		if (m_Screens)
		{
			m_Screens.SetWeapon(m_State);
			m_Screens.Update(camera[3], camera[2], now, m_Display.GetLight(), m_Brightness);
		}

		if (now >= m_fNextScan || m_fNextScan > now + SCAN_INTERVAL || m_Gun.IsSwitched())
		{
			m_fNextScan = now + SCAN_INTERVAL;
			m_Wcs.Scan(m_Vehicle);
			m_WcsSeeker.Scan(m_Vehicle);
			UpdateWeapon(now);
			if (m_Radar)
				ShareMarker(world);
			else
				m_bMapTarget = RIS_Target.Get(world, m_vMapTarget);
		}

		UpdateLocked();

		m_State.m_fTime = now;
		m_State.m_Weapon = m_Weapon;
		ResourceName selected = m_State.m_sProjectile;
		m_Wcs.ReadSelection(m_State);
		if (m_State.m_sProjectile != selected)
			m_fNextScan = now;

		UpdateRange();
		UpdateHelicopter();
		m_State.m_Seeker = null;
		if (!m_Weapon)
		{
			ShowWithoutWeapon();
			return;
		}

		float passed = now - m_fUpdated;
		m_fUpdated = now;
		Physics physics = m_Vehicle.GetPhysics();
		if (physics)
			m_vTurn = vector.Lerp(m_vTurn, physics.GetAngularVelocity(), Math.Clamp(passed / TURN_AVERAGE, 0, 1));

		FollowTarget(now);
		vector position, velocity;
		vector direction = GetAim(position, velocity);
		Solve(position, direction, velocity);

		m_Cue.m_bIsGun = m_Weapon == m_Gun;
		m_Cue.m_bIsSeries = m_State.m_bSeries;
		m_Cue.m_bLoaded = m_Weapon.m_bLoaded;
		float distance = vector.DistanceXZ(position, m_Result.m_vImpact);
		m_State.m_bTooClose = m_Result.m_bHit && distance < m_Display.GetMinRange(m_Cue.m_bIsGun);
		if (m_bTargeted)
		{
			m_State.m_Cue = m_Cue;
			m_Steering.Update(m_Obstacles, m_Weapon.m_Params, position, velocity, m_Cue.m_vTarget, m_Motion.m_vVelocity, now);
			if (m_Cue.Update(m_Vehicle.GetOrigin(), m_Result, direction, m_vTurn, m_Steering, now) && !m_State.m_bTooClose)
				AudioSystem.PlaySound(FIRE_SOUND);
		}
		else
		{
			m_State.m_Cue = null;
			m_Cue.Reset();
		}

		m_State.m_vDirection = direction;
		m_State.m_vZero = m_Vehicle.CoordToParent(m_vZero);
		UpdateLock();

		// Without a target the weapon waits, too
		GenericComponent loadout;
		if (m_Weapon == m_Rockets)
			loadout = m_Wcs.GetLoadout();

		bool wouldHit = m_Cue.m_bOnTarget && !m_State.m_bTooClose;
		m_Trigger.Update(m_State.m_bHasLock, loadout, wouldHit);

		// WCS fires the rest of a series by itself, whatever the rockets would hit meanwhile
		if (m_State.m_bSeries && m_State.m_bHasLock && !wouldHit && m_Trigger.HoldsSeries())
			m_Wcs.StopSeries();

		// While the weapon fires at the target nothing is held back
		m_State.m_bWaiting = m_Trigger.IsWaiting() && (!m_Cue.m_bOnTarget || m_State.m_bTooClose);
		if (m_Trigger.IsOverridden())
			m_State.m_fOverridden = now;

		UpdateSlip();

		StartDrawing();
	}

	//------------------------------------------------------------------------------------------------
	//! Once, and not while another message is there: in the queue behind that one it would come when the pilot has the helmet on
	protected void Tell(string missing)
	{
		SCR_PopUpNotification messages = SCR_PopUpNotification.GetInstance();
		if (m_bTold || !messages || messages.GetCurrentMsg())
			return;

		m_bTold = true;
		m_sTold = missing;
		messages.PopupMsg(missing, MESSAGE_TIME);
	}

	//------------------------------------------------------------------------------------------------
	//! Nothing is missing any more. Who takes the helmet off later knows what it is good for.
	protected void StopTelling()
	{
		m_bTold = true;
		if (m_sTold.IsEmpty())
			return;

		SCR_PopUpNotification messages = SCR_PopUpNotification.GetInstance();
		if (messages && messages.GetCurrentMsg() && messages.GetCurrentMsg().m_sText == m_sTold)
			messages.HideCurrentMsg();

		m_sTold = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected void StartDrawing()
	{
		m_bDrawn = true;
		StartFrames(m_Vehicle.GetWorld());
	}

	//------------------------------------------------------------------------------------------------
	//! Called at the beginning of every frame: where the player's eye is in the helicopter. At 50 m/s the camera
	//! would be nearly a metre behind at the end of the frame.
	override void Look()
	{
		if (!m_Vehicle)
			return;

		vector camera[4];
		m_Vehicle.GetWorld().GetCurrentCamera(camera);
		m_vEye = m_Vehicle.CoordToLocal(camera[3]);
	}

	//------------------------------------------------------------------------------------------------
	//! Called at the end of every frame. The fire lock works on in the view from outside.
	override void Draw()
	{
		if (!m_bDrawn || !m_Vehicle || !m_Display)
			return;

		vector eye = m_Vehicle.CoordToParent(m_vEye);
		if (m_Display.IsInFrontOf(eye) && (SHOWN_FROM_OUTSIDE || !IsSeenFromOutside()))
			m_Display.Show(eye, m_State);
		else
			m_Display.Hide();

		if (m_State.m_Seeker)
			m_WcsSeeker.SetOwnMarks(!m_Display.HasSeeker());
	}

	//------------------------------------------------------------------------------------------------
	//! For missiles, and for everything else the sight cannot aim, only what does not need a solution is left
	protected void ShowWithoutWeapon()
	{
		if (m_WcsSeeker.Update(m_Seeker, m_State.m_sProjectile, m_State.m_fTime))
			m_State.m_Seeker = m_Seeker;

		m_Cue.Reset();
		m_Trigger.Update(false, null, false);
		m_State.m_vDirection = m_Vehicle.GetTransformAxis(2);
		m_State.m_Cue = null;
		m_State.m_bWaiting = false;
		m_State.m_bHasLock = false;
		m_State.m_bLocked = false;
		m_State.m_bTooClose = false;
		StartDrawing();
	}

	//------------------------------------------------------------------------------------------------
	//! The pilot turns the knob on the sight, or uses the keys for the same
	protected void UpdateRange()
	{
		float range = m_Display.GetKnobRange(AIR_RANGE);
		if (range != m_fAirRange)
		{
			m_fAirRange = range;
			m_State.m_fNetChanged = m_State.m_fTime;
			if (m_Weapon == m_Gun)
				m_vZero = FindZero();
		}

		m_State.m_fNetRange = range;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateHelicopter()
	{
		m_State.m_bHovers = m_Controller.GetAutohoverEnabled();
		m_State.m_bBrakes = m_Controller.GetWheelBrake() || m_Controller.GetPersistentWheelBrake();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateWeapon(float now)
	{
		RIS_Weapon weapon = FindWeapon();
		if (weapon)
			m_fWeaponSeen = now;

		if (!weapon && m_Weapon && now >= m_fWeaponSeen && now - m_fWeaponSeen < CHANGE_TIME && !m_Wcs.AreMissilesSelected())
		{
			m_fNextScan = now + CHANGE_INTERVAL;
			return;
		}

		m_Weapon = weapon;
		if (m_Weapon == m_Gun)
			m_vZero = FindZero();
	}

	//------------------------------------------------------------------------------------------------
	//! \return where the shells of a level helicopter without speed pass, in the vehicle's own coordinates
	protected vector FindZero()
	{
		vector ahead = m_Gun.m_vLocalDirection * m_fAirRange;
		RIS_RocketSimulator.FlyPast(m_Gun.m_Params, vector.Zero, m_Gun.m_vLocalDirection, vector.Zero, vector.Zero, ahead, null, m_Pass);
		return m_Gun.m_vLocalPosition + ahead + vector.Up * m_Pass.m_fHeight;
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_Weapon FindWeapon()
	{
		if (m_Gun.Scan(m_Vehicle))
			return m_Gun;

		if (m_Rockets.Scan(m_Vehicle) && m_Wcs.AreRocketsSelected())
			return m_Rockets;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The marker on the map is one more way to choose the target of the pilot. Whatever they choose after it takes its place,
	//! and then it is gone from the map, too. So no display goes back to an old one.
	protected void ShareMarker(notnull BaseWorld world)
	{
		vector place;
		bool isNew = RIS_Target.IsNew();
		bool isMarked = RIS_Target.Get(world, place);
		if (isMarked && (isNew || m_bMapTarget && vector.DistanceXZ(place, m_vMapTarget) > MOVED))
		{
			m_bMapTarget = true;
			m_vMapTarget = place;
			m_Radar.TakePlace(place, RIS_ETargetSource.MAP);
			return;
		}

		if (isMarked && !m_Radar.IsPlace(place))
		{
			RIS_Target.Remove();
			isMarked = false;
		}
		else if (!isMarked && m_bMapTarget && m_Radar.IsPlace(m_vMapTarget))
		{
			// The pilot has deleted it
			m_Radar.AskRelease();
		}

		m_bMapTarget = isMarked;
		m_vMapTarget = place;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the crew does not share its target, the camera of the gunner tells itself what it has locked. A gunner who is no
	//! player shares nothing either. The newer one of that and the marker on the map counts.
	protected void UpdateLocked()
	{
		bool wasLocked = m_bLocked;
		m_bLocked = (!m_Radar || m_Radar.HasOwnGunner()) && m_Wcs.GetGunnerTarget(m_vLocked);
		if (!m_bLocked || wasLocked || !m_bMapTarget || m_Radar)
			return;

		RIS_Target.Remove();
		m_bMapTarget = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] now world time in seconds
	protected void FollowTarget(float now)
	{
		bool isShared = m_State.m_bCrewTarget;
		bool isMarked = m_bMapTarget && !m_Radar;
		bool isTracked = m_bLocked && !isShared && !isMarked;
		int number = -1;
		vector position = m_vMapTarget;
		if (isShared)
		{
			number = m_Radar.GetNumber();
			position = m_State.m_vCrewTarget;
		}
		else if (isTracked)
		{
			position = m_vLocked;
		}

		// The way from one target to another is no speed
		bool wasTargeted = m_bTargeted && m_iFollowed == number && m_State.m_bTracked == isTracked;
		m_iFollowed = number;
		m_State.m_bTracked = isTracked;
		m_bTargeted = isShared || isTracked || isMarked;
		m_Cue.m_vTarget = position;

		m_Motion.Update(position, wasTargeted, now);
	}

	//------------------------------------------------------------------------------------------------
	//! Without WCS the trigger cannot be held back, there is nothing to switch then
	protected void UpdateLock()
	{
		m_State.m_bHasLock = m_Wcs.HasTrigger();
		if (m_State.m_bHasLock && m_Trigger.UpdateSwitch())
		{
			m_State.m_fSwitched = m_State.m_fTime;
			SCR_UISoundEntity.SoundEvent(SWITCH_SOUND);
		}

		m_State.m_bLocked = m_State.m_bHasLock && m_Trigger.IsLocked();
	}

	//------------------------------------------------------------------------------------------------
	//! Like the vane of the real sight this measures the air, so wind from the side counts as well
	protected void UpdateSlip()
	{
		Physics physics = m_Vehicle.GetPhysics();
		if (!physics)
			return;

		vector motion = m_Vehicle.VectorToLocal(physics.GetVelocity() - RIS_RocketSimulator.GetWind());
		motion[1] = 0;
		float needed = SLIP_START;
		if (m_State.m_bSlips)
			needed = SLIP_END;

		m_State.m_bSlips = motion.Length() > needed;
		m_State.m_fSlip = Math.Atan2(motion[0], motion[2]) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the player who flies the helicopter needs the sight
	protected bool IsLocalPilot()
	{
		if (!m_Controller)
			return false;

		PilotCompartmentSlot pilotSlot = m_Controller.GetPilotCompartmentSlot();
		if (!pilotSlot)
			return false;

		IEntity pilot = pilotSlot.GetOccupant();
		return pilot && pilot == SCR_PlayerController.GetLocalControlledEntity();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsSeenFromOutside()
	{
		ChimeraCharacter pilot = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		return pilot && pilot.GetCharacterController() && pilot.GetCharacterController().IsInThirdPersonView();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while a menu or the map is open, or the screen gets dark because the player is dead or unconscious
	static bool IsViewCovered()
	{
		if (GetGame().GetMenuManager().IsAnyMenuOpen())
			return true;

		ChimeraCharacter player = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (player && player.GetCharacterController() && player.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return true;

		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		return mapEntity && mapEntity.IsOpen();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] position where the shots leave the weapon
	//! \param[out] velocity velocity of the helicopter there
	//! \return direction of the weapon
	protected vector GetAim(out vector position, out vector velocity)
	{
		position = m_Vehicle.CoordToParent(m_Weapon.m_vLocalPosition);
		Physics physics = m_Vehicle.GetPhysics();
		if (physics)
			velocity = physics.GetVelocityAt(position);

		return m_Vehicle.VectorToParent(m_Weapon.m_vLocalDirection);
	}

	//------------------------------------------------------------------------------------------------
	//! Work out where a shot fired now comes down, and where it passes a target that flies
	protected void Solve(vector position, vector direction, vector velocity)
	{
		float level = -float.MAX;
		m_Cue.m_bFlies = false;
		if (m_bTargeted)
		{
			level = m_Cue.m_vTarget[1];
			m_Cue.m_bFlies = m_Obstacles.GetHeight(m_Cue.m_vTarget) > FLYING_HEIGHT;
		}

		vector wind = RIS_RocketSimulator.GetWind();
		RIS_RocketSimulator.Fly(m_Weapon.m_Params, position, direction, velocity, wind, m_Obstacles, m_Result, level);
		m_State.m_Result = m_Result;
		if (!m_Result.m_bHit)
		{
			// Shells are gone after some seconds. Without ground ahead show where they pass at a usual distance.
			m_Result.m_vImpact = Pass(position, direction, velocity, wind, m_fAirRange);
			m_Result.m_vLevel = m_Result.m_vImpact;
		}

		// Behind a target that flies the ground says nothing about how near the shot comes to it
		float distance = vector.DistanceXZ(position, m_Cue.m_vTarget);
		if (!m_Cue.m_bFlies || (m_Result.m_bHit && vector.DistanceXZ(position, m_Result.m_vImpact) < distance))
			return;

		m_Passing.m_vImpact = Pass(position, direction, velocity, wind, distance);
		m_Passing.m_fTime = m_Pass.m_fTime;
		m_Passing.m_bHit = m_Pass.m_bReached;
		m_State.m_Result = m_Passing;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] distance metres from the weapon on the map
	//! \return where a shot fired now is at that distance when nothing stops it
	protected vector Pass(vector position, vector direction, vector velocity, vector wind, float distance)
	{
		vector flat = Vector(direction[0], 0, direction[2]);
		vector ahead = position + direction * (distance / Math.Max(flat.NormalizeSize(), 0.1));
		RIS_RocketSimulator.FlyPast(m_Weapon.m_Params, position, direction, velocity, wind, ahead, null, m_Pass);
		return ahead + vector.Up * m_Pass.m_fHeight + Vector(flat[2], 0, -flat[0]) * m_Pass.m_fSide;
	}

	//------------------------------------------------------------------------------------------------
	protected void Hide()
	{
		m_bDrawn = false;
		m_Cue.Reset();
		m_Display.Hide();
		m_WcsSeeker.SetOwnMarks(true);
		m_Trigger.Update(false, null, false);
	}
}
