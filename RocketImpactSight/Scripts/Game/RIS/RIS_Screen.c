//! One of the large screens in the cockpit, with the buttons in its frame. It shows one page at a time and does not care
//! what the others show.
class RIS_Screen : Managed
{
	//! Metres the picture lies in front of the screen
	protected static const float LIFT = 0.003;

	//! Metres from which the crew sees it. The camera outside is farther away, and there the hull is in between.
	protected static const float FARTHEST_EYE = 3;

	//! Part of the cockpit
	protected IEntity m_Part;
	protected RIS_Screens m_Owner;
	protected RIS_ScreenButtons m_Buttons;
	protected RIS_ScreenPage m_Page;

	//! In the coordinates of the part, and in metres
	protected vector m_vMiddle;
	protected vector m_vUp;
	protected float m_fWidth;
	protected float m_fHeight;

	//! Part of the square pane that stays free above and below
	protected float m_fEdge;
	protected bool m_bVisible;

	//------------------------------------------------------------------------------------------------
	void RIS_Screen(notnull IEntity part, notnull RIS_Screens owner)
	{
		m_Part = part;
		m_Owner = owner;

		// The screens lean away from the crew
		vector low, high;
		part.GetBounds(low, high);
		m_vMiddle = (low + high) * 0.5;
		m_vUp = Vector(0, high[1] - low[1], high[2] - low[2]);
		m_fHeight = m_vUp.NormalizeSize();
		m_fWidth = high[0] - low[0];
		if (m_fWidth > 0)
			m_fEdge = Math.Max((1 - m_fHeight / m_fWidth) * 0.5, 0);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_Screen()
	{
		if (m_Buttons)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Buttons);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] models parts of the names of their models. Other mods put prefabs of their own into the cockpit, but with
	//! the same models.
	//! \return parts of the cockpit with these models, in the same order, without those there are not
	static array<IEntity> FindParts(notnull IEntity vehicle, notnull array<string> models)
	{
		array<IEntity> parts = {};
		foreach (string model : models)
		{
			IEntity part = vehicle.GetChildren();
			while (part && !(part.GetVObject() && part.GetVObject().GetResourceName().Contains(model)))
			{
				part = part.GetSibling();
			}

			if (part)
				parts.Insert(part);
		}

		return parts;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the helicopter has lost it
	bool IsFitted()
	{
		return m_Part && m_fWidth > 0 && m_fHeight > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return part of a square pane that stays free above and below the screen
	float GetEdge()
	{
		return m_fEdge;
	}

	//------------------------------------------------------------------------------------------------
	//! \return a pane for pictures as large as the screen
	RIS_Pane CreatePane(ResourceName material)
	{
		return new RIS_Pane(m_Part, GetPlace(), m_vUp, m_fWidth, material);
	}

	//------------------------------------------------------------------------------------------------
	//! Shows the pictures of a pane here, too
	void AddPane(notnull RIS_Pane pane)
	{
		pane.Repeat(m_Part, GetPlace(), m_vUp);
	}

	//------------------------------------------------------------------------------------------------
	protected vector GetPlace()
	{
		return m_vMiddle + SCR_Math3D.Cross(m_vUp, vector.Right) * LIFT;
	}

	//------------------------------------------------------------------------------------------------
	bool IsVisible()
	{
		return m_bVisible;
	}

	//------------------------------------------------------------------------------------------------
	//! For the time in which the player can see the cockpit
	void Show()
	{
		m_bVisible = true;
		if (!m_Buttons)
			m_Buttons = RIS_ScreenButtons.Create(m_Part, m_vMiddle, m_vUp, this, m_Owner.CreateFrame());
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		m_bVisible = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] eye where the player looks from
	//! \return true while the words above its picture, that for the defence page among them, are in the view of the player
	bool IsInView(vector eye)
	{
		if (!m_bVisible || !IsFitted())
			return false;

		vector mat[4];
		m_Part.GetWorldTransform(mat);
		vector words = (m_vMiddle + m_vUp * (m_fHeight * 0.45)).Multiply4(mat);
		if (vector.Distance(eye, words) > FARTHEST_EYE)
			return false;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		vector place = workspace.ProjWorldToScreenNative(words, m_Part.GetWorld());
		return place[2] > 0 && place[0] > 0 && place[1] > 0 && place[0] < workspace.GetWidth() && place[1] < workspace.GetHeight();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player has chosen to look at all of them
	bool IsChosen()
	{
		return m_Owner.GetView().IsWanted();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks at it or at its frame
	bool IsLookedAt()
	{
		return m_bVisible && m_Buttons && m_Buttons.IsLookedAt();
	}

	//------------------------------------------------------------------------------------------------
	RIS_ScreenPage GetPage()
	{
		return m_Page;
	}

	//------------------------------------------------------------------------------------------------
	void SetPage(notnull RIS_ScreenPage page)
	{
		m_Page = page;
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the button the player looks at, -1 for none
	int GetMarked()
	{
		if (!m_Buttons)
			return -1;

		return m_Buttons.GetMarked();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] corners those of the screen, in the coordinates of the helicopter
	void AddCorners(notnull array<vector> corners)
	{
		if (m_Buttons)
			m_Buttons.AddCorners(corners);
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the page this button calls now, -1 for none
	protected int GetCalledPage(int button)
	{
		int called = m_Page.GetCalledPage(button);
		if (called >= 0)
			return called;

		return m_Owner.GetCalledPage(button);
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the player reads at a button in the frame, empty when it does nothing
	string GetHint(int button)
	{
		if (!m_bVisible)
			return string.Empty;

		if (button == RIS_ScreenPage.BRIGHTNESS)
			return "Screens: Brightness " + RIS_Brightness.GetScreenKnob().ToString();

		int called = GetCalledPage(button);
		if (called < 0)
			return m_Page.GetHint(button);

		if (called == m_Page.GetNumber())
			return string.Empty;

		return m_Owner.GetPageHint(called);
	}

	//------------------------------------------------------------------------------------------------
	void Press(int button)
	{
		if (button == RIS_ScreenPage.BRIGHTNESS || GetHint(button).IsEmpty())
			return;

		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
		int called = GetCalledPage(button);
		if (called < 0)
			m_Page.Press(button);
		else
			m_Owner.Show(this, called);

		m_Page.ShowPressed(button);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the wheel changes something there
	bool IsDial(int button)
	{
		if (button == RIS_ScreenPage.BRIGHTNESS)
			return m_bVisible;

		return m_bVisible && GetCalledPage(button) < 0 && m_Page.IsDial(button);
	}

	//------------------------------------------------------------------------------------------------
	//! \return how far that dial is turned, from 0 to 1
	float GetTurned(int button)
	{
		if (button == RIS_ScreenPage.BRIGHTNESS)
			return RIS_Brightness.GetScreenTurned();

		return m_Page.GetTurned();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] step 1 when the wheel is turned away from the player, otherwise -1
	void Turn(int button, int step)
	{
		if (button == RIS_ScreenPage.BRIGHTNESS)
			RIS_Brightness.TurnScreens(step);
		else if (!m_Page.Turn(step))
			return;

		SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.TOGGLE_ON);
	}
}
