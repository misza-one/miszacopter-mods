class RIS_ScreenButtonsClass : RIS_SwitchClass
{
}

//! The buttons in the frame of a screen. The player looks at one and uses it like any other switch in the cockpit.
//! For the game all of them are one switch as large as the screen: what it offers lies up to 14 mm beside the look,
//! which is half the way to the next button. Which one is meant is therefore decided here.
class RIS_ScreenButtons : RIS_Switch
{
	//! Buttons on each side, and numbers of the first ones: the upper and the lower row from the left, the left
	//! and the right one from above
	static const int COUNT = 7;
	static const int UPPER = 0;
	static const int LOWER = 7;
	static const int LEFT = 14;
	static const int RIGHT = 21;

	//! Number that stands for the picture between them
	static const int PICTURE = 28;

	//! Light around the button
	static const ResourceName MARK_MATERIAL = "{6469A303B934B00C}Assets/RIS_ButtonMark.emat";

	//! Metres from which a hand can reach them
	protected static const float REACH = 2;

	//! How far from a switch of the helicopter itself the player may look at most, and how far from the screen it can be to
	//! count as one in its frame, all in metres
	protected static const float OTHER_REACH = 0.02;
	protected static const float OTHER_DEPTH = 0.05;

	//! Knows what the buttons do now
	protected RIS_Screen m_Screen;

	//! And this one where they are
	protected ref RIS_ScreenFrame m_Frame;

	//! Where on the screen the player looks, in metres from its middle
	protected vector m_vLooked;

	//! Where the screen is in the helicopter, and in the part of the cockpit
	protected vector m_vPlace[4];
	protected vector m_vInPart[4];

	protected ref RIS_ButtonMark m_Mark;
	protected RIS_ButtonMarks m_Marks;
	protected int m_iMarked = -1;

	//! Number of the button the player looks at, -1 for none. And whether they look at the screen or its frame at all.
	protected int m_iButton = -1;
	protected bool m_bLookedAt;

	//! Switches of the helicopter itself in the frame, in metres from the middle of the screen, and whether the player looks
	//! at one of them
	protected ref array<vector> m_aOthers = {};
	protected bool m_bAtOther;

