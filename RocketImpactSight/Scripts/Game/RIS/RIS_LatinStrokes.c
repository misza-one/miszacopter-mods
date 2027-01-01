//! Letters made of straight strokes as on the displays of American helicopters. RIS_Strokes has the Russian ones.
class RIS_LatinStrokes
{
	//! Every letter lies on a grid of 4 by 6. Each pair of digits is a corner, to the right and up, and a blank lifts the pen.
	protected static const float GRID_WIDTH = 4;
	protected static const float GRID_HEIGHT = 6;

	//! Room for one letter on that grid, and for a dot or two
	protected static const float STEP = 5.5;
	protected static const float DOT_STEP = 2.6;

	//! The small o stands for the sign of a degree
	protected static const string LETTERS = "0123456789+-.%ABCDEFGHIJKLMNOPQRSTUVWXYZ/:o=";
	protected static const string SHAPES = "103041453616050110 0145|152620 1030|05163645440040|05163645443313 334241301001|30360242|460603334241301001|"
		+ "4536160501103041423303|064610|130405163645443313 1302011030414233|0110304145361605041343|0343 2125|0343|1011|"
		+ "0046 0506 4041|0004264440 0242|000636454433 0333 3342413000|4536160501103041|00062644422000|46060040 0333|"
		+ "460600 0333|45361605011030414323|0006 4046 0343|1030 2026 1636|3641301001 1646|0006 4602 1340|060040|"
		+ "0006234640|00064046|103041453616050110|00063645443303|103041453616050110 2240|00063645443303 2340|"
		+ "453616050413334241301001|0646 2620|060110304146|062046|0600234046|0046 0640|0623 4623 2320|06460040|0046|"
		+ "1112 1415|0516253605|0242 0444";
	protected static ref array<string> s_aShapes;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetShapes()
	{
		if (!s_aShapes)
			s_aShapes = RIS_Table.Split(SHAPES);

		return s_aShapes;
	}

	//------------------------------------------------------------------------------------------------
	protected static float GetStep(string letter)
	{
		if (letter == "." || letter == ":")
			return DOT_STEP;

		return STEP;
	}

	//------------------------------------------------------------------------------------------------
	//! \return from the beginning of this letter to that of the next one, when a letter is 6 high
	static float GetRoom(string letter)
	{
		return GetStep(letter);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false for a word with a letter there is no shape for
	static bool CanWrite(string text)
	{
		for (int i = 0, count = text.Length(); i < count; i++)
		{
			if (text[i] != " " && LETTERS.IndexOf(text[i]) < 0)
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] height height of a letter
	//! \return width of the whole word
	static float GetWidth(string text, float height)
	{
		float width = GRID_WIDTH - STEP;
		for (int i = 0, count = text.Length(); i < count; i++)
		{
			width += GetStep(text[i]);
		}

		return width * height / GRID_HEIGHT;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y lower left corner of the word, y counts downwards
	//! \param[in] height height of a letter
	//! \return the corners of every stroke
	static array<ref array<float>> Write(string text, float x, float y, float height)
	{
		array<ref array<float>> strokes = {};
		float scale = height / GRID_HEIGHT;
		for (int i = 0, count = text.Length(); i < count; i++)
		{
			string letter = text[i];
			int number = LETTERS.IndexOf(letter);
			if (number >= 0)
			{
				array<string> lines = {};
				GetShapes()[number].Split(" ", lines, true);
				foreach (string line : lines)
				{
					array<float> corners = {};
					for (int k = 0; k + 1 < line.Length(); k += 2)
					{
						corners.Insert(x + line[k].ToFloat() * scale);
						corners.Insert(y - line[k + 1].ToFloat() * scale);
					}

					strokes.Insert(corners);
				}
			}

			x += GetStep(letter) * scale;
		}

		return strokes;
	}
}
