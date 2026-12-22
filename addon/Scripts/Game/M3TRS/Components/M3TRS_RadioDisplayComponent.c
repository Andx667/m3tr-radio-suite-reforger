[ComponentEditorProps(category: "M3TRS", description: "Live display of an M3TRS radio: its LCD drawn onto the model while the local player holds it.")]
class M3TRS_RadioDisplayComponentClass : ScriptComponentClass
{
}

//! Field on the display: widget name and its box as fractions of the glass (x, y, width, height),
//! as LCD_POS in the Arma 3 mod's radio dialogs
class M3TRS_DisplayField
{
	string m_sName;
	float m_fX, m_fY, m_fW, m_fH;

	//------------------------------------------------------------------------------------------------
	void M3TRS_DisplayField(string name, float x, float y, float w, float h)
	{
		m_sName = name;
		m_fX = x;
		m_fY = y;
		m_fW = w;
		m_fH = h;
	}
}

//! The radio's LCD, drawn onto the model with a render target (as vanilla's ballistic table,
//! SCR_DataDisplayGadgetComponent): the model has a copy of its display faces with a material
//! whose colour map is "$rendertarget" and whose opacity follows m_iOpacityMapId. While the local
//! player holds the radio, a layout with an RTTextureWidget is attached to the entity and redrawn
//! whenever what it shows changes; otherwise the copy is transparent and the printed display of
//! the model's texture shows.
//!
//! Only on machines with a screen, only for the local player's own radio in hand. Shows the home
//! screen as the Arma 3 mod's (common/fnc_menuHome.sqf): RX/TX, OWN with the radio's number,
//! CH "M" (frequency set by hand, as the real radio's manual mode, since the port has no presets),
//! the frequency of the first transceiver, battery bars (blinking when low), PWR (LO without an
//! antenna); booting and off states. SIG stays NO (Reforger doesn't tell a radio it receives),
//! SEC NO, SQ OFF (no encryption or tone squelch in Reforger).
class M3TRS_RadioDisplayComponent : ScriptComponent
{
	protected static const float REFRESH_INTERVAL = 0.2;
	//! Below this charge the battery blinks (Arma 3 mod: BATTERY_LOW)
	protected static const float BATTERY_LOW = 0.1;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Display layout: RTTextureWidget RTTexture0 with the fields", "layout", category: "M3TRS")]
	protected ResourceName m_sLayout;

	[Attribute("512 300 0", desc: "Size of the render target in the layout (pixels; x y)", category: "M3TRS")]
	protected vector m_vTextureSize;

	[Attribute("0.018 0.07 0", desc: "Top left of the glass on the display texture (fractions; x y)", category: "M3TRS")]
	protected vector m_vGlassMin;

	[Attribute("0.988 0.988 0", desc: "Bottom right of the glass on the display texture (fractions; x y)", category: "M3TRS")]
	protected vector m_vGlassMax;

	[Attribute("5W", desc: "Transmit power shown on the display", category: "M3TRS")]
	protected string m_sPowerText;

	//! Read by the display material (Refs "M3TRS_RadioDisplayComponent.m_iOpacityMapId"):
	//! 1 shows the render target, 0 hides it
	int m_iOpacityMapId;

	protected ref array<ref M3TRS_DisplayField> m_aFields;
	protected SCR_GadgetComponent m_Gadget;
	protected BaseRadioComponent m_Radio;
	protected M3TRS_RadioBootComponent m_Boot;
	protected M3TRS_RadioBatteryComponent m_Battery;
	protected M3TRS_RadioAntennaComponent m_Antenna;

	protected Widget m_wRoot;
	protected RTTextureWidget m_wRenderTarget;
	protected float m_fRefreshIn;
	//! What the display shows, to redraw only on a change
	protected string m_sShown;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		// No screen, nothing to draw
		if (System.IsConsoleApp())
			return;

		m_Gadget = SCR_GadgetComponent.Cast(owner.FindComponent(SCR_GadgetComponent));
		m_Radio = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		m_Boot = M3TRS_RadioBootComponent.Cast(owner.FindComponent(M3TRS_RadioBootComponent));
		m_Battery = M3TRS_RadioBatteryComponent.Cast(owner.FindComponent(M3TRS_RadioBatteryComponent));
		m_Antenna = M3TRS_RadioAntennaComponent.Cast(owner.FindComponent(M3TRS_RadioAntennaComponent));
		if (!m_Gadget || !m_Radio || m_sLayout.IsEmpty())
			return;

