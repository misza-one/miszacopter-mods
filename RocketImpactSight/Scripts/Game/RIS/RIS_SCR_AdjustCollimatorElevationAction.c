//! The knob used to raise the reticle of the helicopter's own sight. With the glass of the rocket sight in
//! its place it sets the range of the fixed net, so its name tells that range.
modded class SCR_AdjustCollimatorElevationAction
{
	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!RIS_Mi24Display.IsInUse() || !m_SightsComponent)
			return super.GetActionNameScript(outName);

		outName = string.Format("Sight range %1 m", RIS_ImpactSight.GetKnobRange(m_SightsComponent));
		return true;
	}
}
