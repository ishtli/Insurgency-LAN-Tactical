using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Text.RegularExpressions;

public static class ManagedServer {
    private static readonly string resolvedRoot=ServerLocation.Resolve(AppDomain.CurrentDomain.BaseDirectory,Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),Environment.GetEnvironmentVariable("INSURGENCY_LAN_SERVER_ROOT"),@"D:\InsurgencyLAN-ManagedServer");
    public static string Root {get{return resolvedRoot;}}
    public const int GamePort=27016, SidePort=27006;
    public static string HostAddress {get;private set;}
    private static string secret;
    public static string Proof(string id){return Path.Combine(Root,"launcher-verification",id+".verified");}
    public static bool Installed(string id){string plugin=id=="healthkit"?"healthkit.smx":id=="bomber"?"SuicideBomber.smx":"tactical_assist.smx";return File.Exists(Path.Combine(Root,"srcds.exe"))&&File.Exists(Path.Combine(Root,@"insurgency\addons\sourcemod\plugins",plugin));}
    public static bool Ready(string id){try{string plugin=id=="healthkit"?"healthkit.smx":id=="bomber"?"SuicideBomber.smx":"tactical_assist.smx";string path=Path.Combine(Root,@"insurgency\addons\sourcemod\plugins",plugin);if(!File.Exists(Path.Combine(Root,"srcds.exe"))||!File.Exists(Proof(id))||!File.Exists(path))return false;using(var sha=System.Security.Cryptography.SHA256.Create()){string hash=BitConverter.ToString(sha.ComputeHash(File.ReadAllBytes(path))).Replace("-","");return File.ReadAllText(Proof(id)).Trim()==hash;}}catch{return false;}}
    public static bool ProfileVerified(SessionProfile p){return p.Modules.Where(m=>p.RequiresPlugin(m.Id)).All(m=>Ready(m.Id))&&(!p.Enabled("stage")||Ready("stage-"+p.Map));}
    public static bool ProfileReady(SessionProfile p){return ProfileReady(p,Installed);}
    public static bool ProfileReady(SessionProfile p,Func<string,bool> installed){return p.Modules.Where(m=>p.RequiresPlugin(m.Id)).All(m=>installed(m.Id));}
    public static string ReadinessMessage(SessionProfile p){var missing=p.Modules.Where(m=>p.RequiresPlugin(m.Id)&&!Installed(m.Id)).Select(m=>ModuleSpec.Find(m.Id).Name).ToList();return "缺少本地服务端或插件文件："+String.Join("、",missing);}
    public static bool NeedsTacticalCore(SessionProfile p){return p.Modules.Any(m=>p.RequiresPlugin(m.Id)&&m.Id!="healthkit"&&m.Id!="bomber");}
    public static string BundleIssue(SessionProfile p,string bundleRoot){
        if(!NeedsTacticalCore(p))return null;string path=Path.Combine(Path.GetFullPath(bundleRoot),@"server-plugins\tactical_assist.smx");
        if(!File.Exists(path)||new FileInfo(path).Length<64)return "启动器缺少配套生产插件。请完整解压启动器压缩包，并保留同目录的 server-plugins 文件夹；不要只运行单独的 exe。";
        try{using(var input=new BinaryReader(File.OpenRead(path)))if(input.ReadUInt32()!=0x53504646)return "配套生产插件不是有效的 SMX 文件，请重新完整解压本版本。";}catch(IOException){return "配套生产插件暂时无法读取，请检查 server-plugins 文件夹。";}catch(UnauthorizedAccessException){return "配套生产插件无法读取，请检查 server-plugins 文件夹的读取权限。";}
        return null;
    }
    public static void AssertBundle(SessionProfile p,string bundleRoot){string issue=BundleIssue(p,bundleRoot);if(issue!=null)throw new IOException(issue);}
    public static Process Start(SessionProfile p,LocalContent content){
        p.Validate();AssertBundle(p,AppDomain.CurrentDomain.BaseDirectory);if(!ProfileReady(p))throw new IOException(ReadinessMessage(p));
        if(String.IsNullOrWhiteSpace(LanSession.CheckpointCycle(Root)))throw new IOException("未找到已安装的 Checkpoint 推点地图池，请检查服务端 mapcycle_checkpoint.txt 和地图文件。");
        if(Process.GetProcessesByName("srcds").Any(q=>{try{return String.Equals(q.MainModule.FileName,Path.Combine(Root,"srcds.exe"),StringComparison.OrdinalIgnoreCase);}catch{return true;}}))throw new IOException("本地服务端已在运行，请先退出上次房间。");
        if(System.Net.NetworkInformation.IPGlobalProperties.GetIPGlobalProperties().GetActiveUdpListeners().Any(e=>e.Port==GamePort||e.Port==SidePort))throw new IOException("服务端端口 27016 或 27006 已被占用。请先退出其它本地房间；启动器启动的客户端会使用独立端口。");
        if(NeedsTacticalCore(p))SyncTacticalPlugin(Root,AppDomain.CurrentDomain.BaseDirectory);
        HostAddress=LanSession.LocalAddress();
        LanSession.Install(Root,p.Map,p.Theater(),new PlayPreset{FriendlyBots=p.FriendlyBots},p.Enemies,Math.Min(p.Difficulty,3),p.MaxRounds,p.FriendlyFire);LanSession.Mount(Root,p.Theater(),content);AiEnhancements.Install(Root,p,content);LanSession.MountMap(Root,p.Map,content);LanSession.WriteWorkshopList(Root,p.Theater(),p.Map,content);
        secret=Convert.ToBase64String(Guid.NewGuid().ToByteArray());
        string rules=ProfileStore.Rules(p)+"\nsm_tactical_host_steamid \""+GameInstall.ActiveSteamId()+"\"\nsm_tactical_host_ip \""+HostAddress+"\"\nrcon_password \""+secret+"\"\nlog on\n";
        File.WriteAllText(Path.Combine(LanSession.SessionDir(Root),@"cfg\codex_lan_rules.cfg"),rules,Encoding.ASCII);
        var process=Process.Start(new ProcessStartInfo(Path.Combine(Root,"srcds.exe"),Arguments(p)) {UseShellExecute=true,WindowStyle=ProcessWindowStyle.Hidden,WorkingDirectory=Root});
        string bootError=null;
        DateTime deadline=DateTime.UtcNow.AddSeconds(180);
        try{while(DateTime.UtcNow<deadline){if(process.HasExited)throw new IOException("本地服务端启动失败，请查看服务端日志。");Thread.Sleep(1500);try{if(Command("status").Contains("hostname")){AssertPluginsLoaded(p,Command("sm plugins list"));ConfigureArmor(Command("listtheateritems"));if(ServerQuery.Ready(HostAddress,GamePort,p.Map))return process;bootError="RCON 已响应，但游戏 UDP 查询尚未就绪。";}}catch(IOException ex){bootError=ex.Message;}catch(SocketException ex){bootError=ex.Message;}}throw new IOException("本地服务端未就绪。"+(bootError==null?"请查看日志。":bootError));}catch{Stop(process);throw;}
    }
    public static string Arguments(SessionProfile p){p.Validate();return "-game insurgency -console -insecure -nobattleye -strictportbind -ip 0.0.0.0 -maxplayers 48 -port "+GamePort+" -clientport "+SidePort+" -tickrate 64 -workshop +sv_master_legacy_mode 1 +setmaster disable +sv_workshop_enabled 1 +sv_workshop_list_file codex_subscribed_file_ids.txt +sv_workshop_mapcycle_start 0 +sv_workshop_mapcycle_random 0 +servercfgfile codex_lan_rules.cfg +exec codex_lan_rules.cfg +map "+p.Map+" checkpoint";}
    public static string Command(string command){using(var r=new LocalRcon(GamePort,secret))return r.Execute(command);}
    // Called only after Start has established that our server is stopped.
    // Keep the in-progress room on its loaded version; install the bundled
    // production plugin atomically before the next server process is created.
    internal static void SyncTacticalPlugin(string serverRoot,string bundleRoot){
        string root=Path.GetFullPath(serverRoot),source=Path.Combine(Path.GetFullPath(bundleRoot),@"server-plugins\tactical_assist.smx"),dir=Path.Combine(root,@"insurgency\addons\sourcemod\plugins"),target=Path.Combine(dir,"tactical_assist.smx"),backups=Path.Combine(root,"launcher-backups");
        if(!File.Exists(Path.Combine(root,"srcds.exe"))||!Directory.Exists(dir))throw new IOException("本地服务端目录不完整。");
        if(!File.Exists(source)||new FileInfo(source).Length<64)throw new IOException("启动器缺少生产插件，请保留同目录 server-plugins 文件夹。");
        foreach(string path in new[]{root,dir,source,target,backups})if((File.Exists(path)||Directory.Exists(path))&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new IOException("插件同步路径不能是链接。");
        byte[] bytes=File.ReadAllBytes(source);if(File.Exists(target)&&File.ReadAllBytes(target).SequenceEqual(bytes))return;
        Directory.CreateDirectory(backups);string temp=Path.Combine(dir,".codex-core-"+Guid.NewGuid().ToString("N")+".tmp"),backup=Path.Combine(backups,"tactical-assist-"+Guid.NewGuid().ToString("N")+".smx");
        try{File.WriteAllBytes(temp,bytes);if(File.Exists(target))File.Replace(temp,target,backup);else File.Move(temp,target);}finally{if(File.Exists(temp))File.Delete(temp);}
    }
    public static void AssertPluginsLoaded(SessionProfile p,string listing){
        var required=new List<string>();if(p.Enabled("healthkit"))required.Add("Lua Health Kit");if(p.Enabled("bomber"))required.Add("SuicideBomber");if(p.RequiresPlugin("hud")||p.RequiresPlugin("feedback")||p.RequiresPlugin("stage")||p.RequiresPlugin("botvote")||p.RequiresPlugin("aiperception")||p.RequiresPlugin("tcebehavior")||p.RequiresPlugin("replay"))required.Add("Local Tactical Assist");
        var missing=required.Where(name=>!Regex.IsMatch(listing,@"^\s*\d+\s+\"""+Regex.Escape(name)+@"\""\s+\([^\r\n]+\)\s+by\s",RegexOptions.Multiline)).ToArray();
        if(missing.Length>0)throw new IOException("插件未成功加载："+String.Join("、",missing)+"。本次不启动不完整的辅助规则。");
        if(p.RequiresPlugin("stage")||p.RequiresPlugin("aiperception")||p.RequiresPlugin("tcebehavior")||p.RequiresPlugin("replay")){var match=Regex.Match(listing,"\\\"Local Tactical Assist\\\"\\s+\\(([^)]+)\\)");Version version;Version minimum=new Version(1,0,3);if(!match.Success||!Version.TryParse(match.Groups[1].Value,out version)||version<minimum)throw new IOException("当前 AI 选项需要 Local Tactical Assist "+minimum+" 或更新版本，请使用本版本启动器及配套 server-plugins。");}
    }
    public static Dictionary<string,List<int>> ArmorIds(string output){
        var result=new Dictionary<string,List<int>>{{"light",new List<int>()},{"heavy",new List<int>()}};
        var match=Regex.Match(output,@"Explosives:\s*\d+\s*\r?\n(?<gear>[\s\S]*?)Player Gear:\s*(?<count>\d+)");if(!match.Success)throw new IOException("无法读取当前剧本的护甲定义。");
        var names=match.Groups["gear"].Value.Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries).Select(s=>s.Trim()).Where(s=>s.Length>0).ToArray();int count=Int32.Parse(match.Groups["count"].Value);if(names.Length!=count||count>254)throw new IOException("护甲定义数量不一致。");
        for(int i=0;i<names.Length;i++){if(names[i].Contains("light_armor"))result["light"].Add(i);if(names[i].Contains("heavy_armor"))result["heavy"].Add(i);}return result;
    }
    private static void ConfigureArmor(string output){foreach(var pair in ArmorIds(output))Command("sm_tactical_armor_"+pair.Key+" \""+String.Join(",",pair.Value)+"\"");}
    public static void Stop(Process process){if(process==null)return;try{if(!process.HasExited){try{Command("quit");}catch{}if(!process.WaitForExit(5000)){process.Kill();if(!process.WaitForExit(5000))throw new IOException("本地服务端尚未退出，保留本次配置以免清理运行中文件。");}}process.Dispose();LanSession.Cleanup(Root);}catch(InvalidOperationException){}}
}

public static class ServerQuery {
    private static string Zero(BinaryReader r){var b=new List<byte>();byte c;while((c=r.ReadByte())!=0){if(b.Count>=4096)throw new IOException("UDP 服务器字段过长。");b.Add(c);}return Encoding.UTF8.GetString(b.ToArray());}
    public static bool InfoMatches(byte[] data,string map){try{using(var r=new BinaryReader(new MemoryStream(data))){if(r.ReadInt32()!=-1||r.ReadByte()!=0x49)return false;r.ReadByte();Zero(r);return Zero(r)==map&&Zero(r)=="insurgency";}}catch(EndOfStreamException){return false;}}
    public static bool Ready(string address,int port,string map){using(var udp=new UdpClient(System.Net.Sockets.AddressFamily.InterNetwork)){udp.Client.ReceiveTimeout=1000;udp.Connect(address,port);byte[] query=new byte[]{255,255,255,255,84}.Concat(Encoding.ASCII.GetBytes("Source Engine Query\0")).ToArray();udp.Send(query,query.Length);var peer=new System.Net.IPEndPoint(System.Net.IPAddress.Any,0);byte[] reply=udp.Receive(ref peer);if(reply.Length>=9&&reply[4]==0x41){query=query.Concat(reply.Skip(5).Take(4)).ToArray();udp.Send(query,query.Length);reply=udp.Receive(ref peer);}return InfoMatches(reply,map);}}
}

public sealed class LocalRcon : IDisposable {
    private readonly TcpClient client;private readonly NetworkStream stream;private int seq=10;
    public LocalRcon(int port,string password){client=new TcpClient();client.ReceiveTimeout=1500;client.SendTimeout=1500;var connect=client.BeginConnect("127.0.0.1",port,null,null);if(!connect.AsyncWaitHandle.WaitOne(1500)){client.Close();throw new IOException("本地 RCON 连接超时。");}client.EndConnect(connect);stream=client.GetStream();Write(3,1,password);for(int i=0;i<3;i++){var p=Read();if(p.Item2==2){if(p.Item1!=1)throw new IOException("本地 RCON 认证失败。");return;}}throw new IOException("本地 RCON 未返回认证结果。");}
    private void Write(int type,int id,string value){byte[] body=Encoding.UTF8.GetBytes(value);using(var b=new MemoryStream())using(var w=new BinaryWriter(b)){w.Write(body.Length+10);w.Write(id);w.Write(type);w.Write(body);w.Write((short)0);byte[] data=b.ToArray();stream.Write(data,0,data.Length);}}
    private byte[] Bytes(int size){var data=new byte[size];int done=0;while(done<size){int n=stream.Read(data,done,size-done);if(n==0)throw new IOException("RCON 连接已关闭。");done+=n;}return data;}
    private Tuple<int,int,string> Read(){int size=BitConverter.ToInt32(Bytes(4),0);if(size<10||size>4194304)throw new IOException("RCON 响应大小无效。");byte[] data=Bytes(size);return Tuple.Create(BitConverter.ToInt32(data,0),BitConverter.ToInt32(data,4),Encoding.UTF8.GetString(data,8,size-10));}
    public string Execute(string command){int id=++seq;Write(2,id,command);Write(2,++seq,"echo __TACTICAL_RCON_END__");var text=new StringBuilder();for(int i=0;i<256;i++){var p=Read();if(p.Item1==seq||p.Item3.Contains("__TACTICAL_RCON_END__"))return text.ToString();if(p.Item1==id)text.Append(p.Item3);}throw new IOException("RCON 响应过长。");}
    public void Dispose(){stream.Dispose();client.Close();}
}


