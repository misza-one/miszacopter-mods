//! What the voice of the Ka-52 can add to its warning. The first four are also numbers of quarters, clockwise.
enum RIS_EVoiceWord
{
	AHEAD,
	RIGHT,
	BEHIND,
	LEFT,
	UNKNOWN
}

//! The warnings of the Ka-52 by tone and voice, instead of the one sound WCS has for everything. In a recording of a real one
//! a tone of 942 Hz lasts 0.54 seconds, and 0.95 seconds after its beginning a woman says "Атака" and from where. That
//! is what a missile gets here. No recording tells how the real one warns of a radar, so that tone and "Облучение" are an
//! addition, and so is the tone that goes on while the missile comes.
//! The directions are those of the defence page, so the voice tells no more than the server allows. In the recording the
//! voice calls a missile "Стингер" after the direction. The other three names are an addition.
//! It belongs to the helicopter and not to its screens, which stand still behind the camera of the gunner.
class RIS_VoiceAlarm : Managed
{
	protected static const string SOUND_HANDLE = "m_iMissileSoundHandle";

	protected static const ResourceName MISSILE_TONE = "{6469A303B934B020}Sounds/RIS_MissileTone.wav";
	protected static const ResourceName RADAR_TONE = "{6469A303B934B021}Sounds/RIS_RadarTone.wav";

	// In the order of RIS_EVoiceWord
	protected static const ref array<ResourceName> MISSILE_WORDS = {
		"{6469A303B934B022}Sounds/RIS_MissileAhead.wav", "{6469A303B934B023}Sounds/RIS_MissileRight.wav",
		"{6469A303B934B024}Sounds/RIS_MissileBehind.wav", "{6469A303B934B025}Sounds/RIS_MissileLeft.wav",
		"{6469A303B934B026}Sounds/RIS_Missile.wav"
	};
	protected static const ref array<ResourceName> RADAR_WORDS = {
		"{6469A303B934B027}Sounds/RIS_RadarAhead.wav", "{6469A303B934B028}Sounds/RIS_RadarRight.wav",
		"{6469A303B934B029}Sounds/RIS_RadarBehind.wav", "{6469A303B934B02A}Sounds/RIS_RadarLeft.wav",
		"{6469A303B934B02B}Sounds/RIS_Radar.wav"
	};

	//! What the voice calls a missile, how long that takes, and what is in the names the game has for it: of the files of
	//! WCS and others, or what a battery says of itself. The last list has the number of the sound for each of those.
	protected static const ref array<ResourceName> KINDS = {
		"{6469A303B934B02C}Sounds/RIS_KindStinger.wav", "{6469A303B934B02D}Sounds/RIS_KindIgla.wav",
		"{6469A303B934B02E}Sounds/RIS_KindS125.wav", "{6469A303B934B02F}Sounds/RIS_KindHawk.wav"
	};
	protected static const ref array<float> KIND_TIMES = {0.9, 0.75, 1.85, 0.75};
	protected static const ref array<string> KIND_NAMES = {"FIM92", "AIM92", "9K39", "9M313", "C-125", "XOK"};
	protected static const ref array<int> KIND_NUMBERS = {0, 0, 1, 1, 2, 3};

	//! Seconds from the beginning of a tone to the words, and those the words take at most
	protected static const float MISSILE_WORD = 0.95;
	protected static const float MISSILE_TIME = 1.35;
	protected static const float RADAR_WORD = 0.7;
	protected static const float RADAR_TIME = 1.65;

	//! Seconds between two tones while a missile comes, those without a sentence after which it tells that the helicopter has
	//! turned, and those after a sentence in which another direction follows without a tone
	protected static const float TONE_STEP = 1.2;
	protected static const float REST = 2;
	protected static const float FOLLOWS = 0.3;

	protected IEntity m_Vehicle;
	protected SCR_HelicopterControllerComponent m_Crew;
	protected ref RIS_WcsDefence m_Defence;
	protected GenericComponent m_Warner;
	protected SoundComponent m_Sounds;

	protected AudioHandle m_Playing = AudioHandle.Invalid;
	protected int m_iSilenced = AudioHandle.Invalid;

	//! What is told now, when its words come (below zero when they were said) and until when that lasts
	protected int m_iTelling = RIS_EThreat.NONE;
	protected float m_fWord = -1;
	protected float m_fBusy;

	//! The direction that was told last, and when the kind of that missile follows, below zero when it does not
	protected int m_iWord = RIS_EVoiceWord.UNKNOWN;
	protected float m_fKind = -1;
	protected float m_fTone;

