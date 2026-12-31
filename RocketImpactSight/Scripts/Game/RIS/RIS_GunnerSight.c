//! What the sight adds to the picture of the gunner's camera of the Ka-52 and the Mi-24. WCS draws that picture, this lies
//! on top of it. In both a word tells what the fire lock does. Only the Ka-52 has the rest: corners around the vehicles
//! and helicopters that the radar has found, a closed white square around the target of the gunner, a yellow one with a word
//! around that of the pilot, and under the middle a "C" when the gun or the missile would hit, like in the sights of the
//! real one. An "X" there is a trigger that waits. When the target of the pilot is outside the picture, an arrow at the edge
//! points to it.
class RIS_GunnerSight : RIS_LinePicture
{
	//! Widgets of WCS around the picture of the camera, and the part of it that its instruments leave free
	protected static const string KA52_APERTURE = "KA52VideoAperture";
	protected static const string MI24_APERTURE = "RUHelicopterVideoAperture";

	protected static const float LEFT = 0.0785;
	protected static const float TOP = 0.0630;
	protected static const float RIGHT = 0.9215;
	protected static const float BOTTOM = 0.9370;

	// Sizes as parts of the height of the picture: half a frame at least and at most, and half its side with a target
	protected static const float MIN_FRAME = 0.019;
	protected static const float MAX_FRAME = 0.35;
	protected static const float CORNER = 0.55;
	protected static const float LINE = 0.0032;
	protected static const float SHADOW = 2.6;
	protected static const float LETTER = 0.019;
	protected static const float NAME = 0.028;
	protected static const float OTHER_LETTER = 0.024;
	protected static const float GAP = 0.012;
	protected static const float FIRE = 0.045;
	protected static const float FIRE_PLACE = 0.2;
	protected static const float WORD_PLACE = 0.29;
	protected static const float EDGE = 0.04;

	//! How far from the edge the arrow is that points out of the picture, and its size, as parts of the height
	protected static const float ARROW_PLACE = 0.1;
	protected static const float ARROW = 0.022;

	//! A distance needs so much room around it, as parts of the height of the picture, otherwise it is left out
	protected static const float CROWD_ACROSS = 0.06;
	protected static const float CROWD_DOWN = 0.07;

	//! How much larger than the vehicle a frame is
	protected static const float ROOM = 1.15;

	//! Seconds for one flash of the target while the radar only guesses where it is
	protected static const float FLASH = 0.6;

	protected static const int SHADOW_COLOR = 0xB0000000;
	protected static const vector WRITING = "60 230 100";
	protected static const vector FOUND = "255 205 60";
	protected static const vector CHOSEN = "255 255 255";

	protected CanvasWidget m_wCanvas;
	protected bool m_bIsKa52;

	//! Eye of the camera and its axes, pixels for one metre at a distance of one metre, and the middle of the view
	//! and the size of the canvas in pixels
	protected vector m_vEye[4];
	protected float m_fZoom;
	protected float m_fMiddleX;
	protected float m_fMiddleY;
	protected float m_fWidth;

	//! Dark edges of the lines, they lie under all of them
	protected ref array<ref CanvasWidgetCommand> m_aShadows = {};

	//! Middles of the frames in this picture, x and y in turn
	protected ref array<float> m_aPlaces = {};

	//------------------------------------------------------------------------------------------------
	void ~RIS_GunnerSight()
	{
		if (m_wCanvas)
			m_wCanvas.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		if (m_wCanvas && m_wCanvas.IsVisible())
			m_wCanvas.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] radar null when there is none
	//! \param[in] eye where the camera is and its axes, like in the picture that comes next
	//! \param[in] view degrees from the lower to the upper edge of the screen
	//! \param[in] now world time in seconds
	void Draw(RIS_Radar radar, notnull RIS_GunLayer layer, notnull RIS_GunnerLock lock, vector eye[4], float view, float now)
	{
		if (!FindPicture())
			return;

		if (!m_wCanvas.IsVisible())
			m_wCanvas.SetVisible(true);

		float left, top;
		m_wCanvas.GetScreenPos(left, top);
		m_wCanvas.GetScreenSize(m_fWidth, m_fPixels);
		if (view <= 0 || m_fPixels <= 0)
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		Math3D.MatrixCopy(eye, m_vEye);
		m_fZoom = workspace.GetHeight() * 0.5 / Math.Tan(view * 0.5 * Math.DEG2RAD);
		m_fMiddleX = workspace.GetWidth() * 0.5 - left;
		m_fMiddleY = workspace.GetHeight() * 0.5 - top;
		m_wCanvas.SetSizeInUnits(Vector(m_fWidth, m_fPixels, 0));
		m_fLine = Math.Max(LINE * m_fPixels, 1);
		m_aCommands = {};
		m_aShadows = {};
		if (radar)
			AddContacts(radar, now);

		AddLock(layer, lock);
		foreach (CanvasWidgetCommand line : m_aCommands)
			m_aShadows.Insert(line);

		m_wCanvas.SetDrawCommands(m_aShadows);
	}

