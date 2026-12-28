//! Compares where the weapon points with where it has to point, and says when to fire.
class RIS_FireCue
{
	//! Seconds between the signal and the moment the pilot has pressed the trigger
	static const float REACTION = 0.3;

	//! Degrees the weapon may point past the right direction. The pods scatter rockets wider than that.
	protected static const float PITCH_TOLERANCE = 0.15;
	protected static const float YAW_TOLERANCE = 0.3;

	//! Close to the target the same number of metres is a wider angle: this near the middle is a hit, too
	protected static const float NEAR_MISS = 3;

	//! The signal goes out, and a gun stops, when the error gets this many times bigger than allowed
	protected static const float RELEASE = 1.5;

	//! Seconds without the signal after which it counts as a new one
	protected static const float PAUSE = 1;

	//! Degrees between two frames, more than that is not a sweep over the target but a jump
	protected static const float LARGEST_SWEEP = 3;

	vector m_vTarget;

	//! True when the target is not on the ground
	bool m_bFlies;

	//! A gun fires on while the trigger is held, it must not stop and start again at every small movement
	bool m_bIsGun;

	//! True while a series of rockets leaves the pods
	bool m_bIsSeries;

	//! Without anything to fire there is no signal
	bool m_bLoaded;

	//! Metres from the helicopter to the target
	float m_fDistance;

	//! Metres the rockets fall behind the target, negative in front of it
	float m_fLong;

	//! Degrees the nose has to turn to the right and to come up, negative to the left and down
	float m_fTurn;
	float m_fRaise;

	//! False when the error is too small to matter
	bool m_bWrongRange;
	bool m_bWrongHeading;

	//! Signal for the pilot
	bool m_bFire;

	//! True when rockets fired at this very moment hit the target
	bool m_bOnTarget;

	protected bool m_bCompared;
	protected float m_fFireStart;
	protected float m_fLastFire = -PAUSE;

	//------------------------------------------------------------------------------------------------
	//! \param[in] from the helicopter
	//! \param[in] now impact of rockets fired right now
	//! \param[in] rockets direction of the rockets
	//! \param[in] turning turning speed of the helicopter
	//! \param[in] steering direction that hits the target
	//! \param[in] time world time in seconds
	//! \return true when a new signal to fire begins
	bool Update(vector from, notnull RIS_FlightResult now, vector rockets, vector turning, notnull RIS_Steering steering, float time)
	{
		m_fDistance = vector.DistanceXZ(from, m_vTarget);
		m_fLong = vector.DistanceXZ(from, now.m_vLevel) - m_fDistance;
		if (!steering.m_bFound)
		{
			Reset();
			return false;
		}

		float lastRaise = m_fRaise;
		Compare(rockets, steering.m_vDirection, m_fRaise, m_fTurn);
		float near = Math.Atan2(NEAR_MISS, vector.Distance(from, m_vTarget)) * Math.RAD2DEG;
		float pitchTolerance = Math.Max(PITCH_TOLERANCE, near);
		float yawTolerance = Math.Max(YAW_TOLERANCE, near);
		m_bWrongRange = Math.AbsFloat(m_fRaise) > pitchTolerance;
		m_bWrongHeading = Math.AbsFloat(m_fTurn) > yawTolerance;

		// A quick movement can take the nose over the right direction between two frames
		bool passed = m_bCompared && lastRaise * m_fRaise < 0 && Math.AbsFloat(lastRaise - m_fRaise) < LARGEST_SWEEP;
		m_bCompared = true;

		// Something can stop the rockets in their present direction, too
		bool isStopped = now.m_bHit && vector.DistanceXZ(from, now.m_vImpact) < m_fDistance - RIS_RocketSimulator.GetNearTarget(m_fDistance);
		float allowed = 1;
		if ((m_bIsGun || m_bIsSeries) && m_bOnTarget)
			allowed = RELEASE;

		bool isAimed = Math.AbsFloat(m_fTurn) <= yawTolerance * allowed && (Math.AbsFloat(m_fRaise) <= pitchTolerance * allowed || passed);
		m_bOnTarget = !steering.m_bBlocked && !isStopped && isAimed;

		float raise, turn;
		vector ahead = rockets + SCR_Math3D.Cross(turning, rockets) * REACTION;
		Compare(ahead.Normalized(), steering.m_vDirection, raise, turn);
		allowed = 1;
		if (m_bFire)
			allowed = RELEASE;

		bool willHit = m_bLoaded && !steering.m_bBlocked && Math.AbsFloat(raise) < pitchTolerance * allowed && Math.AbsFloat(turn) < yawTolerance * allowed;
		bool isNew = willHit && !m_bFire && time - m_fLastFire > PAUSE;
		if (willHit && !m_bFire)
			m_fFireStart = time;

		// A short chance has to stay visible until the pilot can react to it
		m_bFire = willHit || (m_bFire && time - m_fFireStart < REACTION);
		if (m_bFire)
			m_fLastFire = time;

		return isNew;
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_bFire = false;
		m_bOnTarget = false;
		m_bCompared = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] raise degrees from one direction up to the other
	//! \param[out] turn degrees from one direction to the other, positive to the right
	protected void Compare(vector from, vector to, out float raise, out float turn)
	{
		raise = (Math.Asin(to[1]) - Math.Asin(from[1])) * Math.RAD2DEG;
		float side = to[0] * from[2] - to[2] * from[0];
		float along = to[0] * from[0] + to[2] * from[2];
		turn = Math.Atan2(side, along) * Math.RAD2DEG;
	}
}
