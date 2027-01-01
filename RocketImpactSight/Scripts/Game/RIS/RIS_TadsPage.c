//! The picture of the sight (TADS) on the display between the hands of the gunner of the AH-64D, with what the real one shows in it. It
//! begins with heat. Nothing has a dark edge, as in the real one, the picture itself is darker below the lines. What moves it, zooms it
//! and catches a target is the same as with the camera of the Ka-52.
//! On the displays of the pilot it is the page VIDEO (RIS_VidLines): what the gunner looks at, with a zoom of its own. While nobody sits
//! at the sight the pilot moves the picture, and all is as with the camera of the Ka-52.
class RIS_TadsPage : RIS_CameraPage
{
	//! Part of the page the picture has from above. Its middle is where the cross is, and the words of the keys lie on its lower edge.
	protected static const float LOWER_EDGE = 0.96;

	//! What the player has chosen, for the next helicopter, too
	protected static bool s_bTadsHeat = true;
	protected static float s_fTadsZoom = 0.33;
	protected static float s_fVideoZoom = 0.51;

	//! The keys of the pilot
	protected static const int AHEAD_KEY = RIS_Ah64Frame.UPPER + 1;
	protected static const int HEAD_KEY = RIS_Ah64Frame.UPPER + 3;
	protected static const int SIGHT_KEY = RIS_Ah64Frame.UPPER + 5;
	protected static const int VIEW_KEY = RIS_Ah64Frame.LEFT;
	protected static const int HEAT_KEY = RIS_Ah64Frame.RIGHT + 1;
	protected static const int TELEVISION_KEY = RIS_Ah64Frame.RIGHT + 2;
	protected static const int TRACK_KEY = RIS_Ah64Frame.RIGHT + 3;

	//! Zoom of the three views: wide (W), narrow (N) and nearest (Z), and how near to one of them it has to be to count as that
	protected static const string VIEWS = "0|0.51|1";
	protected static ref array<float> s_aViews;
	protected static const float SAME_VIEW = 0.02;

	protected ref RIS_TadsLines m_Lines;
	protected ref RIS_VidLines m_PilotLines;

	//! True while the player sits on the gunner's seat, and while somebody sits there at all
	protected bool m_bIsGunner = true;
	protected bool m_bTaken = true;

	//! False while the generators stand still, and when the sight is destroyed
	protected bool m_bHasPicture = true;

	//! True while the radar or its memory has something for the key for the next target
	protected bool m_bKnowsAny;

