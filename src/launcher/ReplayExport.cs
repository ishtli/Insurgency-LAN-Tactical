using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;

public static class ReplayExport {
    private static string Session(string path){
        try{using(var stream=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete))using(var reader=new StreamReader(stream,Encoding.UTF8)){
            var line=new StringBuilder();int ch;while((ch=reader.Read())!=-1&&ch!='\n'&&line.Length<8192)line.Append((char)ch);
            var row=new JavaScriptSerializer{MaxJsonLength=8192,RecursionLimit=8}.Deserialize<Dictionary<string,object>>(line.ToString());object value;
            return row!=null&&row.TryGetValue("event",out value)&&(string)value=="session_start"&&row.TryGetValue("session",out value)?Convert.ToString(value):"";
        }}catch(IOException){return "";}catch(ArgumentException){return "";}catch(InvalidOperationException){return "";}
    }
    private static void Snapshot(string source,string target){
        using(var input=new FileStream(source,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete))using(var output=new FileStream(target,FileMode.CreateNew,FileAccess.Write)){
            long remaining=input.Length;if(remaining>268435456)throw new InvalidDataException(UiText.T("日志超过单文件 256 MiB 上限。"));byte[] buffer=new byte[65536];int count;
            while(remaining>0&&(count=input.Read(buffer,0,(int)Math.Min(buffer.Length,remaining)))>0){output.Write(buffer,0,count);remaining-=count;}
        }
    }
    public static int Bundle(string selected,string destination){
        selected=Path.GetFullPath(selected);destination=Path.GetFullPath(destination);string key=Session(selected);
        var paths=String.IsNullOrEmpty(key)?new[]{selected}:Directory.GetFiles(Path.GetDirectoryName(selected),"*.jsonl").Where(p=>Session(p)==key).OrderBy(p=>p,StringComparer.Ordinal).ToArray();
        if(paths.Length==0)throw new FileNotFoundException(UiText.T("没有可导出的日志。"));if(paths.Length>64)throw new InvalidDataException(UiText.T("同局分段超过 64 份，请分批导出。"));
        string folder=Path.Combine(Path.GetTempPath(),"TacticalReplay-"+Guid.NewGuid().ToString("N")),zip=destination+"."+Guid.NewGuid().ToString("N")+".tmp";Directory.CreateDirectory(folder);
        try{
            long total=0;foreach(string path in paths){total+=new FileInfo(path).Length;if(total>1073741824)throw new InvalidDataException(UiText.T("复盘包原始记录超过 1 GiB，请分批导出。"));string copy=Path.Combine(folder,Path.GetFileName(path));Snapshot(path,copy);ReplayAnalysis.Analyze(copy);}
            File.WriteAllText(Path.Combine(folder,"READ-ME.txt"),UiText.T("真人游玩复盘包 / Tactical Rehearsal\r\n同局地图分段、原始 JSONL、中文摘要与结构化摘要。\r\n记录会标明测试模式；没有标注测试模式不等于本局一定有人游玩。\r\nJSONL 内含匿名局内编号、地图坐标、装备与 AI 状态；不包含昵称、SteamID、IP 或 RCON 密码。\r\n实时导出可能包含未关闭 / 最后半行记录；分析器会跳过不完整行。退出游戏后导出最完整。\r\n射击是限速采样，不能用来计算完整命中率。每 64 MiB 分段；各段有同一 session 和独立 part。\r\n不含游戏资源、原生服务端日志或个人预设。\r\n"),new UTF8Encoding(false));
            ZipFile.CreateFromDirectory(folder,zip,CompressionLevel.Optimal,false);if(File.Exists(destination))File.Replace(zip,destination,null);else File.Move(zip,destination);return paths.Length;
        }finally{if(File.Exists(zip))File.Delete(zip);foreach(string path in Directory.GetFiles(folder))File.Delete(path);Directory.Delete(folder);}
    }
}
