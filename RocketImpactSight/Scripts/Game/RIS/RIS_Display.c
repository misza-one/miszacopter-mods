//! Shows the sight to the pilot. Every helicopter gets the display its real model aims with: the glass of
//! its sight, its head-up display or the helmet of the pilot. The real Mi-8, UH-1H and AH-6M have only a
//! plain mark to aim with and no computer, so they and all other helicopters get nothing.
class RIS_Display
{
	protected IEntity m_Vehicle;

	//------------------------------------------------------------------------------------------------
	//! \return null when this helicopter has nothing to show the sight on
	static RIS_Display Create(notnull IEntity vehicle)
	{
		RIS_Display display = new RIS_Mi24Display(vehicle);
		if (display.IsFitted())
			return display;

		display = new RIS_Ka52Display(vehicle);
		if (display.IsFitted())
			return display;

		display = new RIS_Ah1Display(vehicle);
		if (display.IsFitted())
			return display;

		display = new RIS_Ah64Display(vehicle);
		if (display.IsFitted())
			return display;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_Display(notnull IEntity vehicle)
	{
		m_Vehicle = vehicle;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the helicopter has what this display needs
	bool IsFitted()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] missing tells the pilot what is missing
	//! \return false when the pilot lacks something, then the whole sight is off
	bool IsReady(out string missing)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] eye where the player looks from
	//! \return true when that is the pilot's seat behind this display
	bool IsInFrontOf(vector eye)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame. IsInFrontOf has to be asked first.
	//! \param[in] eye where the player looks from
	void Show(vector eye, notnull RIS_SightState state)
	{
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when Show has drawn what the seeker of an infrared missile does, then nobody else has to
	bool HasSeeker()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Give the helicopter its own display back
	void Release()
	{
		Hide();
	}

	//------------------------------------------------------------------------------------------------
	//! \return brightness that suits the daylight, from 0 to 1
	float GetLight()
	{
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] middle metres when nobody has touched the knob, or when there is none
	//! \return metres the pilot has set with the knob on the sight
	float GetKnobRange(float middle)
	{
		return middle;
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres to the impact below which the fire lock holds the weapon back because it is too close
	float GetMinRange(bool isGun)
	{
		return 0;
	}
}
