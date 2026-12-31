//! Draws the strokes of the helmet display of the AH-64D onto the whole screen. All of them go into one mesh of triangles, because
//! hundreds of lines as commands of their own would cost much more. Places are pixels on a 1080p screen from its middle, to the
//! right and down. The game does not smooth edges, so a stroke is as wide as whole pixels, and an upright or level one lies on
//! whole pixels, too.
class RIS_IhadssPen
{
	//! Pixels on a 1080p screen
	protected static const float WIDTH = 2.5;

	//! The canvas takes this number as light and not as colour: on the screen it is 50FF78
	protected static const int COLOR = 0x0014FF30;

	//! The game draws nothing of a mesh with more than 399 strokes
	protected static const int MOST_STROKES = 390;

	//! What a stroke of a letter reaches past its ends, as a part of its width, so that the corners are closed
	protected static const float CLOSED = 0.35;

	//! Height of a letter in its own steps (RIS_LatinStrokes)
	protected static const float LETTER_STEPS = 6;

	ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected ref array<ref TriMeshDrawCommand> m_aMeshes = {};
	protected ref array<ref PolygonDrawCommand> m_aAreas = {};

	//! The strokes of every letter that was drawn before, four numbers for each
	protected ref map<string, ref array<float>> m_mLetters = new map<string, ref array<float>>();

	protected float m_fMiddleX;
	protected float m_fMiddleY;
	protected float m_fScale;
	protected float m_fWidth;
	protected int m_iColor;
	protected int m_iMeshes;
	protected int m_iAreas;
	protected int m_iStrokes;

