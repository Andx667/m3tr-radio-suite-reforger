//! Power switch of an M3TRS radio. Unlike vanilla's SCR_RadioToggleUserAction it doesn't need the
//! radio inspected in the hands, so it works on manpacks and on radios lying on the ground.
//!
//! Only the server switches; it replicates the power to everyone. With M3TRS_RadioBootComponent
//! the radio boots before it comes on.
class M3TRS_RadioPowerAction : ScriptedUserAction
{
	protected BaseRadioComponent m_Radio;
	protected M3TRS_RadioBootComponent m_Boot;
	protected M3TRS_RadioBatteryComponent m_Battery;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Radio = BaseRadioComponent.Cast(pOwnerEntity.FindComponent(BaseRadioComponent));
		m_Boot = M3TRS_RadioBootComponent.Cast(pOwnerEntity.FindComponent(M3TRS_RadioBootComponent));
		m_Battery = M3TRS_RadioBatteryComponent.Cast(pOwnerEntity.FindComponent(M3TRS_RadioBatteryComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return m_Radio != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		// Switching off always works; switching on needs power
		if (!m_Battery || m_Radio.IsPowered() || IsBooting() || m_Battery.HasPower())
			return true;

		SetCannotPerformReason(m_Battery.GetNoPowerReason());
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Radio)
			return;

		// Read before the server switches (on a listen server it is the same machine)
		bool switchingOn = !m_Radio.IsPowered() && !IsBooting();

		if (Replication.IsServer())
		{
			if (m_Boot)
				m_Boot.TogglePower();
			else
				m_Radio.SetPower(!m_Radio.IsPowered());
		}

		if (pUserEntity && pUserEntity == SCR_PlayerController.GetLocalControlledEntity())
		{
			if (switchingOn)
				SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_ON);
			else
				SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_OFF);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsBooting()
	{
		return m_Boot && m_Boot.IsBooting();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_Radio)
			return false;

		if (IsBooting())
			outName = "Turn off (booting)";
		else if (m_Radio.IsPowered())
			outName = "#AR-UserAction_TurnOff";
		else
			outName = "#AR-UserAction_TurnOn";

		return true;
	}
}
