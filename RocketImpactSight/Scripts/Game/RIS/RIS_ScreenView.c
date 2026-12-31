//! Brings the eyes of the player before the large screens of their seat, straight in front of the middle of them and near
//! enough that these fill the picture. The cockpit stays around them, and with free look they can turn their head from
//! there. The camera of the seat asks for it in every frame.
class RIS_ScreenView
{
	protected static const string ACTION = "RIS_ScreenView";
	protected static const string CONTEXT = "RIS_ScreenViewContext";

	//! Seconds on the way there or back
	protected static const float TIME = 0.3;

	//! How much wider than the screens the picture is, and metres from the eyes to them
	protected static const float MARGIN = 1.03;
	protected static const float DISTANCE = 0.42;

	//! That distance in this helicopter, and degrees by which the eyes are higher than straight in front of the screens, where
	//! the hand on the stick is in the way
	protected float m_fDistance = DISTANCE;
	protected float m_fAbove;

	//! Degrees by which the player can turn their head to the sides, and up or down
	protected static const float MOST_ASIDE = 70;
	protected static const float MOST_UP = 50;

	//! With the head turned this many degrees away from the screens it is upright again
	protected static const float UPRIGHT = 40;

	//! Metres by which the place of the seat seems to change from picture to picture, because the numbers of the world are
	//! not finer, and the part of such a change that counts
	protected static const float COARSE = 0.005;
	protected static const float STEADY = 0.02;

	//! Seconds in which the head goes back to the middle after free look
	protected static const float RETURN = 0.15;

	//! The one of the seat of the local player, null while there is none
	protected static RIS_ScreenView s_Own;

	protected ref RIS_HeldKey m_Key = new RIS_HeldKey(ACTION, CONTEXT);

	//! True while the player wants to see the screens, and whether they did when they pressed the key
	protected bool m_bWanted;
	protected bool m_bBefore;

	//! From 0 for the usual view to 1 for the screens
	protected float m_fPart;

	//! Corners of the screens in the coordinates of the helicopter
	protected ref array<vector> m_aCorners = {};

	//! Degrees from the lower to the upper edge of the picture, 0 while that is not known. And the angle by which the
	//! screens would lean to the side there, because they are seen from beside.
	protected float m_fView;
	protected float m_fLean;

	//! Where the coordinates of the camera are in the helicopter
	protected vector m_vSeat;

	//! Degrees to the right and up by which the player has turned their head, and what the game said of it last
	protected vector m_vTurned;
	protected vector m_vLook;

	//! True while the screens are shown to a player who was looking through a sight and will go back to it. And whether that
	//! was the camera of the gunner, or the place behind the pane that WCS offers the pilot.
	protected bool m_bOverSight;
	protected bool m_bFromCamera;
	protected bool m_bFromVehicleAim;

	//! True when the camera of the gunner has to be opened again
	protected bool m_bOpensCamera;

