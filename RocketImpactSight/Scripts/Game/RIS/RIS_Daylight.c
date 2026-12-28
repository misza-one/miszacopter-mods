//! How light it is outside, for the lamps of displays without a light sensor of their own.
class RIS_Daylight
{
	//! Hours between full night and full day, half of them before the sun comes up
	protected static const float DAWN = 1;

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
}
