//! How light it is outside, for the lamps of displays without a light sensor of their own, and how much the sun warms everything.
class RIS_Daylight
{
	//! Hours between full night and full day, half of them before the sun comes up
	protected static const float DAWN = 1;

	//! Sine of the height of the sun at noon in summer. A low sun warms the ground less than at noon, but what stands upright just as
	//! much. This power of its height lies between the two, tried on pictures of heat from sunrise to sunset.
	protected static const float NOON = 0.81;
	protected static const float WARMING = 0.3;

	//! What the game calls overcast: 0 for a clear sky, 1 for one with clouds and gaps, 2 when no sun comes through
	protected static const float COVERED = 2;

	//! The weather changes gradually from a clear sky to one with clouds, and so much of the way the first shadows come
	protected static const float SHADOWS = 0.4;

	//------------------------------------------------------------------------------------------------
	//! \return from 0 at night to 1 by day
	static float Get(notnull BaseWorld world)
	{
		ChimeraWorld chimera = ChimeraWorld.CastFrom(world);
		if (!chimera)
			return 1;

		TimeAndWeatherManagerEntity manager = chimera.GetTimeAndWeatherManager();
		float up, down;
		if (!manager || !manager.GetSunriseHour(up) || !manager.GetSunsetHour(down))
			return 1;

		float hour = manager.GetTimeOfTheDay();
		return Math.Clamp(Math.Min(hour - up, down - hour) / DAWN + 0.5, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place above which the clouds count
	//! \param[in] gaps the most it is under clouds with gaps, where the shadow of a cloud can lie anywhere: the game does not tell where
	//! \return how much the sun warms everything, from 0 without it to 1 at noon
	static float GetSun(notnull BaseWorld world, vector place, float gaps = 1)
	{
		ChimeraWorld chimera = ChimeraWorld.CastFrom(world);
		if (!chimera || !chimera.GetTimeAndWeatherManager())
			return 1;

		TimeAndWeatherManagerEntity manager = chimera.GetTimeAndWeatherManager();
		vector sun, moon;
		float phase;
		manager.GetCurrentSunMoonDirAndPhase(sun, moon, phase);
		float height = Math.Clamp(-sun[1] / NOON, 0, 1);
		float warmth = Math.Pow(height, WARMING);
		LocalWeatherSituation weather = new LocalWeatherSituation();
		if (height == 0 || !manager.TryGetCompleteLocalWeather(weather, 0, place))
			return warmth;

		float clouds = weather.GetOvercast();
		float some = Math.Min(warmth, gaps);
		if (clouds < SHADOWS)
			return Math.Lerp(warmth, some, Math.Max(clouds, 0) / SHADOWS);

		return some * Math.Clamp(COVERED - clouds, 0, 1);
	}
}
