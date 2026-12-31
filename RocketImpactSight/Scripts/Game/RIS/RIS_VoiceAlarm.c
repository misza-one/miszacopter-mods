//! Speaks of radars and missiles in the helmets, instead of the one sound WCS has for everything. What is said, and when, is
//! different in every helicopter. The directions are those of the defence page, so a voice tells no more than the server allows.
//! It belongs to the helicopter and not to its screens, which stand still behind the camera of the gunner.
class RIS_VoiceAlarm : Managed
{
	protected static const string SOUND_HANDLE = "m_iMissileSoundHandle";

	protected IEntity m_Vehicle;
	protected SCR_HelicopterControllerComponent m_Crew;
	protected ref RIS_WcsDefence m_Defence;
	protected GenericComponent m_Warner;
	protected SoundComponent m_Sounds;

	protected AudioHandle m_Playing = AudioHandle.Invalid;
	protected int m_iSilenced = AudioHandle.Invalid;

	//! What is told now, when its next words come (below zero when all were said) and until when that lasts
	protected int m_iTelling = RIS_EThreat.NONE;
	protected float m_fWord = -1;
	protected float m_fBusy;

	//! True while missiles are in the air, and whether one of them is not told yet
	protected bool m_bAttack;
	protected bool m_bMissileDue;

	//! True after a missile that flies elsewhere, the words follow only when it comes after all
	protected bool m_bHeldBack;
	protected bool m_bBattery;
	protected float m_fSounded;

	//! Radars that were heard so far, and whether the last one is not told yet
	protected int m_iRadars;
	protected bool m_bRadarDue;

	//------------------------------------------------------------------------------------------------
	//! \param[in] defence the one of the screens
	//! \return false where the warner of WCS is missing, because such a helicopter knows of nothing, and without all of the
	//! sounds: then the other alarm stays
	bool Start(notnull IEntity vehicle, notnull SCR_HelicopterControllerComponent crew, notnull RIS_WcsDefence defence)
	{
		m_Vehicle = vehicle;
		m_Crew = crew;
		m_Defence = defence;
		m_Warner = defence.GetWarner();
		m_Sounds = SoundComponent.Cast(vehicle.FindComponent(SoundComponent));
		array<ResourceName> sounds = {};
		AddSounds(sounds);
		if (!m_Warner || !m_Sounds || !HasSounds(sounds))
			return false;

		GetGame().GetCallqueue().CallLater(Update, 0, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to add every sound it needs
	protected void AddSounds(notnull array<ResourceName> sounds);

	//------------------------------------------------------------------------------------------------
	//! PlaySound does not tell that a file is missing, its handle is valid then as well
	protected bool HasSounds(notnull array<ResourceName> sounds)
	{
		foreach (ResourceName name : sounds)
		{
			Resource sound = Resource.Load(name);
			if (sound && sound.IsValid())
				continue;

			Print("RIS: no voice, because this sound is missing: " + name, LogLevel.WARNING);
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_VoiceAlarm()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);

		Stop();
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		if (!m_Vehicle || !m_Warner)
			return;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player || player == m_Vehicle || player.GetRootParent() != m_Vehicle)
		{
			Reset();
			return;
		}

		float now = m_Vehicle.GetWorld().GetWorldTime() * 0.001;
		SilenceWarner();
		m_Defence.Update(now);
		RIS_ThreatAlarm threats = m_Crew.RIS_GetThreatAlarm();
		LookForMissiles(threats, now);
		LookForRadars(threats, now);
		if (m_bAttack)
			TellMissiles(now);
		else if (m_bRadarDue && now >= m_fBusy)
			Begin(RIS_EThreat.RADAR, now);

		if (m_fWord < 0 || now < m_fWord)
			return;

		m_fWord = -1;
		Continue(threats, now);
	}

	//------------------------------------------------------------------------------------------------
	//! Is called in every frame while a missile is in the air
	protected void TellMissiles(float now);

	//------------------------------------------------------------------------------------------------
	//! Begins a sentence and sets m_fWord and m_fBusy
	//! \param[in] threat what the sentence is about (RIS_EThreat)
	protected void Begin(int threat, float now)
	{
		m_iTelling = threat;
	}

	//------------------------------------------------------------------------------------------------
	//! Is called when m_fWord has come, for the next words of the sentence
	protected void Continue(RIS_ThreatAlarm threats, float now);

	//------------------------------------------------------------------------------------------------
	//! One missile, one alarm: ends the sound of WCS in the frame after it has begun. The time of its beginning stays, because
	//! others ask for that.
	protected void SilenceWarner()
	{
		int handle;
		int field = RIS_WcsLink.FindField(m_Warner.Type(), SOUND_HANDLE);
		if (field < 0 || !m_Warner.Type().GetVariableValue(m_Warner, field, handle) || handle == AudioHandle.Invalid || handle == m_iSilenced)
			return;

		m_iSilenced = handle;
		m_Sounds.Terminate(handle);
	}

	//------------------------------------------------------------------------------------------------
	protected void LookForMissiles(RIS_ThreatAlarm threats, float now)
	{
		bool isBattery = threats && threats.IsOn();
		float sounded = RIS_MissileWatch.GetSounded(m_Warner);
		bool isSounding = RIS_MissileWatch.IsSounding(m_Warner, now);
		bool isAttack = isBattery || isSounding || !m_Defence.m_aSectors.IsEmpty();
		if (isAttack && (!m_bAttack || isBattery && !m_bBattery || isSounding && sounded != m_fSounded))
			m_bMissileDue = true;

		m_bAttack = isAttack;
		m_bBattery = isBattery;
		m_fSounded = sounded;
		if (isAttack)
			return;

		m_bMissileDue = false;
		m_bHeldBack = false;
	}

	//------------------------------------------------------------------------------------------------
	//! A new radar is told once. Nobody needs to hear that while a missile comes.
	protected void LookForRadars(RIS_ThreatAlarm threats, float now)
	{
		if (threats && threats.GetFound() != m_iRadars)
		{
			m_iRadars = threats.GetFound();
			m_bRadarDue = true;
		}

		if (m_bAttack || !threats || !threats.IsTracked())
			m_bRadarDue = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Play(ResourceName sound)
	{
		Stop();
		m_Playing = AudioSystem.PlaySound(sound);
	}

	//------------------------------------------------------------------------------------------------
	protected void Stop()
	{
		if (m_Playing != AudioHandle.Invalid && !AudioSystem.IsSoundPlayed(m_Playing))
			AudioSystem.TerminateSound(m_Playing);

		m_Playing = AudioHandle.Invalid;
	}

	//------------------------------------------------------------------------------------------------
	//! Whoever gets in again hears of the radars that have the helicopter then
	protected void Reset()
	{
		Stop();
		m_iTelling = RIS_EThreat.NONE;
		m_fWord = -1;
		m_fBusy = 0;
		m_bAttack = false;
		m_bBattery = false;
		m_bMissileDue = false;
		m_bHeldBack = false;
		m_bRadarDue = false;
		m_iRadars = 0;
	}
}
