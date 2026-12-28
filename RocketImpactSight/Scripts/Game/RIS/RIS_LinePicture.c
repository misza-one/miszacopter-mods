//! A picture made of lines and of letters made of lines.
class RIS_LinePicture : Managed
{
	//! Colours of what the crew has marked
	protected static const vector HOSTILE = "255 40 30";
	protected static const vector OWN = "40 150 255";
	protected static const vector UNKNOWN = "215 90 255";

	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};

	//! Pixels that all sizes are parts of, and the width of a line in pixels
	protected float m_fPixels;
	protected float m_fLine = 1;

	//! What is left of the colours, from 0 to 1
	protected float m_fLight = 1;

	//------------------------------------------------------------------------------------------------
	//! \param[in] size half an edge in pixels
	protected void AddSquare(float x, float y, float size, vector color)
	{
		AddLine({x - size, y - size, x + size, y - size, x + size, y + size, x - size, y + size}, color, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y lower corner of the word
	//! \param[in] align -1 when x is the left end of the word, 0 its middle, 1 its right end
	protected void Write(string word, float x, float y, float size, vector color, int align)
	{
		float height = size * m_fPixels;
		x -= RIS_Strokes.GetWidth(word, height) * (align + 1) * 0.5;

		array<float> ends = {};
		RIS_Strokes.Write(word, 0, 0, height, ends);
		for (int i = 0; i + 3 < ends.Count(); i += 4)
		{
			AddLine({x + ends[i], y - ends[i + 1], x + ends[i + 2], y - ends[i + 3]}, color);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddLine(notnull array<float> corners, vector color, bool closed = false)
	{
		int red = color[0] * m_fLight;
		int green = color[1] * m_fLight;
		int blue = color[2] * m_fLight;
		LineDrawCommand line = new LineDrawCommand();
		line.m_Vertices = corners;
		line.m_iColor = 0xFF000000 | red << 16 | green << 8 | blue;
		line.m_fWidth = m_fLine;
		line.m_bShouldEnclose = closed;
		m_aCommands.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	//! \return for example 1.6 for 1580 metres
	protected static string GetKilometres(float metres)
	{
		int tenths = Math.Round(metres * 0.01);
		string whole = (tenths / 10).ToString();
		string rest = (tenths % 10).ToString();
		return whole + "." + rest;
	}

	//------------------------------------------------------------------------------------------------
	//! \return seconds, and from the first minute on whole minutes, in the letters of RIS_Strokes
	static string GetAge(float seconds)
	{
		int minutes = Math.Floor(seconds / 60);
		if (minutes > 0)
			return minutes.ToString() + " MiH";

		int rest = Math.Floor(Math.Max(seconds, 0));
		return rest.ToString() + " CEK";
	}

	//------------------------------------------------------------------------------------------------
	//! \return the word for a mark in the letters of RIS_Strokes, empty without one
	static string GetMarkWord(RIS_EMark mark)
	{
		switch (mark)
		{
			case RIS_EMark.UNKNOWN: return "HEi3B";
			case RIS_EMark.HOSTILE: return "qyxOj";
			case RIS_EMark.OWN: return "CBOj";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] otherwise colour of what has no mark
	protected vector GetMarkColor(RIS_EMark mark, vector otherwise)
	{
		switch (mark)
		{
			case RIS_EMark.UNKNOWN: return UNKNOWN;
			case RIS_EMark.HOSTILE: return HOSTILE;
			case RIS_EMark.OWN: return OWN;
		}

		return otherwise;
	}
}
