//! Fills RIS_IhadssData for the helmet display of the AH-64D: what the helicopter does, where the pilot looks, the target and
//! the weapon. What belongs to WCS is asked by name, as in RIS_WcsLink.
class RIS_IhadssReader
{
	protected static const float KNOTS = 1.943844;
	protected static const float KMH_TO_KNOTS = 0.539957;
	protected static const float FEET = 3.28084;

	//! The nose of the real one points so many degrees below the axis of the hull
	protected static const float NOSE_DOWN = 4.9;

	//! Knots over the ground at which the picture changes: on the way up, and on the way down. In between it stays as it is, so
	//! that it does not flicker.
	protected static const float FAST = 63;
	protected static const float NOT_FAST = 57;
	protected static const float MOVING = 12;
	protected static const float NOT_MOVING = 8;

	//! Seconds over which the change of the speed is averaged. The ring shows it for three seconds ahead, so it would tremble. It
	//! also follows only as far as it has to, that is so many knots a second behind.
	protected static const float PUSH_AVERAGE = 1;
	protected static const float PUSH_SLACK = 0.1;

	//! Knots over the ground from which on there is a flight path, and from which on it is told when the helicopter is at its point
	protected static const float LEAST_PATH = 5;
	protected static const float LEAST_TIME = 15;

	//! Seconds from which on that time is given in hours and minutes instead of minutes and seconds
	protected static const int LONG_TIME = 300;

	//! What lies on the world stays so many pixels of a 1080p screen away from its edge
	protected static const float EDGE = 80;
	protected static const float HALF_HEIGHT = 540;

	//! Metres to a place in some direction, so far away that it does not matter from where one looks
	protected static const float FAR = 5000;

	//! Pixels between the target and the place to aim at, from which on they count as two
	protected static const float SMALLEST_LEAD = 12;

	//! Milliseconds between two looks at the gunner and the camera
	protected static const int LOOK_STEP = 300;

	//! Parts of the turret that know the distance of the laser and whether the camera is broken
	protected static const string RANGER = "WCS_Armament_FireControlComponent";
	protected static const string RESULTS = "WCS_EArmamentRangeResult";
	protected static const string LOADOUT = "WCS_Armament_LoadoutComponent";

	ref RIS_IhadssData m_Data = new RIS_IhadssData();
	protected IEntity m_Vehicle;
	protected ref RIS_FlightData m_Flight = new RIS_FlightData();
	protected ref RIS_GunnerCamera m_Camera;
	protected GenericComponent m_Ranger;
	protected GenericComponent m_Loadout;
	protected int m_iNextLook;
	protected int m_iRange;

	protected bool m_bFast;
	protected bool m_bMoves;

	//! The heading with which the automatic hover began
	protected bool m_bHovered;
	protected float m_fHoverHeading;

	//! Speed in the last frame, and how it changes, in metres a second and in the axes of the world
	protected vector m_vVelocity;
	protected vector m_vPush;
	protected vector m_vShownPush;
	protected float m_fTime = -1;

	//! Half of the width of a screen that is 1080 high, and how far before the eye it would have to stand
	protected float m_fHalfWidth;
	protected float m_fFocus = 1;

	//! Knows the point to fly to, and where that is, only valid while there is one
	protected SCR_HelicopterControllerComponent m_Crew;
	protected vector m_vPoint;

	//! To see that rockets have left: how many there were, and when the last one of them comes down
	protected ResourceName m_sWas;
	protected int m_iWas;
	protected float m_fLands = -1;

