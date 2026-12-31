//! A display of the AH-64D. The outer ones of the gunner are turned towards the seat, which the bounds of their models do not tell, so
//! their corners were measured in the models. The one between the hands of the gunner (TEDAC) is smaller than the others.
class RIS_Ah64Screen : RIS_Screen
{
	static const string GUNNER_LEFT_PART = "AH64D_Display_Torque.";
	static const string SIGHT_PART = "AH64D_Display_Gunner_Camera.";
	static const string GUNNER_RIGHT_PART = "AH64D_Display_Radar.";

	//! Metres between the middle of the corners and that of the model, more means that it is another model
	protected static const float SAME = 0.01;

	//! Unit vector to the right edge, in the coordinates of the part
	protected vector m_vRight = vector.Right;

	//! True for the one between the hands of the gunner, which has buttons of its own
	protected bool m_bIsSight;

	//! False for those of the other seat, which nobody sees from here
	protected bool m_bOwn;

	//------------------------------------------------------------------------------------------------
	void RIS_Ah64Screen(notnull IEntity part, notnull RIS_Screens owner)
	{
		if (!part.GetVObject())
			return;

		string model = part.GetVObject().GetResourceName();
		m_bIsSight = model.Contains(SIGHT_PART);
		if (model.Contains(GUNNER_LEFT_PART))
			SetCorners("-0.4013 2.2381 3.5468", "-0.2432 2.2304 3.5747", "-0.4028 2.0818 3.5121");
		else if (model.Contains(GUNNER_RIGHT_PART))
			SetCorners("0.2387 2.2292 3.5916", "0.3971 2.2308 3.5642", "0.2343 2.0730 3.5567");
	}

	//------------------------------------------------------------------------------------------------
	protected void SetCorners(vector upperLeft, vector upperRight, vector lowerLeft)
	{
		vector middle = (upperRight + lowerLeft) * 0.5;
		if (vector.Distance(middle, m_vMiddle) > SAME)
			return;

		m_vMiddle = middle;
		m_vRight = upperRight - upperLeft;
		m_fWidth = m_vRight.NormalizeSize();
		m_vUp = upperLeft - lowerLeft;
		m_fHeight = m_vUp.NormalizeSize();
		m_fEdge = Math.Max((1 - m_fHeight / m_fWidth) * 0.5, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres from edge to edge of a square that covers all of it
	protected float GetSize()
	{
		return Math.Max(m_fWidth, m_fHeight);
	}

	//------------------------------------------------------------------------------------------------
	override protected vector GetPlace()
	{
		return m_vMiddle + SCR_Math3D.Cross(m_vUp, m_vRight) * LIFT;
	}

	//------------------------------------------------------------------------------------------------
	override RIS_Pane CreatePane(ResourceName material)
	{
		return new RIS_Pane(m_Part, GetPlace(), m_vUp, GetSize(), material, m_vRight);
	}

	//------------------------------------------------------------------------------------------------
	override void AddPane(notnull RIS_Pane pane)
	{
		pane.Repeat(m_Part, GetPlace(), m_vUp, m_vRight, GetSize());
	}

	//------------------------------------------------------------------------------------------------
	void SetOwn(bool isOwn)
	{
		m_bOwn = isOwn;
		if (!isOwn)
			Hide();
	}

	//------------------------------------------------------------------------------------------------
	override void Show()
	{
		if (!m_bOwn)
			return;

		m_bVisible = true;
		if (m_Buttons)
			return;

		RIS_ScreenFrame frame = m_Owner.CreateFrame();
		if (m_bIsSight)
			frame = new RIS_TedacFrame();

		m_Buttons = RIS_ScreenButtons.Create(m_Part, m_vMiddle, m_vUp, this, frame, m_vRight);
	}
}
