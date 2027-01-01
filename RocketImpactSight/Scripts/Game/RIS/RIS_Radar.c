//! The radar in the nose of the Ka-52, after its real Arbalet. It sweeps over a sector ahead and finds vehicles and
//! helicopters that nothing hides. It does not know friend from foe, so the crew marks them, and does not find people. The crew takes one
//! of them as the target for the sight, and from then on the radar follows it.
//! There is one radar for the pilot and the gunner: it is on for both, and they have the same range. But each of them has a
//! target of their own, whatever it was chosen with, also when it is only a place on the ground. The gunner sees that of the
//! pilot everywhere, the pilot that of the gunner only on the radar and the map.
//! Every player's game looks for itself, only what the crew has chosen goes through the server.
//! A short look is enough: what it has found stays in RIS_RadarMemory when it is switched off, and the key goes through these
//! places, too. The cameras turn there, and only with them such a place becomes a vehicle again.
class RIS_Radar : Managed
{
	//! What the helmet of the AH-64D calls a target that was chosen on the map
	static const string MAP_WORD = "TRN";

	//! Keys of the crew, and the contexts they work in
	protected static const string SWITCH_ACTION = "RIS_Radar";
	protected static const string OFF_ACTION = "RIS_RadarOff";
	protected static const string SCAN_ACTION = "RIS_RadarScan";
	protected static const string SWITCH_CONTEXT = "RIS_RadarContext";
	protected static const string TARGET_ACTION = "RIS_RadarTarget";
	protected static const string TARGET_CONTEXT = "RIS_RadarTargetContext";
	protected static const string HOSTILE_ACTION = "RIS_MarkHostile";
	protected static const string UNKNOWN_ACTION = "RIS_MarkUnknown";
	protected static const string OWN_ACTION = "RIS_MarkOwn";
	protected static const string CLEAR_ACTION = "RIS_ClearOld";
	protected static const string MARK_CONTEXT = "RIS_MarkContext";

	//! Degrees added to the beam, so that nothing slips through between two frames
	protected static const float BEAM = 0.5;

	//! Metres to the edge of the picture. The knob and the wheel set anything between the least and the most of a helicopter in
	//! such steps. No radar has less or more than these.
	protected static const int LEAST_RANGE = 2000;
	protected static const int MOST_RANGE = 10000;
	protected static const int RANGE_STEP = 100;

	//! Metres below which it finds nothing
	protected static const float NEAREST = 50;

	//! Where to look at the highest part of a vehicle, as a part of its height, and metres it can be above the middle. The box around
	//! a dish or a rail that stands up is much higher than the thing itself. With three metres a battery and the helicopter come
	//! into each other's sight at the same time.
	protected static const float UPPER_EDGE = 0.85;
	protected static const float HIGHEST_PART = 3;

	//! As many as the real one can follow at a time
	protected static const int MOST = 20;

	//! Seconds after which something goes out that the beam does not find any more, and for which the radar knows where
	//! exactly it is, long enough for the way there and back
	protected static const float FORGET_TIME = 9;
	protected static const float WATCH_TIME = 4.3;

	//! Seconds between two looks at the target, how long the radar goes by the last ones when it cannot see the
	//! target any more
	protected static const float LOOK_INTERVAL = 0.25;
	protected static const float LOSE_TIME = 8;

	//! Seconds after which a place counts no more that the gunner's camera has let go
	protected static const float LET_GO_TIME = 1;

	//! Metres above the ground from which a place the gunner has locked is only the sky
	protected static const float IN_THE_SKY = 40;

	//! Metres between two places that count as the same
	static const float SAME_PLACE = 2;

	//! Metres from the cross of a camera within which the crew sees what is there
	protected static const float LOOK_NEAR = 30;

	//! Metres beside the body of something that still count as a hit on it
	protected static const float NEAR_BODY = 0.3;

	//! Key of the game for the switches in the cockpit, and seconds after which it counts as held
	protected static const string USE_ACTION = "PerformAction";
	protected static const float HOLD_TIME = 0.5;

	//! Seconds without the key after which it begins again with what is nearest to the line of sight
	protected static const float PICK_PAUSE = 4;

	//! Makes a place farther than all others that the radar has found empty, so that it comes last. The same for what the crew
	//! has marked as its own.
	protected static const float EMPTY = 1000;

	//! Sine of the angle below the nose at which somebody looks into the cockpit and not at a target
	protected static const float LOOKS_INSIDE = -0.3;

	//! After a longer time than this between two frames the player has looked at the map, and after a much longer one
	//! the radar knows nothing any more
	protected static const float LONGEST_FRAME = 0.1;
	protected static const float LONGEST_PAUSE = 20;

	//! All vehicles there are, for all radars, and what else a radar shall find, like the launcher of a battery. On a server
	//! without a player only the latter.
	protected static ref array<IEntity> s_aVehicles = {};

	//! Those of them that are no vehicle and always stand at the same place
	protected static ref array<IEntity> s_aStanding = {};

	//! What the player has chosen last, for the next helicopter
	protected static bool s_bOn;

	protected IEntity m_Vehicle;

	//! Knows what the crew has chosen
	protected SCR_HelicopterControllerComponent m_Crew;
	protected ref RIS_Obstacles m_Obstacles;
	protected ref RIS_RadarKind m_Kind;
	//! What a destroyed helicopter loses, and its radar with it
	protected ref array<IEntity> m_aParts;

	//! What the player has pressed on the page of the radar
	protected bool m_bNextAsked;

	//! Where the player has looked from in the last frame, and the unit vector to where they have looked
	protected vector m_vEye;
	protected vector m_vLook;
	protected bool m_bReleaseAsked;

	//! What a button of a page does that the player holds down now, and for how many seconds, below zero while there is none
	protected RIS_ERadarButton m_eButton;
	protected float m_fButtonHeld = -1;

	protected ref RIS_HeldKey m_SwitchKey = new RIS_HeldKey(SWITCH_ACTION, SWITCH_CONTEXT);
	protected ref RIS_HeldKey m_ScanKey = new RIS_HeldKey(SCAN_ACTION, SWITCH_CONTEXT);
	protected ref RIS_HeldKey m_TargetKey = new RIS_HeldKey(TARGET_ACTION, TARGET_CONTEXT);
	protected ref RIS_HeldKey m_ClearKey = new RIS_HeldKey(CLEAR_ACTION, MARK_CONTEXT);
	protected ref RIS_Knob m_RangeKnob = new RIS_Knob("RIS_RadarRangeKnob");
	protected ref array<ref RIS_RadarContact> m_aContacts = {};

	//! For the paper maps of the own side
	protected ref RIS_TeamReport m_Report = new RIS_TeamReport();

	//! What it has lost, and which of it the player has chosen as their target, null while that is something else
	protected ref RIS_RadarMemory m_Memory = new RIS_RadarMemory();
	protected ref RIS_RadarTrace m_Recalled;

	//! What the player has already gone through with the key. To look at a place takes time, so what is remembered counts
	//! until all of it had its turn.
	protected ref array<RIS_RadarContact> m_aPassed = {};
	protected ref array<RIS_RadarTrace> m_aPassedTraces = {};

	//! True when that was also the place on the ground the other one has chosen
	protected bool m_bPassedPlace;

	//! What the pilot has chosen and what the gunner has, and which of them is that of the player
	protected ref RIS_CrewTarget m_PilotTarget = new RIS_CrewTarget(RIS_ESeat.PILOT);
	protected ref RIS_CrewTarget m_GunnerTarget = new RIS_CrewTarget(RIS_ESeat.GUNNER);
	protected RIS_CrewTarget m_Own;
	protected RIS_CrewTarget m_Other;

	//! What the crew has marked, a target keeps its place in the list as long as it has a mark (GetMarkNumber)
	protected ref array<RplId> m_aNumbered = {};

