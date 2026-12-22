//! Mission settings of the M3TR Radio Suite, the Reforger counterpart of the Arma 3 mod's CBA
//! settings. Set per mission in the mission header (the server config's "missionHeader" or the
//! scenario's .conf):
//!
//!     "m_M3TRS_Settings": { "m_bBatteries": 1, "m_fBatteryLifeScale": 0.5 }
//!
//! Read on the server. Components that clients need a setting for replicate it themselves
//! (M3TRS_RadioBatteryComponent).
[BaseContainerProps()]
class M3TRS_Settings
{
	[Attribute("0", desc: "Radios run on batteries that drain, and batteries can be swapped. Off: radios work without a battery")]
	protected bool m_bBatteries;

	[Attribute("1", desc: "Battery life as a multiple of the real one (MR3000P 10 h, M3TR 12 h). 0.5: half as long", params: "0.01 10 0.01")]
	protected float m_fBatteryLifeScale;

	protected static ref M3TRS_Settings s_Defaults;

	//------------------------------------------------------------------------------------------------
	//! Settings of the running mission, or the defaults if its header sets none
	static M3TRS_Settings Get()
	{
		SCR_MissionHeader header = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());
		if (header && header.m_M3TRS_Settings)
			return header.m_M3TRS_Settings;

		// Made with new, so the attribute defaults don't apply: the getters fall back themselves
		if (!s_Defaults)
			s_Defaults = new M3TRS_Settings();

		return s_Defaults;
	}

	//------------------------------------------------------------------------------------------------
	bool AreBatteriesEnabled()
	{
		return m_bBatteries;
	}

	//------------------------------------------------------------------------------------------------
	float GetBatteryLifeScale()
	{
		if (m_fBatteryLifeScale <= 0)
			return 1;

		return m_fBatteryLifeScale;
	}
}

modded class SCR_MissionHeader
{
	[Attribute(desc: "M3TR Radio Suite settings", category: "M3TRS")]
	ref M3TRS_Settings m_M3TRS_Settings;
}
