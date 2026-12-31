//! What the sight adds to the picture of the gunner's camera of the AH-64D (TADS), the same as in that of the Ka-52 but in English:
//! corners around what the radar has found, a closed square around the target of the gunner, one with PLT around that of the pilot,
//! and an arrow to it at the edge. FIRE under the middle means that the shells would hit, which the real one does not tell. The
//! words of the fire lock stand where WCS says why the weapon does not fire (RIS_InhibitText).
class RIS_TadsSight : RIS_GunnerSight
{
	protected static const string TADS_APERTURE = "TADSVideoAperture";

	//! Where the lines begin, as parts of the picture: under the word for the sensor
	protected static const float LINES_LEFT = 0.0625;
	protected static const float LINES_TOP = 0.34;

	//------------------------------------------------------------------------------------------------
	override protected void AddLock(notnull RIS_GunLayer layer, notnull RIS_GunnerLock lock)
	{
		if (layer.IsReady())
			Write("FIRE", m_fMiddleX, m_fMiddleY + FIRE_PLACE * m_fPixels, NAME, WRITING, 0);
	}

	//------------------------------------------------------------------------------------------------
	override protected Widget FindAperture(notnull WorkspaceWidget workspace)
	{
		return workspace.FindAnyWidget(TADS_APERTURE);
	}

	//------------------------------------------------------------------------------------------------
	//! Its instruments stand in the picture itself
	override protected void PlaceCanvas()
	{
		FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);
		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);
	}

	//------------------------------------------------------------------------------------------------
	override protected void GetLines(out float left, out float top)
	{
		left = LINES_LEFT * m_fWidth;
		top = LINES_TOP * m_fPixels;
	}

	//------------------------------------------------------------------------------------------------
	override protected string GetSourceName(notnull RIS_Radar radar)
	{
		bool isSeen;
		return radar.GetTargetWord(isSeen);
	}

	//------------------------------------------------------------------------------------------------
	//! Who looks through this camera is the gunner, so the other one is the pilot
	override protected string GetOtherName(notnull RIS_Radar radar)
	{
		return "PLT";
	}

	//------------------------------------------------------------------------------------------------
	override protected string GetTargetAge(notnull RIS_Radar radar)
	{
		float age = radar.GetAimSeconds();
		if (age < 0)
			return string.Empty;

		int minutes = Math.Floor(age / 60);
		if (minutes > 0)
			return minutes.ToString() + " MIN";

		int seconds = Math.Floor(age);
		return seconds.ToString() + " SEC";
	}

	//------------------------------------------------------------------------------------------------
	override protected string GetMarkName(RIS_EMark mark)
	{
		switch (mark)
		{
			case RIS_EMark.UNKNOWN: return "UNKNOWN";
			case RIS_EMark.HOSTILE: return "HOSTILE";
			case RIS_EMark.OWN: return "OWN";
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	override protected float GetWidth(string word, float height)
	{
		return RIS_LatinStrokes.GetWidth(word, height);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Write(string word, float x, float y, float size, vector color, int align)
	{
		float height = size * m_fPixels;
		x -= RIS_LatinStrokes.GetWidth(word, height) * (align + 1) * 0.5;
		array<ref array<float>> strokes = RIS_LatinStrokes.Write(word, x, y, height);
		foreach (array<float> stroke : strokes)
		{
			AddLine(stroke, color);
		}
	}
}