	//! Number of the last target, and of the one of the pilot that the gunner's key has already gone to
	protected int m_iNumber;
	protected int m_iOffered;

	//! Camera of the gunner, for the pilot, too. Null in a helicopter without one.
	protected ref RIS_GunnerCamera m_Gunner;

	//! The camera in the nose, null in a helicopter without its screen. In its picture the key takes what is seen there.
	protected RIS_CameraPage m_Page;

	//! What the player has already gone through in that picture
	protected ref array<IEntity> m_aCaught = {};

	//! True while the gunner's camera stays on a place that is only remembered
	protected bool m_bOnRecalled;

	//! What the radar has turned the gunner's camera to, null when the gunner turns it
	protected ref RIS_RadarContact m_InCamera;
	protected bool m_bStarted;

	//! Time of the radar in seconds, it stands still while the player looks at the map
	protected float m_fTime;
	protected float m_fUpdated;
	protected float m_fNextLook;
	protected float m_fPicked;

	//! Degrees from the nose to the beam, and 1 while it goes to the right, -1 to the left
	protected float m_fBeam;
	protected int m_iWay = 1;

	//! True while the radar was on in the last frame, and how many ways from edge to edge a single scan still has, 0 when the
	//! radar stays on
	protected bool m_bWasLit;
	protected int m_iScan;

	//! What there was before the key was pressed, for the case that it is held
	protected bool m_bWasOn;
	protected int m_iWasRange;

	//------------------------------------------------------------------------------------------------
	//! \return null for a helicopter without a radar
	static RIS_Radar Create(notnull IEntity vehicle, notnull SCR_HelicopterControllerComponent crew)
	{
		array<IEntity> parts;
		RIS_RadarKind kind = RIS_RadarKind.Find(vehicle, parts);
		if (!kind)
			return null;

		RIS_Radar radar = new RIS_Radar();
		radar.m_Vehicle = vehicle;
		radar.m_Crew = crew;
		radar.m_Obstacles = new RIS_Obstacles(vehicle.GetWorld(), vehicle);
		radar.m_Kind = kind;
		radar.m_aParts = parts;
		if (kind.HasGunner())
			radar.m_Gunner = RIS_GunnerCamera.Find(vehicle);

		radar.TakeSeat(RIS_ESeat.PILOT);
		return radar;
	}

