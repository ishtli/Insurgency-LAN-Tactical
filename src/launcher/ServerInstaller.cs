using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;

public sealed class ServerInstallationCheck {
    public readonly List<string> Missing=new List<string>();
    public bool Ready {get{return Missing.Count==0;}}
}

// Native launcher installer. No PowerShell/CMD subprocess and no game launch.
public static class ServerInstaller {
    public sealed class Dependency {public string version,url,sha256;}
    internal static readonly string[] ValveFiles={"srcds.exe",@"insurgency\gameinfo.txt",@"insurgency\bin\server.dll"};
    internal static readonly Dictionary<string,string[]> RuntimeFiles=new Dictionary<string,string[]> {
        {"metamod",new[]{@"addons\metamod.vdf",@"addons\metamod\bin\server.dll",@"addons\metamod\bin\metamod.2.insurgency.dll"}},
        {"sourcemod",new[]{@"addons\metamod\sourcemod.vdf",@"addons\sourcemod\bin\sourcemod_mm.dll",@"addons\sourcemod\bin\sourcemod.2.insurgency.dll",@"addons\sourcemod\bin\sourcemod.logic.dll",@"addons\sourcemod\extensions\dhooks.ext.dll",@"addons\sourcemod\extensions\sdktools.ext.2.insurgency.dll",@"addons\sourcemod\extensions\sdkhooks.ext.2.insurgency.dll"}}
    };
    static readonly string[] ProjectFiles={"tactical_assist.smx","SuicideBomber.smx",@"gamedata\insurgency.games.txt"};
    static bool HasFile(string file){return File.Exists(file)&&new FileInfo(file).Length>0;}
    internal static bool Inside(string child,string parent){return String.Equals(child.TrimEnd('\\'),parent.TrimEnd('\\'),StringComparison.OrdinalIgnoreCase)||child.StartsWith(parent.TrimEnd('\\')+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase);}
    public static string ValidateTarget(string root,string bundle,string game){
        if(String.IsNullOrWhiteSpace(root)||root.IndexOfAny(new[]{'\r','\n','\0','"'})>=0)throw new IOException("请选择独立的服务端文件夹。");
        root=Path.GetFullPath(root).TrimEnd('\\');bundle=Path.GetFullPath(bundle).TrimEnd('\\');
        string user=Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),windows=Environment.GetFolderPath(Environment.SpecialFolder.Windows);
        if(root==Path.GetPathRoot(root).TrimEnd('\\')||Inside(root,windows)||String.Equals(root,user,StringComparison.OrdinalIgnoreCase)||Inside(bundle,root)||Inside(root,bundle)||(!String.IsNullOrEmpty(game)&&(Inside(root,Path.GetFullPath(game))||Inside(Path.GetFullPath(game),root)))||File.Exists(Path.Combine(root,"insurgency.exe")))throw new IOException("请选择独立的服务端文件夹，不要使用系统、启动器或游戏客户端目录。");
        ResourceMount.NoLinks(root);return root;
    }
    internal static void ValidateBundle(string bundle){
        foreach(string item in ProjectFiles){string file=Path.Combine(bundle,"server-plugins",item);if(!HasFile(file))throw new IOException("启动器缺少配套生产插件。请完整解压发布包并保留 server-plugins 文件夹。");if(item.EndsWith(".smx")){using(var reader=new BinaryReader(File.OpenRead(file)))if(new FileInfo(file).Length<64||reader.ReadUInt32()!=0x53504646)throw new IOException("配套生产插件不是有效的 SMX 文件。");}}
        string issue=RuntimeBundle.GamedataIssue(bundle);if(issue!=null)throw new IOException(issue);
    }
    internal static string[] Maps(string root){string dir=Path.Combine(root,@"insurgency\maps");return Directory.Exists(dir)?Directory.GetFiles(dir,"*_coop.bsp").Where(p=>HasFile(p)&&LocalContent.SafeToken(Path.GetFileNameWithoutExtension(p))).Select(Path.GetFileNameWithoutExtension).OrderBy(s=>s).ToArray():new string[0];}
    public static ServerInstallationCheck Check(string root,string bundle){
        var result=new ServerInstallationCheck();
        try{ValidateBundle(bundle);}catch(IOException ex){result.Missing.Add(ex.Message);}
        foreach(string file in ValveFiles)if(!HasFile(Path.Combine(root,file)))result.Missing.Add(file);
        foreach(string file in RuntimeFiles.Values.SelectMany(s=>s))if(!HasFile(Path.Combine(root,"insurgency",file)))result.Missing.Add(file);
        foreach(string file in ProjectFiles){string target=Path.Combine(root,@"insurgency\addons\sourcemod",file.StartsWith("gamedata")?file:Path.Combine("plugins",file));if(!HasFile(target))result.Missing.Add(file);else if(HasFile(Path.Combine(bundle,"server-plugins",file))&&Hash(target)!=Hash(Path.Combine(bundle,"server-plugins",file)))result.Missing.Add("配套文件需要更新："+file);}
        if(Maps(root).Length==0)result.Missing.Add("Checkpoint 地图");
        if(String.IsNullOrWhiteSpace(LanSession.CheckpointCycle(root)))result.Missing.Add("Checkpoint 地图轮换列表");
        return result;
    }
    internal static Dictionary<string,Dependency> Dependencies(){using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("Dependencies.json")){if(stream==null)throw new IOException("启动器缺少安装依赖清单。");using(var reader=new StreamReader(stream))return new JavaScriptSerializer().Deserialize<Dictionary<string,Dependency>>(reader.ReadToEnd());}}
    internal static string Hash(string file){using(var sha=SHA256.Create())using(var stream=File.OpenRead(file))return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-","");}
    internal static string Archive(Dependency dependency,string cache,CancellationToken token,Action<string> report){
        var uri=new Uri(dependency.url);if(uri.Scheme!="https"||!Regex.IsMatch(dependency.sha256,@"\A[0-9A-Fa-f]{64}\z"))throw new IOException("安装依赖清单无效。");
        Directory.CreateDirectory(cache);ResourceMount.NoLinks(cache);string file=Path.Combine(cache,Path.GetFileName(uri.AbsolutePath));ResourceMount.NoLinks(file);
        if(File.Exists(file)&&String.Equals(Hash(file),dependency.sha256,StringComparison.OrdinalIgnoreCase))return file;
        string temp=file+"-"+Guid.NewGuid().ToString("N")+".download";
        try{
            report("下载官方运行时："+Path.GetFileName(file));ServicePointManager.SecurityProtocol|=(SecurityProtocolType)3072;
            var request=(HttpWebRequest)WebRequest.Create(uri);request.Timeout=30000;request.ReadWriteTimeout=30000;
            using(token.Register(()=>request.Abort()))using(var response=request.GetResponse())using(var input=response.GetResponseStream())using(var output=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                var buffer=new byte[131072];long bytes=0;int count;var next=DateTime.UtcNow;
                while((count=input.Read(buffer,0,buffer.Length))!=0){token.ThrowIfCancellationRequested();output.Write(buffer,0,count);bytes+=count;if(DateTime.UtcNow>=next){report(String.Format("下载进度：{0:0.0} MB",bytes/1048576.0));next=DateTime.UtcNow.AddSeconds(1);}}
            }
            token.ThrowIfCancellationRequested();if(!String.Equals(Hash(temp),dependency.sha256,StringComparison.OrdinalIgnoreCase))throw new IOException("官方下载文件校验失败，未执行安装。请稍后重试或更新启动器。");
            if(File.Exists(file))File.Replace(temp,file,null);else File.Move(temp,file);return file;
        }catch(WebException){token.ThrowIfCancellationRequested();throw;}finally{if(File.Exists(temp))File.Delete(temp);}
    }
    internal static string EntryTarget(string root,string relative){
        if(String.IsNullOrEmpty(relative)||Path.IsPathRooted(relative)||relative.Contains(":"))throw new IOException("压缩包路径无效。");
        string target=Path.GetFullPath(Path.Combine(root,relative.Replace('/',Path.DirectorySeparatorChar)));
        if(!target.StartsWith(Path.GetFullPath(root).TrimEnd('\\')+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("压缩包包含越界路径。");
        ResourceMount.NoLinks(target);return target;
    }
    internal static bool PreserveConfig(string relative){string path=relative.Replace('\\','/').ToLowerInvariant();return path.StartsWith("cfg/")||path.Contains("/configs/")||path.EndsWith(".cfg")||path.EndsWith(".ini");}
    internal static void Extract(string archive,string root,string backup,bool preserveConfig,CancellationToken token){
        Directory.CreateDirectory(root);ResourceMount.NoLinks(root);
        using(var zip=ZipFile.OpenRead(archive))foreach(var entry in zip.Entries){
            token.ThrowIfCancellationRequested();string target=EntryTarget(root,entry.FullName);
            if(entry.FullName.EndsWith("/")||entry.FullName.EndsWith("\\")){Directory.CreateDirectory(target);continue;}
            if(preserveConfig&&PreserveConfig(entry.FullName)&&File.Exists(target))continue;
            Directory.CreateDirectory(Path.GetDirectoryName(target));string temp=target+".setup-"+Guid.NewGuid().ToString("N");
            try{using(var input=entry.Open())using(var output=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None)){var buffer=new byte[131072];int count;while((count=input.Read(buffer,0,buffer.Length))!=0){token.ThrowIfCancellationRequested();output.Write(buffer,0,count);}}
                if(File.Exists(target)&&Hash(temp)==Hash(target))continue;
                string old=null;if(File.Exists(target)&&backup!=null){old=EntryTarget(backup,entry.FullName);Directory.CreateDirectory(Path.GetDirectoryName(old));}
                if(File.Exists(target))File.Replace(temp,target,old);else File.Move(temp,target);
            }finally{if(File.Exists(temp))File.Delete(temp);}
        }
    }
    internal static int RunSteam(string exe,string root,CancellationToken token,Action<string> report){
        var info=new ProcessStartInfo(exe,"+force_install_dir "+(char)34+root.TrimEnd(Path.DirectorySeparatorChar)+(char)34+" +login anonymous +app_info_update 1 +app_update 237410 validate +quit") {UseShellExecute=false,CreateNoWindow=true,WorkingDirectory=Path.GetDirectoryName(exe),RedirectStandardOutput=true,RedirectStandardError=true};
        using(var process=new Process{StartInfo=info}){
            DataReceivedEventHandler handler=(s,e)=>{if(!String.IsNullOrWhiteSpace(e.Data))report(e.Data);};process.OutputDataReceived+=handler;process.ErrorDataReceived+=handler;
            process.Start();process.BeginOutputReadLine();process.BeginErrorReadLine();
            try{while(!process.WaitForExit(200))token.ThrowIfCancellationRequested();process.WaitForExit();token.ThrowIfCancellationRequested();return process.ExitCode;}
            finally{if(!process.HasExited){process.Kill();process.WaitForExit(10000);}}
        }
    }
    internal static bool ValveComplete(string root){string manifest=Path.Combine(root,@"steamapps\appmanifest_237410.acf");return ValveFiles.All(f=>HasFile(Path.Combine(root,f)))&&Maps(root).Length>0&&File.Exists(manifest)&&Regex.IsMatch(File.ReadAllText(manifest),"\"StateFlags\"\\s+\"4\"");}
    internal static Dictionary<string,string> SaveSettings(string root,string backup){
        string game=Path.Combine(root,"insurgency"),cfg=Path.Combine(game,"cfg");var files=new List<string>();
        if(Directory.Exists(cfg))files.AddRange(Directory.GetFiles(cfg,"*",SearchOption.AllDirectories));
        if(Directory.Exists(game))files.AddRange(Directory.GetFiles(game,"mapcycle*.txt"));
        var saved=new Dictionary<string,string>();foreach(string file in files){ResourceMount.NoLinks(file);string target=EntryTarget(backup,file.Substring(root.TrimEnd(Path.DirectorySeparatorChar).Length+1));Directory.CreateDirectory(Path.GetDirectoryName(target));File.Copy(file,target);saved[file]=target;}return saved;
    }
    internal static void RestoreSettings(Dictionary<string,string> saved){
        foreach(var entry in saved){ResourceMount.NoLinks(entry.Key);if(File.Exists(entry.Key)&&Hash(entry.Key)==Hash(entry.Value))continue;Directory.CreateDirectory(Path.GetDirectoryName(entry.Key));string temp=entry.Key+".restore-"+Guid.NewGuid().ToString("N");try{File.Copy(entry.Value,temp);if(File.Exists(entry.Key))File.Replace(temp,entry.Key,null);else File.Move(temp,entry.Key);}finally{if(File.Exists(temp))File.Delete(temp);}}
    }
    internal static void RequireStopped(string root){foreach(var process in Process.GetProcessesByName("srcds").Concat(Process.GetProcessesByName("srcds_x64")))using(process){try{if(String.Equals(Path.GetDirectoryName(process.MainModule.FileName),root.TrimEnd('\\'),StringComparison.OrdinalIgnoreCase))throw new IOException("服务端正在运行，请先停止房间再安装或修复。");}catch(System.ComponentModel.Win32Exception){throw new IOException("无法确认服务端进程状态，请先关闭服务端再重试。");}}}
    internal static void DisableStockNextmap(string root,string backup){
        // SourceMod's stock Nextmap explicitly rejects Insurgency. Keep its
        // binary under disabled/; this game uses its native map rotation.
        string source=Path.Combine(root,@"insurgency\addons\sourcemod\plugins\nextmap.smx");if(!File.Exists(source))return;
        string target=Path.Combine(Path.GetDirectoryName(source),"disabled","nextmap.smx");ResourceMount.NoLinks(source);ResourceMount.NoLinks(target);Directory.CreateDirectory(Path.GetDirectoryName(target));
        if(File.Exists(target)){string old=Path.Combine(backup,"disabled-nextmap.smx.bak");Directory.CreateDirectory(backup);File.Replace(source,target,old);}else File.Move(source,target);
    }
    public static void Install(string root,string bundle,string game,string cache,bool validateValve,CancellationToken token,Action<string> report){
        InstallUsing(root,bundle,game,cache,validateValve,token,report,Dependencies(),RunSteam);
    }
    internal static void InstallUsing(string root,string bundle,string game,string cache,bool validateValve,CancellationToken token,Action<string> report,Dictionary<string,Dependency> dependencies,Func<string,string,CancellationToken,Action<string>,int> runSteam){
        root=ValidateTarget(root,bundle,game);ValidateBundle(bundle);token.ThrowIfCancellationRequested();
        using(var gate=new Mutex(false,"Local\\InsurgencyLAN-Host-"+ManagedServer.GamePort+"-"+ManagedServer.SidePort)){
            bool owned=false;try{try{owned=gate.WaitOne(0);}catch(AbandonedMutexException){owned=true;}if(!owned)throw new IOException("另一个启动器正在准备或维护服务器，请稍候。");RequireStopped(root);
                Directory.CreateDirectory(root);ResourceMount.NoLinks(cache);Directory.CreateDirectory(cache);
                string backup=Path.Combine(root,"launcher-backups","setup-"+Guid.NewGuid().ToString("N").Substring(0,12));
                if(validateValve||!ValveComplete(root)){
                    string archive=Archive(dependencies["steamcmd"],cache,token,report),folder=Path.Combine(cache,"steamcmd"),exe=Path.Combine(folder,"steamcmd.exe");
                    if(!File.Exists(exe))Extract(archive,folder,null,false,token);
                    int exit=1;var saved=SaveSettings(root,Path.Combine(backup,"settings"));try{for(int attempt=1;attempt<=3;attempt++){report("下载或校验 Valve 服务端（"+attempt+"/3）");exit=runSteam(exe,root,token,report);if(exit==0)break;if(token.WaitHandle.WaitOne(3000))token.ThrowIfCancellationRequested();}}finally{RestoreSettings(saved);}
                    if(exit!=0||!ValveComplete(root))throw new IOException("Valve 服务端下载或校验未完成，已有下载进度已保留。请重试。");
                }else report("已找到完整服务端，复用现有游戏文件。");
                foreach(string kind in new[]{"metamod","sourcemod"}){token.ThrowIfCancellationRequested();report("安装或修复运行时："+kind);string archive=Archive(dependencies[kind],cache,token,report);Extract(archive,Path.Combine(root,"insurgency"),Path.Combine(backup,kind),true,token);}
                token.ThrowIfCancellationRequested();DisableStockNextmap(root,backup);report("安装配套插件与接口配置…");string plugins=Path.Combine(root,@"insurgency\addons\sourcemod\plugins");ResourceMount.NoLinks(plugins);Directory.CreateDirectory(plugins);RuntimeBundle.Sync(root,bundle);
                string bomber=Path.Combine(root,@"insurgency\addons\sourcemod\plugins\SuicideBomber.smx"),source=Path.Combine(bundle,@"server-plugins\SuicideBomber.smx");ResourceMount.NoLinks(bomber);
                if(!File.Exists(bomber)||Hash(source)!=Hash(bomber)){Directory.CreateDirectory(backup);string temp=bomber+".setup-"+Guid.NewGuid().ToString("N");try{File.Copy(source,temp);if(File.Exists(bomber))File.Replace(temp,bomber,Path.Combine(backup,"SuicideBomber.smx.bak"));else File.Move(temp,bomber);}finally{if(File.Exists(temp))File.Delete(temp);}}
                string cycle=Path.Combine(root,@"insurgency\mapcycle_checkpoint.txt");if(String.IsNullOrWhiteSpace(LanSession.CheckpointCycle(root))){ResourceMount.NoLinks(cycle);if(File.Exists(cycle)){Directory.CreateDirectory(backup);File.Copy(cycle,Path.Combine(backup,"mapcycle_checkpoint.txt.bak"));}File.WriteAllLines(cycle,Maps(root).Select(m=>m+" checkpoint"),new UTF8Encoding(false));}
                token.ThrowIfCancellationRequested();var check=Check(root,bundle);if(!check.Ready)throw new IOException("安装检查未通过："+String.Join("；",check.Missing));
                report("服务端已准备好。工坊资源由 Steam 订阅与下载。");
            }finally{if(owned)gate.ReleaseMutex();}
        }
    }
}
