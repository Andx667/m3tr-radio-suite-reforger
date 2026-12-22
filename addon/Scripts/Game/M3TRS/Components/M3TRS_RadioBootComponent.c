[ComponentEditorProps(category: "M3TRS", description: "Boot delay of an M3TRS radio: after switching on it sends and receives only after the boot time.")]
class M3TRS_RadioBootComponentClass : ScriptComponentClass
{
}

//! Boot delay, like ACRE2's AN/PRC-152 and the Arma 3 M3TRS radios: a radio switched on stays off
//! for m_fBootTime seconds, then comes on.
//!
//! The server keeps it off: when the radio's BaseRadioComponent reports that it was switched on,
//! the server switches it off again and back on after the boot time. Switching it on again while
//! it boots doesn't skip the wait. A radio that spawns switched on doesn't boot.
class M3TRS_RadioBootComponent : ScriptComponent
{
	[Attribute("3", UIWidgets.EditBox, "Seconds after switching on before the radio sends and receives. 0: none", "0 60 0.1", category: "M3TRS")]
	protected float m_fBootTime;

	protected BaseRadioComponent m_Radio;
	protected bool m_bBooting;
	//! True while this component switches the radio itself, so its own change isn't handled again
	protected bool m_bSwitching;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		m_Radio = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		if (m_Radio)
			m_Radio.m_OnPowerChanged.Insert(OnPowerChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_Radio)
			m_Radio.m_OnPowerChanged.Remove(OnPowerChanged);

		GetGame().GetCallqueue().Remove(FinishBoot);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! True while the radio boots (server only; clients see it as switched off)
	bool IsBooting()
	{
		return m_bBooting;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPowerChanged(bool powered)
	{
		UpdateLocalVonEntries(powered);

		if (!powered || m_bSwitching || m_fBootTime <= 0 || !Replication.IsServer())
			return;

		// Switched on: keep it off until the boot time is over
		SetPower(false);
		if (m_bBooting)
			return;

		m_bBooting = true;
		GetGame().GetCallqueue().CallLater(FinishBoot, m_fBootTime * 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishBoot()
	{
		m_bBooting = false;
		SetPower(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPower(bool powered)
	{
		if (!m_Radio)
			return;

		m_bSwitching = true;
		m_Radio.SetPower(powered);
		m_bSwitching = false;
	}

	//------------------------------------------------------------------------------------------------
	//! The local player's VoN menu entries of this radio follow its power, as SCR_RadioComponent's
	//! own toggle does: they stay unusable while the radio boots.
	protected void UpdateLocalVonEntries(bool powered)
	{
		PlayerController controller = GetGame().GetPlayerController();
		if (!controller || !m_Radio)
			return;

		SCR_VONController vonController = SCR_VONController.Cast(controller.FindComponent(SCR_VONController));
		if (!vonController)
			return;

		array<ref SCR_VONEntry> entries = {};
		vonController.GetVONEntries(entries);
		foreach (SCR_VONEntry entry : entries)
		{
			SCR_VONEntryRadio radioEntry = SCR_VONEntryRadio.Cast(entry);
			if (radioEntry && radioEntry.GetTransceiver() && radioEntry.GetTransceiver().GetRadio() == m_Radio)
				entry.SetUsable(powered);
		}
	}
}