	//------------------------------------------------------------------------------------------------
	//! Every vehicle calls this once. Other addons call it by its name for what is no vehicle and shall be found all the same:
	//! something with a network of its own that does not move, on the server and in the game of every player.
	static void Register(notnull IEntity vehicle)
	{
		s_aVehicles.Insert(vehicle);
		if (Vehicle.Cast(vehicle))
			return;

		s_aStanding.RemoveItem(null);
		s_aStanding.Insert(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for what a crew may take as its target
	static bool CanBeTarget(IEntity entity)
	{
		return entity && (Vehicle.Cast(entity) || s_aStanding.Contains(entity));
	}

	//------------------------------------------------------------------------------------------------
	//! \return what is no vehicle and stands at that place, like a launcher, null when nothing does
	static IEntity FindStanding(vector place)
	{
		foreach (IEntity entity : s_aStanding)
		{
			if (!entity || IsDestroyed(entity))
				continue;

			vector low, high;
			entity.GetBounds(low, high);
			vector local = entity.CoordToLocal(place);
			bool isInside = true;
			for (int i = 0; i < 3; i++)
			{
				if (local[i] < low[i] - NEAR_BODY || local[i] > high[i] + NEAR_BODY)
					isInside = false;
			}

			if (isInside)
				return entity;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return all vehicles there are, some of them may be null
	static array<IEntity> GetVehicles()
	{
		return s_aVehicles;
	}

	//------------------------------------------------------------------------------------------------
	bool IsForGunner()
	{
		return m_Kind.HasGunner();
	}

	//------------------------------------------------------------------------------------------------
	void SetPage(notnull RIS_CameraPage page)
	{
		m_Page = page;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the nearest range there is, in metres
	static int ClampRange(float range)
	{
		return Math.ClampInt(Math.Round(range / RANGE_STEP) * RANGE_STEP, LEAST_RANGE, MOST_RANGE);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the player can use it
	//! \param[in] eye where the player looks from
	//! \param[in] look direction in which the player looks
	//! \param[in] now world time in seconds
	//! \param[in] camera the player's own camera, null for the pilot
	void Update(vector eye, vector look, float now, RIS_GunnerCamera camera = null)
	{
		if (camera)
			TakeSeat(RIS_ESeat.GUNNER);
		else
			TakeSeat(RIS_ESeat.PILOT);

		if (m_aParts.Contains(null))
		{
			m_Own.Clear();
			m_Other.Clear();
			return;
		}

		if (now - m_fUpdated > LONGEST_PAUSE)
			Lose(m_fUpdated);

		float passed = Math.Clamp(now - m_fUpdated, 0, LONGEST_FRAME);
		m_fUpdated = now;
		m_vEye = eye;
		m_vLook = look;
		m_fTime += passed;
		UpdateSwitch(passed);
		if (m_RangeKnob.Update())
			SetRange(Math.Lerp(GetLeastRange(), GetMostRange(), m_RangeKnob.GetPart()));

		ShareTargets();

		// Whoever has switched it on, the beam begins at the edge, so that a single scan passes everything twice
		if (IsOn() && !m_bWasLit)
		{
			m_fBeam = -GetSector();
			m_iWay = 1;
		}

		m_bWasLit = IsOn();
		if (m_bWasLit)
			Sweep(passed);
		else
			StandBy();

		Forget();
		FollowTargets(camera);
		foreach (RIS_RadarTrace trace : m_Memory.GetTraces())
			trace.m_eMark = GetMark(trace.m_Id);

		m_Memory.Update(m_aContacts, now, m_fTime);
		UpdateMarks(passed);
		FollowRecalled();
		m_Report.Update(this, m_Crew, m_aContacts, now, m_fTime);
		UpdateButton(passed);

		// Without the radar the key is only for the targets there are, for what is remembered and for what the camera in the nose
		// can catch. It takes the next target when it is let go, because held it lets go the one there is, and must not go on to another before.
		if (IsOn() || HasTarget() || !m_Other.IsEmpty() || IsPictureLookedAt() || m_bReleaseAsked || !m_Memory.IsEmpty())
		{
			m_TargetKey.Update(passed);
			if (m_Page && m_Page.IsAsked())
				ChooseInPicture(eye, look, camera, false);
			else if (m_TargetKey.m_bTapped || m_bNextAsked)
				Choose(eye, look, camera);
			else if (m_TargetKey.m_bHeld || m_bReleaseAsked)
				Drop(camera);
		}
		else
		{
			m_TargetKey.Reset();
		}

		if (camera && camera.HasLocked())
			TakeLocked(camera);

		m_bNextAsked = false;
		m_bReleaseAsked = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeSeat(RIS_ESeat seat)
	{
		if (seat == RIS_ESeat.GUNNER)
		{
			m_Own = m_GunnerTarget;
			m_Other = m_PilotTarget;
		}
		else
		{
			m_Own = m_PilotTarget;
			m_Other = m_GunnerTarget;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! What is left to do while the radar is off: only targets that were chosen with something else stay
	protected void StandBy()
	{
		if (m_InCamera != m_Own.m_Contact)
			m_InCamera = null;

		Lose(m_fUpdated);
		if (m_Own.m_Contact)
			m_aContacts.Insert(m_Own.m_Contact);

		if (m_Other.m_Contact && m_Other.m_Contact != m_Own.m_Contact)
			m_aContacts.Insert(m_Other.m_Contact);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when somebody of the crew has chosen it
	protected bool IsTarget(notnull RIS_RadarContact contact)
	{
		return contact == m_Own.m_Contact || contact == m_Other.m_Contact;
	}

	//------------------------------------------------------------------------------------------------
	//! The radar does not follow anything any more, but remembers it. What the crew has chosen is no memory.
	//! \param[in] now world time in seconds at which it still did
	protected void Lose(float now)
	{
		foreach (RIS_RadarContact contact : m_aContacts)
		{
			if (!IsTarget(contact) && !(contact.m_Entity && IsDestroyed(contact.m_Entity)))
				Remember(contact, now);
		}

		m_aContacts.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] now world time in seconds
	protected void Remember(notnull RIS_RadarContact contact, float now)
	{
		RIS_RadarTrace trace = m_Memory.Keep(contact, now, m_fTime);

		// What the player has gone through as a vehicle must not come again as a place
		if (m_aPassed.Contains(contact))
			m_aPassedTraces.Insert(trace);
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the radar has lost
	RIS_RadarMemory GetMemory()
	{
		return m_Memory;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the target of the player was when the radar saw it last, null while it is no remembered place
	RIS_RadarTrace GetRecalled()
	{
		return m_Recalled;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the same for the target of the other one of the crew
	RIS_RadarTrace GetOtherRecalled()
	{
		if (m_Other.m_eSource != RIS_ETargetSource.MEMORY || !m_Other.m_bHasPlace)
			return null;

		return m_Memory.FindAt(m_Other.m_vPlace);
	}

	//------------------------------------------------------------------------------------------------
	//! \return how old the target of the player is, empty while it is no remembered place
	string GetAimAge()
	{
		if (!m_Recalled)
			return string.Empty;

		return RIS_LinePicture.GetAge(m_Memory.GetAge(m_Recalled));
	}

	//------------------------------------------------------------------------------------------------
	//! \return the same in seconds, -1 when the target of the player is not remembered
	float GetAimSeconds()
	{
		if (!m_Recalled)
			return -1;

		return m_Memory.GetAge(m_Recalled);
	}

	//------------------------------------------------------------------------------------------------
	//! \return what draws into the picture of the gunner's camera of this helicopter
	RIS_GunnerSight CreateGunnerSight()
	{
		return m_Kind.CreateGunnerSight();
	}

	//------------------------------------------------------------------------------------------------
	//! A remembered place is the target only as long as the memory has it. When the radar finds the vehicle again, that is the
	//! target once more.
	protected void FollowRecalled()
	{
		if (m_Own.m_eSource != RIS_ETargetSource.MEMORY || !m_Own.m_bHasPlace)
		{
			m_Recalled = null;
			return;
		}

		RIS_RadarTrace chosen = m_Recalled;
		if (!chosen || m_Memory.GetTraces().Contains(chosen))
		{
			m_Recalled = m_Memory.FindAt(m_Own.m_vPlace);
			return;
		}

		m_Recalled = null;
		foreach (RIS_RadarContact contact : m_aContacts)
		{
			if (!contact.m_Entity || !chosen.IsSame(contact))
				continue;

			// The other one of the crew may have found it with a camera
			RIS_ETargetSource source = RIS_ETargetSource.RADAR;
			if (contact == m_Other.m_Contact)
				source = m_Other.m_eSource;

			m_Crew.RIS_TakeRadarTarget(m_Own.m_eSeat, RIS_NetworkNumber.Get(contact.m_Entity), source);
			ShareTargets();
			return;
		}

		m_Crew.RIS_DropRadarTarget(m_Own.m_eSeat, RplId.Invalid(), true);
		ShareTargets();
	}

	//------------------------------------------------------------------------------------------------
	//! A button of a page like the keys: it does one thing when it is pressed, and another when it is held
	void HoldButton(RIS_ERadarButton button)
	{
		m_eButton = button;
		m_fButtonHeld = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateButton(float passed)
	{
		if (m_fButtonHeld < 0)
			return;

		m_fButtonHeld += passed;
		bool isHeld = m_fButtonHeld >= HOLD_TIME;
		if (!isHeld && GetGame().GetInputManager().GetActionValue(USE_ACTION) != 0)
			return;

		m_fButtonHeld = -1;
		if (m_eButton == RIS_ERadarButton.CLEAR)
			ClearOld(isHeld);
		else if (m_eButton == RIS_ERadarButton.SCAN && !HasAntenna())
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK_FAIL);
		else if (m_eButton == RIS_ERadarButton.SCAN && isHeld)
			SwitchTo(true);
		else if (m_eButton == RIS_ERadarButton.SCAN && IsOn())
			SwitchTo(false);
		else if (m_eButton == RIS_ERadarButton.SCAN)
			Scan();
		else if (isHeld)
			AskRelease();
		else
			AskNext();
	}

	//------------------------------------------------------------------------------------------------
	//! The keys for the marks, and the one that clears what is old
	protected void UpdateMarks(float passed)
	{
		if (!CanMark() && m_Memory.IsEmpty())
		{
			m_ClearKey.Reset();
			return;
		}

		m_ClearKey.Update(passed);
		if (m_ClearKey.m_bTapped || m_ClearKey.m_bHeld)
			ClearOld(m_ClearKey.m_bHeld);

		InputManager input = GetGame().GetInputManager();
		if (input.GetActionTriggered(HOSTILE_ACTION))
			Mark(RIS_EMark.HOSTILE);
		else if (input.GetActionTriggered(UNKNOWN_ACTION))
			Mark(RIS_EMark.UNKNOWN);
		else if (input.GetActionTriggered(OWN_ACTION))
			Mark(RIS_EMark.OWN);
	}

	//------------------------------------------------------------------------------------------------
	//! Forget what the radar does not see any more
	//! \param[in] all false when that with a mark stays
	protected void ClearOld(bool all)
	{
		if (all)
		{
			m_Memory.Clear();
			m_Crew.RIS_ClearTeam();
		}
		else
		{
			m_Memory.ClearUnmarked();
		}

		m_aPassedTraces.Clear();
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_OFF);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the number of what the crew has marked, from 1 on. It stays the same when another one loses its mark.
	int GetMarkNumber(RplId vehicle)
	{
		array<RplId> marked = m_Crew.RIS_GetMarked();
		foreach (int i, RplId old : m_aNumbered)
		{
			if (!marked.Contains(old))
				m_aNumbered[i] = RplId.Invalid();
		}

		foreach (RplId one : marked)
		{
			if (m_aNumbered.Contains(one))
				continue;

			int free = m_aNumbered.Find(RplId.Invalid());
			if (free < 0)
				m_aNumbered.Insert(one);
			else
				m_aNumbered[free] = one;
		}

		return m_aNumbered.Find(vehicle) + 1;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the crew takes that vehicle for
	RIS_EMark GetMark(RplId vehicle)
	{
		return m_Crew.RIS_GetMark(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the same for the target of the player
	RIS_EMark GetOwnMark()
	{
		return GetMark(GetOwnId());
	}

	//------------------------------------------------------------------------------------------------
	//! \return the vehicle that is the target of the player or was at the remembered place, not valid when there is none
	protected RplId GetOwnId()
	{
		if (m_Own.m_Contact)
			return m_Own.m_Contact.m_Id;

		if (m_Recalled)
			return m_Recalled.m_Id;

		return RplId.Invalid();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the target of the player can have a mark: a vehicle, or the place of one that is remembered
	bool CanMark()
	{
		return GetOwnId().IsValid();
	}

	//------------------------------------------------------------------------------------------------
	//! The target of the player gets this mark, for the whole crew. The same mark once more takes it away.
	void Mark(RIS_EMark mark)
	{
		RplId vehicle = GetOwnId();
		if (!vehicle.IsValid())
		{
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK_FAIL);
			return;
		}

		if (GetMark(vehicle) == mark)
			mark = RIS_EMark.NONE;

		m_Crew.RIS_SetMark(vehicle, mark);
		m_Report.Forget(vehicle);
		m_Report.Hurry();
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the own side sees the marks on its paper maps
	bool IsSharing()
	{
		return m_Crew.RIS_IsSharing();
	}

	//------------------------------------------------------------------------------------------------
	void Share(bool shares)
	{
		m_Crew.RIS_Share(shares);
		m_Report.Hurry();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] entity something the radar does not take for a target any more
	//! \return true while the beam reaches it or a camera is on it, so that the crew knows what has become of it
	bool IsLookedAt(notnull IEntity entity)
	{
		vector middle = GetMiddle(entity);
		vector place;
		IEntity followed;
		if (m_Page && m_Page.GetPlace(place) && vector.Distance(place, middle) < LOOK_NEAR)
			return true;

		if (m_Gunner && m_Gunner.GetFollowed(followed, place) && (followed == entity || vector.Distance(place, middle) < LOOK_NEAR))
			return true;

		float distance;
		float bearing = GetBearing(middle, distance);
		if (!IsOn() || Math.AbsFloat(bearing) > GetSector() || distance < NEAREST || distance > GetRange())
			return false;

		return Reaches(entity, middle);
	}

	//------------------------------------------------------------------------------------------------
	bool IsOn()
	{
		return m_Crew && m_Crew.RIS_IsRadarOn() && HasAntenna();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] position middle of the target, or where it should be while something hides it
	//! \return the target of the player, null when they have not taken one
	RIS_RadarContact GetTarget(out vector position)
	{
		return m_Own.GetVehicle(m_fTime, position);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] position the target or, while something hides it, where it should be
	//! \return true when the player has a target: a vehicle or a place
	bool GetAim(out vector position)
	{
		return m_Own.GetAim(m_fTime, position);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] position like that of the player's own target
	//! \param[out] contact null when it is only a place
	//! \return true when the other one of the crew has a target
	bool GetOtherAim(out vector position, out RIS_RadarContact contact)
	{
		contact = m_Other.GetVehicle(m_fTime, position);
		return m_Other.GetAim(m_fTime, position);
	}

	//------------------------------------------------------------------------------------------------
	//! \return who the other one of the crew is, in the letters of RIS_Strokes: the pilot, or the turret of the gunner
	string GetOtherName()
	{
		if (m_Other.m_eSeat == RIS_ESeat.PILOT)
			return "nilOT";

		return "TA";
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the radar only guesses where the target of the other one is
	bool IsOtherHidden()
	{
		return m_Other.IsHidden(m_fTime);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for the gunner
	bool IsGunner()
	{
		return m_Own.m_eSeat == RIS_ESeat.GUNNER;
	}

	//------------------------------------------------------------------------------------------------
	//! What the camera in the nose follows: the target of the player, and for a gunner without one that of the pilot
	//! \param[out] position like that of a target
	//! \param[out] isVehicle false for a place
	//! \param[out] number higher for a newer target
	//! \return false when there is none
	bool GetShown(out vector position, out bool isVehicle, out int number)
	{
		RIS_CrewTarget target = m_Own;
		if (m_Own.IsEmpty() && IsGunner())
			target = m_Other;

		number = target.m_iNumber;
		isVehicle = target.GetVehicle(m_fTime, position) != null;
		return target.GetAim(m_fTime, position);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that place is the target of the player
	bool IsPlace(vector place)
	{
		return m_Own.IsPlace(place);
	}

	//------------------------------------------------------------------------------------------------
	//! \return a number that changes with every new target
	int GetNumber()
	{
		return m_Own.m_iNumber;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the word for what the target was chosen with: the names of the pages in the cockpit, the turret and the memory
	string GetSource()
	{
		switch (m_Own.m_eSource)
		{
			case RIS_ETargetSource.CAMERA: return "OnC";
			case RIS_ETargetSource.GUNNER: return "TA";
			case RIS_ETargetSource.MAP: return "HBg";
			case RIS_ETargetSource.MEMORY: return "nAM";
		}

		return "PlC";
	}

	//------------------------------------------------------------------------------------------------
	//! \return the same for the pages of the AH-64D
	string GetSourceWord()
	{
		switch (m_Own.m_eSource)
		{
			case RIS_ETargetSource.CAMERA: return "VID";
			case RIS_ETargetSource.GUNNER: return "TADS";
			case RIS_ETargetSource.MAP: return "TSD";
			case RIS_ETargetSource.MEMORY: return "MEM";
		}

		return "FCR";
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] isSeen true when the radar sees it, so that the distance is that of the radar
	//! \return the number of the target on the map of the AH-64D, or the word for what it was chosen with
	string GetTargetWord(out bool isSeen)
	{
		vector position;
		RIS_RadarContact target = GetTarget(position);
		isSeen = target && m_Own.m_eSource == RIS_ETargetSource.RADAR;

		// A place chosen on the map, as the real one calls it
		if (m_Own.m_eSource == RIS_ETargetSource.MAP)
			return MAP_WORD;

		if (!target || m_Own.m_eSource == RIS_ETargetSource.GUNNER)
			return GetSourceWord();

		int number = GetMarkNumber(target.m_Id);
		if (number > 0)
			return "T" + number.ToString(2);

		return GetSourceWord();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when somebody sits at the gunner's camera who is no player. What such a one aims at is no target of the
	//! crew.
	bool HasOwnGunner()
	{
		if (!m_Kind.HasGunner())
			return true;

		return m_Gunner && m_Gunner.IsManned() && !m_Gunner.IsMannedByPlayer();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the player has caught the target with the camera in the nose
	bool IsCaught()
	{
		return m_Own.m_Contact && m_Own.m_eSource == RIS_ETargetSource.CAMERA;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while something hides the target from the camera that has caught it
	bool IsHiddenFromCamera()
	{
		return IsCaught() && m_fTime - m_Own.m_fWatched > RIS_CrewTarget.HIDDEN_TIME;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the radar only guesses where the target is
	bool IsTargetHidden()
	{
		return m_Own.IsHidden(m_fTime);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the beam finds it every time, so that the radar knows where it is now
	bool IsWatched(notnull RIS_RadarContact contact)
	{
		return contact.m_Entity && m_fTime - contact.m_fSeen < WATCH_TIME;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the key for the next target has something of the radar or its memory to go through
	bool KnowsAny()
	{
		return !m_aContacts.IsEmpty() || !m_Memory.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	array<ref RIS_RadarContact> GetContacts()
	{
		return m_aContacts;
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres to the edge of the picture. Before anybody of the crew has switched the radar on or chosen a range there is
	//! none (0), then the one it will begin with.
	float GetRange()
	{
		int range = m_Crew.RIS_GetRadarRange();
		if (range == 0)
			range = m_Kind.GetLastRange();

		return m_Kind.GetRange(ClampRange(range));
	}

	//------------------------------------------------------------------------------------------------
	//! \return 0 for the shortest range, 1 for the longest
	float GetRangePart()
	{
		float least = GetLeastRange();
		return (GetRange() - least) / (GetMostRange() - least);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false for a helicopter without its antenna, or after it has lost that
	bool HasAntenna()
	{
		return m_Vehicle && m_Kind.HasAntenna(m_Vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres, those the key goes through
	array<int> GetRanges()
	{
		return m_Kind.GetRanges();
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres
	int GetLeastRange()
	{
		return m_Kind.GetRanges()[0];
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres
	int GetMostRange()
	{
		return m_Kind.GetRanges()[m_Kind.GetRanges().Count() - 1];
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from the nose to either edge of the sector
	float GetSector()
	{
		return m_Kind.GetSector();
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from the nose to the beam, positive to the right
	float GetBeam()
	{
		return m_fBeam;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] distance metres to there on the map
	//! \return degrees from the nose to there, positive to the right
	float GetBearing(vector position, out float distance)
	{
		vector way = position - m_Vehicle.GetOrigin();
		vector ahead = m_Vehicle.GetTransformAxis(2);
		float along = way[0] * ahead[0] + way[2] * ahead[2];
		float aside = way[0] * ahead[2] - way[2] * ahead[0];
		way[1] = 0;
		distance = way.Length();
		return Math.Atan2(aside, along) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! The beam goes to the other edge and back once, then the radar is off again. What it has found is remembered.
	void Scan()
	{
		if (IsOn())
			m_Kind.KeepRange(m_Crew.RIS_GetRadarRange());

		// It does not count as switched on for the next helicopter
		s_bOn = false;
		m_iScan = 2;
		m_fBeam = -GetSector();
		m_iWay = 1;
		m_Crew.RIS_SwitchRadar(true, m_Kind.GetLastRange());
	}

	//------------------------------------------------------------------------------------------------
	//! \return true during a single scan of this player
	bool IsScanning()
	{
		return m_iScan > 0 && IsOn();
	}

	//------------------------------------------------------------------------------------------------
	void SwitchTo(bool isOn)
	{
		m_iScan = 0;
		if (IsOn())
			m_Kind.KeepRange(m_Crew.RIS_GetRadarRange());

		s_bOn = isOn;
		if (!isOn)
		{
			HandOver(m_Own);
			HandOver(m_Other);
		}

		m_Crew.RIS_SwitchRadar(s_bOn, m_Kind.GetLastRange());
	}

	//------------------------------------------------------------------------------------------------
	//! Before the radar goes off: a camera that shows the target already follows it alone. Otherwise the place stays where the
	//! radar has seen it last.
	protected void HandOver(notnull RIS_CrewTarget target)
	{
		if (target.m_eSource != RIS_ETargetSource.RADAR || !target.m_Contact || !target.m_Contact.m_Entity)
			return;

		IEntity entity = target.m_Contact.m_Entity;
		RplId id = RIS_NetworkNumber.Get(entity);
		if (target.m_eSeat == RIS_ESeat.GUNNER && m_Gunner && m_Gunner.GetLocked() == entity)
		{
			m_Crew.RIS_TakeRadarTarget(target.m_eSeat, id, RIS_ETargetSource.GUNNER);
		}
		else if (target == m_Own && m_Page && m_Page.IsOnTarget() && m_Obstacles.CanWatch(m_Kind.GetCameraWindow(m_Vehicle), entity))
		{
			target.m_fWatched = m_fTime;
			m_Crew.RIS_TakeRadarTarget(target.m_eSeat, id, RIS_ETargetSource.CAMERA);
		}
		else
		{
			m_Crew.RIS_TakePlace(target.m_eSeat, target.m_Contact.m_vPosition, RIS_ETargetSource.MEMORY);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Without the radar, too, because its page shows what is remembered
	//! \param[in] range metres to the edge of the picture
	void SetRange(float range)
	{
		int wanted = m_Kind.GetRange(ClampRange(range));
		if (wanted == m_Crew.RIS_GetRadarRange())
			return;

		m_Kind.KeepRange(wanted);
		m_Crew.RIS_SwitchRadar(IsOn(), m_Kind.GetLastRange());
	}

	//------------------------------------------------------------------------------------------------
	//! After the longest range the shortest one, like the key
	void NextRange()
	{
		SetRange(GetNextRange(Math.Round(GetRange())));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] part 1 from the shortest range to the longest, -1 the other way
	void ChangeRange(float part)
	{
		SetRange(GetRange() + part * (GetMostRange() - GetLeastRange()));
	}

	//------------------------------------------------------------------------------------------------
	//! \return the first range of the key that is longer than this one, after the longest the shortest one
	protected int GetNextRange(int range)
	{
		foreach (int next : m_Kind.GetRanges())
		{
			if (next > range)
				return next;
		}

		return GetLeastRange();
	}

	//------------------------------------------------------------------------------------------------
	//! Take the next target, like the key
	void AskNext()
	{
		m_bNextAsked = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Let go of the target, like the key when it is held
	void AskRelease()
	{
		m_bReleaseAsked = true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the player has a target: a vehicle or a place
	bool HasTarget()
	{
		return !m_Own.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when there is a target the player can let go. Who is alone looks after both of them.
	bool CanRelease()
	{
		return HasTarget() || !m_Other.IsEmpty() && !IsOtherManned();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when another player sits in the other seat
	protected bool IsOtherManned()
	{
		if (IsGunner())
			return m_Crew.GetPilotCompartmentSlot() && EntityUtils.IsPlayer(m_Crew.GetPilotCompartmentSlot().GetOccupant());

		return m_Gunner && m_Gunner.IsMannedByPlayer();
	}

	//------------------------------------------------------------------------------------------------
	//! Pressed once more the key changes the range, and held it switches the radar off. Another key does only that, and a third
	//! one makes a single scan, or switches the radar on when it is held.
	protected void UpdateSwitch(float passed)
	{
		// A new helicopter begins like the last one, unless somebody uses its radar already
		if (!m_bStarted && s_bOn && !IsOn())
			m_Crew.RIS_SwitchRadar(true, m_Kind.GetLastRange());

		m_bStarted = true;
		if (!HasAntenna())
		{
			m_SwitchKey.Reset();
			m_ScanKey.Reset();
			return;
		}

		m_SwitchKey.Update(passed);
		m_ScanKey.Update(passed);
		if (m_ScanKey.m_bTapped)
		{
			Scan();
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		}
		else if (m_ScanKey.m_bHeld)
		{
			SwitchTo(true);
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		}
		else if (m_SwitchKey.m_bPressed)
		{
			m_iScan = 0;
			m_bWasOn = IsOn();
			m_iWasRange = m_Crew.RIS_GetRadarRange();
			if (m_bWasOn)
				m_Kind.KeepRange(GetNextRange(m_iWasRange));

			s_bOn = true;
			m_Crew.RIS_SwitchRadar(s_bOn, m_Kind.GetLastRange());
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		}
		else if (m_SwitchKey.m_bHeld && m_bWasOn)
		{
			// The press has changed the range before
			SwitchTo(false);
			SetRange(m_iWasRange);
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_OFF);
		}
		else if (IsOn() && GetGame().GetInputManager().GetActionTriggered(OFF_ACTION))
		{
			SwitchTo(false);
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_OFF);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Look at everything the beam has passed since the last frame
	protected void Sweep(float passed)
	{
		float left = m_fBeam;
		m_fBeam = Math.Clamp(m_fBeam + m_iWay * passed * GetSector() * 2 / m_Kind.GetSweepTime(), -GetSector(), GetSector());
		float right = m_fBeam;
		if (m_iWay < 0)
		{
			right = left;
			left = m_fBeam;
		}

		bool isAtEdge = Math.AbsFloat(m_fBeam) >= GetSector() && m_fBeam * m_iWay > 0;
		if (isAtEdge)
			m_iWay = -m_iWay;

		for (int i = s_aVehicles.Count() - 1; i >= 0; i--)
		{
			IEntity vehicle = s_aVehicles[i];
			if (!vehicle)
			{
				s_aVehicles.Remove(i);
				continue;
			}

			float distance;
			float bearing = GetBearing(vehicle.GetOrigin(), distance);
			if (bearing >= left - BEAM && bearing <= right + BEAM && distance >= NEAREST && distance <= GetRange())
				Look(vehicle, distance);
		}

		CheckMemory(left, right);
		if (!isAtEdge || m_iScan == 0)
			return;

		m_iScan--;
		if (m_iScan > 0)
			return;

		SwitchTo(false);
		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_OFF);
	}

	//------------------------------------------------------------------------------------------------
	//! Where something was that the radar has lost, it looks again, too
	//! \param[in] left,right degrees from the nose between which the beam was since the last frame
	protected void CheckMemory(float left, float right)
	{
		array<ref RIS_RadarTrace> traces = m_Memory.GetTraces();
		for (int i = traces.Count() - 1; i >= 0; i--)
		{
			RIS_RadarTrace trace = traces[i];
			float distance;
			float bearing = GetBearing(trace.m_vPosition, distance);
			if (bearing < left - BEAM || bearing > right + BEAM || distance < NEAREST || distance > GetRange())
				continue;

			if (m_Obstacles.CanSee(m_Vehicle.CoordToParent(m_Kind.GetAntenna()), trace.m_Entity, trace.m_vPosition))
				m_Memory.Miss(trace, m_fTime);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Look(notnull IEntity vehicle, float distance)
	{
		if (vehicle == m_Vehicle || vehicle.GetWorld() != m_Vehicle.GetWorld() || IsDestroyed(vehicle))
			return;

		vector middle = GetMiddle(vehicle);
		if (!Reaches(vehicle, middle))
			return;

		foreach (RIS_RadarContact contact : m_aContacts)
		{
			if (contact.m_Entity == vehicle)
			{
				contact.See(middle, m_fTime);
				return;
			}
		}

		if (m_aContacts.Count() < MOST || DropFarthest(distance))
			m_aContacts.Insert(new RIS_RadarContact(vehicle, middle, m_fTime));
	}

	//------------------------------------------------------------------------------------------------
	//! Make room for something nearer
	//! \return false when all the others are nearer than that
	protected bool DropFarthest(float distance)
	{
		int farthest = -1;
		foreach (int i, RIS_RadarContact contact : m_aContacts)
		{
			float other;
			GetBearing(contact.m_vPosition, other);
			if (IsTarget(contact) || other <= distance)
				continue;

			farthest = i;
			distance = other;
		}

		if (farthest < 0)
			return false;

		m_aContacts.Remove(farthest);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Forget()
	{
		for (int i = m_aContacts.Count() - 1; i >= 0; i--)
		{
			RIS_RadarContact contact = m_aContacts[i];
			if (IsTarget(contact))
				continue;

			bool isDestroyed = contact.m_Entity && IsDestroyed(contact.m_Entity);
			if (contact.m_Entity && m_fTime - contact.m_fSeen <= FORGET_TIME && !isDestroyed)
				continue;

			if (!isDestroyed)
				Remember(contact, m_fUpdated);

			m_aContacts.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! What the player has chosen has gone through the server or not, and the other one of the crew chooses, too
	protected void ShareTargets()
	{
		bool isNew = Share(m_Own);
		bool isOtherNew = Share(m_Other);
		if (isNew && HasTarget() || isOtherNew && IsGunner() && !m_Other.IsEmpty())
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		else if (isNew)
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_OFF);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when it is another one now
	protected bool Share(notnull RIS_CrewTarget target)
	{
		IEntity wanted = m_Crew.RIS_GetRadarTarget(target.m_eSeat);
		vector place;
		bool hasPlace = m_Crew.RIS_GetPlace(target.m_eSeat, place);
		target.m_eSource = m_Crew.RIS_GetTargetSource(target.m_eSeat);
		bool isSame = !target.m_Contact && !wanted || target.m_Contact && target.m_Contact.m_Entity && target.m_Contact.m_Entity == wanted;
		if (isSame && hasPlace == target.m_bHasPlace && (!hasPlace || vector.Distance(place, target.m_vPlace) < SAME_PLACE))
			return false;

		m_iNumber++;
		m_fNextLook = m_fTime;
		target.m_iNumber = m_iNumber;
		target.m_Contact = null;
		target.m_bHasPlace = hasPlace;
		target.m_vPlace = place;
		target.m_vPlaceNow = place;
		target.m_fWatched = m_fTime;
		target.m_fFollowed = m_fTime;
		if (!wanted)
			return true;

		foreach (RIS_RadarContact contact : m_aContacts)
		{
			if (contact.m_Entity == wanted)
				target.m_Contact = contact;
		}

		if (!target.m_Contact)
		{
			target.m_Contact = new RIS_RadarContact(wanted, GetMiddle(wanted), m_fTime);
			m_aContacts.Insert(target.m_Contact);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The targets get more looks than the others, and so does what the radar has turned the camera to
	protected void FollowTargets(RIS_GunnerCamera camera)
	{
		if (m_fTime < m_fNextLook)
			return;

		m_fNextLook = m_fTime + LOOK_INTERVAL;
		if (m_InCamera && (!camera || !m_InCamera.m_Entity || camera.GetLocked() != m_InCamera.m_Entity))
			m_InCamera = null;

		// Otherwise the camera would go on following it behind a hill
		if (m_InCamera && !Watch(m_InCamera))
		{
			m_InCamera = null;
			camera.Release();
		}

		// When the other one is lost is up to their own game, as long as somebody sits there
		Follow(m_Own, true);
		Follow(m_Other, !IsOtherManned());
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] mayDrop true to let it go when it is lost
	protected void Follow(notnull RIS_CrewTarget target, bool mayDrop)
	{
		bool isLost;
		RplId id = RplId.Invalid();
		if (target.m_bHasPlace)
		{
			isLost = target.m_eSeat == RIS_ESeat.GUNNER && target.m_eSource == RIS_ETargetSource.GUNNER && !FollowPlace(target);
		}
		else if (target.m_Contact)
		{
			isLost = !Watch(target.m_Contact);
			if (target.m_Contact.m_Entity)
				id = RIS_NetworkNumber.Get(target.m_Contact.m_Entity);
		}

		if (!isLost || !mayDrop)
			return;

		m_Crew.RIS_DropRadarTarget(target.m_eSeat, id, !id.IsValid());
		ShareTargets();
	}

	//------------------------------------------------------------------------------------------------
	//! What the gunner holds the camera on is their target only as long as they do that
	//! \return false when they have let it go
	protected bool FollowPlace(notnull RIS_CrewTarget target)
	{
		IEntity entity;
		vector place;
		if (m_Gunner && m_Gunner.GetFollowed(entity, place))
		{
			target.m_vPlaceNow = place;
			target.m_fFollowed = m_fTime;
		}

		return m_fTime - target.m_fFollowed < LET_GO_TIME;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the radar has lost it
	protected bool Watch(notnull RIS_RadarContact contact)
	{
		if (!contact.m_Entity || IsDestroyed(contact.m_Entity))
		{
			m_aContacts.RemoveItem(contact);
			return false;
		}

		// The cameras help with what was chosen with them
		vector middle = GetMiddle(contact.m_Entity);
		if (IsSeenBy(m_Own, contact, middle) || IsSeenBy(m_Other, contact, middle))
		{
			contact.See(middle, m_fTime);
			return true;
		}

		// Behind leaves the radar can still help the camera
		float distance;
		float bearing = GetBearing(middle, distance);
		bool isInside = IsOn() && Math.AbsFloat(bearing) <= GetSector() && distance <= GetMostRange();
		if (isInside && Reaches(contact.m_Entity, middle))
			contact.See(middle, m_fTime);

		return m_fTime - contact.m_fSeen <= LOSE_TIME;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the camera sees the contact with which this one of the crew has chosen it
	protected bool IsSeenBy(notnull RIS_CrewTarget target, notnull RIS_RadarContact contact, vector middle)
	{
		if (target.m_Contact != contact)
			return false;

		if (target.m_eSource == RIS_ETargetSource.GUNNER)
			return m_Gunner && m_Gunner.GetLocked() == contact.m_Entity;

		if (target.m_eSource != RIS_ETargetSource.CAMERA || !m_Kind.IsInCameraReach(m_Vehicle, middle))
			return false;

		// A camera that belongs to the gunner only sees what the gunner looks at
		if (m_Kind.IsCameraShared() && m_Gunner && m_Gunner.IsManned() && m_Gunner.GetLocked() != contact.m_Entity)
			return false;

		if (!m_Obstacles.CanWatch(m_Kind.GetCameraWindow(m_Vehicle), contact.m_Entity))
			return false;

		target.m_fWatched = m_fTime;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! For the gunner the key first turns the camera to what the pilot has marked, but only once for each such target. After
	//! that it turns it to the own target, or takes the next one.
	protected void Choose(vector eye, vector look, RIS_GunnerCamera camera)
	{
		if (IsPictureLookedAt())
		{
			ChooseInPicture(eye, look, camera, true);
			return;
		}

		if (!camera)
		{
			Pick(eye, look, false);
			return;
		}

		if (!m_Other.IsEmpty() && m_Other.m_iNumber != m_iOffered)
		{
			m_iOffered = m_Other.m_iNumber;
			if (!m_Own.IsSame(m_Other))
				TakeOver();
		}

		if (HasTarget() && !IsInCamera(camera) && TurnCamera(camera))
			return;

		Pick(eye, look, camera.IsOpen());
		TurnCamera(camera);
	}

	//------------------------------------------------------------------------------------------------
	//! What the other one of the crew has chosen becomes the target of the player, too
	protected void TakeOver()
	{
		if (m_Page)
			m_Page.Follow();

		if (m_Other.m_bHasPlace)
			m_Crew.RIS_TakePlace(m_Own.m_eSeat, m_Other.m_vPlaceNow, m_Other.m_eSource);
		else if (m_Other.m_Contact && m_Other.m_Contact.m_Entity)
			m_Crew.RIS_TakeRadarTarget(m_Own.m_eSeat, RIS_NetworkNumber.Get(m_Other.m_Contact.m_Entity), m_Other.m_eSource);

		ShareTargets();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks at the picture of the camera in the nose
	protected bool IsPictureLookedAt()
	{
		return m_Page && m_Page.IsLookedAt();
	}

	//------------------------------------------------------------------------------------------------
	//! In the picture of the camera in the nose the key takes what is under the cross: a vehicle, or else the place itself.
	//! While that camera shows the target already or turns to it, the next one in the picture comes, and then the next one of
	//! the radar or of its memory. So at a remembered place it catches what is there, and otherwise goes on to the next.
	//! \param[in] mayGoOn false to stay there when nothing is in the picture
	protected void ChooseInPicture(vector eye, vector look, RIS_GunnerCamera camera, bool mayGoOn)
	{
		bool isNext = HasTarget() && m_Page.IsAtTarget();
		if (!Catch(isNext))
		{
			vector place;
			if (isNext && mayGoOn)
				Pick(eye, look, false);
			else if (isNext)
				SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK_FAIL);
			else if (m_Page.GetPlace(place))
				TakePlace(place, m_Page.GetSource());
			else
				SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK_FAIL);
		}

		if (camera)
			TurnCamera(camera);
	}

	//------------------------------------------------------------------------------------------------
	//! A place on the ground becomes the target of the player
	void TakePlace(vector place, RIS_ETargetSource source)
	{
		if (m_Page)
			m_Page.Follow();

		m_Crew.RIS_TakePlace(m_Own.m_eSeat, place, source);
		ShareTargets();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] isNext true to take another one than the target, from the whole picture
	//! \return false when there is none
	protected bool Catch(bool isNext)
	{
		if (m_fTime - m_fPicked > PICK_PAUSE)
		{
			m_aPassed.Clear();
			m_aCaught.Clear();
		}

		m_fPicked = m_fTime;
		if (!isNext)
			m_aCaught.Clear();

		if (isNext && m_Own.m_Contact)
		{
			m_aPassed.Insert(m_Own.m_Contact);
			m_aCaught.Insert(m_Own.m_Contact.m_Entity);
		}

		IEntity found = m_Page.FindVehicle(m_aCaught, isNext);
		if (!found && isNext && !IsOn() && m_Memory.IsEmpty())
		{
			// Without the radar and its memory there is nothing else to go on with, so begin again
			m_aCaught.Clear();
			if (m_Own.m_Contact)
				m_aCaught.Insert(m_Own.m_Contact.m_Entity);

			found = m_Page.FindVehicle(m_aCaught, isNext);
		}

		if (!found)
			return false;

		// When it is the target of the radar already, nothing else tells that it is caught now
		if (m_Own.m_Contact && m_Own.m_Contact.m_Entity == found)
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);

		m_Own.m_fWatched = m_fTime;
		m_Page.Follow();
		m_Crew.RIS_TakeRadarTarget(m_Own.m_eSeat, RIS_NetworkNumber.Get(found), m_Page.GetSource());
		ShareTargets();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the gunner's camera follows the target of the player
	protected bool IsInCamera(notnull RIS_GunnerCamera camera)
	{
		IEntity entity;
		vector place;
		if (!camera.GetFollowed(entity, place))
			return false;

		if (m_Own.m_Contact)
			return entity && entity == m_Own.m_Contact.m_Entity;

		return camera.IsOnPlace() && IsPlace(place);
	}

	//------------------------------------------------------------------------------------------------
	protected bool TurnCamera(notnull RIS_GunnerCamera camera)
	{
		if (m_Own.m_bHasPlace)
		{
			camera.TurnToPlace(m_Own.m_vPlace);
			camera.HasLocked();
			return true;
		}

		RIS_RadarContact contact = m_Own.m_Contact;
		if (!contact || !contact.m_Entity || !camera.TurnTo(contact.m_Entity, GetMiddle(contact.m_Entity)))
			return false;

		m_InCamera = contact;
		camera.HasLocked();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! While the camera follows a place, the key of WCS first only lets that go and designates when it is pressed again. At a
	//! remembered place the gunner wants to designate what is there, so once is enough. Has to be called in every frame, before
	//! the camera is asked what it follows.
	void ConfirmRecalled(notnull RIS_GunnerCamera camera)
	{
		IEntity entity;
		vector place;
		bool isRecalled = m_Own.m_eSeat == RIS_ESeat.GUNNER && m_Own.m_bHasPlace && m_Own.m_eSource == RIS_ETargetSource.MEMORY;
		if (isRecalled && m_bOnRecalled && camera.IsOpen() && camera.IsSteady())
		{
			camera.HasLocked();
			camera.Designate();
		}

		m_bOnRecalled = isRecalled && camera.GetFollowed(entity, place) && camera.IsOnPlace();
	}

	//------------------------------------------------------------------------------------------------
	//! What the gunner has found with the camera alone becomes their target, a place on the ground as well
	protected void TakeLocked(notnull RIS_GunnerCamera camera)
	{
		IEntity entity;
		vector place;
		if (!camera.GetFollowed(entity, place))
			return;

		// At a place it already looks at, the gunner has just designated what stands there
		bool isThere = entity && m_Own.m_bHasPlace;
		if (IsInCamera(camera) && !isThere)
			return;

		if (entity && s_aVehicles.Contains(entity))
			m_Crew.RIS_TakeRadarTarget(m_Own.m_eSeat, RIS_NetworkNumber.Get(entity), RIS_ETargetSource.GUNNER);
		else if (m_Obstacles.GetHeight(place) > IN_THE_SKY)
			return;
		else
			m_Crew.RIS_TakePlace(m_Own.m_eSeat, place, RIS_ETargetSource.GUNNER);

		ShareTargets();
	}

	//------------------------------------------------------------------------------------------------
	//! Lets go the target of the player, and also the other one when nobody else can do that
	protected void Drop(RIS_GunnerCamera camera)
	{
		BeginAgain();
		m_aPassedTraces.Clear();
		if (m_Page)
			m_Page.Release(HasTarget() && m_Own.m_eSource == RIS_ETargetSource.CAMERA);

		m_Crew.RIS_DropRadarTarget(m_Own.m_eSeat, RplId.Invalid(), true);
		if (!IsOtherManned())
			m_Crew.RIS_DropRadarTarget(m_Other.m_eSeat, RplId.Invalid(), true);

		if (camera)
			camera.Release();

		ShareTargets();
	}

	//------------------------------------------------------------------------------------------------
	//! Take what is nearest to the line of sight, and at the next press the next one. What the other one of the crew has
	//! chosen is among them, also without the radar, and after all of them come the places that are remembered.
	//! \param[in] isOpen true when the player looks through a camera, then never into the cockpit
	protected void Pick(vector eye, vector look, bool isOpen)
	{
		// Without the radar there are only places, and to look at one with a camera takes longer
		if (IsOn() && m_fTime - m_fPicked > PICK_PAUSE)
			BeginAgain();

		m_fPicked = m_fTime;
		PassOwn();
		if (TakeNext(eye, look, isOpen))
			return;

		// That was the last one
		BeginAgain();
		m_aPassedTraces.Clear();
		PassOwn();
		TakeNext(eye, look, isOpen);
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginAgain()
	{
		m_aPassed.Clear();
		m_bPassedPlace = false;
	}

	//------------------------------------------------------------------------------------------------
	//! What is the target already must not come again
	protected void PassOwn()
	{
		if (m_Own.m_Contact)
			m_aPassed.Insert(m_Own.m_Contact);

		if (m_Recalled)
			m_aPassedTraces.Insert(m_Recalled);
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the key would take now, null when that is no vehicle the radar sees
	RIS_RadarContact GetNext()
	{
		if (!IsOn())
			return null;

		bool isPlace;
		bool isInside = m_Vehicle.VectorToLocal(m_vLook)[1] < LOOKS_INSIDE;
		array<RIS_RadarContact> passed = m_aPassed;
		RIS_RadarContact next;
		if (m_fTime - m_fPicked <= PICK_PAUSE)
		{
			m_aPassed = {};
			m_aPassed.Copy(passed);
			m_aPassed.Insert(m_Own.m_Contact);
			next = FindNext(m_vEye, m_vLook, isInside, isPlace);
		}

		// After the last one it begins again
		if (!next)
		{
			m_aPassed = {m_Own.m_Contact};
			next = FindNext(m_vEye, m_vLook, isInside, isPlace);
		}

		m_aPassed = passed;
		return next;
	}

	//------------------------------------------------------------------------------------------------
	//! \return seconds since the radar has seen it
	float GetAge(notnull RIS_RadarContact contact)
	{
		return m_fTime - contact.m_fSeen;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the player has gone through all of them
	protected bool TakeNext(vector eye, vector look, bool isOpen)
	{
		bool isPlace;
		bool isInside = !isOpen && m_Vehicle.VectorToLocal(look)[1] < LOOKS_INSIDE;
		RIS_RadarContact next = FindNext(eye, look, isInside, isPlace);
		if (isPlace || next && next == m_Other.m_Contact)
		{
			m_bPassedPlace = isPlace || m_bPassedPlace;
			TakeOver();
			return true;
		}

		if (next)
		{
			// Who takes a target wants to see it, whatever the camera has shown before
			if (m_Page)
				m_Page.Follow();

			m_Crew.RIS_TakeRadarTarget(m_Own.m_eSeat, RIS_NetworkNumber.Get(next.m_Entity));
			ShareTargets();
			return true;
		}

		RIS_RadarTrace trace = FindTrace(eye, look, isInside);
		if (!trace)
			return false;

		TakePlace(trace.m_vPosition, RIS_ETargetSource.MEMORY);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the remembered place nearest to the line of sight that had no turn yet, also when the radar could not see it
	protected RIS_RadarTrace FindTrace(vector eye, vector look, bool isInside)
	{
		RIS_RadarTrace nearest;
		float least = float.MAX;
		foreach (RIS_RadarTrace trace : m_Memory.GetTraces())
		{
			if (m_aPassedTraces.Contains(trace))
				continue;

			float away = GetAway(trace.m_vPosition, eye, look, isInside);
			if (trace.m_bEmpty || trace.m_eMark == RIS_EMark.OWN)
				away += EMPTY;

			if (away >= least)
				continue;

			least = away;
			nearest = trace;
		}

		return nearest;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] isPlace true when the place is nearer that the other one of the crew has chosen
	protected RIS_RadarContact FindNext(vector eye, vector look, bool isInside, out bool isPlace)
	{
		float least = float.MAX;
		RIS_RadarContact nearest;
		foreach (RIS_RadarContact contact : m_aContacts)
		{
			float distance;
			float bearing = GetBearing(contact.m_vPosition, distance);
			bool isOutside = Math.AbsFloat(bearing) > GetSector() || distance > GetRange();
			if (!contact.m_Entity || isOutside && contact != m_Other.m_Contact || m_aPassed.Contains(contact))
				continue;

			float away = GetAway(contact.m_vPosition, eye, look, isInside);
			if (GetMark(contact.m_Id) == RIS_EMark.OWN)
				away += EMPTY;

			if (away >= least)
				continue;

			least = away;
			nearest = contact;
		}

		isPlace = m_Other.m_bHasPlace && !m_bPassedPlace && !m_Own.IsSame(m_Other) && GetAway(m_Other.m_vPlaceNow, eye, look, isInside) < least;
		return nearest;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] isInside true with the eyes on the instruments, then only the side counts
	//! \return how far a place is from where the player looks. It only serves to compare.
	protected float GetAway(vector position, vector eye, vector look, bool isInside)
	{
		if (!isInside)
			return Math.Acos(Math.Clamp(vector.Dot((position - eye).Normalized(), look), -1, 1));

		float unused;
		float turn = Math.AbsFloat(GetBearing(position, unused) - GetBearing(m_Vehicle.GetOrigin() + look, unused));
		return Math.Min(turn, 360 - turn);
	}

	//------------------------------------------------------------------------------------------------
	//! Its middle or what stands highest on it: a radar that looks over a hill with its dish can be seen there as well
	//! \return true when nothing hides both from the antenna
	protected bool Reaches(notnull IEntity vehicle, vector middle)
	{
		vector antenna = m_Vehicle.CoordToParent(m_Kind.GetAntenna());
		if (m_Obstacles.CanSee(antenna, vehicle, middle))
			return true;

		vector top = middle;
		FindTop(vehicle, top);
		top[1] = Math.Min(top[1], middle[1] + HIGHEST_PART);
		return top[1] > middle[1] + 0.5 && m_Obstacles.CanSee(antenna, vehicle, top);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in,out] top the highest place found so far, a little below the upper edge of the part it belongs to
	protected static void FindTop(notnull IEntity part, inout vector top)
	{
		if (part.GetVObject() && !ParticleEffectEntity.Cast(part))
		{
			vector low, high;
			part.GetBounds(low, high);
			vector place = (low + high) * 0.5;
			place[1] = Math.Lerp(low[1], high[1], UPPER_EDGE);
			place = part.CoordToParent(place);
			if (place[1] > top[1])
				top = place;
		}

		IEntity child = part.GetChildren();
		while (child)
		{
			FindTop(child, top);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The bounds in the world stay metres behind a vehicle that moves, so take its own
	static vector GetMiddle(notnull IEntity vehicle)
	{
		vector low, high;
		vehicle.GetBounds(low, high);
		return vehicle.CoordToParent((low + high) * 0.5);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsDestroyed(notnull IEntity vehicle)
	{
		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(vehicle);
		if (!damage)
			return false;

		// What is no vehicle becomes a wreck in steps, and only the last one of them reaches everybody
		SCR_DestructionMultiPhaseComponent steps = SCR_DestructionMultiPhaseComponent.Cast(damage);
		if (steps && steps.GetNumDamagePhases() > 1 && steps.GetDamagePhase() >= steps.GetNumDamagePhases() - 1)
			return true;

		return damage.GetState() == EDamageState.DESTROYED;
	}
}
