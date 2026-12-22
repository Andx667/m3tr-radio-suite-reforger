//! Tunes the first transceiver of an M3TRS radio one step up or down. Unlike vanilla's
//! SCR_RadioTuningUserAction it doesn't need the radio inspected in the hands, so it works on
//! manpacks and on radios lying on the ground.
//!
//! Only the server tunes; it replicates the frequency to everyone.
class M3TRS_RadioTuneAction : ScriptedUserAction
{
	[Attribute("0", desc: "Tune up instead of down")]
	protected bool m_bTuneUp;

	protected BaseRadioComponent m_Radio;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Radio = BaseRadioComponent.Cast(pOwnerEntity.FindComponent(BaseRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return GetTransceiver() != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_Radio.IsPowered())
		{
			SetCannotPerformReason("Radio is off");
			return false;
		}

		if (GetTargetFrequency() < 0)
		{
			SetCannotPerformReason("End of band");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		BaseTransceiver transceiver = GetTransceiver();
		if (!transceiver)
			return;

		int target = GetTargetFrequency();

		if (Replication.IsServer() && target >= 0 && m_Radio.IsPowered())
			transceiver.SetFrequency(target);

		if (pUserEntity && pUserEntity == SCR_PlayerController.GetLocalControlledEntity())
		{
			if (target < 0)
				SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TUNE_ERROR);
			else if (m_bTuneUp)
				SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TUNE_UP);
			else
				SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TUNE_DOWN);
		}
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		int target = GetTargetFrequency();
		if (target < 0)
			return false;

		outName = WidgetManager.Translate("#AR-UserAction_TuneRadioToFrequency", target / 1000.0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseTransceiver GetTransceiver()
	{
		if (!m_Radio || m_Radio.TransceiversCount() == 0)
			return null;

		return m_Radio.GetTransceiver(0);
	}

	//------------------------------------------------------------------------------------------------
	//! Frequency one step up or down in kHz, -1 past the end of the band
	protected int GetTargetFrequency()
	{
		BaseTransceiver transceiver = GetTransceiver();
		if (!transceiver)
			return -1;

		int step = transceiver.GetFrequencyResolution();
		int target = transceiver.GetFrequency() - step;
		if (m_bTuneUp)
			target = transceiver.GetFrequency() + step;

		if (target < transceiver.GetMinFrequency() || target > transceiver.GetMaxFrequency())
			return -1;

		return target;
	}
}
