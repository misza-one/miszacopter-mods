//! Gives the frames back that a strong zoom of the gunner's camera takes away over a wood: 17 of them became 53 in the same
//! place. The game then draws every leaf up to the end of the view distance many times over, and that costs by the pixel. So
//! the picture gets half as many of them each way until the gunner leaves the zoom, the signs on top of it stay sharp. The view
//! distance is not touched, because nothing may disappear.
//! The setting of the player is never kept waiting in this class: it goes back into the settings of the game in the same
//! moment, before the game can write them to its file. What is drawn and what is set differ only until the game is told
//! to look again, which is all that is needed to have everything as it was, also after a crash.
class RIS_ZoomRelief
{
	protected static const string MODULE = "VideoUserSettings";
	protected static const string SCALE = "ResolutionScale";

	//! Degrees from the lower to the upper edge from where on it is a strong zoom, and where that ends
	protected static const float NARROW = 6;
	protected static const float WIDE = 7.5;

	//! What the picture keeps of its pixels each way, and the lines it has at least
	protected static const float PART = 0.5;
	protected static const float LEAST_LINES = 1080;

	//! A smaller change is not worth the long frame it costs
	protected static const float WORTH = 0.1;

	//! Frames in a second that are enough in any case, and the part of the usual ones below which they have really fallen
	protected static const float ENOUGH = 45;
	protected static const float FALLEN = 0.7;

	//! Milliseconds for which frames are counted, those after the change of the zoom that do not count, and a frame that is no
	//! frame but a pause
	protected static const int COUNTED = 500;
	protected static const int SETTLING = 250;
	protected static const int PAUSE = 1000;

	//! Milliseconds after which the camera counts as closed when nobody has told of it, whatever the reason is
	protected static const int SILENCE = 200;

	//! How often others may tell the game to look at the settings in one zoom, until this class leaves it to them
	protected static const int MOST_TAKEN = 2;

	//! Milliseconds for which it goes on counting after that, for the next time
	protected static const int REST = 10000;

	protected static ref RIS_ZoomRelief s_Instance;

	//! When the camera was told of last, and its angle of view
	protected int m_iTold;
	protected float m_fView;

	protected bool m_bIsNarrow;
	protected bool m_bIsRelieved;

	//! How often somebody else has taken the relief away in this zoom
	protected int m_iTaken;

	//! True while this class itself tells the game to look at the settings
	protected bool m_bTells;

	//! When the last frame was, and since when they are counted
	protected int m_iLast;
	protected int m_iSince;
	protected int m_iFrames;

	//! Frames in a second without a strong zoom, 0 while that is not known
	protected float m_fUsual;

	//------------------------------------------------------------------------------------------------
	void RIS_ZoomRelief()
	{
		m_iLast = System.GetTickCount();
		m_iSince = m_iLast;
		GetGame().GetCallqueue().CallLater(Update, 0, true);
		GetGame().OnUserSettingsChangedInvoker().Insert(OnSettingsChanged);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_ZoomRelief()
	{
		if (!GetGame())
			return;

		if (GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);

		if (GetGame().OnUserSettingsChangedInvoker())
			GetGame().OnUserSettingsChangedInvoker().Remove(OnSettingsChanged);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the gunner looks through the camera. When it is not called any more, for
	//! whatever reason, everything is as before.
	//! \param[in] view degrees from the lower to the upper edge of the picture
	static void Tell(float view)
	{
		// The game sets the number of pixels of a console itself
		RIS_Settings.Load();
		if (!RIS_Settings.s_bFewerPixels || RIS_Settings.IsConsole())
			return;

		if (!s_Instance)
			s_Instance = new RIS_ZoomRelief();

		s_Instance.m_iTold = System.GetTickCount();
		s_Instance.m_fView = view;
	}

	//------------------------------------------------------------------------------------------------
	//! Ends it at once: the world goes away, and with it everything that could do that later
	static void End()
	{
		if (s_Instance)
			s_Instance.Restore();

		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		int now = System.GetTickCount();
		int passed = now - m_iLast;
		m_iLast = now;
		bool isOpen = now - m_iTold < SILENCE + passed;
		bool wasNarrow = m_bIsNarrow;
		if (m_bIsNarrow)
			m_bIsNarrow = isOpen && m_fView < WIDE;
		else
			m_bIsNarrow = isOpen && m_fView <= NARROW;

		if (m_bIsNarrow != wasNarrow)
		{
			m_iTaken = 0;
			if (!m_bIsNarrow)
				Restore();

			Count(now + SETTLING);
			return;
		}

		if (!isOpen && now - m_iTold > REST)
		{
			End();
			return;
		}

		if (passed > PAUSE)
			Count(now);

		if (now < m_iSince)
			return;

		m_iFrames++;
		if (now - m_iSince < COUNTED || m_bIsRelieved)
			return;

		float rate = m_iFrames * 1000.0 / (now - m_iSince);
		Count(now);
		if (!m_bIsNarrow)
			m_fUsual = rate;
		else if (m_iTaken < MOST_TAKEN && IsTooSlow(rate))
			Relieve();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] rate frames in a second in the zoom
	protected bool IsTooSlow(float rate)
	{
		return rate < ENOUGH && (m_fUsual <= 0 || rate < m_fUsual * FALLEN);
	}

	//------------------------------------------------------------------------------------------------
	//! Begin to count the frames
	//! \param[in] since milliseconds at which the first one counts
	protected void Count(int since)
	{
		m_iSince = since;
		m_iFrames = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Relieve()
	{
		float own, least;
		BaseContainer video = GetGame().GetEngineUserSettings().GetModule(MODULE);
		int lines = GetGame().GetWorkspace().GetHeight();
		if (!video || !video.Get(SCALE, own) || lines <= 0)
			return;

		least = LEAST_LINES / lines;
		float scale = Math.Max(own * PART, Math.Min(least, own));
		if (own - scale < WORTH)
			return;

		// The game looks at the setting in the call itself, so that of the player is back before anybody else can see it
		m_bIsRelieved = true;
		video.Set(SCALE, scale);
		Apply();
		video.Set(SCALE, own);
	}

	//------------------------------------------------------------------------------------------------
	protected void Restore()
	{
		if (!m_bIsRelieved)
			return;

		m_bIsRelieved = false;
		Apply();
	}

	//------------------------------------------------------------------------------------------------
	protected void Apply()
	{
		m_bTells = true;
		GetGame().UserSettingsChanged();
		m_bTells = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody else has told the game to look at the settings, so it draws all pixels again
	protected void OnSettingsChanged()
	{
		if (m_bTells)
			return;

		if (m_bIsRelieved)
			m_iTaken++;

		m_bIsRelieved = false;
		Count(System.GetTickCount() + SETTLING);
	}
}
