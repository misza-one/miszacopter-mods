//! Connection to the infrared missiles of the WCS armament addon. It reads what their seeker does, so that the
//! displays can show that, and puts out the marks WCS draws over the whole screen for the same. Everything is
//! looked up by name, because the sight also has to work without that addon.
class RIS_WcsSeeker
{
	protected static const string STATION = "WCS_Armament_WeaponStationComponent";
	protected static const string MODULE = "WCS_Armament_InfraredMissileWeaponStationModuleComponent";
	protected static const string STATES = "EIRLockState";

	// Members of the module and of its marks
	protected static const string STATE = "m_eLockState";
	protected static const string SESSION = "m_LocalSeekerSession";
	protected static const string CANDIDATE = "m_CandidateTargetInfraredEmitterComponent";
	protected static const string TARGET = "m_TargetInfraredEmitterComponent";
	protected static const string LAST_PLACE = "m_vTargetWorldPosFallback";
	protected static const string MARKS = "m_LockUIDisplay";
	protected static const string MARKS_ROOT = "m_wLockRootWidget";

	//! Key and function of WCS that lock what the seeker has found, and unlock it again
	protected static const string LOCK_ACTION = "WCS_Armament_ConfirmLock";
	protected static const string LOCK_FUNCTION = "OnConfirmLock";

	//! Parts of the prefab names of the missiles that lock on their own, as the Igla of the Ka-52 does. With the
	//! others the pilot has to do that.
	protected static const ref array<string> LOCKING_MISSILES = {"9K39"};

	//! Seconds the seeker has to see something warm before it locks that, and until it tries that again
	protected static const float LOCK_TIME = 0.5;
	protected static const float LOCK_INTERVAL = 1;

	protected GenericComponent m_Station;

	//! State of the seeker in the last frame, since when it sees something, and when it has tried to lock
	protected int m_iLastState = -1;
	protected float m_fSeen;
	protected float m_fTried = -LOCK_INTERVAL;

	//! What the seeker saw in the last frame, and what it had locked
	protected Managed m_Candidate;
	protected Managed m_Locked;

	//! True after the pilot has unlocked by hand, and what that was. The seeker leaves that alone until it has lost
	//! it, but it may lock something else beside it.
	protected bool m_bReleased;
	protected Managed m_Released;

	//! Null when the pilot has not selected infrared missiles
	protected Managed m_Module;

	//------------------------------------------------------------------------------------------------
	//! Find the pilot's weapons
	void Scan(notnull IEntity vehicle)
	{
		m_Station = null;
		typename station = STATION.ToType();
		if (station)
			m_Station = GenericComponent.Cast(vehicle.FindComponent(station));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] seeker gets what the seeker does
	//! \param[in] missile prefab of what the pilot has selected
	//! \param[in] now world time in seconds
	//! \return false when the pilot has not selected infrared missiles
	bool Update(notnull RIS_Seeker seeker, ResourceName missile, float now)
	{
		m_Module = null;
		ScriptModule script = GetGame().GetScriptModule();
		typename type = MODULE.ToType();
		Managed module;
		if (!m_Station || !type || !script.Call(m_Station, "GetCurrentLoadedModule", false, module) || !module || !module.IsInherited(type))
			return false;

		m_Module = module;
		seeker.m_bRuns = false;
		seeker.m_bSees = false;
		seeker.m_bLocked = false;
		seeker.m_bWaits = false;
		script.Call(m_Station, "GetAimDirection", false, seeker.m_vAxis);

		Managed session;
		if (GetObject(module, SESSION, session))
			script.Call(session, "IsActive", false, seeker.m_bRuns);

		if (!seeker.m_bRuns)
		{
			m_iLastState = -1;
			m_bReleased = false;
			return true;
		}

		int state;
		int field = RIS_WcsLink.FindField(module.Type(), STATE);
		if (field < 0 || !module.Type().GetVariableValue(module, field, state))
			return true;

		if (state == typename.StringToEnum(STATES.ToType(), "LOCKED"))
		{
			seeker.m_bSees = GetPlace(script, TARGET, seeker.m_vTarget);

			// On a server only the place is sent when the target itself is not known here
			field = RIS_WcsLink.FindField(module.Type(), LAST_PLACE);
			if (!seeker.m_bSees && field >= 0 && module.Type().GetVariableValue(module, field, seeker.m_vTarget))
				seeker.m_bSees = seeker.m_vTarget != vector.Zero;

			seeker.m_bLocked = seeker.m_bSees;
		}
		else if (state == typename.StringToEnum(STATES.ToType(), "DETECTED"))
		{
			seeker.m_bWaits = true;
			seeker.m_bSees = GetPlace(script, CANDIDATE, seeker.m_vTarget);
		}

		LockAlone(script, state, missile, now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The real missile takes the target on its own as soon as it sees it well enough
	protected void LockAlone(notnull ScriptModule script, int state, string missile, float now)
	{
		int last = m_iLastState;
		m_iLastState = state;

		int locked = typename.StringToEnum(STATES.ToType(), "LOCKED");

		// WCS has already done what the key asks for, so what counts is the state before
		if (GetGame().GetInputManager().GetActionTriggered(LOCK_ACTION))
		{
			m_bReleased = last == locked;
			m_Released = m_Locked;
		}

		if (state == typename.StringToEnum(STATES.ToType(), "SEARCHING") || (state == locked && last != locked))
			m_bReleased = false;

		if (state == locked)
			GetObject(m_Module, TARGET, m_Locked);

		if (state != typename.StringToEnum(STATES.ToType(), "DETECTED"))
			return;

		// Of several things WCS takes the one nearest to where the seeker looks. That has to stay the same for
		// a moment. On a server it is not known here.
		Managed candidate;
		GetObject(m_Module, CANDIDATE, candidate);
		if (last != state || candidate != m_Candidate || m_fSeen > now)
			m_fSeen = now;

		m_Candidate = candidate;
		if (m_bReleased && (!candidate || candidate == m_Released))
			return;

		if (now - m_fSeen < LOCK_TIME || (now - m_fTried < LOCK_INTERVAL && now >= m_fTried))
			return;

		foreach (string part : LOCKING_MISSILES)
		{
			if (!missile.Contains(part))
				continue;

			// The same call unlocks again, so it must not come twice
			m_fTried = now;
			script.Call(m_Module, LOCK_FUNCTION, false, null);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The marks WCS draws over the whole screen
	void SetOwnMarks(bool visible)
	{
		Managed marks;
		if (!m_Module || !GetObject(m_Module, MARKS, marks))
			return;

		Widget root;
		int field = RIS_WcsLink.FindField(marks.Type(), MARKS_ROOT);
		if (field < 0 || !marks.Type().GetVariableValue(marks, field, root) || !root)
			return;

		if (visible)
			root.SetOpacity(1);
		else
			root.SetOpacity(0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] name member of the module that knows what is warm
	//! \param[out] place where that is
	protected bool GetPlace(notnull ScriptModule script, string name, out vector place)
	{
		Managed found;
		if (!GetObject(m_Module, name, found))
			return false;

		ScriptComponent emitter = ScriptComponent.Cast(found);
		if (!emitter || !emitter.GetOwner())
			return false;

		vector local;
		script.Call(emitter, "GetPosition", false, local);
		place = emitter.GetOwner().CoordToParent(local);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the owner has no such member, or when that is empty
	protected bool GetObject(notnull Managed owner, string name, out Managed member)
	{
		int field = RIS_WcsLink.FindField(owner.Type(), name);
		return field >= 0 && owner.Type().GetVariableValue(owner, field, member) && member;
	}
}
