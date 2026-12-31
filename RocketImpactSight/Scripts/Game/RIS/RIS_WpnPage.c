//! The weapons page (WPN): the helicopter from above with what hangs under its wings, full of colour what the trigger fires. ARM
//! stands there while something is selected that is not empty, because the game has no switch for it. QTY is how many leave with
//! one pull of the trigger, as WCS fires them. LOCK is the fire lock of this mod, an addition.
class RIS_WpnPage : RIS_Ah64Page
{
	protected static const int WARNINGS_BUTTON = RIS_Ah64Frame.UPPER + 1;
	protected static const int LOCK_BUTTON = RIS_Ah64Frame.RIGHT + 3;

	//! Middle of the helicopter, and from there to the two places under a wing
	protected static const float X = 503;
	protected static const float INNER = 139.5;
	protected static const float OUTER = 237.5;
	protected static const float TIPS = 306;

	//! Parts of the prefabs, their short names on the real display, and whether they are missiles (1), those against aircraft (2),
	//! or rockets (0). The last two missiles the real AH-64D does not carry.
	protected static const string PARTS = "AGM114|AIM9|AIM92|AGM65|M151|M229|M255|M257|M264|M156|M274";
	protected static ref array<string> s_aParts;
	protected static const string SHORT = "L|9|S|65|6PD|6PD|6FL|6IL|6SK|6WP|6TP";
	protected static ref array<string> s_aShort;
	protected static const string KINDS = "1|2|2|1|0|0|0|0|0|0|0";
	protected static ref array<int> s_aKinds;
	protected static const string KIND_WORDS = "RKT|MSL|ATA";
	protected static ref array<string> s_aKindWords;
	protected static const vector BLACK_INK = "0 0 0";

	//! Seconds between two looks at what is selected
	protected static const float INTERVAL = 0.2;

	protected ref RIS_Stores m_Stores;
	protected ref RIS_WcsLink m_Weapons = new RIS_WcsLink();
	protected ref RIS_SightState m_Selection = new RIS_SightState();