	//------------------------------------------------------------------------------------------------
	void RIS_IhadssReader(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		m_Crew = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Everything that stands still on the screen. Has to be called in every frame, at its end, before ReadPlaces.
	//! \param[in] eye where the pilot looks from
	void Read(vector eye, notnull RIS_SightState state)
	{
		m_Data.m_bLineOfSight = true;
		ReadFlight(state);
		ReadPoint(eye);
		ReadCrew();
		ReadWords(eye, state);
	}

	//------------------------------------------------------------------------------------------------
	//! Everything that lies on the world. The projection of the game itself still belongs to the last picture then.
	//! \param[in] camera of the picture that comes next
	//! \param[in] view degrees from the lower to the upper edge of the screen
	//! \param[in] width,height pixels of the screen
	void ReadPlaces(vector camera[4], float view, float width, float height, notnull RIS_SightState state)
	{
		m_fHalfWidth = width / height * HALF_HEIGHT;
		m_fFocus = HALF_HEIGHT / Math.Tan(view * 0.5 * Math.DEG2RAD);
		Beside(camera[2], m_Data.m_fHeadRight, m_Data.m_fHeadUp);

		float down = NOSE_DOWN * Math.DEG2RAD;
		m_Data.m_bNose = See(camera, camera[3] + m_Vehicle.VectorToParent(Vector(0, -Math.Sin(down), Math.Cos(down))) * FAR, m_Data.m_vNose);
		m_Data.m_bPath = m_vVelocity.Length() * KNOTS >= LEAST_PATH && See(camera, camera[3] + m_vVelocity.Normalized() * FAR, m_Data.m_vPath);
		m_Data.m_bPointInView = !m_Data.m_sPoint.IsEmpty() && See(camera, m_vPoint, m_Data.m_vPoint);
		ReadAim(camera, state);
		ReadSeeker(camera, state.m_Seeker);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadFlight(notnull RIS_SightState state)
	{
		m_Flight.Update(m_Vehicle, state.m_bHovers, state.m_fTime);
		m_Data.m_fHeading = m_Flight.m_fHeading;
		m_Data.m_fPitch = m_Flight.m_fPitch;
		m_Data.m_fBank = m_Flight.m_fBank;
		m_Data.m_fRight = m_Flight.m_fRight * KMH_TO_KNOTS;
		m_Data.m_fAhead = m_Flight.m_fAhead * KMH_TO_KNOTS;
		m_Data.m_fHeight = m_Flight.m_fHeight * FEET;
		m_Data.m_fSea = m_Flight.m_fAltitude * FEET;
		m_Data.m_fClimb = m_Flight.m_fClimb * FEET * 60;
		m_Data.m_ePicture = GetPicture(Math.AbsFloat(m_Flight.m_fGroundSpeed) * KMH_TO_KNOTS, state.m_bHovers);
		ReadHover(state.m_bHovers);
		m_Data.m_bSlips = state.m_bSlips;
		m_Data.m_fSlip = state.m_fSlip;
		m_Data.m_fSpeed = 0;
		Physics physics = m_Vehicle.GetPhysics();
		if (!physics)
			return;

		vector velocity = physics.GetVelocity();
		ReadPush(velocity, state.m_fTime);

		// Climbing straight up is no speed for the pilot
		vector air = velocity - RIS_RocketSimulator.GetWind();
		air[1] = 0;
		m_Data.m_fSpeed = air.Length() * KNOTS;
	}

	//------------------------------------------------------------------------------------------------
	//! The pilot of the real one chooses them with a switch
	protected RIS_EIhadssPicture GetPicture(float knots, bool hovers)
	{
		if (m_bFast)
			m_bFast = knots > NOT_FAST;
		else
			m_bFast = knots > FAST;

		if (m_bMoves)
			m_bMoves = knots > NOT_MOVING;
		else
			m_bMoves = knots > MOVING;

		if (hovers)
			return RIS_EIhadssPicture.BOB_UP;

		if (m_bFast)
			return RIS_EIhadssPicture.CRUISE;

		if (m_bMoves)
			return RIS_EIhadssPicture.TRANSITION;

		return RIS_EIhadssPicture.HOVER;
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadHover(bool hovers)
	{
		if (hovers && !m_bHovered)
			m_fHoverHeading = m_Flight.m_fHeading;

		m_bHovered = hovers;
		m_Data.m_bHolds = hovers;
		m_Data.m_bWanted = hovers;
		m_Data.m_fWanted = m_fHoverHeading;
		m_Data.m_bBegan = hovers;
		m_Data.m_fBeganRight = m_Flight.m_fHoverRight * FEET;
		m_Data.m_fBeganAhead = m_Flight.m_fHoverAhead * FEET;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called after ReadFlight. The arrowhead below the heading belongs to the automatic hover while that is on.
	protected void ReadPoint(vector eye)
	{
		m_Data.m_sPoint = string.Empty;
		m_Data.m_sPointTime = string.Empty;
		vector from;
		int number;
		if (m_Crew)
			number = m_Crew.RIS_GetPoint(m_vPoint, from);

		if (number == 0)
			return;

		m_Data.m_sPoint = "W" + number.ToString(2);
		vector way = m_vPoint - eye;
		m_Data.m_sPointRange = RIS_PointChooser.GetNews(number);
		if (m_Data.m_sPointRange.IsEmpty())
			m_Data.m_sPointRange = GetKilometres(way.Length()) + "KM";

		if (!m_Data.m_bHolds)
		{
			m_Data.m_bWanted = true;
			m_Data.m_fWanted = way.ToYaw();
		}

		float knots = Math.AbsFloat(m_Flight.m_fGroundSpeed) * KMH_TO_KNOTS;
		if (knots < LEAST_TIME)
			return;

		int time = Math.Round(way.Length() * KNOTS / knots);
		if (time >= LONG_TIME)
			time = Math.Round(time / 60.0);

		int rest = time % 60;
		m_Data.m_sPointTime = string.Format("%1:%2", (time - rest) / 60, rest.ToString(2));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] now world time in seconds
	protected void ReadPush(vector velocity, float now)
	{
		float passed = now - m_fTime;
		m_Data.m_bPush = m_fTime >= 0 && passed < 1;
		if (!m_Data.m_bPush)
		{
			m_vPush = vector.Zero;
			m_vShownPush = vector.Zero;
		}
		else if (passed > 0)
			m_vPush = vector.Lerp(m_vPush, (velocity - m_vVelocity) * (1 / passed), Math.Clamp(passed / PUSH_AVERAGE, 0, 1));

		vector behind = m_vPush - m_vShownPush;
		float slack = PUSH_SLACK / KNOTS;
		if (behind.Length() > slack)
			m_vShownPush = m_vPush - behind.Normalized() * slack;

		m_fTime = now;
		m_vVelocity = velocity;
		vector nose = m_Vehicle.GetWorldTransformAxis(2);
		vector flat = Vector(nose[0], 0, nose[2]).Normalized();
		m_Data.m_fPushAhead = vector.Dot(m_vShownPush, flat) * KNOTS;
		m_Data.m_fPushRight = (m_vShownPush[0] * flat[2] - m_vShownPush[2] * flat[0]) * KNOTS;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] seeker null while no infrared missile is selected
	protected void ReadSeeker(vector camera[4], RIS_Seeker seeker)
	{
		m_Data.m_iSeeker = 0;
		if (!seeker || !seeker.m_bRuns)
			return;

		vector place = camera[3] + seeker.m_vAxis * FAR;
		if (seeker.m_bSees)
			place = seeker.m_vTarget;

		if (!See(camera, place, m_Data.m_vSeeker))
			return;

		m_Data.m_iSeeker = 1;
		if (seeker.m_bLocked)
			m_Data.m_iSeeker = 3;
		else if (seeker.m_bWaits || seeker.m_bSees)
			m_Data.m_iSeeker = 2;
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadCrew()
	{
		int now = System.GetTickCount();
		if (now >= m_iNextLook)
		{
			m_iNextLook = now + LOOK_STEP;
			LookAtGunner();
		}

		vector line[4];
		m_Data.m_bCamera = m_Camera && m_Camera.GetLine(line);
		if (m_Data.m_bCamera)
			Beside(line[2], m_Data.m_fCameraRight, m_Data.m_fCameraUp);
	}

	//------------------------------------------------------------------------------------------------
	protected void LookAtGunner()
	{
		m_Data.m_sStatus = string.Empty;
		m_Data.m_sOther = string.Empty;
		m_iRange = 0;
		if (!m_Camera)
		{
			m_Camera = RIS_GunnerCamera.Find(m_Vehicle);
			if (!m_Camera)
				return;

			m_Ranger = Find(m_Camera.GetTurret().GetOwner(), RANGER);
			m_Loadout = Find(m_Camera.GetTurret().GetOwner(), LOADOUT);
		}

		if (m_Camera.IsBlank())
			m_Data.m_sStatus = "TADS FAIL";

		ScriptModule script = GetGame().GetScriptModule();
		int result;
		float metres;
		typename results = RESULTS.ToType();
		if (m_Ranger && results && script.Call(m_Ranger, "GetRangeResult", false, result) && result == typename.StringToEnum(results, "VALID") && script.Call(m_Ranger, "GetRange", false, metres))
			m_iRange = Math.Round(metres);

		if (m_Camera.IsManned())
			m_Data.m_sOther = "C" + GetGunnerWeapon(script);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the kind of weapon the gunner has selected, as the pages call it
	protected string GetGunnerWeapon(notnull ScriptModule script)
	{
		Managed queue, weapon;
		ResourceName projectile;
		if (!m_Loadout || !script.Call(m_Loadout, "GetCurrentWeaponQueue", false, queue) || !queue)
			return "GUN";

		if (!script.Call(queue, "GetWeapon", false, weapon) || !weapon || !script.Call(weapon, "GetDefaultProjectile", false, projectile) || projectile.IsEmpty())
			return "GUN";

		return RIS_WpnPage.GetKindWord(projectile);
	}

	//------------------------------------------------------------------------------------------------
	protected GenericComponent Find(IEntity owner, string name)
	{
		typename type = name.ToType();
		if (!type || !owner)
			return null;

		return GenericComponent.Cast(owner.FindComponent(type));
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadAim(vector camera[4], notnull RIS_SightState state)
	{
		RIS_FireCue cue = state.m_Cue;
		vector target;
		m_Data.m_bTarget = GetTarget(state, target);
		m_Data.m_bAim = false;
		if (m_Data.m_bTarget)
		{
			m_Data.m_bTargetInView = See(camera, target, m_Data.m_vTarget);
			if (!m_Data.m_bTargetInView)
				m_Data.m_vTarget = GetSide(target - camera[3], camera, m_Data.m_vTarget);

			RIS_Steering steering = state.m_Steering;
			if (cue && steering.m_bFound && m_Data.m_bTargetInView && See(camera, steering.m_vAim, m_Data.m_vAim))
				m_Data.m_bAim = vector.Distance(m_Data.m_vAim, m_Data.m_vTarget) > SMALLEST_LEAD;
		}

		m_Data.m_bImpact = state.m_Weapon && See(camera, state.m_Result.m_vImpact, m_Data.m_vImpact);
		m_Data.m_bWhole = !state.m_bLocked || (cue && cue.m_bOnTarget);
	}

	//------------------------------------------------------------------------------------------------
	//! The sight only has one for weapons it can aim, but the crew has it with every weapon
	protected bool GetTarget(notnull RIS_SightState state, out vector place)
	{
		if (state.m_Cue)
		{
			place = state.m_Cue.m_vTarget;
			return true;
		}

		place = state.m_vCrewTarget;
		return state.m_bCrewTarget;
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadWords(vector eye, notnull RIS_SightState state)
	{
		m_Data.m_sSight = "P-HMD";
		m_Data.m_sSource = string.Empty;
		m_Data.m_sRange = string.Empty;
		vector target;
		if (GetTarget(state, target))
		{
			m_Data.m_sSource = state.m_sTargetWord;
			string distance = GetKilometres(vector.Distance(eye, target));
			if (state.m_bRadarRange)
				m_Data.m_sRange = "R" + distance;
			else if (state.m_sTargetWord == RIS_Radar.MAP_WORD)
				m_Data.m_sRange = "N" + distance;
			else if (state.m_sTargetWord == "TADS" && m_iRange > 0)
				m_Data.m_sRange = m_iRange.ToString();
			else
				m_Data.m_sRange = "A" + distance;
		}
		else if (state.m_Weapon && state.m_Result.m_bHit)
		{
			m_Data.m_sRange = "A" + GetKilometres(vector.DistanceXZ(eye, state.m_Result.m_vImpact));
		}
		else if (m_iRange > 0)
		{
			// What the gunner has measured last
			m_Data.m_sRange = m_iRange.ToString();
		}

		ReadWeapon(state);
		m_Data.m_sReason = GetReason(state);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadWeapon(notnull RIS_SightState state)
	{
		m_Data.m_sWeapon = string.Empty;
		if (state.m_sProjectile.IsEmpty())
			return;

		if (state.m_Weapon && state.m_sProjectile == m_sWas && state.m_iRounds < m_iWas)
			m_fLands = state.m_fTime + state.m_Result.m_fTime;
		else if (state.m_sProjectile != m_sWas || m_fLands > state.m_fTime + 100)
			m_fLands = -1;

		m_sWas = state.m_sProjectile;
		m_iWas = state.m_iRounds;
		string kind = RIS_WpnPage.GetKindWord(state.m_sProjectile);
		int seconds = Math.Ceil(m_fLands - state.m_fTime);
		if (seconds > 0)
			m_Data.m_sWeapon = kind + " TOF=" + seconds.ToString(2);
		else
			m_Data.m_sWeapon = kind + " " + state.m_iRounds.ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! \return the first of these that is true
	protected string GetReason(notnull RIS_SightState state)
	{
		if (state.IsLockNews())
		{
			if (state.m_bLocked)
				return "LOCK ON";

			return "LOCK OFF";
		}

		if (state.IsKnobNews())
			return "BRT " + state.m_iKnob.ToString();

		if (state.m_iRounds == 0 && !state.m_sProjectile.IsEmpty())
			return "NO AMMO";

		if (state.m_Weapon && state.m_Cue && state.m_Steering.m_bBlocked)
			return "BLOCKED";

		if (state.m_bTooClose)
			return "MIN RANGE";

		if (state.m_bWaiting)
			return "LOCK";

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected string GetKilometres(float metres)
	{
		return (metres * 0.001).ToString(-1, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] right,up degrees from the nose to that direction
	protected void Beside(vector direction, out float right, out float up)
	{
		vector local = m_Vehicle.VectorToLocal(direction);
		right = Math.Atan2(local[0], local[2]) * Math.RAD2DEG;
		up = Math.Atan2(local[1], Math.Sqrt(local[0] * local[0] + local[2] * local[2])) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] seen pixels on a 1080p screen from its middle, to the right and down
	//! \return true when that place is before the eye and not too near to the edge of the screen
	protected bool See(vector camera[4], vector place, out vector seen)
	{
		vector way = place - camera[3];
		float ahead = vector.Dot(way, camera[2]);
		if (ahead < 0.01)
			return false;

		float size = m_fFocus / ahead;
		seen = Vector(vector.Dot(way, camera[0]) * size, -vector.Dot(way, camera[1]) * size, 0);
		return Math.AbsFloat(seen[0]) < m_fHalfWidth - EDGE && Math.AbsFloat(seen[1]) < HALF_HEIGHT - EDGE;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] seen where it would be on the screen, which is wrong for what lies behind the eye
	//! \return a place on the side to which the head has to turn
	protected vector GetSide(vector way, vector camera[4], vector seen)
	{
		if (vector.Dot(way, camera[2]) > 0)
			return seen;

		float side = 1000;
		if (vector.Dot(way, camera[0]) < 0)
			side = -1000;

		return Vector(side, 0, 0);
	}
}
