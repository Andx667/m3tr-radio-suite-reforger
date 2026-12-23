//! Dev project only (never published): play mode in the World Editor runs without a mission
//! header, so the settings come from the test mission's header (Missions/M3TRS_Test.conf: batteries
//! on, life x0.01, MR3000P empty after 6 minutes, M3TR after 7), read here.
//! Don't mod M3TRS_Settings itself for this: the config reader then no longer reads it from headers.
modded class M3TRS_SettingsFallback
{
	protected static const string TEST_MISSION = "{CBC1DA7154B308A7}Missions/M3TRS_Test.conf";

	//------------------------------------------------------------------------------------------------
	override M3TRS_Settings Get()
	{
		// Autotest run with batteries off (M3TRS_AutoTest)
		if (System.IsCLIParam("m3trsNoBatteries"))
			return super.Get();

		SCR_MissionHeader header = SCR_MissionHeader.Cast(MissionHeader.ReadMissionHeader(TEST_MISSION));
		if (!header)
			return super.Get();

		return header.m_M3TRS_Settings;
	}
}
