[ComponentEditorProps(category: "M3TRS", description: "Hides the radio's antenna, GPS antenna and battery models while the radio is in an inventory slot (worn or stored).")]
class M3TRS_HideAttachmentsInSlotComponentClass : ScriptComponentClass
{
}

//! For backpack radios. Worn, the radio shows its worn model on the character, but its child
//! entities (antenna, GPS antenna, battery) would stay at their offsets from the item and float beside the
//! soldier. With this component they are hidden while the radio is in any inventory slot and shown
//! again (if fitted) when it is dropped.
class M3TRS_HideAttachmentsInSlotComponent : ScriptComponent
{
	protected InventoryItemComponent m_Item;
	//! Set from the slot change event's new slot, not read back from the item during the event
	protected bool m_bInSlot;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		m_Item = InventoryItemComponent.Cast(owner.FindComponent(InventoryItemComponent));
		if (m_Item)
		{
			m_bInSlot = m_Item.GetParentSlot() != null;
			m_Item.m_OnParentSlotChangedInvoker.Insert(OnParentSlotChanged);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_Item)
			m_Item.m_OnParentSlotChangedInvoker.Remove(OnParentSlotChanged);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! True if the entity has this component and is in an inventory slot
	static bool ShouldHide(notnull IEntity owner)
	{
		M3TRS_HideAttachmentsInSlotComponent component = M3TRS_HideAttachmentsInSlotComponent.Cast(owner.FindComponent(M3TRS_HideAttachmentsInSlotComponent));
		return component && component.m_bInSlot;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnParentSlotChanged(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		m_bInSlot = newSlot != null;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		M3TRS_RadioAntennaComponent antenna = M3TRS_RadioAntennaComponent.Cast(owner.FindComponent(M3TRS_RadioAntennaComponent));
		if (antenna)
			antenna.UpdateVisuals();

		M3TRS_GpsComponent gps = M3TRS_GpsComponent.Cast(owner.FindComponent(M3TRS_GpsComponent));
		if (gps)
			gps.UpdateVisuals();

		M3TRS_RadioBatteryComponent battery = M3TRS_RadioBatteryComponent.Cast(owner.FindComponent(M3TRS_RadioBatteryComponent));
		if (battery)
			battery.UpdateVisuals();
	}
}
