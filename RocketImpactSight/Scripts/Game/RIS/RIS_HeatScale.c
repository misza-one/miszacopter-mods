//! The greys for a picture of heat with a fixed range of temperatures. The ground is warm in the sun and cool without it, so there is a
//! scale for every step from night over a day without sun to full sun (sources/ah64/heat_scale.py), so small that nobody sees one.
class RIS_HeatScale
{
	//! Each scale is one row of the picture, with some in the colour of its sky before it
	protected static const string ROW = "TempConversionTexRowIndex";
	protected static const int ROWS_BEFORE = 3;

	//! Steps from night to a day without sun, and as many from there to full sun
	protected static const int HALF = 120;

	//! In the shadow of a cloud everything is as cool as without sun, beside it as warm as the sun makes it. So much of the way to full sun
	//! lies the scale that shows both (SOME_SUN of heat_scale.py).
	protected static const float GAPS = 0.25;

	protected ref Material m_Effect;
	protected ref RIS_HeatLevel m_Level = new RIS_HeatLevel(GAPS);
	protected int m_iStep = -1;

	//------------------------------------------------------------------------------------------------
	//! \param[in] effect the picture of heat with these rows
	void RIS_HeatScale(ResourceName effect)
	{
		m_Effect = Material.GetOrLoadMaterial(effect, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the picture is on a screen
	void Update(notnull RIS_ScreenState state)
	{
		int step = Math.Round(m_Level.Get(state.m_Vehicle, state.m_fTime) * HALF);
		if (step == m_iStep || !m_Effect)
			return;

		m_iStep = step;
		m_Effect.SetParam(ROW, ROWS_BEFORE + (ROWS_BEFORE + 1) * step);
	}
}
