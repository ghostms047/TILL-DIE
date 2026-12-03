using System.Collections.Generic;
using TillDie.Core;
using TillDie.Data;

namespace TillDie.Systems
{
    public sealed class Objective
    {
        public string Text;
        public bool Optional;
        public bool Complete;
        public bool Failed;
        public string Progress;

        public string Display()
        {
            string box = Complete ? "[x] " : (Failed ? "[!] " : "[ ] ");
            string suffix = string.IsNullOrEmpty(Progress) ? "" : "  " + Progress;
            return box + Text + suffix;
        }
    }

    /// <summary>
    /// The contract's task list. Every objective reads live session state, so the checklist cannot
    /// claim progress the simulation has not produced.
    /// </summary>
    public sealed class ObjectiveSystem
    {
        public readonly List<Objective> Objectives = new List<Objective>();
        public float TimeLimit = 900f;
        public bool OptionalTimedComplete;
        public bool OptionalNoDeaths = true;

        public void Build()
        {
            Objectives.Clear();
            Objectives.Add(new Objective { Text = "Log three pieces of evidence" });
            Objectives.Add(new Objective { Text = "Capture the manifestation on camera" });
            Objectives.Add(new Objective { Text = "Survive a hunt" });
            Objectives.Add(new Objective { Text = "Identify the entity in the journal" });
            Objectives.Add(new Objective { Text = "Extract from the location" });
            Objectives.Add(new Objective { Text = "Optional: finish under 10 minutes", Optional = true });
            Objectives.Add(new Objective { Text = "Optional: nobody dies", Optional = true });
        }

        public void Tick(float dt)
        {
            GameSession s = Game.Session;
            if (s == null) return;

            int evidence = s.Evidence != null ? s.Evidence.Count : 0;
            Objectives[0].Progress = evidence + "/3";
            Objectives[0].Complete = evidence >= 3;

            Objectives[1].Complete = s.Evidence != null && s.Evidence.Has(EvidenceType.Visual);
            Objectives[2].Complete = s.HuntsSurvived > 0;
            Objectives[3].Complete = s.TeamIdentified;
            Objectives[4].Complete = s.Extracted;

            OptionalTimedComplete = s.Elapsed < TimeLimit;
            Objectives[5].Progress = Rounded(UnityEngine.Mathf.Max(0f, TimeLimit - s.Elapsed)) + "s left";
            Objectives[5].Complete = s.Extracted && OptionalTimedComplete;
            Objectives[5].Failed = s.Elapsed >= TimeLimit;

            Objectives[6].Complete = s.Extracted && s.Deaths == 0;
            Objectives[6].Failed = s.Deaths > 0;
            OptionalNoDeaths = s.Deaths == 0;
        }

        private static string Rounded(float value)
        {
            return UnityEngine.Mathf.CeilToInt(value).ToString();
        }

        public bool AllRequiredComplete
        {
            get
            {
                for (int i = 0; i < Objectives.Count; i++)
                {
                    if (!Objectives[i].Optional && !Objectives[i].Complete) return false;
                }
                return true;
            }
        }
    }
}