	//------------------------------------------------------------------------------------------------
	void ~RIS_ScreenView()
	{
		HoldSight(false);
		if (s_Own == this)
			s_Own = null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the view of the seat this character sits in, null when that is not the player's or has no screens
	static RIS_ScreenView Get(IEntity character)
	{
		if (!s_Own || !character || character != SCR_PlayerController.GetLocalControlledEntity())
			return null;

		return s_Own;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the player can see the cockpit
	//! \param[in] screens those of the seat of the player
	void Update(notnull array<RIS_Screen> screens, notnull RIS_ScreenState state)
	{
		s_Own = this;

		// The player has gone to a sight by themselves. Leaving that must not lead to the screens, or its key would go to and
		// fro between the two for ever.
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		bool isVehicleAim = RIS_VehicleAim.IsOpen(state.m_Vehicle);
		if (m_bWanted && (isVehicleAim || player && player.RIS_IsAiming()))
			Leave();

		// Pressed shortly it stays until the next time, otherwise only as long as the key is down
		m_Key.Update(state.m_fPassed);
		if (m_Key.m_bPressed)
		{
			m_bBefore = m_bWanted;
			if (!m_bWanted)
			{
				m_bFromVehicleAim = isVehicleAim;
				m_bOverSight = isVehicleAim || player && player.RIS_IsAiming();
				HoldSight(m_bOverSight);
				if (isVehicleAim)
					RIS_VehicleAim.Switch(state.m_Vehicle);
			}

			m_bWanted = true;
		}
		else if (m_Key.m_bReleased && m_bWanted && (!m_Key.m_bTapped || m_bBefore))
		{
			// Back to where the player has come from
			bool opensVehicleAim = m_bFromVehicleAim;
			bool opensCamera = m_bFromCamera;
			Leave();
			m_bOpensCamera = opensCamera;
			if (opensVehicleAim)
				RIS_VehicleAim.Switch(state.m_Vehicle);
		}

		if (!IsWanted() && m_fPart == 0)
			return;

		m_aCorners.Clear();
		foreach (RIS_Screen screen : screens)
		{
			screen.AddCorners(m_aCorners);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! For a cockpit in which something is in the way
	//! \param[in] distance metres from the eyes to the screens
	//! \param[in] above degrees by which they are higher than straight in front
	void SetPlace(float distance, float above)
	{
		m_fDistance = distance;
		m_fAbove = above;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called instead of Update while a gunner looks through their camera, which hides the cockpit
	//! \param[in] passed seconds since the last frame
	//! \return true when they want to see the screens now, so that the camera has to be closed
	bool UpdateBehindCamera(float passed)
	{
		m_Key.Update(passed);
		if (!m_Key.m_bPressed)
			return false;

		m_bBefore = false;
		m_bWanted = true;
		m_bOverSight = true;
		m_bFromCamera = true;
		HoldSight(true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once when the gunner goes back from the screens to their camera, so that it has to be opened
	bool TakeOpensCamera()
	{
		bool opens = m_bOpensCamera;
		m_bOpensCamera = false;
		return opens;
	}

	//------------------------------------------------------------------------------------------------
	//! The screens are not wanted any more, and nothing waits behind them
	protected void Leave()
	{
		if (m_bOverSight)
			HoldSight(false);

		m_bWanted = false;
		m_bOverSight = false;
		m_bFromCamera = false;
		m_bFromVehicleAim = false;
		m_bOpensCamera = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] waits true when the view of the sight has to wait until this is called with false
	protected static void HoldSight(bool waits)
	{
		if (!GetGame())
			return;

		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (player)
			player.RIS_HoldSight(waits);
	}

	//------------------------------------------------------------------------------------------------
	//! For the time in which the player cannot see the cockpit
	//! \param[in] keepsKey true when the key still counts
	void Stop(bool keepsKey = false)
	{
		if (!keepsKey)
			m_Key.Reset();

		Leave();
		m_fPart = 0;
		m_fView = 0;
		if (s_Own == this)
			s_Own = null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player wants to see the screens
	bool IsWanted()
	{
		return m_bWanted;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] view degrees the camera would show from the lower to the upper edge
	//! \return degrees it has to show
	float GetView(float view)
	{
		if (m_fPart == 0 || m_fView == 0)
			return view;

		return Math.Lerp(view, m_fView, GetSmooth());
	}

	//------------------------------------------------------------------------------------------------
	//! Slower at the beginning and at the end of the way
	protected float GetSmooth()
	{
		return m_fPart * m_fPart * (3 - 2 * m_fPart);
	}

	//------------------------------------------------------------------------------------------------
	//! Turns the camera of the seat. Has to be called for every picture.
	//! \param[in] vehicle the helicopter
	//! \param[in] space where the coordinates of the camera are in the world
	//! \param[in] look degrees to the right and up by which the game has turned the head
	//! \param[in] isFree true while the player moves the head and not the helicopter
	//! \param[in] isAim true while this is the camera of a gunner and not their eyes
	//! \param[out] camera
	void Turn(notnull IEntity vehicle, vector space[4], vector look, bool isFree, bool isAim, float passed, inout vector camera[4])
	{
		float step = passed / TIME;
		if (IsWanted() && !isAim)
			m_fPart = Math.Min(m_fPart + step, 1);
		else
			m_fPart = Math.Max(m_fPart - step, 0);

		if (m_fPart == 0 || m_aCorners.IsEmpty())
		{
			m_vTurned = vector.Zero;
			m_vLook = look;
			return;
		}

		TurnHead(look, isFree, passed);
		vector body[4], seat[4];
		vehicle.GetWorldTransform(body);
		Math3D.MatrixInvMultiply4(body, space, seat);
		if (vector.Distance(seat[3], m_vSeat) < COARSE)
			seat[3] = vector.Lerp(m_vSeat, seat[3], STEADY);

		m_vSeat = seat[3];
		vector eye = FindEye();
		vector line = FindLine(eye);

		float side = Math.Atan2(line[0], line[2]) + m_vTurned[0] * Math.DEG2RAD;
		float up = Math.Clamp(Math.Asin(line[1]) + m_vTurned[1] * Math.DEG2RAD, -1.5, 1.5);
		line = Vector(Math.Sin(side) * Math.Cos(up), Math.Sin(up), Math.Cos(side) * Math.Cos(up));
		vector goal[4];
		float lean = m_fLean * Math.Max(1 - m_vTurned.Length() / UPRIGHT, 0);
		GetAxes(line, lean, goal);

		vector from[3], to[3], between[3];
		for (int i = 0; i < 3; i++)
		{
			from[i] = camera[i];
			to[i] = goal[i].InvMultiply3(seat);
		}

		float first[4], last[4], now[4];
		Math3D.MatrixToQuat(from, first);
		Math3D.MatrixToQuat(to, last);
		Math3D.QuatLerp(now, first, last, GetSmooth());
		Math3D.QuatToMatrix(now, between);
		for (int i = 0; i < 3; i++)
		{
			camera[i] = between[i];
		}

		camera[3] = vector.Lerp(camera[3], eye.InvMultiply4(seat), GetSmooth());
	}

	//------------------------------------------------------------------------------------------------
	//! \return the place straight in front of the middle of the screens, in the coordinates of the helicopter
	protected vector FindEye()
	{
		vector low = m_aCorners[0];
		vector high = low;
		vector towards;
		foreach (int number, vector corner : m_aCorners)
		{
			for (int i = 0; i < 3; i++)
			{
				low[i] = Math.Min(low[i], corner[i]);
				high[i] = Math.Max(high[i], corner[i]);
			}

			// Every screen has its corners above on the left and right, then below on the left and right
			if (number % 4 == 3)
				towards += SCR_Math3D.Cross(corner - m_aCorners[number - 1], m_aCorners[number - 2] - corner).Normalized();
		}

		// To the crew, whichever way that has turned out
		towards.Normalize();
		if (towards[2] > 0)
			towards = -towards;

		if (m_fAbove != 0)
		{
			vector up = (vector.Up - towards * towards[1]).Normalized();
			towards = towards * Math.Cos(m_fAbove * Math.DEG2RAD) + up * Math.Sin(m_fAbove * Math.DEG2RAD);
		}

		return (low + high) * 0.5 + towards * m_fDistance;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the head is when the view begins does not matter, only how it moves from there
	protected void TurnHead(vector look, bool isFree, float passed)
	{
		if (isFree)
			m_vTurned = m_vTurned + look - m_vLook;
		else
			m_vTurned = vector.Lerp(m_vTurned, vector.Zero, Math.Clamp(passed / RETURN, 0, 1));

		m_vTurned[0] = Math.Clamp(m_vTurned[0], -MOST_ASIDE, MOST_ASIDE);
		m_vTurned[1] = Math.Clamp(m_vTurned[1], -MOST_UP, MOST_UP);
		m_vLook = look;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] line unit vector to the middle of the picture
	//! \param[in] lean angle by which the head leans to the left
	//! \param[out] axes to the right, up and ahead
	protected static void GetAxes(vector line, float lean, out vector axes[4])
	{
		Math3D.DirectionAndUpMatrix(line, vector.Up, axes);
		vector right = axes[0] * Math.Cos(lean) + axes[1] * Math.Sin(lean);
		axes[1] = axes[1] * Math.Cos(lean) - axes[0] * Math.Sin(lean);
		axes[0] = right;
	}

	//------------------------------------------------------------------------------------------------
	//! Finds the view in which all corners of the screens are in the picture, too
	//! \param[in] eye in the coordinates of the helicopter
	//! \return unit vector to its middle
	protected vector FindLine(vector eye)
	{
		float width, height;
		GetGame().GetWorkspace().GetScreenSize(width, height);
		vector line = vector.Forward;
		foreach (vector corner : m_aCorners)
		{
			line += (corner - eye).Normalized();
		}

		line.Normalize();
		float half;
		float lean;
		for (int i = 0; i < 4; i++)
		{
			vector axes[4];
			GetAxes(line, lean, axes);
			float left = float.MAX;
			float low = float.MAX;
			float right = -float.MAX;
			float high = -float.MAX;
			vector before;
			vector edges;
			foreach (int number, vector corner : m_aCorners)
			{
				vector way = corner - eye;
				float ahead = Math.Max(vector.Dot(way, axes[2]), 0.01);
				float x = vector.Dot(way, axes[0]) / ahead;
				float y = vector.Dot(way, axes[1]) / ahead;
				left = Math.Min(left, x);
				right = Math.Max(right, x);
				low = Math.Min(low, y);
				high = Math.Max(high, y);

				// The upper and the lower edge of every screen, from the left to the right
				if (number % 2 == 1)
					edges += Vector(x, y, 0) - before;

				before = Vector(x, y, 0);
			}

			half = Math.Max((high - low) * 0.5, (right - left) * 0.5 * height / Math.Max(width, 1));
			line = axes[2] + axes[0] * ((left + right) * 0.5) + axes[1] * ((low + high) * 0.5);
			line.Normalize();
			lean += Math.Atan2(edges[1], edges[0]);
		}

		m_fLean = lean;
		m_fView = Math.Atan2(half * MARGIN, 1) * 2 * Math.RAD2DEG;
		return line;
	}
}
