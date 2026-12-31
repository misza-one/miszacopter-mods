//! The map of the game as an image on a page, which moves with the helicopter and can be turned, so that the nose is above. The
//! game itself draws the map only with north above, and in every frame. So it draws into a picture that is a little larger than
//! the page, and only for some frames five times a second. When that is finished, it is copied: there are two copies, one is seen,
//! and they change places in the same moment in which the image moves. Otherwise the map would jump a little every time. The game
//! cannot draw into both of them itself, because a second map of it has another grid.
class RIS_TurnedMap : Managed
{
	//! Pixels the picture of a page believes to have (RIS_PagePicture)
	protected static const float BELIEVED = 4096;

	//! How much larger than the page, so that the corners are filled in every direction with the helicopter below the middle
	protected static const float LARGER = 1.9;

	//! Seconds from one picture to the next, frames in which the game draws it, and those in which it is copied after that
	protected static const float INTERVAL = 0.2;
	protected static const int LIT = 3;
	protected static const int COPIED = 2;

	//! A map that is turned is so much larger than the page that one picture is good for longer. That matters, because with every one
	//! the game writes a line into its log for each shape of its map that it cannot fill, 21 on Everon. Seconds for a metre of ground
	//! on the page, the least and the most of them, and seconds after the beginning until then.
	protected static const float LONGER = 0.0005;
	protected static const float LEAST_LONGER = 1;
	protected static const float MOST_LONGER = 4;
	protected static const float SETTLED = 4;

	//! At the beginning, and after the player has looked at their own map, the first pictures have nothing in them or another part
	//! of the world. For so many seconds one follows the other without a pause.
	protected static const float FRESH_TIME = 1;

	//! Around the world of the game there is only the sea. Its colour looks like that of the map there, measured by day and at night.
	protected static const vector SEA = "63 152 169";

	//! What the image may cover
	protected Widget m_wFrame;
	protected ImageWidget m_wTurned;
	protected ImageWidget m_wSea;

	//! What the game draws into, both copies of it, and number of the one that is seen, below zero before the first one
	protected ref RIS_MapPicture m_Picture;
	protected ref array<ref RIS_MapCopy> m_aCopies = {};
	protected int m_iFront = -1;

	protected float m_fLarger;
	protected bool m_bLikePage;

	//! What the last picture was made for, and when the next one is due
	protected float m_fGround;
	protected bool m_bNames;
	protected float m_fNext;
	protected float m_fFreshUntil = -1;

	//! Frames for which the next picture is still drawn and copied, and number of the copy that is finished and not seen yet, both
	//! below zero while there is none
	protected int m_iLit = -1;
	protected int m_iFinished = -1;

	//------------------------------------------------------------------------------------------------
	//! \param[in] page picture of the page
	//! \param[in] larger how much larger than the page the map is. To turn it needs more than to move it.
	//! \param[in] isLikePage true for names and lines as large as if the map lay in the page itself, otherwise they are smaller by
	//! as much as the map is larger
	//! \param[in] sideEdge,edge parts of the page that stay free on the sides, and above and below
	void RIS_TurnedMap(notnull RTTextureWidget page, float larger = LARGER, bool isLikePage = false, float sideEdge = 0, float edge = 0)
	{
		m_fLarger = larger;
		m_bLikePage = isLikePage;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wFrame = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, flags | WidgetFlags.CLIPCHILDREN, Color.White, -1, page);
		if (!m_wFrame)
			return;

		FrameSlot.SetAnchorMin(m_wFrame, sideEdge, edge);
		FrameSlot.SetAnchorMax(m_wFrame, 1 - sideEdge, 1 - edge);
		FrameSlot.SetOffsets(m_wFrame, 0, 0, 0, 0);

