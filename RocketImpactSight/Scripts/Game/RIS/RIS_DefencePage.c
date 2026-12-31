//! Where missiles were fired from, and what is left against them.
class RIS_DefencePage : RIS_ScreenPage
{
	protected static const int SECTORS = 8;
	protected static const float SECTOR = 45;

	//! Seconds for one flash
	protected static const float FLASH = 0.4;

	//! Flares below which the number becomes yellow
	protected static const int FEW_FLARES = 32;

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return DEFENCE;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		float s = m_fPixels;
		float x = 0.5 * s;
		float y = m_fHeight * 0.5;
		AddArc(x, y, 0.2 * s, 0, 360, GREEN);
		for (int i = 0; i < SECTORS; i++)
		{
			AddRay(x, y, (i + 0.5) * SECTOR, 0.2 * s, 0.225 * s, GREEN);
		}

		// The helicopter from above, with its two wings
		AddLine({x, y - 0.075 * s, x + 0.014 * s, y - 0.045 * s, x + 0.01 * s, y + 0.075 * s, x - 0.01 * s, y + 0.075 * s, x - 0.014 * s, y - 0.045 * s}, WHITE, true);
		AddLine({x - 0.05 * s, y + 0.005 * s, x + 0.05 * s, y + 0.005 * s}, WHITE);
		AddLine({x - 0.025 * s, y + 0.07 * s, x + 0.025 * s, y + 0.07 * s}, WHITE);

		bool isFlash = Math.Mod(state.m_fTime, FLASH) < FLASH * 0.5;
		bool isIncoming = state.m_Defence.IsIncoming();
		foreach (int k, int sector : state.m_Defence.m_aSectors)
		{
			vector color = YELLOW;
			if (state.m_Defence.m_aIncoming[k])
				color = RED;

			if (color == YELLOW || isFlash)
				AddSector(x, y, sector * SECTOR, color);
		}

		// A missile comes, and nobody tells from where
		if (isIncoming && isFlash && !state.m_Defence.m_aIncoming.Contains(true))
		{
			for (int n = 0; n < SECTORS; n++)
			{
				AddSector(x, y, n * SECTOR, RED);
			}
		}

		// Where a missile comes from, its red sign is enough
		foreach (int radar : state.m_Defence.m_aRadars)
		{
			if (!state.m_Defence.m_aSectors.Contains(radar))
				AddSector(x, y, radar * SECTOR, YELLOW);
		}

		float left = 0.075 * s;
		float top = 0.12 * s;
		if (isIncoming)
			Write("PAKETA", left, top, LETTER, RED, -1);
		else if (state.m_Defence.IsAttacked())
			Write("nyCK", left, top, LETTER, YELLOW, -1);
		else if (state.m_Defence.IsTracked())
			Write("Oblyq", left, top, LETTER, YELLOW, -1);

		// Which radar it is
		foreach (int n, string name : state.m_Defence.m_aRadarNames)
		{
			Write(name, s - left, top + n * 0.06 * s, LETTER, YELLOW, 1);
		}

		// The words on the switch of the real one: whether flares go out by themselves
		bool isAutomatic;
		if (state.m_Defence.GetAutomatic(isAutomatic))
		{
			string word = "PyqH";
			vector color = YELLOW;
			if (isAutomatic)
			{
				word = "ABT";
				color = GREEN;
			}

			Write(word, s - left, m_fHeight - 0.085 * s, LETTER, color, 1);
		}

		int flares = state.m_Defence.GetFlares();
		if (flares < 0)
			return;

		vector amount = GREEN;
		if (flares == 0)
			amount = RED;
		else if (flares < FEW_FLARES)
			amount = YELLOW;

		Write("lTc", left, m_fHeight - 0.085 * s, LETTER, WHITE, -1);
		Write(flares.ToString(), left + 0.13 * s, m_fHeight - 0.085 * s, LETTER, amount, -1);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddSector(float x, float y, float middle, vector color)
	{
		array<float> corners = {};
		for (int i = -2; i <= 2; i++)
		{
			AddCorner(x, y, middle + i * 10, 0.235 * m_fPixels, corners);
		}

		for (int k = 2; k >= -2; k--)
		{
			AddCorner(x, y, middle + k * 10, 0.27 * m_fPixels, corners);
		}

		// An arc is hollow on one side, so it is made of simple pieces
		for (int piece = 0; piece < 4; piece++)
		{
			int near = piece * 2;
			int far = 18 - near;
			AddArea({corners[near], corners[near + 1], corners[near + 2], corners[near + 3], corners[far - 2], corners[far - 1], corners[far], corners[far + 1]}, color);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddCorner(float x, float y, float angle, float radius, notnull array<float> corners)
	{
		corners.Insert(x + Math.Sin(angle * Math.DEG2RAD) * radius);
		corners.Insert(y - Math.Cos(angle * Math.DEG2RAD) * radius);
	}
}
