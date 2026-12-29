//! Draws a sight on a glass in front of the pilot. What it shows is up to the helicopters.
//! The symbols can lie on the outside world: then they stay in place when the pilot moves the head.
class RIS_GlassDisplay : RIS_Display
{
	//! How the symbols shine: like a reticle, or bright like a head-up display
	protected static const ResourceName GLASS_MATERIAL = "{6469A303B934B001}Assets/RIS_Glass.emat";
	protected static const ResourceName HUD_MATERIAL = "{6469A303B934B004}Assets/RIS_Hud.emat";

	//! Metres the picture reaches past the glass, and lies in front of it
	protected static const float BORDER = 0.005;
	protected static const float GAP = 0.002;

	//! Metres from the glass within which the eye belongs to the pilot
	protected static const float REACH = 1.5;

	//! Smallest cosine between the view and the glass at which something can be seen in it
	protected static const float MIN_FACING = 0.4;

	// The way to something farther aside, above or below, in degrees, is shown as if it were here
	protected static const float MAX_ASIDE = 25;
	protected static const float MAX_RAISED = 20;

	//! Degrees, as the pilot sees them
	protected static const float LINE_WIDTH = 0.08;

	//! A line must not get thinner than this many pixels of the screen
	protected static const float MIN_LINE_PIXELS = 1.6;

	// Infrared missiles, in degrees: the radius of the ring while the seeker looks for something and after it has
	// locked, and half the size of its cross, all as on the head-up display of the Ka-50
	protected static const float SEEKER_RING = 0.5;
	protected static const float LOCKED_RING = 2;
	protected static const float SEEKER_CROSS = 0.3;

	// The fixed net in thousandths: its rings and the marks on its cross, and the degrees between the corners of the rings
	protected static const float THOUSANDTH = 0.0573;
	protected static const float NET_INNER_RING = 15;
	protected static const float NET_OUTER_RING = 40;
	protected static const float NET_STEP = 10;
	protected static const float NET_MARK = 2.5;
	protected static const float NET_LONG_MARK = 6;
	protected static const float NET_DOT = 0.5;
	protected static const int NET_TURN = 15;

	//! Black is invisible on the glass, so it takes away what has been drawn before
	protected static const int COLOR_NONE = 0xFF000000;

	protected ref RIS_GlassShape m_Shape;
	protected ResourceName m_sMaterial = GLASS_MATERIAL;
	protected IEntity m_Part;

	//! Its axes and its origin in the coordinates of the helicopter
	protected vector m_mPart[4];

	//! Null where the real sight has none that is free
	protected RIS_BrightnessKnob m_Knob;
	protected ref RIS_Pane m_Pane;
	protected CanvasWidget m_wCanvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected ref TriMeshDrawCommand m_Mask;

	//! Lines in one mesh
	protected static const int MOST_LINES = 300;
	protected ref array<vector> m_aOutline;
	protected bool m_bVisible;

	//! True while the picture shows what the seeker of a missile does
	protected bool m_bSeekerSeen;

	//! Width and height of the picture in metres and in pixels, and pixels for one metre
	protected float m_fSize;
	protected float m_fPicture;
	protected float m_fScale;
	protected vector m_vForward;

	//! Where the eye was for the picture the game shows now
	protected vector m_vShownEye;

	//! How many times farther from the eye than the glass the picture is, like the picture of a real display
	//! that seems to be far away. Then it stays still when the head shakes. Nothing of the cockpit may stand
	//! in between.
	protected float m_fFar = 1;

	//! Middle of the lower edge of the glass, on the picture in front of it
	protected vector m_vBottom;

	//! Metres the eye may move before the picture is drawn for its new place. The numbers of the world are so coarse that
	//! it trembles by half a millimetre in every frame.
	protected static const float EYE_STEP = 0.001;

	//! The place of the eye the whole picture is drawn for, and where the eye really is
	protected vector m_vEye;
	protected vector m_vTrueEye;
	protected float m_fDepth;
	protected float m_fLine;
	protected int m_iColor;

	//! The symbol being drawn: its place in the picture, and one degree to the right and up from there
	protected vector m_vPlace;
	protected vector m_vRight;
	protected vector m_vUp;

	//! The fixed net: corners of its triangles in degrees, and the width of a line they were made for
	protected ref array<float> m_aNet = {};
	protected ref array<int> m_aNetTriangles = {};
	protected float m_fNetLine;

