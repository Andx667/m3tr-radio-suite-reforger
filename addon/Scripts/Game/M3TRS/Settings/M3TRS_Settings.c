//! Mission settings of the M3TR Radio Suite, the Reforger counterpart of the Arma 3 mod's CBA
//! settings. Set per mission in the mission header (the server config's "missionHeader" or the
//! scenario's .conf):
//!
//!     "m_M3TRS_Settings": { "m_bBatteries": 1, "m_fBatteryLifeScale": 0.5 }
//!
//! Read on the server. Components that clients need a setting for replicate it themselves
//! (M3TRS_RadioBatteryComponent).
//! Don't mod this class: a modded config class with a constructor is no longer read from configs
//! ("Unknown keyword/data" for the header's m_M3TRS_Settings). To supply settings another way, mod
//! M3TRS_SettingsFallback.
[BaseContainerProps()]
class M3TRS_Settings
{
	[Attribute("0", desc: "Radios run on batteries that drain, and batteries can be swapped. Off: radios work without a battery")]
	protected bool m_bBatteries;

	[Attribute("1", desc: "Battery life as a multiple of the real one (MR3000P 10 h, M3TR 12 h). 0.5: half as long", params: "0.01 10 0.01")]
	protected float m_fBatteryLifeScale;

	protected static ref M3TRS_Settings s_Defaults;
	protected static ref M3TRS_Settings s_Fallback;
	//! Mission header the settings were last looked up for, as text: a pointer to the header
	//! would keep the engine resource alive across a script reload
	protected static string s_sHeader;
	protected static bool s_bLookedUp;

	//------------------------------------------------------------------------------------------------
	//! Settings of the running mission: from its header, else from M3TRS_SettingsFallback (e.g.
	//! Workbench play mode, which runs without a mission header), else the defaults
	static M3TRS_Settings Get()
	{
		SCR_MissionHeader header = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());
		if (header && header.m_M3TRS_Settings)
		{
			LookedUp(header, header.m_M3TRS_Settings, "mission header");
			return header.m_M3TRS_Settings;
		}

		// Once per mission (statics outlive Workbench play sessions, but not a script reload)
		string headerText = string.Format("%1", header);
		if (!s_bLookedUp || headerText != s_sHeader)
		{
			M3TRS_SettingsFallback fallback = new M3TRS_SettingsFallback();
			s_Fallback = fallback.Get();
		}

		if (s_Fallback)
		{
			LookedUp(header, s_Fallback, "fallback (M3TRS_SettingsFallback)");
			return s_Fallback;
		}

		// Made with new, so the attribute defaults don't apply: the getters fall back themselves
		if (!s_Defaults)
			s_Defaults = new M3TRS_Settings();

		LookedUp(header, s_Defaults, "defaults");
		return s_Defaults;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs where the settings come from, the first time for each mission header
	protected static void LookedUp(SCR_MissionHeader header, notnull M3TRS_Settings settings, string source)
	{
		string headerText = string.Format("%1", header);
		if (s_bLookedUp && headerText == s_sHeader)
			return;

		s_bLookedUp = true;
		s_sHeader = headerText;
		Print(string.Format("[M3TRS] Settings from %1: batteries %2, battery life x%3", source, settings.AreBatteriesEnabled(), settings.GetBatteryLifeScale()), LogLevel.NORMAL);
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

//! Settings for a mission without M3TRS settings in its header. Mod this class and override Get to
//! supply them another way (the dev project reads its test mission's header with it, since
//! Workbench play mode has no mission header). Asked once per mission.
class M3TRS_SettingsFallback
{
	//------------------------------------------------------------------------------------------------
	//! \return settings to use, or null for the defaults
	M3TRS_Settings Get()
	{
		return null;
	}
}
