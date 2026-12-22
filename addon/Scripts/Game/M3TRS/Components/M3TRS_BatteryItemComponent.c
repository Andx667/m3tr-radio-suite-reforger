[ComponentEditorProps(category: "M3TRS", description: "Makes this item a radio battery with its own charge.")]
class M3TRS_BatteryItemComponentClass : ScriptComponentClass
{
}

//! A battery item for an M3TRS radio (M3TRS_RadioBatteryComponent). Carries its charge, so the
//! battery prefab must not be stackable.
class M3TRS_BatteryItemComponent : ScriptComponent
{
	//! Charge from 0 (empty) to 1 (full). Set on the server, replicated.
	[RplProp()]
	protected float m_fCharge = 1;

	//------------------------------------------------------------------------------------------------
	float GetCharge()
	{
		return m_fCharge;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only
	void SetCharge(float charge)
	{
		m_fCharge = Math.Clamp(charge, 0, 1);
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Charge of a battery entity, -1 if it has no battery component
	static float GetChargeOf(IEntity battery)
	{
		if (!battery)
			return -1;

		M3TRS_BatteryItemComponent component = M3TRS_BatteryItemComponent.Cast(battery.FindComponent(M3TRS_BatteryItemComponent));
		if (!component)
			return -1;

		return component.GetCharge();
	}

	//------------------------------------------------------------------------------------------------
	//! Charge as shown to players: whole percent, rounded down
	static string FormatCharge(float charge)
	{
		int percent = Math.Floor(charge * 100);
		return percent.ToString() + "%";
	}
}
