//! The picture of one page of the screens in the cockpit. It lies on all of them, and only those that show the page let it
//! be seen. So more of them can show the same page, and the view of the camera stays in one picture for good: the game may
//! crash when it is taken out.
class RIS_PagePicture : Managed
{
	protected static const ResourceName MATERIAL = "{6469A303B934B006}Assets/RIS_Screen.emat";
	protected static const string MATERIAL_LIGHT = "EmissiveLV";

	//! How much it shines, in steps of the camera
	protected static const float DAY_LIGHT = -1;
	protected static const float NIGHT_LIGHT = 0.8;

	//! Seconds between two drawings of the lines, and pictures per second
	protected static const float INTERVAL = 0.05;
	protected static const int MAX_RATE = 30;

	//! Width of the picture as a part of the height of the player's screen, enough for the view of the screens, too. And
	//! the pixels its widgets believe it to have: the game leaves out what is small in a picture and does not count how much
	//! its camera magnifies. With so many it draws a car in 2 km. The picture never changes its size: the game crashes when
	//! one with a camera in it does, even while that is hidden.
	protected static const float PICTURE = 0.5;
	protected static const float BELIEVED = 4096;

	//! Frames until the new picture has its size, before a camera may work in it
	protected static const int WARM_UP = 3;

	protected RIS_ScreenPage m_Page;
	protected ref RIS_Pane m_Pane;
	protected CanvasWidget m_wCanvas;

	//! One bit for each screen that shows it
	protected int m_iShown;

	//! True while the page has put its widgets into the picture
	protected bool m_bAttached;
	protected int m_iFrames;
	protected float m_fNextDrawing;

	//------------------------------------------------------------------------------------------------
	void RIS_PagePicture(notnull RIS_ScreenPage page)
	{
		m_Page = page;
	}

	//------------------------------------------------------------------------------------------------
	//! By day the player's eye is used to so much light that the same colours need less of it
	//! \param[in] day 1 by day, 0 at night
	//! \param[in] boost how much brighter than their full colours the screens should be, at least 1
	static void SetLight(float day, float boost)
	{
		float light = Math.Lerp(NIGHT_LIGHT, DAY_LIGHT, day) + Math.Log2(boost);
		Material material = Material.GetOrLoadMaterial(MATERIAL, 0);
		if (material)
			material.SetParam(MATERIAL_LIGHT, light);

		Material mark = Material.GetOrLoadMaterial(RIS_ScreenButtons.MARK_MATERIAL, 0);
		if (mark)
			mark.SetParam(MATERIAL_LIGHT, light);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] screens all there are, always in the same order
	void Update(notnull RIS_ScreenState state, notnull array<ref RIS_Screen> screens)
	{
		int shown;
		m_Page.m_iLooked = -1;
		foreach (int i, RIS_Screen screen : screens)
		{
			if (screen.GetPage() != m_Page || !screen.IsVisible())
				continue;

			shown |= 1 << i;
			if (screen.GetMarked() >= 0)
				m_Page.m_iLooked = screen.GetMarked();
		}

		if (shown == 0)
		{
			Hide();
			return;
		}

		if (!CreatePicture(screens))
			return;

		if (shown != m_iShown)
		{
			m_iShown = shown;
			m_Pane.SetShown(shown);
			m_fNextDrawing = 0;
		}

		// Its widgets know their size only some frames after the first one in which it is visible
		float width, height;
		m_wCanvas.GetScreenSize(width, height);
		if (m_iFrames <= WARM_UP)
		{
			if (width >= 1 && height >= 1)
				m_iFrames++;

			return;
		}

		if (!m_bAttached)
		{
			m_bAttached = true;
			m_Page.Attach(m_Pane.GetPicture(), screens[0].GetEdge());
		}

		m_Page.Update(state);
		m_Page.UpdatePressed(state.m_fPassed);
		if (state.m_fTime < m_fNextDrawing && m_fNextDrawing < state.m_fTime + INTERVAL * 2)
			return;

		m_fNextDrawing = state.m_fTime + INTERVAL;
		m_wCanvas.SetSizeInUnits(Vector(width, height, 0));
		m_wCanvas.SetDrawCommands(m_Page.Paint(state, width, height));
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		if (m_iShown == 0)
			return;

		m_iShown = 0;
		m_Pane.SetShown(0);
		if (m_bAttached)
			m_Page.Detach();

		m_bAttached = false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CreatePicture(notnull array<ref RIS_Screen> screens)
	{
		if (m_wCanvas)
			return true;

		if (m_Pane)
			return false;

		foreach (RIS_Screen screen : screens)
		{
			if (!m_Pane)
				m_Pane = screen.CreatePane(MATERIAL);
			else
				screen.AddPane(m_Pane);
		}

		RTTextureWidget picture = m_Pane.GetPicture();
		if (!picture)
			return false;

		// The pane is a square, the screen lies across its middle
		m_Pane.SetShown(0);
		picture.SetResolutionScale(GetGame().GetWorkspace().GetHeight() * PICTURE / BELIEVED);
		m_Pane.SetPictureSize(BELIEVED);
		picture.SetMaxFPS(MAX_RATE);
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wCanvas = CanvasWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.White, 1, picture));
		if (!m_wCanvas)
			return false;

		float edge = screens[0].GetEdge();
		FrameSlot.SetAnchorMin(m_wCanvas, 0, edge);
		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1 - edge);
		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);
		return true;
	}
}
