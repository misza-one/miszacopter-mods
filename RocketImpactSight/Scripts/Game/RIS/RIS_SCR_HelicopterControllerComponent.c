//! Gives helicopters the rocket impact sight while somebody sits in the pilot seat, a gun that is laid by itself to the
//! gunner, and the radar to the whole crew.
modded class SCR_HelicopterControllerComponent
{
	protected ref RIS_ImpactSight m_RIS_Sight;
	protected ref RIS_GunnerStation m_RIS_Station;

	//! Null without a radar. It stays when the player changes the seat.
	protected ref RIS_Radar m_RIS_Radar;

	//! Null without the screens for them, otherwise like the radar
	protected ref RIS_Screens m_RIS_Screens;

	//! Null where the warner of WCS misses no missile
	protected ref RIS_MissileWatch m_RIS_MissileWatch;

	//! Null until somebody tells of a radar or a missile
	protected ref RIS_ThreatAlarm m_RIS_Alarm;

	//! Only the Ka-52 speaks, which is the one with the screens
	protected ref RIS_VoiceAlarm m_RIS_Voice;

	//! Only on the server, and null where nobody needs a pilot helmet
	protected ref RIS_HelmetStore m_RIS_Helmets;

	//! Where each radar stands that has the helicopter, what it is called on the screens, and whether a missile of it comes
	//! (RIS_EThreat). Only the server knows who has told of it. The game tells only of the one that has changed, so all three
	//! have to ask for it.
	[RplProp(onRplName: "RIS_SoundAlarm")]
	protected ref array<vector> m_aRIS_Threats = {};

	[RplProp(onRplName: "RIS_SoundAlarm")]
	protected ref array<string> m_aRIS_ThreatNames = {};

	[RplProp(onRplName: "RIS_SoundAlarm")]
	protected ref array<int> m_aRIS_ThreatStates = {};

	protected ref array<IEntity> m_aRIS_Threatening = {};

	//! What the crew has chosen on the radar. There is one radar, so this is the same for everybody. But the pilot and the
	//! gunner have a target each.
	[RplProp()]
	protected bool m_bRIS_RadarOn;

	//! Metres to the edge of its picture
	[RplProp()]
	protected int m_iRIS_RadarRange;

	//! The target of the pilot: a vehicle, or a place on the ground
	[RplProp()]
	protected RplId m_RIS_RadarTarget = RplId.Invalid();

	[RplProp()]
	protected bool m_bRIS_HasPlace;

	[RplProp()]
	protected vector m_vRIS_Place;

	//! What it was chosen with. Only a target of the radar needs the radar.
	[RplProp()]
	protected RIS_ETargetSource m_eRIS_Source;

	//! The same for the gunner
	[RplProp()]
	protected RplId m_RIS_GunnerTarget = RplId.Invalid();

	[RplProp()]
	protected bool m_bRIS_GunnerHasPlace;

	[RplProp()]
	protected vector m_vRIS_GunnerPlace;

	[RplProp()]
	protected RIS_ETargetSource m_eRIS_GunnerSource;

	//! The places on the map the crew has chosen to fly to, the first is W01 for them. Which of them it flies to now, 0 without one,
	//! and where the helicopter was when that was chosen.
	[RplProp()]
	protected ref array<vector> m_aRIS_Points = {};

	[RplProp()]
	protected int m_iRIS_Point;

	[RplProp()]
	protected vector m_vRIS_PointFrom;

	//! So many places have a number, and places within so many metres are the same
	protected static const int RIS_MOST_POINTS = 99;
	protected static const float RIS_SAME_POINT = 30;

	//! Changes while somebody of the crew fires flares by hand
	[RplProp()]
	protected int m_iRIS_HandFlares;

	//! At most so many vehicles have a mark
	protected static const int RIS_MOST_MARKS = 40;

	//! Vehicles the crew has marked, and as what (RIS_EMark). Only the server changes them.
	[RplProp()]
	protected ref array<RplId> m_aRIS_Marked = {};

	[RplProp()]
	protected ref array<int> m_aRIS_Marks = {};

	//! True while the paper maps of the own side show what the crew has marked
	[RplProp()]
	protected bool m_bRIS_Shares = true;

	//------------------------------------------------------------------------------------------------
	//! \return true while the local player flies a helicopter with unguided rockets
	static bool RIS_IsSightInUse()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return false;

		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(player);
		if (!vehicle)
			return false;

		SCR_HelicopterControllerComponent controller = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
		return controller && controller.m_RIS_Sight && controller.m_RIS_Sight.IsInUse();
	}

	//------------------------------------------------------------------------------------------------
	//! \return the helicopter of the local player when its crew can choose a place to fly to, as both can in the AH-64D
	static SCR_HelicopterControllerComponent RIS_FindWithPoints()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return null;

		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(player);
		if (!vehicle)
			return null;

		SCR_HelicopterControllerComponent controller = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
		if (controller && RIS_Ah64Screens.Cast(controller.m_RIS_Screens) && controller.RIS_IsInCrew(player))
			return controller;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] place on the ground the crew flies to
	//! \param[out] from where the helicopter was when they chose it
	//! \return its number, 0 without one, then the others stay as they were
	int RIS_GetPoint(out vector place, out vector from)
	{
		if (m_iRIS_Point < 1 || m_iRIS_Point > m_aRIS_Points.Count())
			return 0;

		place = m_aRIS_Points[m_iRIS_Point - 1];
		from = m_vRIS_PointFrom;
		return m_iRIS_Point;
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew, like the switch of the radar: a place on the ground becomes the one to fly to
	//! \param[in] moved number of the point that goes there. With 0 it gets that of an earlier one that is as good as the same, or
	//! else the next.
	void RIS_TakePoint(vector place, int moved = 0)
	{
		int number = moved;
		if (number < 1 || number > m_aRIS_Points.Count())
			number = RIS_FindPointAt(place);

		m_aRIS_Points[number - 1] = place;
		m_iRIS_Point = number;
		m_vRIS_PointFrom = GetOwner().GetOrigin();
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (Replication.IsServer())
			Replication.BumpMe();
		else if (player)
			player.RIS_AskTakePoint(this, place, moved);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the number for a new point. When there are too many of them it takes the place of an old one.
	protected int RIS_FindPointAt(vector place)
	{
		foreach (int i, vector one : m_aRIS_Points)
		{
			if (vector.DistanceXZ(one, place) < RIS_SAME_POINT)
				return i + 1;
		}

		if (m_aRIS_Points.Count() < RIS_MOST_POINTS)
			return m_aRIS_Points.Insert(place) + 1;

		return m_iRIS_Point % RIS_MOST_POINTS + 1;
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew, like the switch of the radar
	void RIS_DropPoint()
	{
		m_iRIS_Point = 0;
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (Replication.IsServer())
			Replication.BumpMe();
		else if (player)
			player.RIS_AskDropPoint(this);
	}

	//------------------------------------------------------------------------------------------------
	bool RIS_IsRadarOn()
	{
		return m_bRIS_RadarOn;
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres to the edge of the picture
	int RIS_GetRadarRange()
	{
		return m_iRIS_RadarRange;
	}

	//------------------------------------------------------------------------------------------------
	//! \return null when that one of the crew has taken no vehicle
	IEntity RIS_GetRadarTarget(RIS_ESeat seat)
	{
		return RIS_NetworkNumber.Find(RIS_GetTargetId(seat));
	}

	//------------------------------------------------------------------------------------------------
	protected RplId RIS_GetTargetId(RIS_ESeat seat)
	{
		if (seat == RIS_ESeat.GUNNER)
			return m_RIS_GunnerTarget;

		return m_RIS_RadarTarget;
	}

	//------------------------------------------------------------------------------------------------
	protected void RIS_SetTarget(RIS_ESeat seat, RplId target, bool hasPlace, vector place, RIS_ETargetSource source)
	{
		if (seat == RIS_ESeat.GUNNER)
		{
			m_RIS_GunnerTarget = target;
			m_bRIS_GunnerHasPlace = hasPlace;
			m_vRIS_GunnerPlace = place;
			m_eRIS_GunnerSource = source;
			return;
		}

		m_RIS_RadarTarget = target;
		m_bRIS_HasPlace = hasPlace;
		m_vRIS_Place = place;
		m_eRIS_Source = source;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] place
	//! \return true when the target of that one is a place on the ground
	bool RIS_GetPlace(RIS_ESeat seat, out vector place)
	{
		if (seat == RIS_ESeat.GUNNER)
		{
			place = m_vRIS_GunnerPlace;
			return m_bRIS_GunnerHasPlace;
		}

		place = m_vRIS_Place;
		return m_bRIS_HasPlace;
	}

	//------------------------------------------------------------------------------------------------
	RIS_ETargetSource RIS_GetTargetSource(RIS_ESeat seat)
	{
		if (seat == RIS_ESeat.GUNNER)
			return m_eRIS_GunnerSource;

		return m_eRIS_Source;
	}

	//------------------------------------------------------------------------------------------------
	int RIS_GetHandFlares()
	{
		return m_iRIS_HandFlares;
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew. It works at once for them, and the server tells everybody else.
	void RIS_SwitchRadar(bool on, int range)
	{
		m_bRIS_RadarOn = on;
		m_iRIS_RadarRange = range;
		if (!on && m_eRIS_Source == RIS_ETargetSource.RADAR)
			m_RIS_RadarTarget = RplId.Invalid();

		if (!on && m_eRIS_GunnerSource == RIS_ETargetSource.RADAR)
			m_RIS_GunnerTarget = RplId.Invalid();

		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (Replication.IsServer())
			Replication.BumpMe();
		else if (player)
			player.RIS_AskSwitchRadar(this, on, range);
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew, like the switch
	//! \param[in] seat whose target it becomes
	void RIS_TakeRadarTarget(RIS_ESeat seat, RplId target, RIS_ETargetSource source = RIS_ETargetSource.RADAR)
	{
		RIS_SetTarget(seat, target, false, vector.Zero, source);
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (Replication.IsServer())
			Replication.BumpMe();
		else if (player)
			player.RIS_AskTakeRadarTarget(this, seat, target, source);
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew, like the switch: a place on the ground becomes the target
	void RIS_TakePlace(RIS_ESeat seat, vector place, RIS_ETargetSource source)
	{
		RIS_SetTarget(seat, RplId.Invalid(), true, place, source);
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (Replication.IsServer())
			Replication.BumpMe();
		else if (player)
			player.RIS_AskTakePlace(this, seat, place, source);
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew, like the switch
	//! \param[in] seat whose target it is
	//! \param[in] target what to let go, in the meantime there may be another one
	//! \param[in] byKey true when that does not matter. Then a gunner's camera nobody uses lets its target go, too.
	void RIS_DropRadarTarget(RIS_ESeat seat, RplId target, bool byKey)
	{
		if (byKey || target == RIS_GetTargetId(seat))
			RIS_SetTarget(seat, RplId.Invalid(), false, vector.Zero, RIS_ETargetSource.RADAR);

		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (Replication.IsServer())
		{
			if (byKey)
				RIS_GunnerCamera.ReleaseUnused(GetOwner());

			Replication.BumpMe();
		}
		else if (player)
		{
			player.RIS_AskDropRadarTarget(this, seat, target, byKey);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew who fires flares by hand, so that the other one does not take them for the automatic ones
	void RIS_TellHandFlares()
	{
		m_iRIS_HandFlares++;
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (Replication.IsServer())
			Replication.BumpMe();
		else if (player)
			player.RIS_AskTellHandFlares(this);
	}

	//------------------------------------------------------------------------------------------------
	RIS_EMark RIS_GetMark(RplId vehicle)
	{
		int number = m_aRIS_Marked.Find(vehicle);
		if (number < 0 || number >= m_aRIS_Marks.Count())
			return RIS_EMark.NONE;

		return m_aRIS_Marks[number];
	}

	//------------------------------------------------------------------------------------------------
	//! \return all vehicles with a mark
	array<RplId> RIS_GetMarked()
	{
		return m_aRIS_Marked;
	}

	//------------------------------------------------------------------------------------------------
	bool RIS_IsSharing()
	{
		return m_bRIS_Shares;
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew: whether the own side sees the marks on its paper maps
	void RIS_Share(bool shares)
	{
		RIS_TeamMarks team = RIS_TeamMarks.GetInstance();
		if (!team)
		{
			m_bRIS_Shares = shares;
			SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (player)
				player.RIS_AskShare(this, shares);

			return;
		}

		m_bRIS_Shares = shares && team.IsAllowed();
		if (!m_bRIS_Shares)
			team.Clear(Replication.FindItemId(this), false);

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew: what they have seen of the marked vehicles
	//! \param[in] places,ages where each was and how many seconds ago
	//! \param[in] wrecks which of them they have seen destroyed
	//! \param[in] teller number of the player who tells it, 0 for that of this game
	void RIS_TellTeam(notnull array<RplId> vehicles, notnull array<vector> places, notnull array<float> ages, notnull array<RplId> wrecks, int teller = 0)
	{
		RIS_TeamMarks team = RIS_TeamMarks.GetInstance();
		if (!team)
		{
			SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (player)
				player.RIS_AskTellTeam(this, vehicles, places, ages, wrecks);

			return;
		}

		if (!team.IsAllowed() && m_bRIS_Shares)
			RIS_Share(false);

		if (!m_bRIS_Shares)
			return;

		if (teller == 0)
			teller = SCR_PlayerController.GetLocalPlayerId();

		RplId own = Replication.FindItemId(this);
		foreach (int i, RplId vehicle : vehicles)
		{
			if (places.IsIndexValid(i) && ages.IsIndexValid(i))
				team.Tell(own, vehicle, RIS_GetMark(vehicle), places[i], ages[i], teller);
		}

		foreach (RplId wreck : wrecks)
		{
			team.TellWreck(own, wreck);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew: the paper maps lose what the crew does not see any more
	void RIS_ClearTeam()
	{
		RIS_TeamMarks team = RIS_TeamMarks.GetInstance();
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (team)
			team.Clear(Replication.FindItemId(this), true);
		else if (player)
			player.RIS_AskClearTeam(this);
	}

	//------------------------------------------------------------------------------------------------
	//! For somebody of the crew. The mark belongs to the vehicle, so it comes back when that is found again.
	void RIS_SetMark(RplId vehicle, RIS_EMark mark)
	{
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!Replication.IsServer())
		{
			if (player)
				player.RIS_AskSetMark(this, vehicle, mark);

			return;
		}

		int number = m_aRIS_Marked.Find(vehicle);
		if (number >= 0)
		{
			m_aRIS_Marked.RemoveOrdered(number);
			m_aRIS_Marks.RemoveOrdered(number);
		}

		if (mark != RIS_EMark.NONE)
		{
			if (m_aRIS_Marked.Count() >= RIS_MOST_MARKS)
			{
				m_aRIS_Marked.RemoveOrdered(0);
				m_aRIS_Marks.RemoveOrdered(0);
			}

			m_aRIS_Marked.Insert(vehicle);
			m_aRIS_Marks.Insert(mark);
		}

		RIS_TeamMarks team = RIS_TeamMarks.GetInstance();
		if (team)
			team.Change(Replication.FindItemId(this), vehicle, mark);

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that character sits where the radar can be used
	bool RIS_IsInCrew(IEntity character)
	{
		if (!character)
			return false;

		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(character.FindComponent(CompartmentAccessComponent));
		if (!access)
			return false;

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!PilotCompartmentSlot.Cast(slot) && !TurretCompartmentSlot.Cast(slot))
			return false;

		return slot.GetOwner() && slot.GetOwner().GetRootParent() == GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	//! Only on the server. Other addons call it by its name, when a radar follows the helicopter and when it fires at it. The
	//! crew hears that from any distance.
	//! \param[in] source the battery
	//! \param[in] state what it does now (RIS_EThreat), NONE when it has lost the helicopter
	//! \param[in] name what the radar is called, in the letters of the screens (RIS_Strokes)
	void RIS_SetThreat(IEntity source, int state, string name)
	{
		// What was deleted in the meantime does not threaten anybody
		for (int i = m_aRIS_Threatening.Count() - 1; i >= 0; i--)
		{
			if (m_aRIS_Threatening[i] && m_aRIS_Threatening[i] != source)
				continue;

			m_aRIS_Threatening.Remove(i);
			m_aRIS_Threats.Remove(i);
			m_aRIS_ThreatNames.Remove(i);
			m_aRIS_ThreatStates.Remove(i);
		}

		if (state != RIS_EThreat.NONE && source)
		{
			m_aRIS_Threatening.Insert(source);
			m_aRIS_Threats.Insert(source.GetOrigin());
			m_aRIS_ThreatNames.Insert(name);
			m_aRIS_ThreatStates.Insert(state);
		}

		Replication.BumpMe();
		RIS_SoundAlarm();
	}

	//------------------------------------------------------------------------------------------------
	protected void RIS_SoundAlarm()
	{
		if (System.IsConsoleApp())
			return;

		if (!m_RIS_Alarm)
			m_RIS_Alarm = new RIS_ThreatAlarm(GetOwner());

		m_RIS_Alarm.Set(m_aRIS_Threats, m_aRIS_ThreatStates, m_aRIS_ThreatNames);
	}

	//------------------------------------------------------------------------------------------------
	//! \return null while nobody has told of anything
	RIS_ThreatAlarm RIS_GetThreatAlarm()
	{
		return m_RIS_Alarm;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when a voice tells of radars and missiles, so that no other alarm has to sound
	bool RIS_IsAlarmSpoken()
	{
		return m_RIS_Voice != null;
	}

	//------------------------------------------------------------------------------------------------
	RIS_MissileWatch RIS_GetMissileWatch()
	{
		return m_RIS_MissileWatch;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_RIS_Helmets = RIS_HelmetStore.Create(owner);
	}

	//------------------------------------------------------------------------------------------------
	override void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		super.OnCompartmentEntered(vehicle, mgr, occupant, managerId, slotID);
		if (m_RIS_Helmets)
			m_RIS_Helmets.Enter(occupant);

		if (System.IsConsoleApp())
			return;

		if (!m_RIS_MissileWatch)
			m_RIS_MissileWatch = RIS_MissileWatch.Create(vehicle);

		BaseCompartmentSlot slot = mgr.FindCompartment(slotID, managerId);
		bool isPilot = slot == GetPilotCompartmentSlot();
		if (!isPilot && !TurretCompartmentSlot.Cast(slot))
			return;

		if (!m_RIS_Radar)
			m_RIS_Radar = RIS_Radar.Create(vehicle, this);

		if (!m_RIS_Screens)
			m_RIS_Screens = RIS_Screens.Create(vehicle, m_RIS_Radar);

		if (!m_RIS_Voice && m_RIS_Screens)
		{
			RIS_VoiceAlarm voice = m_RIS_Screens.CreateVoice();
			if (voice.Start(vehicle, this, m_RIS_Screens.GetDefence()))
				m_RIS_Voice = voice;
		}

		if (isPilot && !m_RIS_Sight)
			m_RIS_Sight = new RIS_ImpactSight(vehicle, this, m_RIS_Radar, m_RIS_Screens);
		else if (!isPilot && !m_RIS_Station)
		{
			RIS_Screens screens;
			if (m_RIS_Screens && m_RIS_Screens.IsForGunner())
				screens = m_RIS_Screens;

			RIS_Radar radar;
			if (m_RIS_Radar && m_RIS_Radar.IsForGunner())
				radar = m_RIS_Radar;

			m_RIS_Station = new RIS_GunnerStation(vehicle, slot, radar, screens);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		super.OnCompartmentLeft(vehicle, mgr, occupant, managerId, slotID);
		if (m_RIS_Helmets)
			m_RIS_Helmets.Leave();

		BaseCompartmentSlot slot = mgr.FindCompartment(slotID, managerId);
		if (slot == GetPilotCompartmentSlot())
			m_RIS_Sight = null;
		else if (m_RIS_Station && m_RIS_Station.GetSeat() == slot)
			m_RIS_Station = null;

		if (occupant != SCR_PlayerController.GetLocalControlledEntity())
			return;

		if (m_RIS_Screens)
			m_RIS_Screens.Leave();
	}
}
