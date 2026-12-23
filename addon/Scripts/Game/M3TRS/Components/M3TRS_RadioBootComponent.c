[ComponentEditorProps(category: "M3TRS", description: "Boot delay of an M3TRS radio: after switching on it sends and receives only after the boot time.")]
class M3TRS_RadioBootComponentClass : ScriptComponentClass
{
}

//! Boot delay, like ACRE2's AN/PRC-152 and the Arma 3 M3TRS radios: a radio switched on boots for
//! m_fBootTime seconds before it comes on.
//!
//! Everything happens on the server, which replicates the radio's power and the booting state:
//! - M3TRS_RadioPowerAction calls TogglePower(): off if on or booting, otherwise it boots.
//! - Anything else that switches the radio on (scripts, other mods) is caught in OnPowerChanged:
//!   the radio goes off again and boots, one frame later.
//! A radio that spawns switched on doesn't boot.
class M3TRS_RadioBootComponent : ScriptComponent
{
	[Attribute("3", UIWidgets.EditBox, "Seconds after switching on before the radio sends and receives. 0: none", "0 60 0.1", category: "M3TRS")]
	protected float m_fBootTime;

	protected BaseRadioComponent m_Radio;

	//! True while the radio boots. Replicated, so every machine can show it.
	[RplProp()]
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
		GetGame().GetCallqueue().Remove(BootAfterSwitchedOn);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! True while the radio boots
	bool IsBooting()
	{
		return m_bBooting;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. The power switch: switches the radio off if it is on or booting, otherwise
	//! starts booting it.
	void TogglePower()
	{
		if (!m_Radio)
			return;

		if (m_Radio.IsPowered() || m_bBooting)
		{
			CancelBoot();
			SetPower(false);
			return;
		}

		StartBoot();
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Boots the radio, or switches it on if it has no boot time. Does nothing
	//! without power (M3TRS_RadioBatteryComponent).
	void StartBoot()
	{
		if (!HasPower())
			return;

		if (m_fBootTime <= 0)
		{
			SetPower(true);
			return;
		}

		if (m_bBooting)
			return;

		m_bBooting = true;
		Replication.BumpMe();
		GetGame().GetCallqueue().CallLater(FinishBoot, m_fBootTime * 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Stops booting; the radio stays off.
	void CancelBoot()
	{
		if (!m_bBooting)
			return;

		GetGame().GetCallqueue().Remove(FinishBoot);
		m_bBooting = false;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishBoot()
	{
		m_bBooting = false;
		Replication.BumpMe();
		if (HasPower())
			SetPower(true);
	}

	//------------------------------------------------------------------------------------------------
	//! False if the radio's battery is missing or empty
	protected bool HasPower()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;

		M3TRS_RadioBatteryComponent battery = M3TRS_RadioBatteryComponent.Cast(owner.FindComponent(M3TRS_RadioBatteryComponent));
		return !battery || battery.HasPower();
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
	protected void OnPowerChanged(bool powered)
	{
		UpdateLocalVonEntries(powered);

		if (m_bSwitching || !Replication.IsServer())
			return;

		// Switched by something other than TogglePower
		if (!powered)
		{
			CancelBoot();
			return;
		}

		// Not here: switching the power inside its own event is a recursive invoke, which the
		// engine refuses with a script exception
		if (m_fBootTime > 0)
			GetGame().GetCallqueue().CallLater(BootAfterSwitchedOn, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Something other than TogglePower switched the radio on: off again, and boot
	protected void BootAfterSwitchedOn()
	{
		// Switched off again in the meantime
		if (!m_Radio || !m_Radio.IsPowered())
			return;

		SetPower(false);
		StartBoot();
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
