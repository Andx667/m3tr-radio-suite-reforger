//! Reports radio transmissions to the server for battery drain (M3TRS_RadioBatteryComponent).
//!
//! Only the transmitting player's machine knows that it transmits and on which radio
//! (SCR_VoNComponent). The local player controller checks it every frame and sends the
//! transmitting time on a radio with a battery to the server about once a second, through its own
//! RPC: the player controller is the one entity the player's machine owns for sure.
modded class SCR_PlayerController
{
	protected static const float M3TRS_REPORT_INTERVAL = 1;

	protected RplId m_M3TRS_TransmitRadio = RplId.Invalid();
	protected float m_fM3TRS_TransmitTime;

	//------------------------------------------------------------------------------------------------
	override void OnUpdate(float timeSlice)
	{
		super.OnUpdate(timeSlice);

		if (m_bIsLocalPlayerController)
			M3TRS_UpdateTransmitTime(timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	protected void M3TRS_UpdateTransmitTime(float timeSlice)
	{
		RplId radio = M3TRS_GetTransmittingBatteryRadio();
		if (radio != m_M3TRS_TransmitRadio)
		{
			M3TRS_ReportTransmitTime();
			m_M3TRS_TransmitRadio = radio;
		}

		if (radio == RplId.Invalid())
			return;

		m_fM3TRS_TransmitTime += timeSlice;
		if (m_fM3TRS_TransmitTime >= M3TRS_REPORT_INTERVAL)
			M3TRS_ReportTransmitTime();
	}

	//------------------------------------------------------------------------------------------------
	//! Replication id of the radio the local player transmits on, if it has a battery
	protected RplId M3TRS_GetTransmittingBatteryRadio()
	{
		SCR_VONController vonController = SCR_VONController.Cast(FindComponent(SCR_VONController));
		if (!vonController)
			return RplId.Invalid();

		SCR_VoNComponent von = vonController.GetVONComponent();
		if (!von || !von.IsTransmitingRadio())
			return RplId.Invalid();

		BaseTransceiver transceiver = von.GetTransmitRadio();
		if (!transceiver || !transceiver.GetRadio())
			return RplId.Invalid();

		IEntity radio = transceiver.GetRadio().GetOwner();
		if (!radio || !radio.FindComponent(M3TRS_RadioBatteryComponent))
			return RplId.Invalid();

		RplComponent rpl = RplComponent.Cast(radio.FindComponent(RplComponent));
		if (!rpl)
			return RplId.Invalid();

		return rpl.Id();
	}

	//------------------------------------------------------------------------------------------------
	protected void M3TRS_ReportTransmitTime()
	{
		if (m_fM3TRS_TransmitTime > 0 && m_M3TRS_TransmitRadio != RplId.Invalid())
			Rpc(M3TRS_RpcAsk_TransmitTime, m_M3TRS_TransmitRadio, m_fM3TRS_TransmitTime);

		m_fM3TRS_TransmitTime = 0;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void M3TRS_RpcAsk_TransmitTime(RplId radioId, float seconds)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(radioId));
		if (!rpl)
			return;

		IEntity radio = rpl.GetEntity();
		if (!radio)
			return;

		M3TRS_RadioBatteryComponent battery = M3TRS_RadioBatteryComponent.Cast(radio.FindComponent(M3TRS_RadioBatteryComponent));
		if (battery)
			battery.AddTransmitTime(seconds);
	}
}
