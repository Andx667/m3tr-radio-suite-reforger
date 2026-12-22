//! Mission settings of the M3TR Radio Suite, the Reforger counterpart of the Arma 3 mod's CBA
//! settings. Set per mission in the mission header (the server config's "missionHeader" or the
//! scenario's .conf):
//!
//!     "m_M3TRS_Settings": { }
//!
//! Placeholder: no settings yet. Batteries (on/off, battery life, rack charge time) come here.
[BaseContainerProps()]
class M3TRS_Settings
{
	protected static ref M3TRS_Settings s_Defaults;

	//------------------------------------------------------------------------------------------------
	//! Settings of the running mission, or the defaults if its header sets none
	static M3TRS_Settings Get()
	{
		SCR_MissionHeader header = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());
		if (header && header.m_M3TRS_Settings)
			return header.m_M3TRS_Settings;

		if (!s_Defaults)
			s_Defaults = new M3TRS_Settings();

		return s_Defaults;
	}
}

modded class SCR_MissionHeader
{
	[Attribute(desc: "M3TR Radio Suite settings", category: "M3TRS")]
	ref M3TRS_Settings m_M3TRS_Settings;
}
