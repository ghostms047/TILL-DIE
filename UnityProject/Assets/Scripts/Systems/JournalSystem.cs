using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;

namespace TillDie.Systems
{
    public enum EvidenceMark
    {
        Unknown = 0,
        Confirmed = 1,
        Possible = 2,
        Impossible = 3
    }

    /// <summary>
    /// The investigation journal. Evidence is marked manually (confirmed / possible / impossible) and
    /// the remaining entity list is derived from those marks, which is the whole deduction loop: every
    /// confirmation and every rule-out has to be earned in the building.
    /// </summary>
    public sealed class JournalSystem
    {
        public readonly Dictionary<EvidenceType, EvidenceMark> Marks = new Dictionary<EvidenceType, EvidenceMark>();
        public readonly List<string> Observations = new List<string>();
        public string SubmittedEntityId;
        public string SubmittedEntityName;
        public bool Correct;

        public void Reset()
        {
            Marks.Clear();
            Observations.Clear();
            SubmittedEntityId = null;
            SubmittedEntityName = null;
            Correct = false;
            for (int i = 0; i < EvidenceCatalog.All.Length; i++) Marks[EvidenceCatalog.All[i]] = EvidenceMark.Unknown;
        }

        public JournalSystem()
        {
            Reset();
        }

        public EvidenceMark MarkOf(EvidenceType type)
        {
            EvidenceMark mark;
            return Marks.TryGetValue(type, out mark) ? mark : EvidenceMark.Unknown;
        }

        public void SetMark(EvidenceType type, EvidenceMark mark, bool networked)
        {
            Marks[type] = mark;
            if (networked && Game.Net != null)
            {
                if (Game.Session != null && Game.Session.IsServer) Game.Net.BroadcastJournalMark(type, (int)mark);
                else Game.Net.RequestJournalMark(type, (int)mark);
            }
        }

        public void CycleMark(EvidenceType type)
        {
            EvidenceMark current = MarkOf(type);
            EvidenceMark next;
            switch (current)
            {
                case EvidenceMark.Unknown: next = EvidenceMark.Confirmed; break;
                case EvidenceMark.Confirmed: next = EvidenceMark.Possible; break;
                case EvidenceMark.Possible: next = EvidenceMark.Impossible; break;
                default: next = EvidenceMark.Unknown; break;
            }
            SetMark(type, next, true);
        }

        /// <summary>Evidence detected by equipment is confirmed automatically for everyone.</summary>
        public void AutoConfirm(EvidenceType type)
        {
            Marks[type] = EvidenceMark.Confirmed;
        }

        public void Note(string observation)
        {
            if (string.IsNullOrEmpty(observation)) return;
            if (Observations.Contains(observation)) return;
            if (Observations.Count > 24) Observations.RemoveAt(0);
            Observations.Add(observation);
        }

        public bool IsConsistent(EntityDefinition entity)
        {
            if (entity == null) return false;
            for (int i = 0; i < EvidenceCatalog.All.Length; i++)
            {
                EvidenceType type = EvidenceCatalog.All[i];
                EvidenceMark mark = MarkOf(type);
                Presence presence = entity.GetPresence(type);

                if (mark == EvidenceMark.Confirmed && presence == Presence.Absent) return false;
                if (mark == EvidenceMark.Impossible && presence != Presence.Absent) return false;
            }
            return true;
        }

        public List<EntityDefinition> Remaining()
        {
            List<EntityDefinition> result = new List<EntityDefinition>();
            List<EntityDefinition> all = EntityDatabase.All;
            for (int i = 0; i < all.Count; i++)
            {
                if (IsConsistent(all[i])) result.Add(all[i]);
            }
            return result;
        }

        public int ConfirmedCount()
        {
            int count = 0;
            for (int i = 0; i < EvidenceCatalog.All.Length; i++)
            {
                if (MarkOf(EvidenceCatalog.All[i]) == EvidenceMark.Confirmed) count++;
            }
            return count;
        }

        public bool Submit(EntityDefinition guess, bool networked)
        {
            if (guess == null || Game.Session == null) return false;
            SubmittedEntityId = guess.Id;
            SubmittedEntityName = guess.Name;
            Correct = guess.Id == Game.Session.Entity.Id;
            if (networked && Game.Net != null)
            {
                if (Game.Session.IsServer) Game.Net.BroadcastIdentify(guess.Id);
                else Game.Net.RequestIdentify(guess.Id);
            }
            if (Game.Session.IsServer) Game.Session.OnIdentified(guess.Id);
            return Correct;
        }
    }
}