	//------------------------------------------------------------------------------------------------
	void RIS_TadsPage(notnull IEntity vehicle)
	{
		m_Camera = new RIS_TadsCamera(vehicle);
		m_Lines = new RIS_TadsLines(m_Camera);
		m_PilotLines = new RIS_VidLines(m_Camera);
		m_fZoom = s_fTadsZoom;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetViews()
	{
		if (!s_aViews)
			s_aViews = RIS_Table.SplitFloats(VIEWS);

		return s_aViews;
	}

	//------------------------------------------------------------------------------------------------
	void SetGunner(bool isGunner)
	{
		m_bIsGunner = isGunner;
		m_fZoom = GetTurned();
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsHeatChosen()
	{
		return s_bTadsHeat;
	}

	//------------------------------------------------------------------------------------------------
	override protected void ChooseHeat(bool isHeat)
	{
		s_bTadsHeat = isHeat;
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		if (!m_bIsGunner)
			return s_fVideoZoom;

		return s_fTadsZoom;
	}

	//------------------------------------------------------------------------------------------------
	override void ZoomTo(float part)
	{
		if (m_bIsGunner)
			s_fTadsZoom = Math.Clamp(part, 0, 1);
		else
			s_fVideoZoom = Math.Clamp(part, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	override protected string GetLabel(int button)
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		if (button == RIS_ScreenButtons.PICTURE)
			return super.GetHint(button);

		if (m_bIsGunner)
			return string.Empty;

		int view = button - VIEW_KEY;
		if (view >= 0 && view < GetViews().Count())
			return "Camera: Zoom x" + GetTenths(WIDEST / GetView(GetViews()[view]));

		if (button == HEAT_KEY && m_bHasHeat && !IsHeatChosen())
			return "Camera: Thermal";

		if (button == TELEVISION_KEY && HasHeat())
			return "Camera: Television";

		if (button == TRACK_KEY)
			return "Camera: Catch Target";

		if (m_bTaken)
			return string.Empty;

		if (button == AHEAD_KEY)
			return "Camera: Look Ahead";

		if (button == HEAD_KEY)
			return "Camera: Follow My Head";

		if (button == SIGHT_KEY)
			return "Camera: Follow Target";

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		// What has no hint does nothing now
		if (m_bIsGunner || GetHint(button).IsEmpty())
			return;

		int view = button - VIEW_KEY;
		if (view >= 0 && view < GetViews().Count())
			ZoomTo(GetViews()[view]);
		else if (button == HEAT_KEY || button == TELEVISION_KEY)
			ChangeChannel();
		else if (button == TRACK_KEY)
			m_bAsked = true;
		else if (button == AHEAD_KEY)
			SetWay(RIS_NoseCamera.AHEAD);
		else if (button == HEAD_KEY)
			SetWay(RIS_NoseCamera.OBSERVE);
		else if (button == SIGHT_KEY)
			SetWay(RIS_NoseCamera.TRACK);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial(int button)
	{
		return button == RIS_ScreenButtons.PICTURE;
	}

	//------------------------------------------------------------------------------------------------
	//! It is the sight of the gunner itself, so the crew has a target from here as from its camera. What the pilot has caught is called
	//! VID, as the page.
	override RIS_ETargetSource GetSource()
	{
		if (!m_bIsGunner)
			return super.GetSource();

		return RIS_ETargetSource.GUNNER;
	}

	//------------------------------------------------------------------------------------------------
	//! This picture stands in the middle before the gunner, unlike that of the pilot. So the key for the next target goes through what the radar has found,
	//! wherever the gunner looks, and takes what is under the cross only when there is nothing of that. The key of WCS for the sight
	//! always does.
	override bool IsLookedAt()
	{
		return super.IsLookedAt() && (!m_bIsGunner || !m_bKnowsAny);
	}

	//------------------------------------------------------------------------------------------------
	//! The turret goes on with its target by itself, so the radar need not hand it over to this page
	override bool IsOnTarget()
	{
		return !m_bTaken && super.IsOnTarget();
	}

	//------------------------------------------------------------------------------------------------
	override bool IsAtTarget()
	{
		if (!m_bTaken)
			return super.IsAtTarget();

		return m_bIsGunner && m_bShown && (m_Camera.m_bTracks || m_Camera.m_bOnPlace);
	}

	//------------------------------------------------------------------------------------------------
	//! The gunner who takes a target turns the turret there, see RIS_Radar.TurnCamera
	override void Follow()
	{
		if (!m_bTaken)
			super.Follow();
	}

	//------------------------------------------------------------------------------------------------
	override void Release(bool isCaught)
	{
		if (!m_bTaken)
			super.Release(isCaught);
	}

	//------------------------------------------------------------------------------------------------
	override void ChangeWay()
	{
		if (!m_bTaken)
			super.ChangeWay();
	}

	//------------------------------------------------------------------------------------------------
	//! With a gunner the pilot only looks on
	override void Move(float right, float up, float passed)
	{
		if (!m_bTaken)
		{
			super.Move(right, up, passed);
			return;
		}

		if (!m_bIsGunner || !m_bShown || right == 0 && up == 0)
		{
			m_fMoving = 0;
			return;
		}

		m_fMoving += passed;
		float step = Math.Min(MOVE_SLOW + MOVE_GAIN * m_fMoving, MOVE_FAST) * m_fView * passed;
		m_Camera.Move(right * step, up * step, false);
	}

	//------------------------------------------------------------------------------------------------
	override protected void PlaceView(float edge)
	{
		FrameSlot.SetAnchorMin(m_wView, 0, 0);
		FrameSlot.SetAnchorMax(m_wView, 1, LOWER_EDGE);
	}

	//------------------------------------------------------------------------------------------------
	override void Attach(notnull Widget picture, float edge)
	{
		super.Attach(picture, edge);
		m_bHasPicture = true;
	}

	//------------------------------------------------------------------------------------------------
	override void Update(notnull RIS_ScreenState state)
	{
		m_bKnowsAny = state.m_Radar && state.m_Radar.KnowsAny();
		m_bTaken = RIS_TadsCamera.IsTaken(state);
		m_Lines.m_bFails = state.m_Gunner && state.m_Gunner.IsBlank();
		bool hasPicture = m_Lines.IsOn(state) && !m_Lines.m_bFails;
		if (hasPicture != m_bHasPicture && m_wView)
			m_wView.SetVisible(hasPicture);

		m_bHasPicture = hasPicture;
		if (hasPicture)
			super.Update(state);
	}

	//------------------------------------------------------------------------------------------------
	override array<ref CanvasWidgetCommand> Paint(notnull RIS_ScreenState state, float width, float height)
	{
		m_fPixels = width;
		m_fHeight = height;
		if (m_bIsGunner)
		{
			m_Lines.m_bHeat = HasHeat();
			return m_Lines.Paint(state, width, height);
		}

		m_PilotLines.m_bFails = m_Lines.m_bFails;
		m_PilotLines.m_bHeat = HasHeat();
		m_PilotLines.m_bHasHeat = m_bHasHeat;
		m_PilotLines.m_bTaken = m_bTaken;
		m_PilotLines.m_iWay = s_iWay;
		m_PilotLines.m_iView = -1;
		foreach (int i, float zoom : GetViews())
		{
			if (Math.AbsFloat(s_fVideoZoom - zoom) < SAME_VIEW)
				m_PilotLines.m_iView = i;
		}

		return m_PilotLines.Paint(state, width, height);
	}
}
