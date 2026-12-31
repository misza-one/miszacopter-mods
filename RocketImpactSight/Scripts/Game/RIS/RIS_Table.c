//! Tables in one text, with a stroke between the entries. The game puts the first values of all static arrays of all mods into one
//! function, and that has a limit: with the 112 mods of a server it was nearly full, and one table too many means that nothing
//! compiles any more, neither there nor for its players. A text costs next to nothing there, and it is only taken apart when it
//! is needed.
class RIS_Table
{
	//------------------------------------------------------------------------------------------------
	static array<string> Split(string text)
	{
		array<string> entries = {};
		text.Split("|", entries, false);
		return entries;
	}

	//------------------------------------------------------------------------------------------------
	static array<float> SplitFloats(string text)
	{
		array<float> numbers = {};
		foreach (string entry : Split(text))
		{
			numbers.Insert(entry.ToFloat());
		}

		return numbers;
	}

	//------------------------------------------------------------------------------------------------
	static array<int> SplitInts(string text)
	{
		array<int> numbers = {};
		foreach (string entry : Split(text))
		{
			numbers.Insert(entry.ToInt());
		}

		return numbers;
	}

	//------------------------------------------------------------------------------------------------
	static array<vector> SplitVectors(string text)
	{
		array<vector> places = {};
		foreach (string entry : Split(text))
		{
			places.Insert(entry.ToVector());
		}

		return places;
	}
}