	//------------------------------------------------------------------------------------------------
	//! Has to be called before everything else in a frame
	//! \param[in] width,height pixels of the screen
	//! \param[in] light from 0 to 1
	void Begin(float width, float height, float light)
	{
		m_fMiddleX = Math.Round(width * 0.5);
		m_fMiddleY = Math.Round(height * 0.5);
		m_fScale = height / 1080;
		m_fWidth = Math.Max(Math.Round(WIDTH * m_fScale), 1);
		int alpha = 255 * Math.Clamp(light, 0, 1);
		m_iColor = alpha << 24 | COLOR;
		m_iMeshes = 0;
		m_iAreas = 0;
		m_iStrokes = MOST_STROKES;
		m_aCommands.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called after everything else in a frame. m_aCommands are ready then.
	void End()
	{
		if (m_iMeshes > 0)
			Close(m_aMeshes[m_iMeshes - 1]);
	}

	//------------------------------------------------------------------------------------------------
	void Line(float fromX, float fromY, float toX, float toY)
	{
		Stroke(fromX, fromY, toX, toY, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] corners pairs of pixels
	void Path(notnull array<float> corners, bool isClosed = false)
	{
		int count = corners.Count();
		for (int i = 0; i + 3 < count; i += 2)
		{
			Stroke(corners[i], corners[i + 1], corners[i + 2], corners[i + 3], CLOSED);
		}

		if (isClosed && count > 4)
			Stroke(corners[count - 2], corners[count - 1], corners[0], corners[1], CLOSED);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] corners pairs of pixels around it, at least three
	void Area(notnull array<float> corners)
	{
		if (m_iAreas >= m_aAreas.Count())
		{
			PolygonDrawCommand added = new PolygonDrawCommand();
			added.m_Vertices = {};
			m_aAreas.Insert(added);
		}

		PolygonDrawCommand area = m_aAreas[m_iAreas];
		m_iAreas++;
		area.m_iColor = m_iColor;
		area.m_Vertices.Clear();
		for (int i = 0, count = corners.Count(); i + 1 < count; i += 2)
		{
			area.m_Vertices.Insert(m_fMiddleX + corners[i] * m_fScale);
			area.m_Vertices.Insert(m_fMiddleY + corners[i + 1] * m_fScale);
		}

		m_aCommands.Insert(area);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] y middle of the letters
	//! \param[in] height of a letter
	//! \param[in] align -1 when x is the left end of the word, 0 for its middle, 1 for the right end
	//! \return width of the word
	float Text(string text, float x, float y, float height, int align = 0)
	{
		float width = RIS_LatinStrokes.GetWidth(text, height);
		float step = height / LETTER_STEPS;
		float low = y + height * 0.5;
		x -= width * (align + 1) * 0.5;
		for (int i = 0, count = text.Length(); i < count; i++)
		{
			string letter = text[i];
			array<float> strokes = GetLetter(letter);
			for (int k = 0, ends = strokes.Count(); k < ends; k += 4)
			{
				Stroke(x + strokes[k] * step, low + strokes[k + 1] * step, x + strokes[k + 2] * step, low + strokes[k + 3] * step, CLOSED);
			}

			x += RIS_LatinStrokes.GetRoom(letter) * step;
		}

		return width;
	}

	//------------------------------------------------------------------------------------------------
	//! \return number of strokes in this frame
	int GetStrokes()
	{
		return Math.Max(m_iMeshes - 1, 0) * MOST_STROKES + m_iStrokes;
	}

	//------------------------------------------------------------------------------------------------
	protected array<float> GetLetter(string letter)
	{
		array<float> strokes = m_mLetters.Get(letter);
		if (strokes)
			return strokes;

		strokes = {};
		foreach (array<float> corners : RIS_LatinStrokes.Write(letter, 0, 0, LETTER_STEPS))
		{
			for (int i = 0; i + 3 < corners.Count(); i += 2)
			{
				strokes.Insert(corners[i]);
				strokes.Insert(corners[i + 1]);
				strokes.Insert(corners[i + 2]);
				strokes.Insert(corners[i + 3]);
			}
		}

		m_mLetters.Insert(letter, strokes);
		return strokes;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] more what it reaches past both ends, as a part of its width
	protected void Stroke(float fromX, float fromY, float toX, float toY, float more)
	{
		fromX = m_fMiddleX + fromX * m_fScale;
		fromY = m_fMiddleY + fromY * m_fScale;
		toX = m_fMiddleX + toX * m_fScale;
		toY = m_fMiddleY + toY * m_fScale;
		float alongX = toX - fromX;
		float alongY = toY - fromY;
		float length = Math.Sqrt(alongX * alongX + alongY * alongY);
		if (length < 0.01)
			return;

		float half = m_fWidth * 0.5;
		if (Math.AbsFloat(alongX) < 0.01)
		{
			fromX = Math.Round(fromX - half) + half;
			toX = fromX;
		}
		else if (Math.AbsFloat(alongY) < 0.01)
		{
			fromY = Math.Round(fromY - half) + half;
			toY = fromY;
		}

		alongX = alongX / length;
		alongY = alongY / length;
		float past = m_fWidth * more;
		fromX -= alongX * past;
		fromY -= alongY * past;
		toX += alongX * past;
		toY += alongY * past;
		float sideX = -alongY * half;
		float sideY = alongX * half;

		array<float> corners = Open();
		corners.Insert(fromX + sideX);
		corners.Insert(fromY + sideY);
		corners.Insert(toX + sideX);
		corners.Insert(toY + sideY);
		corners.Insert(toX - sideX);
		corners.Insert(toY - sideY);
		corners.Insert(fromX - sideX);
		corners.Insert(fromY - sideY);
	}

	//------------------------------------------------------------------------------------------------
	//! \return where the corners of the next stroke go
	protected array<float> Open()
	{
		if (m_iStrokes >= MOST_STROKES)
		{
			if (m_iMeshes > 0)
				Close(m_aMeshes[m_iMeshes - 1]);

			if (m_iMeshes >= m_aMeshes.Count())
			{
				TriMeshDrawCommand added = new TriMeshDrawCommand();
				added.m_Vertices = {};
				added.m_Indices = {};
				m_aMeshes.Insert(added);
			}

			TriMeshDrawCommand mesh = m_aMeshes[m_iMeshes];
			mesh.m_iColor = m_iColor;
			mesh.m_Vertices.Clear();
			m_aCommands.Insert(mesh);
			m_iMeshes++;
			m_iStrokes = 0;
		}

		m_iStrokes++;
		return m_aMeshes[m_iMeshes - 1].m_Vertices;
	}

	//------------------------------------------------------------------------------------------------
	//! The triangles are the same for every stroke, so only what is missing or too much has to change
	protected void Close(notnull TriMeshDrawCommand mesh)
	{
		int strokes = mesh.m_Vertices.Count() / 8;
		int known = mesh.m_Indices.Count() / 6;
		if (known > strokes)
		{
			mesh.m_Indices.Resize(strokes * 6);
			return;
		}

		for (int i = known; i < strokes; i++)
		{
			int first = i * 4;
			mesh.m_Indices.Insert(first);
			mesh.m_Indices.Insert(first + 1);
			mesh.m_Indices.Insert(first + 2);
			mesh.m_Indices.Insert(first);
			mesh.m_Indices.Insert(first + 2);
			mesh.m_Indices.Insert(first + 3);
		}
	}
}
