//! Letters made of straight strokes, like on a head-up display.
class RIS_Strokes
{
	//! Every letter lies on a grid of 4 by 6. Each pair of digits is a corner, to the right and up, and a
	//! blank lifts the pen.
	protected static const float GRID_WIDTH = 4;
	protected static const float GRID_HEIGHT = 6;

	//! Room for one letter on that grid, and for a dot or two
	protected static const float STEP = 5.6;
	protected static const float DOT_STEP = 2.4;

	//! The Russian letters that look like no Latin one: p for the small р, y for У, q for Ч, i for И, g for Г,
	//! l for Л, n for П, z for Я, d for Д, b for Б, c for Ц, s for Ь, w for Ш, j for Й, x for Ж
	protected static const string LETTERS = "0123456789+-.%ABCDEFGHIKLMNOPRSTUVXYpyqiglnzdbcsw/:jx";
	protected static const string SHAPES = "103041453616050110|152620 1030|05163645440040|05163645443313 334241301001|30360242|460603334241301001|"
		+ "4536160501103041423303|064610|130405163645443313 1302011030414233|0110304145361605041343|0343 2125|0343|1011|"
		+ "0046 0506 4041|0004264440 0242|000636454433 0333 3342413000|4536160501103041|00062644422000|46060040 0333|"
		+ "460600 0333|45361605011030414323|0006 4046 0343|1030 2026 1636|0006 4602 1340|060040|0006234640|00064046|"
		+ "103041453616050110|00063645443303|00063645443303 2340|453616050413334241301001|0646 2620|060110304146|062046|"
		+ "0046 0640|0623 4623 2320|00043443423101|06041343 4641301001|06041343 4046|06004640|000646|00164640|00064640|"
		+ "4046160503134342 1300|0001414001 113646 4146 3616|4606003041423303|06014146 4140|06003041423303|06004046 2026|"
		+ "0046|1112 1415|06004640 1737|0046 0640 2026";
	protected static ref array<string> s_aShapes;

	protected static ref array<ref array<float>> s_aLetters;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetShapes()
	{
		if (!s_aShapes)
			s_aShapes = RIS_Table.Split(SHAPES);

		return s_aShapes;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] height height of a letter
	//! \return width of the whole word
	static float GetWidth(string text, float height)
	{
		float width = GRID_WIDTH - STEP;
		for (int i = 0; i < text.Length(); i++)
		{
			if (text[i] == "." || text[i] == ":")
				width += DOT_STEP;
			else
				width += STEP;
		}

		return width * height / GRID_HEIGHT;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x,y lower left corner of the word
	//! \param[in] height height of a letter
	//! \param[out] ends gets both ends of every stroke
	//! \return where the next letter would begin
	static float Write(string text, float x, float y, float height, notnull array<float> ends)
	{
		if (!s_aLetters)
			ReadShapes();

		float scale = height / GRID_HEIGHT;
		for (int i = 0; i < text.Length(); i++)
		{
			string letter = text[i];
			int number = LETTERS.IndexOf(letter);
			if (number >= 0)
			{
				array<float> strokes = s_aLetters[number];
				for (int k = 0, count = strokes.Count(); k < count; k += 2)
				{
					ends.Insert(x + strokes[k] * scale);
					ends.Insert(y + strokes[k + 1] * scale);
				}
			}

			if (letter == "." || letter == ":")
				x += DOT_STEP * scale;
			else
				x += STEP * scale;
		}

		return x;
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadShapes()
	{
		s_aLetters = {};
		foreach (string shape : GetShapes())
		{
			array<float> strokes = {};
			array<string> lines = {};
			shape.Split(" ", lines, true);
			foreach (string line : lines)
			{
				for (int i = 0; i + 3 < line.Length(); i += 2)
				{
					strokes.Insert(line[i].ToFloat());
					strokes.Insert(line[i + 1].ToFloat());
					strokes.Insert(line[i + 2].ToFloat());
					strokes.Insert(line[i + 3].ToFloat());
				}
			}

			s_aLetters.Insert(strokes);
		}
	}
}
