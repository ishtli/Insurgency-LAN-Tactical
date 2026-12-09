using System;
using System.IO;
using System.Text;
using System.Collections.Generic;

public sealed class VpkEntry {
    public string Path, Archive;
    public ushort ArchiveIndex;
    public uint Offset, Length;
    public byte[] Preload;
    public long DataStart;
}
public static class Vpk {
    private static string Z(BinaryReader r) {
        var bytes = new List<byte>(); byte b;
        while ((b = r.ReadByte()) != 0) {
            bytes.Add(b); if (bytes.Count > 4096) throw new InvalidDataException("VPK string too long");
        }
        return Encoding.UTF8.GetString(bytes.ToArray());
    }
    public static List<VpkEntry> Read(string archive) {
        var entries = new List<VpkEntry>();
        using (var f = File.Open(archive, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
        using (var r = new BinaryReader(f)) {
            if (r.ReadUInt32() != 0x55aa1234) throw new InvalidDataException("Not a VPK");
            uint ver = r.ReadUInt32(), size = r.ReadUInt32();
            int header = ver == 1 ? 12 : ver == 2 ? 28 : 0;
            if (header == 0 || size > 64 * 1024 * 1024 || header + (long)size > f.Length) throw new InvalidDataException("Bad VPK header");
            f.Position = header;
            while (f.Position < header + (long)size) {
                string ext = Z(r); if (ext.Length == 0) break;
                while (true) {
                    string dir = Z(r); if (dir.Length == 0) break;
                    while (true) {
                        string name = Z(r); if (name.Length == 0) break;
                        r.ReadUInt32(); ushort pre = r.ReadUInt16(), idx = r.ReadUInt16();
                        uint off = r.ReadUInt32(), len = r.ReadUInt32();
                        if (r.ReadUInt16() != 0xffff) throw new InvalidDataException("Bad VPK entry");
                        byte[] preload = r.ReadBytes(pre);
                        entries.Add(new VpkEntry { Path = (dir == " " ? "" : dir + "/") + name + (ext == " " ? "" : "." + ext), Archive = archive, ArchiveIndex = idx, Offset = off, Length = len, Preload = preload, DataStart = header + (long)size });
                    }
                }
            }
        }
        return entries;
    }
    public static byte[] ReadBytes(VpkEntry e) {
        if (e.Length + e.Preload.Length > 4 * 1024 * 1024) throw new InvalidDataException("Text too large");
        string archive = e.Archive;
        long offset = e.DataStart + e.Offset;
        if (e.ArchiveIndex != 0x7fff) {
            if (!archive.EndsWith("_dir.vpk", StringComparison.OrdinalIgnoreCase)) throw new InvalidDataException("Missing directory archive");
            archive = archive.Substring(0, archive.Length - 8) + "_" + e.ArchiveIndex.ToString("D3") + ".vpk";
            offset = e.Offset;
        }
        using (var m = new MemoryStream()) {
            m.Write(e.Preload, 0, e.Preload.Length);
            using (var f = File.Open(archive, FileMode.Open, FileAccess.Read, FileShare.ReadWrite)) {
                f.Position = offset; byte[] bytes = new byte[e.Length]; int pos = 0, read;
                while (pos < bytes.Length && (read = f.Read(bytes, pos, bytes.Length - pos)) > 0) pos += read;
                if (pos != bytes.Length) throw new EndOfStreamException();
                m.Write(bytes, 0, bytes.Length);
            }
            return m.ToArray();
        }
    }
    public static string ReadText(VpkEntry e) {
        byte[] bytes=ReadBytes(e);
        using(var reader=new StreamReader(new MemoryStream(bytes),Encoding.UTF8,true))return reader.ReadToEnd();
    }
}
public static class Inspect {
    public static void Main(string[] args) {
        foreach (string path in args) {
            Console.WriteLine("ARCHIVE: " + path);
            foreach (var e in Vpk.Read(path)) {
                if (e.Path.EndsWith(".theater") || e.Path.EndsWith(".cfg") || e.Path.EndsWith(".bsp")) {
                    Console.WriteLine(e.Path);
                    if (e.Path.EndsWith(".cfg")) Console.WriteLine(Vpk.ReadText(e));
                }
            }
        }
    }
}