	//! What the player on this seat has selected: that of the pilot above, or that of the gunner
	protected RIS_SightState m_Shown;
	protected float m_fNext;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetParts()
	{
		if (!s_aParts)
			s_aParts = RIS_Table.Split(PARTS);

		return s_aParts;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetShort()
	{
		if (!s_aShort)
			s_aShort = RIS_Table.Split(SHORT);

		return s_aShort;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<int> GetKinds()
	{
		if (!s_aKinds)
			s_aKinds = RIS_Table.SplitInts(KINDS);

		return s_aKinds;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetKindWords()
	{
		if (!s_aKindWords)
			s_aKindWords = RIS_Table.Split(KIND_WORDS);

		return s_aKindWords;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_WpnPage(notnull IEntity vehicle)
	{
		m_Stores = new RIS_Stores(vehicle);
		m_Weapons.Scan(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	override int GetNumber()
	{
		return WEAPONS;
	}

	//------------------------------------------------------------------------------------------------
	override int GetCalledPage(int button)
	{
		if (button == WARNINGS_BUTTON)
			return DEFENCE;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	override string GetHint(int button)
	{
		if (button != LOCK_BUTTON)
			return string.Empty;

		if (RIS_Trigger.IsLockChosen())
			return "Fire Lock: Off";

		return "Fire Lock: On";
	}

	//------------------------------------------------------------------------------------------------
	override void Press(int button)
	{
		if (button == LOCK_BUTTON)
			RIS_Trigger.SwitchLock();
	}

	//------------------------------------------------------------------------------------------------
	override void Update(notnull RIS_ScreenState state)
	{
		m_Stores.Update(state.m_fTime);
		if (state.m_fTime < m_fNext && m_fNext < state.m_fTime + INTERVAL * 2)
			return;

		m_fNext = state.m_fTime + INTERVAL;
		m_Weapons.ReadSelection(m_Selection);
	}

	//------------------------------------------------------------------------------------------------
	//! \return number in PARTS, -1 for something unknown
	protected static int FindPart(ResourceName prefab)
	{
		string name = FilePath.StripPath(prefab);
		int found = -1;
		foreach (int i, string part : GetParts())
		{
			// AIM92 has AIM9 in it, the longer one counts
			if (name.Contains(part) && (found < 0 || part.Length() > GetParts()[found].Length()))
				found = i;
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the kind of weapon as the pages call it
	static string GetKindWord(ResourceName prefab)
	{
		return GetKindWords()[GetKind(prefab)];
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] rounds how many are left
	//! \return what is selected as the pages call it, the gun as well, empty when that is nothing
	static string GetWeaponWord(notnull RIS_SightState selected, out int rounds)
	{
		if (!selected.m_sProjectile.IsEmpty())
		{
			rounds = Math.Max(selected.m_iRounds, 0);
			return GetKindWord(selected.m_sProjectile);
		}

		if (!selected.m_Weapon || selected.m_Weapon.m_sPrefab.IsEmpty())
			return string.Empty;

		rounds = Math.Max(selected.m_Weapon.m_iRounds, 0);
		return "GUN";
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetShort(ResourceName prefab)
	{
		int part = FindPart(prefab);
		if (part < 0)
			return "RKT";

		return GetShort()[part];
	}

	//------------------------------------------------------------------------------------------------
	//! \return number in KIND_WORDS
	protected static int GetKind(ResourceName prefab)
	{
		int part = FindPart(prefab);
		if (part < 0)
			return 0;

		return GetKinds()[part];
	}

	//------------------------------------------------------------------------------------------------
	override protected void Draw(notnull RIS_ScreenState state)
	{
		Box(0, 0, 1000, 1000, vector.Zero, true);
		m_Shown = m_Selection;
		if (state.m_bIsGunner && state.m_Selected)
			m_Shown = state.m_Selected;

		DrawWords(state);
		DrawBody(state);
		DrawStation(RIS_Stores.OUTER_LEFT, X - OUTER);
		DrawStation(RIS_Stores.INNER_LEFT, X - INNER);
		DrawStation(RIS_Stores.INNER_RIGHT, X + INNER);
		DrawStation(RIS_Stores.OUTER_RIGHT, X + OUTER);
		DrawTip(RIS_Stores.LEFT_TIP, X - TIPS);
		DrawTip(RIS_Stores.RIGHT_TIP, X + TIPS);
		DrawInventory();
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawWords(notnull RIS_ScreenState state)
	{
		Leads("CHAN", 226, UPPER, DIM);
		Leads("ASE", 334, UPPER, BRIGHT);
		Leads("CODE", 551, UPPER, DIM);
		Leads("COORD", 660, UPPER, DIM);
		Leads("UTIL", 768, UPPER, DIM);
		if (state.m_bIsGunner)
		{
			DrawPair("SIGHT", "TADS", 251, 100, 391, 198, BRIGHT, 26);
			DrawPair("ACQ", "FXD", 614, 100, 752, 198, BRIGHT, 26);
		}
		else
		{
			DrawPair("SIGHT", "HMD", 251, 100, 391, 198, BRIGHT, 26);
			DrawPair("ACQ", "TADS", 614, 100, 752, 198, BRIGHT, 26);
		}

		DrawPair("LST", "A", 253, 226, 363, 308, DIM, 22);
		DrawPair("LRFD", "A", 642, 226, 750, 308, DIM, 22);
		int rounds;
		string weapon = GetWeaponWord(m_Shown, rounds);
		bool isGun = m_Shown.m_sProjectile.IsEmpty();
		bool isArmed = !weapon.IsEmpty() && rounds > 0;
		if (isArmed)
			DrawArmed();
		else
			DrawSafe();

		string quantity = "-";
		if (isGun)
			quantity = "-";
		else if (isArmed && m_Shown.m_iShots > 0)
			quantity = m_Shown.m_iShots.ToString();
		else if (isArmed)
			quantity = "1";

		if (isArmed && !isGun && m_Shown.m_eFireMode == RIS_EFireMode.ALL)
			quantity = "ALL";

		Choice("QTY", quantity, 972, 220, BRIGHT, 1);

		// What the player has chosen, dim while it holds nothing back: with missiles, and without the helmet
		vector lit = DIM;
		if (state.m_Selected && (state.m_Selected.m_bHasLock || state.m_bIsGunner && isGun))
			lit = BRIGHT;

		string lock = "OFF";
		if (RIS_Trigger.IsLockChosen())
			lock = "ON";

		Choice("LOCK", lock, 972, 417, lit, 1);

		Choice("LRFD", "FIRST", 972, 634, DIM, 1);
		Choice("ACQ", "TADS", 972, 743, DIM, 1);
		Boxed("WPN", 184, UNDER - 2, BRIGHT);
		Cursor();
		if (weapon.IsEmpty())
			return;

		Boxed(weapon, 684, UNDER - 2, BRIGHT);
		Box(650, UNDER + 20, 718, UNDER + 30, BRIGHT, true);
		Text("MANRNG", 802, UNDER - 34, 22, BRIGHT);
		Boxed("A", 809, UNDER + 2, BRIGHT);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawPair(string word, string chosen, float left, float top, float right, float bottom, vector color, float height)
	{
		Window(left, top, right, bottom, color, vector.Zero, 13);
		float x = (left + right) * 0.5;
		float y = (top + bottom) * 0.5;
		Text(word, x, y - height * 0.72, height, color);
		Text(chosen, x, y + height * 0.72, height, color);
	}

	//------------------------------------------------------------------------------------------------
	//! Black squares on yellow all around
	protected void DrawArmed()
	{
		Window(431, 92, 577, 196, AMBER, AMBER, 16);
		for (int i = 0; i < 4; i++)
		{
			float x = 444 + i * 34;
			Box(x, 98, x + 18, 116, BLACK_INK, true);
			Box(x, 172, x + 18, 190, BLACK_INK, true);
		}

		for (int k = 0; k < 2; k++)
		{
			float y = 122 + k * 26;
			Box(437, y, 455, y + 18, BLACK_INK, true);
			Box(553, y, 571, y + 18, BLACK_INK, true);
		}

		Text("ARM", 504, 144, 34, BLACK_INK, 0, 6);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawSafe()
	{
		Window(431, 92, 577, 196, BRIGHT, BRIGHT, 16);
		Text("SAFE", 504, 144, 34, BLACK_INK, 0, 6);
	}

	//------------------------------------------------------------------------------------------------
	//! The helicopter from above with its gun, and behind it the flares
	protected void DrawBody(notnull RIS_ScreenState state)
	{
		Stroke({420, 470, 420, 290, 432, 252, 462, 240, 474, 218, 532, 218, 544, 240, 574, 252, 586, 290, 586, 470}, BRIGHT, 4);
		Stroke({420, 578, 420, 767, 586, 767, 586, 578}, BRIGHT, 4);
		if (m_Stores.m_iShells >= 0)
		{
			Box(494, 238, 512, 258, BRIGHT);
			Stroke({497, 258, 497, 318}, BRIGHT);
			Stroke({509, 258, 509, 318}, BRIGHT);
			Box(481, 318, 526, 382, BRIGHT);
			bool isGun = m_Shown.m_sProjectile.IsEmpty() && m_Shown.m_Weapon && m_Stores.m_iShells > 0;
			vector ink = BRIGHT;
			if (isGun)
				ink = BLACK_INK;

			Box(439, 382, 567, 442, BRIGHT, isGun);
			Text(m_Stores.m_iShells.ToString(), X, 412, 34, ink);
		}

		int flares = state.m_Defence.GetFlares();
		if (flares < 0)
			return;

		Window(439, 614, 567, 754, BRIGHT, vector.Zero, 15);
		Text("FLARE", X, 640, MIDDLE, BRIGHT);
		Text(flares.ToString(), X, 682, 33, BRIGHT);
		bool isAutomatic;
		if (!state.m_Defence.GetAutomatic(isAutomatic) || !isAutomatic)
			return;

		Box(460, 711, 546, 743, AMBER, true);
		Text("AUTO", X, 727, 22, BLACK_INK, 0, 4.2);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] x middle of that place
	protected void DrawStation(int number, float x)
	{
		RIS_Station station = m_Stores.GetStation(number);
		if (station.m_iMost == 0)
			return;

		bool isSelected = station.m_sPrefab == m_Shown.m_sProjectile;
		if (GetKind(station.m_sPrefab) == 0)
		{
			DrawPod(station, x, isSelected);
			return;
		}

		// Two and two on the launcher for four, a single one in the middle. The upper ones go first.
		if (station.m_iMost == 1)
		{
			DrawMissile(x, 446, GetShort(station.m_sPrefab), station.m_iCount > 0, isSelected);
			return;
		}

		for (int i = 0; i < Math.Min(station.m_iMost, 4); i++)
		{
			float side = -21.5;
			if (i % 2 == 1)
				side = 21.5;

			float top = 512;
			if (i > 1)
				top = 376;

			DrawMissile(x + side, top, GetShort(station.m_sPrefab), i < station.m_iCount, isSelected);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The small missiles at the tip of a wing, one sign with their number
	protected void DrawTip(int number, float x)
	{
		RIS_Station station = m_Stores.GetStation(number);
		if (station.m_iMost == 0)
			return;

		DrawMissile(x, 446, GetShort(station.m_sPrefab), station.m_iCount > 0, station.m_sPrefab == m_Shown.m_sProjectile);
		vector color = BRIGHT;
		if (station.m_iCount == 0)
			color = DIM;

		Text(station.m_iCount.ToString(), x, 590, MIDDLE, color);
	}

	//------------------------------------------------------------------------------------------------
	//! A pod with rockets, dim when it is empty
	protected void DrawPod(notnull RIS_Station station, float x, bool isSelected)
	{
		vector color = BRIGHT;
		vector ink = BRIGHT;
		if (station.m_iCount == 0)
		{
			color = DIM;
			ink = DIM;
		}
		else if (isSelected)
		{
			ink = BLACK_INK;
		}

		float left = x - 39.5;
		float right = x + 39.5;
		Box(left, 416, right, 608, color, isSelected && station.m_iCount > 0, 4);
		for (int i = 0; i < 5; i++)
		{
			Circle(left + 8 + i * 15.75, 416, 8, color, 0, 0, 360, true);
		}

		Text(GetShort(station.m_sPrefab), x, 490, MIDDLE, ink, 0, 5.4);
		Text(station.m_iCount.ToString(), x, 536, MIDDLE, ink, 0, 5);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] top of its nose
	protected void DrawMissile(float x, float top, string word, bool isThere, bool isSelected)
	{
		vector color = BRIGHT;
		if (!isThere)
			color = DIM;

		array<float> body = {
			x - 19, top + 122, x - 19, top + 20, x - 12, top + 5, x, top, x + 12, top + 5, x + 19, top + 20, x + 19, top + 122
		};
		if (isThere && isSelected)
		{
			Fill(body, color);
			Text(word, x, top + 76, MIDDLE, BLACK_INK, 0, 5);
			return;
		}

		Stroke(body, color, THIN, true);
		if (!isThere)
			return;

		Stroke({x - 19, top + 22, x + 19, top + 22}, color, 3);
		Stroke({x - 19, top + 34, x + 19, top + 34}, color, 3);
		Text(word, x, top + 76, MIDDLE, color);
	}

	//------------------------------------------------------------------------------------------------
	//! On the left all that is there, each kind once
	protected void DrawInventory()
	{
		Stroke({8, 143, 118, 143, 118, 340}, BRIGHT);
		Stroke({118, 560, 118, 740, 18, 740}, BRIGHT);
		string word = "INVENTORY";
		for (int i = 0; i < word.Length(); i++)
		{
			Text(word[i], 122, 354 + i * 24, 19, BRIGHT);
		}

		array<ResourceName> known = {};
		for (int number = 0; number < RIS_Stores.COUNT; number++)
		{
			RIS_Station station = m_Stores.GetStation(number);
			if (station.m_iMost == 0 || known.Contains(station.m_sPrefab))
				continue;

			float y = 220 + known.Count() * 108.6;
			known.Insert(station.m_sPrefab);
			vector color = BRIGHT;
			int left = m_Stores.CountAll(station.m_sPrefab);
			if (left == 0)
				color = DIM;

			Box(18, y - 34, 92, y + 34, color);
			Text(GetShort(station.m_sPrefab), 55, y - 14, 24, color);
			Text(left.ToString(), 55, y + 16, 24, color);
		}
	}
}