		// The MR3000P's home screen (Arma 3 mod: mr3000p/RscRadioDialog.hpp)
		m_aFields = {
			new M3TRS_DisplayField("Mode", 0.03, 0.02, 0.1, 0.13),
			new M3TRS_DisplayField("RxTx", 0.36, 0.02, 0.15, 0.13),
			new M3TRS_DisplayField("Own", 0.6, 0.02, 0.37, 0.13),
			new M3TRS_DisplayField("ChannelLabel", 0.03, 0.16, 0.12, 0.12),
			new M3TRS_DisplayField("FrequencyLabel", 0.3, 0.16, 0.45, 0.12),
			new M3TRS_DisplayField("Unit", 0.78, 0.16, 0.19, 0.12),
			new M3TRS_DisplayField("Channel", 0.02, 0.29, 0.21, 0.32),
			new M3TRS_DisplayField("Modulation", 0.23, 0.29, 0.1, 0.15),
			new M3TRS_DisplayField("Frequency", 0.33, 0.31, 0.65, 0.28),
			new M3TRS_DisplayField("Rule", 0.03, 0.645, 0.94, 0.012),
			new M3TRS_DisplayField("Battery1", 0.04, 0.72, 0.035, 0.11),
			new M3TRS_DisplayField("Battery2", 0.085, 0.72, 0.035, 0.11),
			new M3TRS_DisplayField("Battery3", 0.13, 0.72, 0.035, 0.11),
			new M3TRS_DisplayField("Battery4", 0.175, 0.72, 0.035, 0.11),
			new M3TRS_DisplayField("Signal", 0.27, 0.71, 0.17, 0.13),
			new M3TRS_DisplayField("Secure", 0.45, 0.71, 0.17, 0.13),
			new M3TRS_DisplayField("Squelch", 0.62, 0.71, 0.15, 0.13),
			new M3TRS_DisplayField("Power", 0.78, 0.71, 0.19, 0.13),
			new M3TRS_DisplayField("BatteryLabel", 0.03, 0.85, 0.2, 0.13),
			new M3TRS_DisplayField("SignalLabel", 0.27, 0.85, 0.17, 0.13),
			new M3TRS_DisplayField("SecureLabel", 0.45, 0.85, 0.17, 0.13),
			new M3TRS_DisplayField("SquelchLabel", 0.62, 0.85, 0.15, 0.13),
			new M3TRS_DisplayField("PowerLabel", 0.78, 0.85, 0.19, 0.13),
			new M3TRS_DisplayField("Message", 0.03, 0.3, 0.94, 0.3)
		};

		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		bool show = ShouldShow(owner);
		if (show && !m_wRoot)
			CreateDisplay(owner);
		else if (!show && m_wRoot)
			ClearDisplay(owner);

		if (!m_wRoot)
			return;

		m_fRefreshIn -= timeSlice;
		if (m_fRefreshIn > 0)
			return;

		m_fRefreshIn = REFRESH_INTERVAL;
		Redraw();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(StopRendering);
		ClearDisplay(owner);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! In the local player's hand
	protected bool ShouldShow(IEntity owner)
	{
		if (!m_Gadget || m_Gadget.GetMode() != EGadgetMode.IN_HAND)
			return false;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		return player && owner.GetRootParent() == player;
	}

