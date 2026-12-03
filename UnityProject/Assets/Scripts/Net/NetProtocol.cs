using System;
using System.IO;
using System.Text;
using UnityEngine;

namespace TillDie.Net
{
    public enum MsgType : byte
    {
        JoinRequest = 1,
        JoinAccept = 2,
        JoinReject = 3,
        PlayerState = 4,
        Door = 5,
        Light = 6,
        Evidence = 7,
        Hunt = 8,
        WorldEvent = 9,
        Ghost = 10,
        Prop = 11,
        Death = 12,
        ReviveStart = 13,
        Revive = 14,
        Chat = 15,
        JournalMark = 16,
        Identify = 17,
        Breaker = 18,
        Hidden = 19,
        Leave = 20,
        Extract = 21,
        Ping = 22
    }

    public struct PlayerNet
    {
        public int Id;
        public string Name;
        public Vector3 Position;
        public float Yaw;
        public float Pitch;
        public float Sanity;
        public bool Crouching;
        public bool Sprinting;
        public bool Alive;
        public bool Hidden;
        public int Held;

        public void Write(BinaryWriter writer)
        {
            writer.Write(Id);
            writer.Write(Name ?? "Investigator");
            writer.Write(Position.x);
            writer.Write(Position.y);
            writer.Write(Position.z);
            writer.Write(Yaw);
            writer.Write(Pitch);
            writer.Write(Sanity);
            writer.Write(Crouching);
            writer.Write(Sprinting);
            writer.Write(Alive);
            writer.Write(Hidden);
            writer.Write(Held);
        }

        public static PlayerNet Read(BinaryReader reader)
        {
            PlayerNet p = new PlayerNet();
            p.Id = reader.ReadInt32();
            p.Name = reader.ReadString();
            float x = reader.ReadSingle();
            float y = reader.ReadSingle();
            float z = reader.ReadSingle();
            p.Position = new Vector3(x, y, z);
            p.Yaw = reader.ReadSingle();
            p.Pitch = reader.ReadSingle();
            p.Sanity = reader.ReadSingle();
            p.Crouching = reader.ReadBoolean();
            p.Sprinting = reader.ReadBoolean();
            p.Alive = reader.ReadBoolean();
            p.Hidden = reader.ReadBoolean();
            p.Held = reader.ReadInt32();
            return p;
        }
    }

    public struct LanHost
    {
        public string Name;
        public string Address;
        public int Port;
        public int Players;
        public string MapName;
    }

    public static class NetProtocol
    {
        public const string DiscoveryMagic = "TILLDIE_DISCOVER";
        public const string ResponseMagic = "TILLDIE_HOST";

        public static byte[] Frame(MsgType type, Action<BinaryWriter> payload)
        {
            using (MemoryStream stream = new MemoryStream())
            {
                using (BinaryWriter writer = new BinaryWriter(stream, Encoding.UTF8, true))
                {
                    writer.Write((byte)type);
                    if (payload != null) payload(writer);
                }
                return stream.ToArray();
            }
        }

        public static void WriteString(BinaryWriter writer, string value)
        {
            writer.Write(value ?? "");
        }

        public static string ReadStringSafe(BinaryReader reader)
        {
            try { return reader.ReadString(); }
            catch (Exception) { return ""; }
        }
    }

    /// <summary>Length-prefixed framing shared by the host and the client.</summary>
    public static class NetFraming
    {
        public static void WriteFrame(Stream stream, byte[] payload)
        {
            byte[] header = BitConverter.GetBytes(payload.Length);
            stream.Write(header, 0, 4);
            stream.Write(payload, 0, payload.Length);
            stream.Flush();
        }

        public static byte[] ReadFrame(Stream stream)
        {
            byte[] header = new byte[4];
            int read = 0;
            while (read < 4)
            {
                int got = stream.Read(header, read, 4 - read);
                if (got <= 0) return null;
                read += got;
            }
            int length = BitConverter.ToInt32(header, 0);
            if (length <= 0 || length > 512 * 1024) return null;
            byte[] buffer = new byte[length];
            read = 0;
            while (read < length)
            {
                int got = stream.Read(buffer, read, length - read);
                if (got <= 0) return null;
                read += got;
            }
            return buffer;
        }
    }
}