		// Without STRETCH an image is drawn as large as its texture, whatever size the widget has
		m_wSea = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, flags | WidgetFlags.STRETCH, Color.Black, 0, m_wFrame));
		m_wTurned = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, flags | WidgetFlags.STRETCH, Color.White, 1, m_wFrame));
		if (!m_wSea || !m_wTurned)
			return;

		FrameSlot.SetAnchorMin(m_wSea, 0, 0);
		FrameSlot.SetAnchorMax(m_wSea, 1, 1);
		FrameSlot.SetOffsets(m_wSea, 0, 0, 0, 0);
		FrameSlot.SetAnchorMin(m_wTurned, 0.5, 0.5);
		FrameSlot.SetAnchorMax(m_wTurned, 0.5, 0.5);
		FrameSlot.SetAlignment(m_wTurned, 0, 0);

		float units = BELIEVED;
		float resolution = page.GetResolutionScale() * larger;
		if (isLikePage)
		{
			units = BELIEVED * larger;
			resolution = page.GetResolutionScale();
		}

		// The lines of the grid are thinner than a pixel. On a map that is turned they become dots, or dark strokes at a right angle.
		m_Picture = new RIS_MapPicture(units, resolution, isLikePage);
		for (int i = 0; i < 2; i++)
		{
			m_aCopies.Insert(new RIS_MapCopy(units, resolution));
		}
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_TurnedMap()
	{
		m_aCopies = null;
		m_Picture = null;
		if (m_wFrame)
			m_wFrame.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the page can be seen: to give the image its picture once is not enough, because at
	//! first that has no size yet, and the image would stay white
	void Rebind()
	{
		if (m_iLit >= 0 && m_Picture)
		{
			m_iLit--;
			if (m_iLit >= COPIED)
			{
				m_Picture.Continue();
			}
			else if (m_iLit >= 0)
			{
				m_Picture.End();
				m_aCopies[GetBack()].Take(m_Picture);
			}
			else
			{
				m_iFinished = GetBack();
				m_aCopies[m_iFinished].Keep();
			}
		}

		Bind();
	}

	//------------------------------------------------------------------------------------------------
	protected void Bind()
	{
		if (!m_wTurned || m_iFront < 0)
			return;

		m_wTurned.SetImageTexture(0, m_aCopies[m_iFront].m_wPicture);
		m_wTurned.SetImage(0);
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of the copy that is not seen
	protected int GetBack()
	{
		if (m_iFront == 0)
			return 1;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Begins with the next picture. The game draws it in the frames after this one, see Rebind.
	//! \param[in] ground metres of ground from the left to the right edge of the page
	protected void MakePicture(notnull SCR_MapEntity mapEntity, vector place, float ground, float now, bool hasNames)
	{
		if (m_fFreshUntil < 0)
			m_fFreshUntil = now + FRESH_TIME;

		// A map that is turned is never larger than the world, because the game would draw a dark field around that
		float part = m_fLarger;
		if (!m_bLikePage && mapEntity.GetMapSizeX() > 0)
			part = Math.Min(m_fLarger, mapEntity.GetMapSizeX() / ground);

		// A new one does not know its size in the first frames, and while the player looks at their own map there is none
		if (!m_Picture.Begin(place, ground * part, hasNames))
		{
			m_fFreshUntil = now + FRESH_TIME;
			return;
		}

		// This frame is the first of them
		m_iLit = LIT + COPIED - 1;
		m_fGround = ground;
		m_bNames = hasNames;
		m_fNext = now + INTERVAL;
		if (now < m_fFreshUntil)
			m_fNext = now;
		else if (!m_bLikePage && now > m_fFreshUntil + SETTLED)
			m_fNext = now + Math.Clamp(ground * LONGER, LEAST_LONGER, MOST_LONGER);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place of the helicopter, or whatever belongs into the middle
	//! \param[in] heading degrees from north to its nose
	//! \param[in] ground metres of ground from the left to the right edge of the page
	//! \param[in] down how far down the page that place is, from 0 to 1
	//! \param[in] light what is left of the colours, from 0 to 1
	//! \param[in] now world time in seconds
	//! \param[in] hasNames true for the names of places and small pictures, which only make sense with north above
	//! \return false while there is no picture yet
	bool Show(vector place, float heading, float ground, float down, float light, float now, bool hasNames = false)
	{
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (!m_wTurned || !m_wSea || !m_Picture || !mapEntity)
			return false;

		if (m_iFinished >= 0)
		{
			m_iFront = m_iFinished;
			m_iFinished = -1;
			Bind();
		}

		// While another one is drawn nothing begins, otherwise none would get finished as long as the player turns the wheel
		bool isDue = now >= m_fNext || m_fNext > now + MOST_LONGER * 2 || ground != m_fGround || hasNames != m_bNames;
		if (isDue && m_iLit < 0 && m_iFinished < 0)
			MakePicture(mapEntity, place, ground, now, hasNames);

		bool isReady = m_iFront >= 0;
		m_wTurned.SetVisible(isReady);
		m_wSea.SetVisible(isReady);
		if (!isReady)
			return false;

		// Turned around its own middle, which is put where it belongs then. A picture for another width is only larger or smaller
		// until the next one is there.
		RIS_MapCopy front = m_aCopies[m_iFront];
		float part = front.m_fGround / ground;
		float right = (front.m_vMiddle[0] - place[0]) / ground;
		float below = (place[2] - front.m_vMiddle[2]) / ground;
		float sinus = Math.Sin(heading * Math.DEG2RAD);
		float cosinus = Math.Cos(heading * Math.DEG2RAD);
		float x = right * cosinus + below * sinus;
		float y = down - 0.5 + below * cosinus - right * sinus;
		float size = GetGame().GetWorkspace().DPIUnscale(BELIEVED);
		m_wTurned.SetPivot(0.5, 0.5);
		m_wTurned.SetRotation(-heading);
		FrameSlot.SetSize(m_wTurned, size * part, size * part);
		FrameSlot.SetPos(m_wTurned, (x - 0.5 * part) * size, (y - 0.5 * part) * size);
		m_wTurned.SetColor(new Color(light, light, light, 1));

		// In whole numbers so dark a colour would lose its hue
		m_wSea.SetColor(new Color(SEA[0] * light / 255, SEA[1] * light / 255, SEA[2] * light / 255, 1));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where that picture of a set lies in its texture, null when there is none
	ImageDrawCommand GetImage(ResourceName images, string image)
	{
		if (!m_Picture)
			return null;

		return m_Picture.m_Sheet.GetImage(images, image);
	}

	//------------------------------------------------------------------------------------------------
	//! The player's own map gets back what it needs. When the page comes back, it begins with the last picture and gets a new one.
	void Hide()
	{
		m_iLit = -1;
		m_iFinished = -1;
		m_fNext = 0;
		m_fFreshUntil = -1;
		if (m_Picture)
			m_Picture.Hide();

		foreach (RIS_MapCopy copy : m_aCopies)
		{
			copy.Keep();
		}

		if (m_wTurned)
			m_wTurned.SetVisible(false);

		if (m_wSea)
			m_wSea.SetVisible(false);
	}
}