	//------------------------------------------------------------------------------------------------
	protected void CreateDisplay(IEntity owner)
	{
		m_wRoot = GetGame().GetWorkspace().CreateWidgets(m_sLayout);
		if (!m_wRoot)
			return;

		m_wRenderTarget = RTTextureWidget.Cast(m_wRoot.FindAnyWidget("RTTexture0"));
		if (!m_wRenderTarget)
		{
			Print("[M3TRS] " + m_sLayout + " has no RTTextureWidget RTTexture0", LogLevel.WARNING);
			m_wRoot.RemoveFromHierarchy();
			m_wRoot = null;
			return;
		}

		PlaceFields();
		SetText("Own", "OWN:" + GetOwnNumber(owner));
		SetText("Channel", "M");
		m_wRenderTarget.SetRenderTarget(owner);
		m_wRenderTarget.SetEnabled(false);
		m_iOpacityMapId = 1;
		m_sShown = string.Empty;
		m_fRefreshIn = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearDisplay(IEntity owner)
	{
		m_iOpacityMapId = 0;

		if (m_wRenderTarget && owner && !owner.IsDeleted())
			m_wRenderTarget.RemoveRenderTarget(owner);

		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();

		m_wRoot = null;
		m_wRenderTarget = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Positions and font sizes of the fields from their boxes on the glass
	protected void PlaceFields()
	{
		float width = m_vTextureSize[0];
		float height = m_vTextureSize[1];
		float left = m_vGlassMin[0] * width;
		float top = m_vGlassMin[1] * height;
		float glassWidth = (m_vGlassMax[0] - m_vGlassMin[0]) * width;
		float glassHeight = (m_vGlassMax[1] - m_vGlassMin[1]) * height;

		foreach (M3TRS_DisplayField field : m_aFields)
		{
			Widget widget = m_wRoot.FindAnyWidget(field.m_sName);
			if (!widget)
				continue;

			float h = field.m_fH * glassHeight;
			FrameSlot.SetPos(widget, left + field.m_fX * glassWidth, top + field.m_fY * glassHeight);
			FrameSlot.SetSize(widget, field.m_fW * glassWidth, h);

			TextWidget text = TextWidget.Cast(widget);
			if (text)
				text.SetExactFontSize(h * 0.95);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Draws the current state if it changed
	protected void Redraw()
	{
		string state = "off";
		if (m_Boot && m_Boot.IsBooting())
			state = "boot";
		else if (m_Radio.IsPowered())
			state = "on";

		string rxTx = "RX";
		if (state == "on" && IsLocalPlayerTransmitting())
			rxTx = "TX";

		string frequency = GetFrequencyText();
		int bars = GetBatteryBars();
		string power = m_sPowerText;
		if (m_Antenna && !m_Antenna.HasAntenna())
			power = "LO";

		string shown = string.Format("%1|%2|%3|%4|%5", state, rxTx, frequency, bars, power);
		if (shown == m_sShown)
			return;

		m_sShown = shown;

		ImageWidget background = ImageWidget.Cast(m_wRoot.FindAnyWidget("Background"));
		if (background)
		{
			if (state == "off")
				background.SetColor(Color.FromRGBA(92, 102, 94, 255));
			else
				background.SetColor(Color.FromRGBA(179, 199, 194, 255));
		}

		Widget content = m_wRoot.FindAnyWidget("Content");
		if (content)
			content.SetVisible(state != "off");

		bool home = state == "on";
		foreach (M3TRS_DisplayField field : m_aFields)
		{
			Widget widget = m_wRoot.FindAnyWidget(field.m_sName);
			if (widget)
				widget.SetVisible(home == (field.m_sName != "Message"));
		}

		SetText("Message", "M3TR");
		SetText("RxTx", rxTx);
		SetText("Frequency", frequency);
		SetText("Power", power);
		for (int i = 1; i <= 4; i++)
		{
			Widget bar = m_wRoot.FindAnyWidget("Battery" + i);
			if (bar && home)
				bar.SetVisible(i <= bars);
		}

		// Render the changed texture once
		m_wRenderTarget.SetEnabled(true);
		GetGame().GetCallqueue().CallLater(StopRendering, 100);
	}

	//------------------------------------------------------------------------------------------------
	//! The texture keeps its last frame; rendering stops until the next change
	protected void StopRendering()
	{
		if (m_wRenderTarget)
			m_wRenderTarget.SetEnabled(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetText(string name, string value)
	{
		TextWidget text = TextWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (text)
			text.SetText(value);
	}

	//------------------------------------------------------------------------------------------------
	//! Frequency of the first transceiver in MHz with three decimals ("148.950")
	protected string GetFrequencyText()
	{
		if (m_Radio.TransceiversCount() == 0 || !m_Radio.GetTransceiver(0))
			return "---.---";

		int kHz = m_Radio.GetTransceiver(0).GetFrequency();
		string decimals = (kHz % 1000).ToString();
		while (decimals.Length() < 3)
			decimals = "0" + decimals;

		return (kHz / 1000).ToString() + "." + decimals;
	}

	//------------------------------------------------------------------------------------------------
	//! Battery bars 0 to 4; full without batteries enabled
	protected int GetBatteryBars()
	{
		if (!m_Battery || !m_Battery.IsEnabled())
			return 4;

		float charge = m_Battery.GetCharge();
		if (charge <= 0)
			return 0;

		// Low: blinks once a second
		if (charge < BATTERY_LOW && System.GetTickCount() % 1000 < 500)
			return 0;

		return Math.Clamp(Math.Ceil(charge * 4), 1, 4);
	}

	//------------------------------------------------------------------------------------------------
	//! Two digits that stay the same for this radio on every machine (from its replication ID), as
	//! the Arma 3 mod's number from the ACRE2 radio ID
	protected string GetOwnNumber(IEntity owner)
	{
		RplComponent rpl = RplComponent.Cast(owner.FindComponent(RplComponent));
		if (!rpl)
			return "00";

		RplId id = Replication.FindItemId(rpl);
		if (!id.IsValid())
			return "00";

		int number = Math.AbsInt(id.AsString().Hash()) % 100;
		if (number < 10)
			return "0" + number.ToString();

		return number.ToString();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLocalPlayerTransmitting()
	{
		PlayerController controller = GetGame().GetPlayerController();
		if (!controller)
			return false;

		SCR_VONController vonController = SCR_VONController.Cast(controller.FindComponent(SCR_VONController));
		if (!vonController)
			return false;

		SCR_VoNComponent von = vonController.GetVONComponent();
		if (!von || !von.IsTransmitingRadio())
			return false;

		BaseTransceiver transceiver = von.GetTransmitRadio();
		return transceiver && transceiver.GetRadio() == m_Radio;
	}
}
