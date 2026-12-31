//! The picture of the sight (TADS) on the display between the hands of the gunner of the AH-64D, with what the real one shows in it. It
//! begins with heat. Nothing has a dark edge, as in the real one, the picture itself is darker below the lines. What moves it, zooms it
//! and catches a target is the same as with the camera of the Ka-52.
class RIS_TadsPage : RIS_CameraPage
{
	//! Part of the page the picture has from above. Its middle is where the cross is, and the words of the keys lie on its lower edge.
	protected static const float LOWER_EDGE = 0.96;

	//! What the player has chosen, for the next helicopter, too
	protected static bool s_bTadsHeat = true;
	protected static float s_fTadsZoom = 0.33;

	protected ref RIS_TadsLines m_Lines;

	//! False while the generators stand still, and when the sight is destroyed
	protected bool m_bHasPicture = true;

	//! True while the radar or its memory has something for the key for the next target
	protected bool m_bKnowsAny;

	//------------------------------------------------------------------------------------------------
	void RIS_TadsPage(notnull IEntity vehicle)
	{
		m_Camera = new RIS_TadsCamera(vehicle);
		m_Lines = new RIS_TadsLines(m_Camera);
		m_fZoom = s_fTadsZoom;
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
		return s_fTadsZoom;
	}

	//------------------------------------------------------------------------------------------------
	override void ZoomTo(float part)
	{
		s_fTadsZoom = Math.Clamp(part, 0, 1);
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

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button);

	//------------------------------------------------------------------------------------------------
	override bool IsDial(int button)
	{
		return button == RIS_ScreenButtons.PICTURE;
	}

	//------------------------------------------------------------------------------------------------
	//! It is the sight of the gunner itself, so the crew has a target from here as from its camera
	override RIS_ETargetSource GetSource()
	{
		return RIS_ETargetSource.GUNNER;
	}

	//------------------------------------------------------------------------------------------------
	//! This picture stands in the middle before the gunner. So the key for the next target goes through what the radar has found,
	//! wherever the gunner looks, and takes what is under the cross only when there is nothing of that. The key of WCS for the sight
	//! always does.
	override bool IsLookedAt()
	{
		return super.IsLookedAt() && !m_bKnowsAny;
	}

	//------------------------------------------------------------------------------------------------
	//! The turret goes on with its target by itself, so the radar need not hand it over to this page
	override bool IsOnTarget()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool IsAtTarget()
	{
		return m_bShown && (m_Camera.m_bTracks || m_Camera.m_bOnPlace);
	}

	//------------------------------------------------------------------------------------------------
	//! Who takes a target turns the turret there, see RIS_Radar.TurnCamera
	override void Follow();

	//------------------------------------------------------------------------------------------------
	override void Release(bool isCaught);

	//------------------------------------------------------------------------------------------------
	override void ChangeWay();

	//------------------------------------------------------------------------------------------------
	override void Move(float right, float up, float passed)
	{
		if (!m_bShown || right == 0 && up == 0)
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
		m_Lines.m_bHeat = HasHeat();
		return m_Lines.Paint(state, width, height);
	}
}