	//! True while missiles are in the air, whether one of them is not told yet, and where those are that were told
	protected bool m_bAttack;
	protected bool m_bMissileDue;

	//! True after the tone for a missile that flies elsewhere, "Атака" follows only when it comes after all
	protected bool m_bHeldBack;
	protected bool m_bBattery;
	protected float m_fSounded;
	protected ref array<int> m_aSaid = {};

	//! Radars that were heard so far, and whether the last one is not told yet
	protected int m_iRadars;
	protected bool m_bRadarDue;

	//------------------------------------------------------------------------------------------------
	//! \param[in] defence the one of the screens
	//! \return null where the warner of WCS is missing, because such a helicopter knows of nothing, and without all of the
	//! sounds: then the other alarm stays
	static RIS_VoiceAlarm Create(notnull IEntity vehicle, notnull SCR_HelicopterControllerComponent crew, notnull RIS_WcsDefence defence)
	{
		GenericComponent warner = defence.GetWarner();
		SoundComponent sounds = SoundComponent.Cast(vehicle.FindComponent(SoundComponent));
		if (!warner || !sounds || !HasSounds())
			return null;

		RIS_VoiceAlarm voice = new RIS_VoiceAlarm();
		voice.m_Vehicle = vehicle;
		voice.m_Crew = crew;
		voice.m_Defence = defence;
		voice.m_Warner = warner;
		voice.m_Sounds = sounds;
		GetGame().GetCallqueue().CallLater(voice.Update, 0, true);
		return voice;
	}

	//------------------------------------------------------------------------------------------------
	//! PlaySound does not tell that a file is missing, its handle is valid then as well
	protected static bool HasSounds()
	{
		array<ResourceName> names = {MISSILE_TONE, RADAR_TONE};
		names.InsertAll(MISSILE_WORDS);
		names.InsertAll(RADAR_WORDS);
		names.InsertAll(KINDS);
		foreach (ResourceName name : names)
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
		LookForRadars(threats);
		if (m_bAttack)
			TellMissiles(now);
		else if (m_bRadarDue && now >= m_fBusy)
			Begin(RIS_EThreat.RADAR, now);

		if (m_fWord >= 0 && now >= m_fWord)
		{
			m_fWord = -1;
			if (m_iTelling == RIS_EThreat.MISSILE && !m_Defence.IsIncoming())
			{
				m_bHeldBack = true;
				m_fKind = -1;
				m_fBusy = now;
			}
			else if (m_iTelling == RIS_EThreat.MISSILE)
			{
				m_iWord = ChooseMissile();
				Play(MISSILE_WORDS[m_iWord]);
			}
			else
			{
				Play(RADAR_WORDS[ChooseRadar(threats)]);
			}
		}
	}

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
		{
			ForgetPassed();
			return;
		}