	//------------------------------------------------------------------------------------------------
	//! Under the middle: whether the weapon hits, and what the fire lock does
	protected void AddLock(notnull RIS_GunLayer layer, notnull RIS_GunnerLock lock)
	{
		string waiting = "ABT";
		if (m_bIsKa52)
		{
			waiting = string.Empty;
			AddPermission(layer.IsReady(), lock.IsWaiting());
		}

		// The words on the switch in the cockpit, in the letters of RIS_Strokes
		string word = lock.GetWord("ABT", "PyqH", waiting, "PyqH");
		if (!word.IsEmpty())
			Write(word, m_fMiddleX, m_fMiddleY + WORD_PLACE * m_fPixels, FIRE, FOUND, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPermission(bool isReady, bool isWaiting)
	{
		float y = m_fMiddleY + FIRE_PLACE * m_fPixels;
		if (isReady)
			Write("C", m_fMiddleX, y, FIRE, WRITING, 0);
		else if (isWaiting)
			Write("X", m_fMiddleX, y, FIRE, FOUND, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! WCS makes a new picture every time the gunner looks through the camera, and the canvas goes with the old one
	protected bool FindPicture()
	{
		if (m_wCanvas)
			return true;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		Widget aperture = FindAperture(workspace);
		if (!aperture)
			return false;

		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wCanvas = CanvasWidget.Cast(workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.White, 1, aperture));
		if (!m_wCanvas)
			return false;

		PlaceCanvas();
		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the widget of WCS around the picture of the camera, null while there is none
	protected Widget FindAperture(notnull WorkspaceWidget workspace)
	{
		Widget aperture = workspace.FindAnyWidget(KA52_APERTURE);
		m_bIsKa52 = aperture != null;
		if (!aperture)
			aperture = workspace.FindAnyWidget(MI24_APERTURE);

		return aperture;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to leave the instruments of WCS free
	protected void PlaceCanvas()
	{
		FrameSlot.SetAnchorMin(m_wCanvas, LEFT, TOP);
		FrameSlot.SetAnchorMax(m_wCanvas, RIGHT, BOTTOM);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] left,top pixels to the left end and to the lower edge of the first line of words
	protected void GetLines(out float left, out float top)
	{
		left = EDGE * m_fPixels;
		top = left + NAME * m_fPixels;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the word for what the target was chosen with, and while there is none that for the radar
	protected string GetSourceName(notnull RIS_Radar radar)
	{
		if (radar.HasTarget())
			return radar.GetSource();

		return "PlC";
	}

	//------------------------------------------------------------------------------------------------
	//! \return the word for the other one of the crew
	protected string GetOtherName(notnull RIS_Radar radar)
	{
		return radar.GetOtherName();
	}

	//------------------------------------------------------------------------------------------------
	//! \return how old the remembered place is that is the target, otherwise empty
	protected string GetTargetAge(notnull RIS_Radar radar)
	{
		return radar.GetAimAge();
	}

	//------------------------------------------------------------------------------------------------
	protected string GetMarkName(RIS_EMark mark)
	{
		return GetMarkWord(mark);
	}

	//------------------------------------------------------------------------------------------------
	//! \return width of a word in pixels
	protected float GetWidth(string word, float height)
	{
		return RIS_Strokes.GetWidth(word, height);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddContacts(notnull RIS_Radar radar, float now)
	{
		vector position, others;
		RIS_RadarContact target = radar.GetTarget(position);
		RIS_RadarContact other;
		bool hasOther = radar.GetOtherAim(others, other);
		m_aPlaces.Clear();
		if (target)
			AddFrame(radar, target.m_Entity, position, CHOSEN, !radar.IsTargetHidden() || Math.Mod(now, FLASH) < FLASH * 0.5);
		else if (radar.GetAim(position))
			AddFrame(radar, null, position, CHOSEN, true);

		if (hasOther)
			AddOther(radar, other, others, target && target == other, now);

		foreach (RIS_RadarContact contact : radar.GetContacts())
		{
			if (contact != target && contact != other && radar.IsWatched(contact))
				AddFrame(radar, contact.m_Entity, RIS_Radar.GetMiddle(contact.m_Entity), GetMarkColor(radar.GetMark(contact.m_Id), FOUND), true);
		}

		float left, top;
		GetLines(left, top);
		float step = NAME * 1.6 * m_fPixels;

		// What the crew takes the own target for has a line of its own, beside it are the instruments
		float below = top + step;
		RIS_EMark ownMark = radar.GetOwnMark();
		if (ownMark != RIS_EMark.NONE)
		{
			Write(GetMarkName(ownMark), left, below, NAME, GetMarkColor(ownMark, CHOSEN), -1);
			below += step;
		}

		if (hasOther)
		{
			RIS_EMark otherMark = RIS_EMark.NONE;
			if (other)
				otherMark = radar.GetMark(other.m_Id);

			AddDistance(radar, GetOtherName(radar) + " ", others, left, below, FOUND, otherMark);
		}

		if (!radar.IsOn() && !radar.HasTarget())
			return;

		string name = GetSourceName(radar) + " ";

		// The gunner may look elsewhere, then only this tells that there is a target
		if (radar.GetAim(position))
			AddDistance(radar, name, position, left, top, WRITING, RIS_EMark.NONE, GetTargetAge(radar));
		else
			Write(name, left, top, NAME, WRITING, -1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] mark what the crew takes it for, stands behind the distance
	//! \param[in] age how old a remembered place is, otherwise empty. It stands at the same place.
	protected void AddDistance(notnull RIS_Radar radar, string name, vector position, float x, float y, vector color, RIS_EMark mark, string age = string.Empty)
	{
		float distance;
		radar.GetBearing(position, distance);
		Write(name, x, y, NAME, color, -1);
		string number = GetKilometres(distance) + "  ";
		x += GetWidth(name, NAME * m_fPixels);
		Write(number, x, y, NAME, CHOSEN, -1);
		x += GetWidth(number, NAME * m_fPixels);
		if (!age.IsEmpty())
			Write(age, x, y, NAME, FOUND, -1);

		string word = GetMarkName(mark);
		if (!word.IsEmpty())
			Write(word, x, y, NAME, GetMarkColor(mark, CHOSEN), -1);
	}

	//------------------------------------------------------------------------------------------------
	//! What the pilot has marked
	//! \param[in] contact null for a place on the ground
	//! \param[in] isSame true when the gunner has chosen the same, then the frame is there already
	protected void AddOther(notnull RIS_Radar radar, RIS_RadarContact contact, vector position, bool isSame, float now)
	{
		vector way = position - m_vEye[3];
		float ahead = vector.Dot(way, m_vEye[2]);
		float across = vector.Dot(way, m_vEye[0]);
		float down = -vector.Dot(way, m_vEye[1]);
		IEntity entity;
		if (contact)
			entity = contact.m_Entity;

		float half;
		float x = m_fMiddleX + across / Math.Max(ahead, 1) * m_fZoom;
		float y = m_fMiddleY + down / Math.Max(ahead, 1) * m_fZoom;
		if (ahead <= 1 || !FindFrame(entity, ahead, x, y, half))
		{
			AddArrow(GetOtherName(radar), across, down);
			return;
		}

		bool isLit = !radar.IsOtherHidden() || Math.Mod(now, FLASH) < FLASH * 0.5;
		if (!isSame && isLit)
		{
			// The number under it belongs to the first of two that are close together
			bool isFree = HasRoom(x, y);
			AddSquare(x, y, half, FOUND);
			if (isFree)
				AddNumber(radar, position, x, y, half, FOUND);
		}

		m_aPlaces.Insert(x);
		m_aPlaces.Insert(y);
		Write(GetOtherName(radar), x, y - half - GAP * m_fPixels, OTHER_LETTER, FOUND, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] across,down direction in the picture to something that is outside
	protected void AddArrow(string name, float across, float down)
	{
		float length = Math.Sqrt(across * across + down * down);
		if (length <= 0)
			return;

		across /= length;
		down /= length;
		float room = ARROW_PLACE * m_fPixels;
		float reach = Math.Min((m_fWidth * 0.5 - room) / Math.Max(Math.AbsFloat(across), 0.001), (m_fPixels * 0.5 - room) / Math.Max(Math.AbsFloat(down), 0.001));
		float x = m_fMiddleX + across * reach;
		float y = m_fMiddleY + down * reach;
		float size = ARROW * m_fPixels;
		float backX = x - across * size;
		float backY = y - down * size;
		AddLine({x + across * size, y + down * size, backX - down * size, backY + across * size, backX + down * size, backY - across * size}, FOUND, true);

		// The word stands on the side of the middle
		float halfWord = GetWidth(name, OTHER_LETTER * m_fPixels) * 0.5;
		float inside = size * 2 + Math.AbsFloat(across) * halfWord + Math.AbsFloat(down) * OTHER_LETTER * 0.5 * m_fPixels;
		Write(name, x - across * inside, y - down * inside + OTHER_LETTER * 0.5 * m_fPixels, OTHER_LETTER, FOUND, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] entity null for a place on the ground
	//! \param[in] ahead metres along the line of sight
	//! \param[in] x,y middle of the frame in pixels
	//! \param[out] half half the side of the frame in pixels
	//! \return false when it is not completely in the picture
	protected bool FindFrame(IEntity entity, float ahead, float x, float y, out float half)
	{
		vector low, high;
		if (entity)
			entity.GetBounds(low, high);

		half = Math.Max(high[0] - low[0], high[2] - low[2]) * 0.5 * ROOM / ahead * m_fZoom;
		half = Math.Clamp(half, MIN_FRAME * m_fPixels, MAX_FRAME * m_fPixels);
		return x >= half && y >= half && x <= m_fWidth - half && y <= m_fPixels - half;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] entity null for a target that is only a place on the ground
	//! \param[in] color CHOSEN for the target
	protected void AddFrame(notnull RIS_Radar radar, IEntity entity, vector middle, vector color, bool isLit)
	{
		bool isTarget = color == CHOSEN;
		vector place = middle - m_vEye[3];
		float ahead = vector.Dot(place, m_vEye[2]);
		if (ahead <= 1)
			return;

		float x = m_fMiddleX + vector.Dot(place, m_vEye[0]) / ahead * m_fZoom;
		float y = m_fMiddleY - vector.Dot(place, m_vEye[1]) / ahead * m_fZoom;
		float half;
		if (!FindFrame(entity, ahead, x, y, half))
			return;

		// Also while the target is dark in a flash, otherwise the numbers around it would flash the other way round
		bool isFree = isTarget || HasRoom(x, y);
		m_aPlaces.Insert(x);
		m_aPlaces.Insert(y);
		if (!isLit)
			return;

		if (isTarget)
			AddSquare(x, y, half, color);
		else
			AddCorners(x, y, half, color);

		if (isFree)
			AddNumber(radar, middle, x, y, half, color);
	}

	//------------------------------------------------------------------------------------------------
	//! Kilometres to there, under its frame
	protected void AddNumber(notnull RIS_Radar radar, vector position, float x, float y, float half, vector color)
	{
		// Under a large frame in the middle the number would lie on the letter that tells when to fire
		float below = y + half + (GAP + LETTER) * m_fPixels;
		float letter = m_fMiddleY + FIRE_PLACE * m_fPixels;
		float under = letter + (GAP + LETTER) * m_fPixels;
		if (Math.AbsFloat(x - m_fMiddleX) < CROWD_ACROSS * m_fPixels && below > letter - FIRE * m_fPixels && below < under)
			below = under;

		float distance;
		radar.GetBearing(position, distance);
		Write(GetKilometres(distance), x, below, LETTER, color, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the numbers there would lie on each other
	protected bool HasRoom(float x, float y)
	{
		for (int i = 0; i + 1 < m_aPlaces.Count(); i += 2)
		{
			if (Math.AbsFloat(x - m_aPlaces[i]) < CROWD_ACROSS * m_fPixels && Math.AbsFloat(y - m_aPlaces[i + 1]) < CROWD_DOWN * m_fPixels)
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddCorners(float x, float y, float half, vector color)
	{
		float side = Math.Min(half, MIN_FRAME * 2 * m_fPixels) * CORNER;
		for (int across = -1; across <= 1; across += 2)
		{
			for (int down = -1; down <= 1; down += 2)
			{
				float cornerX = x + across * half;
				float cornerY = y + down * half;
				AddLine({cornerX - across * side, cornerY, cornerX, cornerY, cornerX, cornerY - down * side}, color);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! With a dark edge, the sky and a warm engine are as bright as the lines
	override protected void AddLine(notnull array<float> corners, vector color, bool closed = false)
	{
		LineDrawCommand shadow = new LineDrawCommand();
		shadow.m_Vertices = corners;
		shadow.m_iColor = SHADOW_COLOR;
		shadow.m_fWidth = m_fLine * SHADOW;
		shadow.m_bShouldEnclose = closed;
		m_aShadows.Insert(shadow);
		super.AddLine(corners, color, closed);
	}
}