	//! The glass leans towards the pilot. One degree further up it is nearer by this part.
	protected float m_fLean;

	//------------------------------------------------------------------------------------------------
	void RIS_GlassDisplay(notnull IEntity vehicle)
	{
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_GlassDisplay()
	{
		Release();
		if (m_Knob)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Knob);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsFitted()
	{
		return m_Shape != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Look for the glass in the helicopter
	protected void Attach(notnull RIS_GlassShape shape)
	{
		m_Part = shape.FindPart(m_Vehicle);
		if (!m_Part)
			return;

		m_Shape = shape;
		m_fSize = Math.Max(m_Shape.m_fHeight, m_Shape.m_fHalfWidth * 2) + BORDER * 2;
		m_vForward = SCR_Math3D.Cross(vector.Right, m_Shape.m_vUp);
		m_vBottom = m_Shape.m_vBottom - m_vForward * GAP;
		m_aOutline = m_Shape.GetOutline();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] eye where the player looks from
	//! \return true when that is the pilot's seat behind a glass the sight can be drawn on
	override bool IsInFrontOf(vector eye)
	{
		if (!m_Part)
			return false;

		RIS_PartPlace.Get(m_Vehicle, m_Part, m_mPart);
		m_vTrueEye = m_Vehicle.CoordToLocal(eye).InvMultiply4(m_mPart);
		if (vector.DistanceSq(m_vTrueEye, m_vEye) > EYE_STEP * EYE_STEP)
			m_vEye = m_vTrueEye;

		m_fDepth = vector.Dot(m_vBottom - m_vEye, m_vForward);
		return m_fDepth > 0 && vector.Distance(m_vEye, m_vBottom) < REACH;
	}

	//------------------------------------------------------------------------------------------------
	//! Start a new picture. IsInFrontOf has to be asked first.
	//! \return false when there is nothing to draw on
	protected bool Begin()
	{
		if (!CreatePane())
			return false;

		if (!m_bVisible)
			SetVisible(true);

		if (m_Pane.FitPicture(m_fDepth))
		{
			m_fPicture = m_Pane.GetPictureSize();
			m_fScale = m_fPicture / m_fSize;
			CreateMask();
		}

		m_bSeekerSeen = false;
		m_fLine = Math.Max(LINE_WIDTH, MIN_LINE_PIXELS / RIS_Pane.GetPixelsPerDegree());
		m_aCommands.Clear();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish()
	{
		m_aCommands.Insert(m_Mask);
		m_wCanvas.SetDrawCommands(m_aCommands);

		// The game shows a picture one frame after it was drawn, but the pane stands in its new place at once.
		// The glass is so near that the few millimetres the head moves meanwhile are a degree outside. All of the picture
		// has to be drawn for the same place of the eye, or its parts jump to and fro.
		if (m_vShownEye == vector.Zero)
			m_vShownEye = m_vEye;

		m_Pane.Follow(m_vShownEye, m_vTrueEye, m_fFar);
		m_vShownEye = m_vEye;
	}

	//------------------------------------------------------------------------------------------------
	override void Hide()
	{
		m_bSeekerSeen = false;
		if (m_bVisible)
			SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasSeeker()
	{
		return m_bSeekerSeen;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetVisible(bool visible)
	{
		m_bVisible = visible;
		m_Pane.SetVisible(visible);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the shot has to go: a diamond, or a cross when something is in the way
	protected void AddAimMark(notnull RIS_Steering steering, float size)
	{
		if (!steering.m_bBlocked)
		{
			AddLines({0, size, size, 0, 0, -size, -size, 0}, true, 1);
			return;
		}

		float arm = size * 0.7;
		AddLines({-arm, arm, arm, -arm}, false, 1);
		AddLines({-arm, -arm, arm, arm}, false, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from where the weapon has to point down to the target
	protected float GetDrop(vector toTarget, vector weapon)
	{
		return (Math.Asin(weapon[1]) - Math.Asin(toTarget.Normalized()[1])) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] turn degrees clockwise from the top
	protected void AddPoint(notnull array<float> corners, float turn, float radius)
	{
		corners.Insert(Math.Sin(turn * Math.DEG2RAD) * radius);
		corners.Insert(Math.Cos(turn * Math.DEG2RAD) * radius);
	}

	//------------------------------------------------------------------------------------------------
	//! Get ready to draw a symbol
	//! \param[in] direction where the pilot sees it, in the coordinates of the part
	//! \return false when it cannot be seen in the direction of the glass
	protected bool Place(vector direction)
	{
		vector up = (vector.Up - direction * direction[1]).Normalized() * Math.DEG2RAD;
		vector right = SCR_Math3D.Cross(up, direction);
		vector beside, above;
		if (!Project(direction, m_vPlace) || !Project(direction + right, beside) || !Project(direction + up, above))
			return false;

		m_fLean = vector.Dot(up, m_vForward) / vector.Dot(direction, m_vForward);
		m_vRight = beside - m_vPlace;
		m_vUp = (above - m_vPlace) * (1 + m_fLean);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Get ready to draw something that belongs to the glass and not to the outside world. On every real
	//! display of this kind it seems to be far away. So it is made for the usual place of the pilot's eye, and
	//! keeps its direction and its size when the head moves, also in the view for aiming nearer to the glass.
	//! \param[in] eye the usual place, in the coordinates of the part
	//! \param[in] onGlass where it lies on the glass from there: metres to the right of the middle, and up from the lower edge
	//! \param[in] size degrees for one unit of the drawing
	//! \return false when it cannot be seen
	protected bool PlaceOnGlass(vector eye, vector onGlass, float size = 1)
	{
		vector place = m_vBottom + vector.Right * onGlass[0] + m_Shape.m_vUp * onGlass[1];
		if (!Place((place - eye).Normalized()))
			return false;

		m_vRight = m_vRight * size;
		m_vUp = m_vUp * size;
		m_fLean = m_fLean * size;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Bring the symbol from outside back onto the glass
	//! \param[in] margin degrees to the edge
	protected void MoveToEdge(float margin)
	{
		float aside = m_vRight.Length() * margin;
		float above = m_vUp.Length() * margin;
		vector low = ToPixels(Vector(-m_Shape.m_fHalfWidth, 0, 0));
		vector high = ToPixels(Vector(m_Shape.m_fHalfWidth, m_Shape.m_fHeight, 0));
		m_vPlace[0] = Math.Clamp(m_vPlace[0], low[0] + aside, high[0] - aside);
		m_vPlace[1] = Math.Clamp(m_vPlace[1], high[1] + above, low[1] - above);
	}

	//------------------------------------------------------------------------------------------------
	//! What the seeker of an infrared missile does, as on the head-up display of the Ka-50: a small ring where
	//! it looks, a small cross on what it has found, and a large ring when it has locked that
	//! \param[in] hasRing false when something else already shows where it looks
	//! \param[in] isPinned true to keep the cross at the edge, with an X, when its place is beyond the glass
	protected void AddSeeker(vector eye, notnull RIS_Seeker seeker, bool hasRing, bool isPinned)
	{
		m_bSeekerSeen = true;
		if ((hasRing || seeker.m_bLocked) && Place(ToGlass(seeker.m_vAxis)))
		{
			if (seeker.m_bLocked)
				AddCircle(LOCKED_RING, 1.5);
			else
				AddCircle(SEEKER_RING, 1);
		}

		if (!seeker.m_bSees || !Place(ToFront(ToGlass(seeker.m_vTarget - eye))))
			return;

		m_bSeekerSeen = IsOnGlass(0);
		if (!m_bSeekerSeen && !isPinned)
			return;

		if (!m_bSeekerSeen)
		{
			m_bSeekerSeen = true;
			MoveToEdge(SEEKER_CROSS * 2);
			AddLines({-SEEKER_CROSS, -SEEKER_CROSS, SEEKER_CROSS, SEEKER_CROSS}, false, 1);
			AddLines({-SEEKER_CROSS, SEEKER_CROSS, SEEKER_CROSS, -SEEKER_CROSS}, false, 1);
		}

		AddLines({-SEEKER_CROSS, 0, SEEKER_CROSS, 0}, false, 1.5);
		AddLines({0, -SEEKER_CROSS, 0, SEEKER_CROSS}, false, 1.5);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddCircle(float radius, float width)
	{
		array<float> circle = {};
		for (int turn = 0; turn < 360; turn += 15)
		{
			AddPoint(circle, turn, radius);
		}

		AddLines(circle, true, width);
	}

	//------------------------------------------------------------------------------------------------
	//! The fixed net of the Russian sights: two rings, and a cross with marks. A symbol has to be placed first.
	//! \param[in] gap,aside,up,down thousandths from the middle to where the lines of the cross begin and end
	protected void AddNetMesh(float gap, float aside, float up, float down, bool hasDot)
	{
		if (m_fNetLine != m_fLine)
			CreateNet(gap, aside, up, down, hasDot);

		AddMesh(m_aNet, m_aNetTriangles);
	}

	//------------------------------------------------------------------------------------------------
	//! It has many lines and never changes, so it is not made again for every picture
	protected void CreateNet(float gap, float aside, float up, float down, bool hasDot)
	{
		m_fNetLine = m_fLine;
		array<float> inner = {};
		array<float> outer = {};
		for (int turn = 0; turn < 360; turn += NET_TURN)
		{
			AddPoint(inner, turn, NET_INNER_RING * THOUSANDTH);
			AddPoint(outer, turn, NET_OUTER_RING * THOUSANDTH);
		}

		array<float> ends = {};
		float dot = NET_DOT * THOUSANDTH;
		array<float> middle = {-dot, 0, dot, 0, 0, -dot, 0, dot};
		if (hasDot)
			ends.InsertAll(middle);

		Connect(inner, true, ends);
		Connect(outer, true, ends);
		AddNetArm(ends, 1, 0, gap, aside);
		AddNetArm(ends, -1, 0, gap, aside);
		AddNetArm(ends, 0, 1, gap, up);
		AddNetArm(ends, 0, -1, gap, down);
		m_aNet.Clear();
		m_aNetTriangles.Clear();
		Widen(ends, 1, m_aNet, m_aNetTriangles);
	}

	//------------------------------------------------------------------------------------------------
	//! One of the four lines of the net's cross, with a mark at every tenth thousandth
	//! \param[in] right -1 or 1 for a line to the side, otherwise 0
	//! \param[in] up -1 or 1 for an upright line, otherwise 0
	protected void AddNetArm(notnull array<float> ends, float right, float up, float gap, float length)
	{
		right *= THOUSANDTH;
		up *= THOUSANDTH;
		array<float> arm = {right * gap, up * gap, right * length, up * length};
		ends.InsertAll(arm);
		for (float mark = NET_STEP * 2; mark < length; mark += NET_STEP)
		{
			if (mark == NET_OUTER_RING)
				continue;

			float size = NET_MARK;
			if (Math.Mod(mark, NET_STEP * 2) == 0)
				size = NET_LONG_MARK;

			array<float> across = {
				right * mark - up * size, up * mark - right * size,
				right * mark + up * size, up * mark + right * size
			};
			ends.InsertAll(across);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] margin degrees that have to be left to the edge
	//! \return true when the place of the symbol is on the glass
	protected bool IsOnGlass(float margin)
	{
		float right = (m_vPlace[0] - m_fPicture * 0.5 + m_vRight.Length() * margin) / m_fScale;
		float left = (m_vPlace[0] - m_fPicture * 0.5 - m_vRight.Length() * margin) / m_fScale;
		float top = (m_fPicture - m_vPlace[1] + m_vUp.Length() * margin) / m_fScale - BORDER;
		float bottom = (m_fPicture - m_vPlace[1] - m_vUp.Length() * margin) / m_fScale - BORDER;
		return right < m_Shape.m_fHalfWidth && left > -m_Shape.m_fHalfWidth && top < m_Shape.m_fHeight && bottom > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] place where the direction goes through the glass, in pixels of the picture
	protected bool Project(vector direction, out vector place)
	{
		float facing = vector.Dot(direction, m_vForward);
		if (facing < MIN_FACING)
			return false;

		vector onGlass = m_vEye + direction * (m_fDepth / facing) - m_vBottom;
		place = ToPixels(Vector(onGlass[0], vector.Dot(onGlass, m_Shape.m_vUp), 0));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] onGlass metres to the right of the middle, and up from the lower edge
	protected vector ToPixels(vector onGlass)
	{
		return Vector(m_fPicture * 0.5 + onGlass[0] * m_fScale, m_fPicture - (onGlass[1] + BORDER) * m_fScale, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place in pixels of the picture
	//! \return where the pilot sees it, as a unit vector in the coordinates of the part
	protected vector GetDirection(vector place)
	{
		float right = (place[0] - m_fPicture * 0.5) / m_fScale;
		float up = (m_fPicture - place[1]) / m_fScale - BORDER;
		vector onGlass = m_vBottom + vector.Right * right + m_Shape.m_vUp * up;
		return (onGlass - m_vEye).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] way pixels of the picture, near the symbol's place
	//! \return the same way in degrees to the right and up
	protected vector ToDegrees(vector way)
	{
		float up = vector.Dot(way, m_vUp) / m_vUp.LengthSq();
		return Vector(vector.Dot(way, m_vRight) / m_vRight.LengthSq(), up, 0) / (1 - m_fLean * up);
	}

	//------------------------------------------------------------------------------------------------
	//! \return unit vector in the coordinates of the part
	protected vector ToGlass(vector worldDirection)
	{
		return m_Vehicle.VectorToLocal(worldDirection.Normalized()).InvMultiply3(m_mPart);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] direction unit vector in the coordinates of the part
	//! \return the same, or for something beside or behind the pilot the direction to turn to
	protected vector ToFront(vector direction)
	{
		vector angles = direction.VectorToAngles();
		float aside = Math.Repeat(angles[0] + 180, 360) - 180;
		float raised = Math.Repeat(angles[1] + 180, 360) - 180;
		if (Math.AbsFloat(aside) <= MAX_ASIDE && Math.AbsFloat(raised) <= MAX_RAISED)
			return direction;

		return Vector(Math.Clamp(aside, -MAX_ASIDE, MAX_ASIDE), Math.Clamp(raised, -MAX_RAISED, MAX_RAISED), 0).AnglesToVector();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] corners pairs of degrees to the right of the symbol's place and up from it
	protected array<float> ToPicture(notnull array<float> corners)
	{
		array<float> picture = {};
		for (int i = 0; i < corners.Count(); i += 2)
		{
			vector corner = m_vPlace + (m_vRight * corners[i] + m_vUp * corners[i + 1]) / (1 + m_fLean * corners[i + 1]);
			picture.Insert(corner[0]);
			picture.Insert(corner[1]);
		}

		return picture;
	}

	//------------------------------------------------------------------------------------------------
	//! Line from corner to corner
	//! \param[in] corners pairs of degrees to the right of the symbol's place and up from it
	protected void AddLines(notnull array<float> corners, bool closed, float width)
	{
		array<float> ends = {};
		Connect(corners, closed, ends);
		AddSeparateLines(ends, width);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] ends both ends of every line, as pairs of degrees like above
	protected void AddSeparateLines(notnull array<float> ends, float width)
	{
		array<float> edges = {};
		array<int> triangles = {};
		Widen(ends, width, edges, triangles);
		AddMesh(edges, triangles);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] ends gets both ends of the lines from corner to corner
	protected void Connect(notnull array<float> corners, bool closed, notnull array<float> ends)
	{
		int count = corners.Count() / 2;
		int lines = count;
		if (!closed)
			lines--;

		for (int i = 0; i < lines; i++)
		{
			int next = (i + 1) % count;
			array<float> line = {corners[i * 2], corners[i * 2 + 1], corners[next * 2], corners[next * 2 + 1]};
			ends.InsertAll(line);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Every line is drawn as an area. The glass leans, so a line of the same number of pixels would look
	//! thinner across than upright.
	//! \param[in] ends both ends of every line
	//! \param[out] edges gets the four corners of every line
	//! \param[out] triangles gets the numbers of the corners of two triangles for every line
	protected void Widen(notnull array<float> ends, float width, notnull array<float> edges, notnull array<int> triangles)
	{
		for (int i = 0, count = ends.Count() / 4; i < count; i++)
		{
			vector from = Vector(ends[i * 4], ends[i * 4 + 1], 0);
			vector to = Vector(ends[i * 4 + 2], ends[i * 4 + 3], 0);

			// A little longer than from corner to corner, that closes the corners
			vector along = (to - from).Normalized() * (m_fLine * width * 0.5);
			vector across = Vector(-along[1], along[0], 0);
			from = from - along;
			to = to + along;
			array<float> area = {
				from[0] + across[0], from[1] + across[1], from[0] - across[0], from[1] - across[1],
				to[0] - across[0], to[1] - across[1], to[0] + across[0], to[1] + across[1]
			};
			edges.InsertAll(area);

			int first = i * 4;
			array<int> halves = {first, first + 1, first + 2, first, first + 2, first + 3};
			triangles.InsertAll(halves);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] corners pairs of degrees like above, and the triangles that Widen has made with them
	protected void AddMesh(notnull array<float> corners, notnull array<int> triangles)
	{
		array<ref TriMeshDrawCommand> meshes = {};
		CutMesh(ToPicture(corners), triangles, meshes);
		foreach (TriMeshDrawCommand mesh : meshes)
		{
			mesh.m_iColor = m_iColor;
			m_aCommands.Insert(mesh);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The game draws nothing at all of a mesh with more than 399 lines, so a long one becomes several
	//! \param[in] corners pairs of pixels, four pairs for every line
	//! \param[in] triangles six numbers of corners for every line
	protected void CutMesh(notnull array<float> corners, notnull array<int> triangles, notnull array<ref TriMeshDrawCommand> meshes)
	{
		int lines = corners.Count() / 8;
		for (int first = 0; first < lines; first += MOST_LINES)
		{
			TriMeshDrawCommand mesh = new TriMeshDrawCommand();
			meshes.Insert(mesh);
			if (lines <= MOST_LINES)
			{
				mesh.m_Vertices = corners;
				mesh.m_Indices = triangles;
				return;
			}

			// The numbers begin again with every mesh
			int count = Math.Min(MOST_LINES, lines - first);
			mesh.m_Vertices = {};
			mesh.m_Indices = {};
			for (int i = 0; i < count * 8; i++)
			{
				mesh.m_Vertices.Insert(corners[first * 8 + i]);
			}

			for (int n = 0; n < count * 6; n++)
			{
				mesh.m_Indices.Insert(triangles[n]);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddArea(notnull array<float> corners)
	{
		PolygonDrawCommand area = new PolygonDrawCommand();
		area.m_Vertices = corners;
		area.m_iColor = m_iColor;
		m_aCommands.Insert(area);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] red,green,blue the colour in full light, from 0 to 255
	//! \param[in] light brightness, from 0 to 1
	protected int MixColor(float red, float green, float blue, float light)
	{
		int r = red * light;
		int g = green * light;
		int b = blue * light;
		return 0xFF000000 | r << 16 | g << 8 | b;
	}

	//------------------------------------------------------------------------------------------------
	//! Cuts off everything that reaches past the glass
	protected void CreateMask()
	{
		m_Mask = new TriMeshDrawCommand();
		m_Mask.m_iColor = COLOR_NONE;
		m_Mask.m_Vertices = {};
		m_Mask.m_Indices = {};
		int count = m_aOutline.Count();
		float middle = m_Shape.m_fHeight * 0.5;
		foreach (int i, vector corner : m_aOutline)
		{
			vector inside = ToPixels(corner);
			vector outside = ToPixels(Vector(corner[0] * 3, middle + (corner[1] - middle) * 3, 0));
			m_Mask.m_Vertices.Insert(inside[0]);
			m_Mask.m_Vertices.Insert(inside[1]);
			m_Mask.m_Vertices.Insert(outside[0]);
			m_Mask.m_Vertices.Insert(outside[1]);

			int next = (i + 1) % count;
			array<int> triangles = {i * 2, i * 2 + 1, next * 2, next * 2, i * 2 + 1, next * 2 + 1};
			m_Mask.m_Indices.InsertAll(triangles);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool CreatePane()
	{
		if (m_wCanvas)
			return true;

		vector middle = m_vBottom + m_Shape.m_vUp * (m_fSize * 0.5 - BORDER);
		m_Pane = new RIS_Pane(m_Part, middle, m_Shape.m_vUp, m_fSize, m_sMaterial);
		if (!m_Pane.GetPicture())
			return false;

		m_wCanvas = CreateCanvas(m_Pane);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return something to draw on that fills the pane
	protected CanvasWidget CreateCanvas(notnull RIS_Pane pane)
	{
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		CanvasWidget canvas = CanvasWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.White, 0, pane.GetPicture()));
		FrameSlot.SetAnchorMin(canvas, 0, 0);
		FrameSlot.SetAnchorMax(canvas, 1, 1);
		FrameSlot.SetOffsets(canvas, 0, 0, 0, 0);
		return canvas;
	}
}