		m_bMissileDue = false;
		m_bHeldBack = false;
		m_aSaid.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! A new radar is told once. Nobody needs to hear that while a missile comes.
	protected void LookForRadars(RIS_ThreatAlarm threats)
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
	protected void TellMissiles(float now)
	{
		if (m_iTelling == RIS_EThreat.MISSILE && now < m_fBusy)
			return;

		// The tone tells of every launch, the words only of a missile that comes, like the red sign on the page
		bool isComing = m_Defence.IsIncoming();
		if (m_bMissileDue && !isComing)
			Begin(RIS_EThreat.MISSILE, now);

		if (!isComing)
			return;

		if (m_bHeldBack)
		{
			m_bHeldBack = false;
			m_bMissileDue = true;
		}

		// While what was told is still right, another direction is another missile, and that cannot wait
		bool isUnsaid = FindUnsaid() != RIS_EVoiceWord.UNKNOWN;
		bool isMore = isUnsaid && !m_aSaid.IsEmpty();
		if (isMore && m_iTelling == RIS_EThreat.MISSILE && now < m_fBusy + FOLLOWS)
		{
			m_bMissileDue = false;
			m_fWord = now;
			m_fBusy = now + MISSILE_TIME;
			m_fKind = m_fBusy;
			return;
		}

		if (m_fKind >= 0)
		{
			m_fKind = -1;
			int kind = FindKind(now);
			if (kind >= 0)
			{
				m_fBusy = now + KIND_TIMES[kind];
				Play(KINDS[kind]);
				return;
			}
		}

		if (m_bMissileDue || isMore || isUnsaid && now >= m_fBusy + REST)
		{
			Begin(RIS_EThreat.MISSILE, now);
			return;
		}

		if (now < m_fTone + TONE_STEP || !m_bBattery && !m_Defence.m_aIncoming.Contains(true))
			return;

		m_fTone = now;
		Play(MISSILE_TONE);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] threat what the sentence is about (RIS_EThreat)
	protected void Begin(int threat, float now)
	{
		m_iTelling = threat;
		m_fTone = now;
		if (threat == RIS_EThreat.MISSILE)
		{
			m_fWord = now + MISSILE_WORD;
			m_fBusy = m_fWord + MISSILE_TIME;

			// After a turn, when nothing of what was told is right any more, it is still the same missile
			m_fKind = -1;
			if (m_bMissileDue || !m_aSaid.IsEmpty())
				m_fKind = m_fBusy;

			m_bMissileDue = false;
			Play(MISSILE_TONE);
		}
		else
		{
			m_bRadarDue = false;
			m_fWord = now + RADAR_WORD;
			m_fBusy = m_fWord + RADAR_TIME;
			Play(RADAR_TONE);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return a direction that was not told yet or, when there is none, one that is still right
	protected int ChooseMissile()
	{
		int word = FindUnsaid();
		if (word != RIS_EVoiceWord.UNKNOWN)
			m_aSaid.Insert(word);
		else if (!m_aSaid.IsEmpty() && !m_Defence.m_aSectors.IsEmpty())
			word = m_aSaid[m_aSaid.Count() - 1];

		return word;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the number of the kind of missile that comes from where the voice has told, -1 when that is not sure
	protected int FindKind(float now)
	{
		if (m_iWord == RIS_EVoiceWord.UNKNOWN || !m_Crew.RIS_GetMissileWatch())
			return -1;

		array<int> sectors = {};
		array<string> names = {};
		m_Crew.RIS_GetMissileWatch().AddNames(now, sectors, names);
		int found = -1;
		foreach (int i, int sector : sectors)
		{
			if (!IsNear(m_iWord, sector))
				continue;

			int kind = -1;
			foreach (int k, string part : KIND_NAMES)
			{
				if (names[i].Contains(part))
					kind = KIND_NUMBERS[k];
			}

			// Two of different kinds from the same side
			if (kind < 0 || found >= 0 && kind != found)
				return -1;

			found = kind;
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the direction of the radar that was found last
	protected int ChooseRadar(RIS_ThreatAlarm threats)
	{
		if (!threats || !threats.IsTracked())
			return RIS_EVoiceWord.UNKNOWN;

		array<vector> places = threats.GetPlaces();
		return GetWord(RIS_MissileWatch.GetSector(m_Vehicle, places[places.Count() - 1]));
	}

	//------------------------------------------------------------------------------------------------
	//! Those straight from one side go before those between two
	//! \return a direction from which one comes and that was not told yet, otherwise UNKNOWN
	protected int FindUnsaid()
	{
		int best = RIS_EVoiceWord.UNKNOWN;
		int most;
		foreach (int i, int sector : m_Defence.m_aSectors)
		{
			if (!m_Defence.m_aIncoming[i] || IsSaid(sector))
				continue;

			int points = 1;
			if (sector % 2 == 0)
				points++;

			if (points <= most)
				continue;

			most = points;
			best = GetWord(sector);
		}

		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] sector see RIS_WcsDefence
	protected int GetWord(int sector)
	{
		if (sector % 2 == 0)
			return sector / 2;

		// Between two of them the side tells more
		if (sector < 4)
			return RIS_EVoiceWord.RIGHT;

		return RIS_EVoiceWord.LEFT;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that word is not wrong for that direction
	protected bool IsNear(int word, int sector)
	{
		int apart = (sector - word * 2 + 8) % 8;
		return apart <= 1 || apart == 7;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsSaid(int sector)
	{
		foreach (int word : m_aSaid)
		{
			if (IsNear(word, sector))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! When the helicopter turns, what was told before is not right any more
	protected void ForgetPassed()
	{
		if (m_Defence.m_aSectors.IsEmpty())
			return;

		for (int i = m_aSaid.Count() - 1; i >= 0; i--)
		{
			bool isRight;
			foreach (int sector : m_Defence.m_aSectors)
			{
				isRight = isRight || IsNear(m_aSaid[i], sector);
			}

			if (!isRight)
				m_aSaid.Remove(i);
		}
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
		m_fKind = -1;
		m_fBusy = 0;
		m_bAttack = false;
		m_bBattery = false;
		m_bMissileDue = false;
		m_bHeldBack = false;
		m_bRadarDue = false;
		m_iRadars = 0;
		m_aSaid.Clear();
	}
}
