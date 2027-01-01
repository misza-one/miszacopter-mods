//! What the gunner of the AH-64D sees in the helmet: only where things are outside. Speed, height, distance, weapon and why it does not
//! fire stand on the screens of that seat, right below. The real one has more: while the helmet is the sight the whole picture of the
//! pilot, and while TADS is the sight that of the middle screen once more. Both would lie on that screen here.
class RIS_GunnerHelmet
{
	//! Milliseconds between two looks at the own helmet
	protected static const int HELMET_INTERVAL = 500;

	//! Brightness that is left at night, and the least the gunner can choose, as for the pilot
	protected static const float NIGHT_PART = 0.7;
	protected static const float SMALLEST_LIGHT = 0.15;

	protected IEntity m_Vehicle;
	protected ref RIS_Ah64Cross m_Cross;
	protected ref RIS_GunnerReader m_Reader;
	protected ref RIS_IhadssPen m_Pen = new RIS_IhadssPen();
	protected ref RIS_GunnerSymbols m_Symbols = new RIS_GunnerSymbols();
	protected CanvasWidget m_wCanvas;

	//! The one of this player that is seen now, and whether it was drawn since the end of the last frame
	protected static RIS_GunnerHelmet s_Waiting;
	protected bool m_bDrawn;

	protected bool m_bHelmet;
	protected int m_iNextLook;

	//! True after it was switched on once. Who switches it off then wants it to stay off.
	protected bool m_bStarted;
	protected bool m_bVisible;
	protected float m_fLight = 1;
	protected float m_fTime;

	//------------------------------------------------------------------------------------------------
	//! \param[in] sight null when WCS cannot turn the turret of this seat
	//! \param[in] screens those of this helicopter, null when it has none
	//! \return null for a helicopter without this display
	static RIS_GunnerHelmet Create(notnull IEntity vehicle, RIS_GunnerCamera sight, RIS_Screens screens)
	{
		if (!RIS_Ah64Display.IsIn(vehicle) || RIS_Ah64Display.IsOld())
			return null;

		RIS_GunnerHelmet helmet = new RIS_GunnerHelmet(vehicle);
		helmet.m_Reader.Setup(sight, screens);
		return helmet;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_GunnerHelmet(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
		m_Cross = new RIS_Ah64Cross(vehicle);
		m_Reader = new RIS_GunnerReader(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_GunnerHelmet()
	{
		if (s_Waiting == this)
			s_Waiting = null;

		if (m_wCanvas)
			m_wCanvas.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! \return brightness that suits the daylight, from 0 to 1
	float GetLight()
	{
		return Math.Lerp(NIGHT_PART, 1, RIS_Daylight.Get(m_Vehicle.GetWorld()));
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called at the end of every frame
	//! \param[in] isOwn true while the local player is the gunner
	//! \param[in] isFree true while they look around in the cockpit, and not through the camera, at the screens from near or at a menu
	//! \param[in] light brightness from 0 to 1
	void Update(bool isOwn, bool isFree, float light)
	{
		if (!isOwn || !IsWorn())
		{
			// Without the helmet everything stays as WCS has it
			m_Cross.Show();
			SetVisible(false);
			return;
		}

		if (!m_bStarted)
		{
			m_bStarted = true;
			if (!m_Cross.IsOn())
				m_Cross.Switch();
		}

		m_Cross.Hide(true);
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!isFree || !workspace || !m_Cross.IsOn() || IsSeenFromOutside())
		{
			SetVisible(false);
			return;
		}

		if (!m_wCanvas)
			m_wCanvas = RIS_Ah64Display.CreateLayer(workspace);

		if (!m_wCanvas)
			return;

		m_fLight = Math.Max(light, SMALLEST_LIGHT);
		m_fTime = m_Vehicle.GetWorld().GetWorldTime() * 0.001;
		m_Reader.ReadSeat();
		s_Waiting = this;
		SetVisible(true);

		// The camera of the coming picture is known a little later (DrawBefore). Without that the last one has to do.
		if (!m_bDrawn)
		{
			vector camera[4];
			m_Vehicle.GetWorld().GetCurrentCamera(camera);
			Draw(camera);
		}

		m_bDrawn = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the helmet display of this player waits for the camera of the coming picture
	static bool IsWaiting()
	{
		return s_Waiting && s_Waiting.m_bVisible;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] camera of the coming picture
	static void DrawBefore(vector camera[4])
	{
		s_Waiting.Draw(camera);
		s_Waiting.m_bDrawn = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(vector camera[4])
	{
		CameraManager manager = GetGame().GetCameraManager();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!m_Vehicle || m_Vehicle.IsDeleted() || !m_wCanvas || !workspace || !manager || !manager.CurrentCamera())
			return;

		float width = workspace.GetWidth();
		float height = workspace.GetHeight();
		m_wCanvas.SetSizeInUnits(Vector(width, height, 0));
		m_Reader.ReadOutside(camera, Math.Clamp(manager.CurrentCamera().GetVerticalFOV(), 1, 175), width, height, m_fTime);
		m_Pen.Begin(width, height, m_fLight);
		m_Symbols.Draw(m_Reader.m_Data, m_Pen);
		m_Pen.End();
		m_wCanvas.SetDrawCommands(m_Pen.m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsWorn()
	{
		int now = System.GetTickCount();
		if (now < m_iNextLook)
			return m_bHelmet;

		m_iNextLook = now + HELMET_INTERVAL;
		m_bHelmet = RIS_Ah64Display.HasHelmet(SCR_PlayerController.GetLocalControlledEntity());
		return m_bHelmet;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsSeenFromOutside()
	{
		ChimeraCharacter gunner = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		return gunner && gunner.GetCharacterController() && gunner.GetCharacterController().IsInThirdPersonView();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetVisible(bool isVisible)
	{
		if (m_bVisible == isVisible)
			return;

		m_bVisible = isVisible;
		if (m_wCanvas)
			m_wCanvas.SetVisible(isVisible);
	}
}
