//! Guns, and all weapons that WCS has not made itself, take their trigger from the controls of the pilot's
//! character. While the fire lock has taken over the key, it works them here.
//! It also turns the eyes of the player at once to where they push the hat of a joystick, and back when they let it go.
modded class SCR_CharacterControllerComponent
{
	//! The trigger of WCS, and those of the game that WCS copies it to
	protected static const ref array<string> RIS_TRIGGERS = {"VehicleFire", "TurretFire", "HelicopterFire"};

	protected static const string RIS_LOOK_LEFT_ACTION = "RIS_LookLeft";
	protected static const string RIS_LOOK_RIGHT_ACTION = "RIS_LookRight";
	protected static const string RIS_LOOK_UP_ACTION = "RIS_LookUp";
	protected static const string RIS_LOOK_DOWN_ACTION = "RIS_LookDown";
	protected static const string RIS_LOOK_CONTEXT = "RIS_LookContext";

	//! Degrees to the side, and between that and ahead or behind, then up, and down to the instruments
	protected static const float RIS_ASIDE = 90;
	protected static const float RIS_BETWEEN = 45;
	protected static const float RIS_UPWARDS = 40;
	protected static const float RIS_DOWNWARDS = 35;

	//! True while the player holds the hat
	protected bool m_bRIS_Looks;

	//------------------------------------------------------------------------------------------------
	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		bool isMine = player && owner == SCR_PlayerController.GetLocalControlledEntity();
		if (isMine)
			RIS_Look();

		RIS_ETrigger trigger = RIS_Trigger.GetState();
		if (isMine && trigger != RIS_ETrigger.FREE)
		{
			float value;
			if (trigger == RIS_ETrigger.PRESSED)
				value = 1;

			foreach (string action : RIS_TRIGGERS)
			{
				am.SetActionValue(action, value);
			}
		}

		super.OnPrepareControls(owner, am, dt, player);
	}

	//------------------------------------------------------------------------------------------------
	//! The action of the game for looking ahead again (FreelookReset) sometimes forgets how high the player looks
	protected void RIS_Look()
	{
		InputManager input = GetGame().GetInputManager();
		input.ActivateContext(RIS_LOOK_CONTEXT);
		float side = input.GetActionValue(RIS_LOOK_RIGHT_ACTION) - input.GetActionValue(RIS_LOOK_LEFT_ACTION);
		float up = input.GetActionValue(RIS_LOOK_UP_ACTION) - input.GetActionValue(RIS_LOOK_DOWN_ACTION);
		bool looks = side != 0 || up != 0;
		vector angles;
		if (side != 0)
			angles[0] = (RIS_ASIDE - up * RIS_BETWEEN) * side;
		else if (up > 0)
			angles[1] = RIS_UPWARDS;
		else if (up < 0)
			angles[1] = -RIS_DOWNWARDS;

		if (looks || m_bRIS_Looks)
			GetInputContext().SetLookAtAngles(angles * Math.DEG2RAD);

		m_bRIS_Looks = looks;
	}
}
