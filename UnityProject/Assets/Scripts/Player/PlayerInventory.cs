using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;
using TillDie.Equipment;
using UnityEngine;

namespace TillDie.Player
{
    /// <summary>
    /// Holds the four equipped items. Items are built from the loadout at session start, parented to
    /// the hand, and only the selected one is visible and powered.
    /// </summary>
    public sealed class PlayerInventory
    {
        public PlayerRig Owner;
        public readonly EquipmentItem[] Slots = new EquipmentItem[4];
        public int ActiveSlot = -1;

        public EquipmentItem Active
        {
            get { return ActiveSlot >= 0 && ActiveSlot < Slots.Length ? Slots[ActiveSlot] : null; }
        }

        public void Bind(PlayerRig owner)
        {
            Owner = owner;
        }

        public void Build(List<EquipmentId> loadout)
        {
            for (int i = 0; i < Slots.Length; i++)
            {
                if (Slots[i] != null)
                {
                    Object.Destroy(Slots[i].gameObject);
                    Slots[i] = null;
                }
            }

            for (int i = 0; i < Slots.Length; i++)
            {
                if (loadout == null || i >= loadout.Count) continue;
                EquipmentItem item = EquipmentFactory.Create(loadout[i], Owner, i);
                Slots[i] = item;
            }

            Select(Slots[0] != null ? 0 : -1);
        }

        public void Select(int slot)
        {
            if (slot < 0 || slot >= Slots.Length)
            {
                for (int i = 0; i < Slots.Length; i++)
                {
                    if (Slots[i] != null) Slots[i].SetEquipped(false);
                }
                ActiveSlot = -1;
                return;
            }
            if (Slots[slot] == null) return;

            for (int i = 0; i < Slots.Length; i++)
            {
                if (Slots[i] != null) Slots[i].SetEquipped(i == slot);
            }
            ActiveSlot = slot;
            if (Game.Audio != null) Game.Audio.PlayUISoft();
        }

        public void Cycle()
        {
            if (Slots.Length == 0) return;
            for (int step = 1; step <= Slots.Length; step++)
            {
                int next = (ActiveSlot + step) % Slots.Length;
                if (Slots[next] != null)
                {
                    Select(next);
                    return;
                }
            }
        }

        public void Tick(float dt)
        {
            if (TouchInput.InventorySlotRequested)
            {
                TouchInput.InventorySlotRequested = false;
                Select(TouchInput.SlotIndex);
            }

            if (Input.GetKeyDown(KeyCode.Alpha1)) Select(0);
            if (Input.GetKeyDown(KeyCode.Alpha2)) Select(1);
            if (Input.GetKeyDown(KeyCode.Alpha3)) Select(2);
            if (Input.GetKeyDown(KeyCode.Alpha4)) Select(3);
            if (Input.GetKeyDown(KeyCode.Q)) Cycle();
            if (Input.GetKeyDown(KeyCode.G) || TouchInput.DropRequested)
            {
                TouchInput.DropRequested = false;
                Drop();
            }

            for (int i = 0; i < Slots.Length; i++)
            {
                if (Slots[i] == null) continue;
                Slots[i].Tick(dt, i == ActiveSlot);
            }
        }

        public void UsePressed()
        {
            EquipmentItem item = Active;
            if (item != null) item.Use(Owner);
        }

        public void Drop()
        {
            EquipmentItem item = Active;
            if (item == null) return;
            item.DropToWorld(Owner);
            Slots[ActiveSlot] = null;
            ActiveSlot = -1;
            Cycle();
        }

        public int CountOf(EquipmentId id)
        {
            int count = 0;
            for (int i = 0; i < Slots.Length; i++)
            {
                if (Slots[i] != null && Slots[i].Definition.Id == id) count++;
            }
            return count;
        }

        public EquipmentItem Find(EquipmentId id)
        {
            for (int i = 0; i < Slots.Length; i++)
            {
                if (Slots[i] != null && Slots[i].Definition.Id == id) return Slots[i];
            }
            return null;
        }
    }
}