	//------------------------------------------------------------------------------------------------
	void ~RIS_ScreenButtons()
	{
		if (m_Marks)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Marks);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] part screen of the cockpit
	//! \param[in] middle,up middle of the screen and the unit vector to its upper edge, in the coordinates of the part
	//! \param[in] frame where the buttons are
	//! \param[in] right unit vector to its right edge, for a screen that is turned to the side
	static RIS_ScreenButtons Create(notnull IEntity part, vector middle, vector up, notnull RIS_Screen screen, notnull RIS_ScreenFrame frame, vector right = vector.Right)
	{
		Resource prefab = Resource.Load(frame.GetButtons());
		if (!prefab || !prefab.IsValid())
			return null;

		RIS_ScreenButtons buttons = RIS_ScreenButtons.Cast(GetGame().SpawnEntityPrefabLocal(prefab, part.GetWorld()));
		if (!buttons)
			return null;

		// The helicopter moves in the meantime, so the place counts from the part
		vector place[4];
		place[0] = right;
		place[1] = up;
		place[2] = -SCR_Math3D.Cross(up, right);
		place[3] = middle;
		part.AddChild(buttons, -1);
		buttons.SetLocalTransform(place);
		Math3D.MatrixCopy(place, buttons.m_vInPart);
		buttons.m_Mark = new RIS_ButtonMark(buttons, frame.GetMarkSize(), MARK_MATERIAL);
		buttons.m_Marks = RIS_ButtonMarks.Create(part, place, buttons, frame.GetMarks());
		IEntity vehicle = part.GetRootParent();
		vector within[4];
		RIS_PartPlace.Get(vehicle, part, within);
		for (int i = 0; i < 3; i++)
		{
			buttons.m_vPlace[i] = place[i].Multiply3(within);
		}

		buttons.m_vPlace[3] = place[3].Multiply4(within);
		buttons.m_Screen = screen;
		buttons.m_Frame = frame;
		if (frame.HasOthers())
			buttons.FindOthers(vehicle);

		return buttons;
	}

	//------------------------------------------------------------------------------------------------
	//! WCS has put the switch for its automatic flares into the frame of a screen, and it works from far beside its place
	protected void FindOthers(notnull IEntity vehicle)
	{
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(vehicle.FindComponent(ActionsManagerComponent));
		array<UserActionContext> contexts = {};
		if (manager)
			manager.GetContextList(contexts);

		foreach (UserActionContext context : contexts)
		{
			vector world[4];
			if (!context || !context.GetTransformationWorld(world))
				continue;

			vector place = vehicle.CoordToLocal(world[3]).InvMultiply4(m_vPlace);
			if (m_Frame.IsNear(place) && Math.AbsFloat(place[2]) < OTHER_DEPTH)
				m_aOthers.Insert(place);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y place on the screen in metres from its middle, to the right and up
	//! \param[in] button number of the button of the screen there, -1 for none
	//! \return true when a switch of the helicopter itself is nearer
	protected bool IsAtOther(float x, float y, int button)
	{
		float least = OTHER_REACH;
		if (button >= 0 && button != PICTURE)
			least = Math.Min(vector.Distance(m_Frame.GetMiddle(button), Vector(x, y, 0)), OTHER_REACH);

		foreach (vector place : m_aOthers)
		{
			if (vector.Distance(Vector(place[0], place[1], 0), Vector(x, y, 0)) < least)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Only at the beginning of a frame the camera still fits the helicopter. Later the one has moved, and the other not
	//! yet. The parts of the helicopter follow it later, too, so the way goes over the helicopter itself.
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		IEntity vehicle = GetRootParent();
		if (vehicle == this || IsHeld())
			return;

		vector camera[4];
		GetWorld().GetCurrentCamera(camera);
		vector from = vehicle.CoordToLocal(camera[3]).InvMultiply4(m_vPlace);
		vector along = vehicle.VectorToLocal(camera[2]).InvMultiply3(m_vPlace);
		int before = m_iButton;
		m_iButton = -1;
		m_bLookedAt = false;
		m_bAtOther = false;
		if (along[2] != 0)
		{
			float far = -from[2] / along[2];
			m_vLooked = from + along * far;
			if (far >= 0 && far <= REACH)
			{
				m_iButton = m_Frame.FindButton(m_vLooked[0], m_vLooked[1], before);
				m_bLookedAt = m_Frame.IsNear(m_vLooked);
				m_bAtOther = m_bLookedAt && IsAtOther(m_vLooked[0], m_vLooked[1], m_iButton);
				if (m_bAtOther)
					m_iButton = -1;
			}
		}

		ShowMark();
	}

	//------------------------------------------------------------------------------------------------
	//! Light around the button the player looks at. The switch itself moves there, too, because the game shows its key
	//! where the switch is.
	protected void ShowMark()
	{
		int marked = -1;
		if (!GetHint().IsEmpty())
			marked = m_iButton;

		if (marked == m_iMarked)
			return;

		m_iMarked = marked;
		vector place[4];
		Math3D.MatrixCopy(m_vInPart, place);
		if (marked >= 0)
			place[3] = (m_Frame.GetMiddle(marked) + Vector(0, 0, -m_Frame.GetMarkLift())).Multiply4(m_vInPart);

		SetLocalTransform(place);
		m_Mark.SetLit(marked >= 0 && marked != PICTURE);
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the button the player looks at, -1 for none that does something
	int GetMarked()
	{
		return m_iMarked;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] corners those of the screen with its frame, in the coordinates of the helicopter
	void AddCorners(notnull array<vector> corners)
	{
		foreach (vector corner : m_Frame.GetCorners())
		{
			corners.Insert(corner.Multiply4(m_vPlace));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks at the screen or at its frame
	override bool IsLookedAt()
	{
		return m_bLookedAt;
	}

	//------------------------------------------------------------------------------------------------
	override bool IsAlone()
	{
		if (!m_Screen || !m_Screen.IsVisible())
			return false;

		// Between two screens the player still looks at them
		return m_bLookedAt && !m_bAtOther || !m_Frame.HasOthers() && m_Screen.IsChosen();
	}

	//------------------------------------------------------------------------------------------------
	override protected void AddMarks(notnull array<IEntity> entities)
	{
		if (m_Marks && m_Screen && m_Screen.IsVisible())
			entities.Insert(m_Marks);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the button does something now and is not the one the player looks at
	bool IsUsable(int button)
	{
		return button != m_iMarked && m_Screen && !m_Screen.GetHint(button).IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the player reads at the button they look at, empty when there is none that does something
	override string GetHint()
	{
		if (m_iButton < 0 || !m_Screen || !m_Screen.IsVisible())
			return string.Empty;

		return m_Screen.GetHint(m_iButton);
	}

	//------------------------------------------------------------------------------------------------
	override void Press()
	{
		if (m_iButton >= 0 && m_iButton != PICTURE && m_Screen)
			m_Screen.Press(m_iButton);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsDial()
	{
		return m_iButton >= 0 && m_Screen && m_Screen.IsDial(m_iButton);
	}

	//------------------------------------------------------------------------------------------------
	override float GetTurned()
	{
		if (!m_Screen)
			return 0;

		return m_Screen.GetTurned(m_iButton);
	}

	//------------------------------------------------------------------------------------------------
	override void Turn(int step)
	{
		if (m_Screen)
			m_Screen.Turn(m_iButton, step);
	}
}
