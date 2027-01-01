//! What a gunner gets: a gun that is laid by itself, a fire lock, and with a radar its keys, its picture on the screen and what it has
//! found in the picture of the camera. The radar itself is the same as the pilot's.
class RIS_GunnerStation : RIS_FrameUser
{
	//! Seconds after which the screens are told again what is selected
	protected static const float WEAPON_INTERVAL = 0.25;

	//! Seconds in which the cockpit can still be seen when the gunner opens the camera
	protected static const float OPENING = 0.6;

	//! Seconds in which the camera may still be open after the gunner has gone from it to the screens
	protected static const float CLOSING = 1;

	protected IEntity m_Vehicle;
	protected BaseCompartmentSlot m_Seat;
	protected float m_fNextWeapon;

	//! When the camera was opened, below zero while it is closed
	protected float m_fOpened = -1;

	//! Until when it may take to close it
	protected float m_fClosed;

	//! Null when the helicopter has none
	protected RIS_Radar m_Radar;
	protected RIS_Screens m_Screens;
	protected ref RIS_GunnerCamera m_Camera;
	protected ref RIS_GunLayer m_Layer;
	protected ref RIS_GunnerLock m_Lock = new RIS_GunnerLock();
	protected ref RIS_GunnerSight m_Sight = new RIS_GunnerSight();
	protected ref RIS_RangeText m_Range = new RIS_RangeText();
	protected ref RIS_InhibitText m_Inhibit = new RIS_InhibitText();
	protected ref RIS_Brightness m_Brightness = new RIS_Brightness();

	//! True while the gunner looks through the camera
	protected bool m_bDrawn;

	//! Null in a helicopter whose gunner has no helmet display. True while they see the cockpit, and how bright it has to be then.
	protected ref RIS_GunnerHelmet m_Helmet;
	protected bool m_bCockpit;
	protected float m_fLight = 1;

	//------------------------------------------------------------------------------------------------
	void RIS_GunnerStation(notnull IEntity vehicle, notnull BaseCompartmentSlot seat, RIS_Radar radar, RIS_Screens screens)
	{
		m_Vehicle = vehicle;
		m_Seat = seat;
		m_Radar = radar;
		m_Screens = screens;
		m_Camera = RIS_GunnerCamera.Create(seat.GetOwner());
		if (m_Camera)
			m_Layer = new RIS_GunLayer(vehicle, m_Camera.GetTurret(), m_Camera);

		if (radar)
			m_Sight = radar.CreateGunnerSight();

		m_Helmet = RIS_GunnerHelmet.Create(vehicle, m_Camera, screens);
		GetGame().GetCallqueue().CallLater(Update, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_GunnerStation()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);
	}

	//------------------------------------------------------------------------------------------------
	BaseCompartmentSlot GetSeat()
	{
		return m_Seat;
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		m_bDrawn = false;
		m_bCockpit = false;
		BaseWorld world = GetGame().GetWorld();
		if (!world || !m_Vehicle || !IsLocalGunner() || RIS_ImpactSight.IsViewCovered())
		{
			m_Lock.Release();
			if (m_Screens && IsLocalGunner())
				m_Screens.Hide();

			return;
		}

		float now = world.GetWorldTime() * 0.001;
		m_bDrawn = m_Camera && m_Camera.IsOpen();
		m_bCockpit = !m_bDrawn;
		if (m_Radar && m_Camera)
			m_Radar.ConfirmRecalled(m_Camera);

		if (m_Layer)
			m_Layer.FollowCross();

		if (m_Radar || m_Screens)
			UpdateScreens(world, now);

		if (m_Layer)
		{
			m_Layer.Update(now);
			m_Lock.Update(m_Layer, now);
		}

		StartFrames(world);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateScreens(notnull BaseWorld world, float now)
	{
		float light = RIS_Ka52Display.GetCockpitLight(world);
		m_Brightness.UpdateKnob(m_Screens && m_Screens.AreLookedAt());
		if (m_Helmet)
			m_fLight = m_Brightness.Get(m_Helmet.GetLight(), now);
		else
			m_Brightness.Get(light, now);

		vector camera[4];
		world.GetCurrentCamera(camera);
		if (m_Radar)
			m_Radar.Update(camera[3], camera[2], now, m_Camera);

		if (!m_Screens)
			return;

		// Behind the camera nobody sees the cockpit
		if (m_bDrawn && (now >= m_fClosed || m_fClosed > now + CLOSING))
		{
			if (m_fOpened < 0)
				m_fOpened = now;

			if (now > m_fOpened + OPENING)
				m_Screens.Hide(true);
			else
				m_Screens.LeaveView();

			if (m_Screens.GetView().UpdateBehindCamera(world.GetTimeSlice()))
			{
				m_Camera.Open(false);
				m_fClosed = now + CLOSING;
			}

			return;
		}

		m_fOpened = -1;

		if (m_Layer && (now >= m_fNextWeapon || m_fNextWeapon > now + WEAPON_INTERVAL * 2))
		{
			m_fNextWeapon = now + WEAPON_INTERVAL;
			m_Screens.SetWeapon(m_Layer.GetSelection());
		}

		m_Screens.Update(camera[3], camera[2], now, light, m_Brightness);
		if (m_Screens.GetView().TakeOpensCamera())
			m_Camera.Open(true);
	}

	//------------------------------------------------------------------------------------------------
	override void Draw()
	{
		// Near the screens it would lie on what the gunner wants to read there
		if (m_Helmet && m_Vehicle)
			m_Helmet.Update(IsLocalGunner(), m_bCockpit && !(m_Screens && m_Screens.IsViewed()), m_fLight);

		vector eye[4];
		float view;
		if (!m_bDrawn || !m_Vehicle || !m_Camera.GetView(eye, view))
		{
			m_Sight.Hide();
			return;
		}

		RIS_ZoomRelief.Tell(view);
		m_Sight.Draw(m_Radar, m_Layer, m_Lock, eye, view, m_Vehicle.GetWorld().GetWorldTime() * 0.001);
		if (m_Layer.IsWorking())
			m_Range.Show(m_Layer.GetRange());

		m_Inhibit.Show(m_Lock.GetWord("LOCK ON", "LOCK OFF", "LOCK", "OVERRIDE"));
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLocalGunner()
	{
		IEntity gunner;
		if (m_Seat)
			gunner = m_Seat.GetOccupant();

		return gunner && gunner == SCR_PlayerController.GetLocalControlledEntity();
	}
}
