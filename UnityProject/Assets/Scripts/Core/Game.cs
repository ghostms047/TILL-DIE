using TillDie.Net;
using TillDie.Systems;
using TillDie.UI;
using TillDie.World;
using UnityEngine;

namespace TillDie.Core
{
    /// <summary>
    /// The one place the running game's services live. Everything reaches the session, audio and
    /// network through here, which keeps scene references out of the gameplay code.
    /// </summary>
    public static class Game
    {
        public static GameSession Session;
        public static AudioDirector Audio;
        public static NetTransport Net;
        public static GameUI UI;
        public static NavGrid Nav;
        public static bool Paused;

        public static bool InSession
        {
            get { return Session != null && Session.Active; }
        }

        public static bool IsServer
        {
            get { return Session != null && Session.IsServer; }
        }

        public static void Toast(string message)
        {
            if (UI != null) UI.Toast(message);
            else Debug.Log("[TILL DIE] " + message);
        }

        public static void ClearSession()
        {
            if (Session != null) Session.Stop();
            Session = null;
            Nav = null;
            Paused = false;
        }
    }
}
