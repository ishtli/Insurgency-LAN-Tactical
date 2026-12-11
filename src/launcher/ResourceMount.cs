using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;

// Workshop inputs are read-only. Cross-volume copies persist outside custom/;
// session cleanup only removes the aliases recorded in mounts.txt.
internal static class ResourceMount {
    const string Marker="InsurgencyLAN-resource-cache-v1";
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern bool CreateHardLink(string destination,string source,IntPtr reserved);
    static bool Link(string destination,string source){return CreateHardLink(destination,source,IntPtr.Zero);}
    internal static string CacheDirectory(string root){return Path.Combine(Path.GetFullPath(root),"launcher-resource-cache");}
    internal static string Key(string source){using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(Encoding.UTF8.GetBytes(Path.GetFullPath(source).ToUpperInvariant()))).Replace("-","").Substring(0,32);}
    internal static void NoLinks(string path){for(string p=Path.GetFullPath(path);p!=null;p=Path.GetDirectoryName(p)){if((File.Exists(p)||Directory.Exists(p))&&(File.GetAttributes(p)&FileAttributes.ReparsePoint)!=0)throw new IOException("资源目标路径不能是符号链接或目录联接。");}}
    static string Stamp(FileInfo file){return file.Length+"/"+file.LastWriteTimeUtc.Ticks;}
    internal static void Copy(string source,string destination,CancellationToken token){
        bool created=false;try{using(var input=new FileStream(source,FileMode.Open,FileAccess.Read,FileShare.Read))using(var output=new FileStream(destination,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
            created=true;var buffer=new byte[1024*1024];int count;while((count=input.Read(buffer,0,buffer.Length))!=0){token.ThrowIfCancellationRequested();output.Write(buffer,0,count);}output.Flush(true);
        }token.ThrowIfCancellationRequested();}catch{if(created&&File.Exists(destination))File.Delete(destination);throw;}
    }
    internal static void Mount(string root,string source,string destination,CancellationToken token,Func<string,string,bool> linker=null){
        token.ThrowIfCancellationRequested();source=Path.GetFullPath(source);destination=Path.GetFullPath(destination);NoLinks(destination);
        if(File.Exists(destination)||Directory.Exists(destination))throw new IOException("临时资源名称已存在："+Path.GetFileName(destination));
        if(!File.Exists(source))throw new IOException("工坊文件不存在，请等待 Steam 下载完成："+Path.GetFileName(source));
        var link=linker??Link;if(link(destination,source))return;
        string cache=CacheDirectory(root);NoLinks(cache);string owner=Path.Combine(cache,"owner.txt");
        if(!Directory.Exists(cache)){Directory.CreateDirectory(cache);File.WriteAllText(owner,Marker,Encoding.ASCII);}
        if(!File.Exists(owner)||File.ReadAllText(owner)!=Marker)throw new IOException("资源缓存目录不属于本启动器。");
        string key=Key(source),data=Path.Combine(cache,key+".vpk"),stampFile=Path.Combine(cache,key+".stamp");NoLinks(data);NoLinks(stampFile);
        var before=new FileInfo(source);string stamp=Stamp(before);
        bool reusable=File.Exists(data)&&File.Exists(stampFile)&&new FileInfo(stampFile).Length<128&&File.ReadAllText(stampFile)==stamp&&Stamp(new FileInfo(data))==stamp;
        if(!reusable){
            string temp=Path.Combine(cache,"transfer-"+Guid.NewGuid().ToString("N")+".partial");
            try{
                var drive=new DriveInfo(Path.GetPathRoot(cache));if(drive.AvailableFreeSpace<before.Length+16*1024*1024)throw new IOException("服务端所在磁盘空间不足，无法准备工坊资源："+Path.GetFileName(source));
                Copy(source,temp,token);if(Stamp(new FileInfo(source))!=stamp)throw new IOException("工坊文件正在更新，请等待 Steam 下载结束后重试。");
                File.SetLastWriteTimeUtc(temp,before.LastWriteTimeUtc);
                if(File.Exists(data))File.Replace(temp,data,null);else File.Move(temp,data);
                File.WriteAllText(stampFile,stamp,Encoding.ASCII);
            }finally{if(File.Exists(temp))File.Delete(temp);}
        }
        token.ThrowIfCancellationRequested();
        if(!link(destination,data))Copy(data,destination,token);
    }
}
