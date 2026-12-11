using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;

public enum ServerHostState { Stopped, Starting, Running, Stopping, Faulted }

public sealed class ServerHostSample {
    public string Map="", Players="—", Fps="—";
    public int ProcessId;
    public int Humans=-1,Friendlies,Enemies;
    public double MemoryMiB;
    public DateTime At;
    public static ServerHostSample Parse(string status,string stats) {
        var sample=new ServerHostSample();
        var map=Regex.Match(status,@"(?m)^\s*map\s*:\s*(\S+)");if(map.Success)sample.Map=map.Groups[1].Value;
        var players=Regex.Match(status,@"(?m)^\s*players\s*:\s*([^\r\n]+)");if(players.Success)sample.Players=players.Groups[1].Value.Trim();
        var room=Regex.Match(status,@"(?m)^TACTICAL_ROOM map=(\S+) humans=(\d+) friendlies=(\d+) enemies=(\d+) capacity=4\s*$");
        if(room.Success){sample.Map=room.Groups[1].Value;sample.Humans=Int32.Parse(room.Groups[2].Value);sample.Friendlies=Int32.Parse(room.Groups[3].Value);sample.Enemies=Int32.Parse(room.Groups[4].Value);}
        // Read only the aggregate lines; never expose player IPs or Steam IDs.
        string[] lines=stats.Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);
        for(int i=0;i+1<lines.Length;i++){
            string[] head=Regex.Split(lines[i].Trim(),@"\s+"),row=Regex.Split(lines[i+1].Trim(),@"\s+");
            int fps=Array.FindIndex(head,s=>s.Equals("FPS",StringComparison.OrdinalIgnoreCase));double value;
            if(fps>=0&&fps<row.Length&&Double.TryParse(row[fps],NumberStyles.Float,CultureInfo.InvariantCulture,out value))sample.Fps=value.ToString("0.0",CultureInfo.InvariantCulture);
        }
        return sample;
    }
}

public interface IHostedServer {
    bool HasExited { get; }
    int ExitCode { get; }
    ServerHostSample ReadSample();
    void Stop();
}

public sealed class ManagedHostedServer : IHostedServer {
    private readonly Process process;
    public ManagedHostedServer(Process value){process=value;}
    public bool HasExited {get{return process.HasExited;}}
    public int ExitCode {get{return process.ExitCode;}}
    public ServerHostSample ReadSample(){
        string state=ManagedServer.Command("status; stats; sm_tactical_room_status");var sample=ServerHostSample.Parse(state,state);
        process.Refresh();sample.ProcessId=process.Id;sample.MemoryMiB=process.WorkingSet64/1048576.0;sample.At=DateTime.UtcNow;return sample;
    }
    public void Stop(){ManagedServer.Stop(process);}
}

// Owns only the dedicated-server process. Client presence and the UI window's
// visibility deliberately have no effect on this lifecycle.
public sealed class ServerHostSession {
    private readonly Func<SessionProfile,LocalContent,CancellationToken,IHostedServer> start;
    private Task<IHostedServer> starting;
    private Task stopping;
    private Task<ServerHostSample> probing;
    private CancellationTokenSource cancellation;
    private IHostedServer server;
    private bool stopRequested;
    private string exitProblem;
    private DateTime nextProbe;
    private int generation,probeGeneration;
    public ServerHostState State {get;private set;}
    public string Message {get;private set;}
    public string QueryError {get;private set;}
    public int QueryFailures {get;private set;}
    public int CompletedRuns {get;private set;}
    public DateTime StartedAt {get;private set;}
    public ServerHostSample Sample {get;private set;}
    public SessionProfile Profile {get;private set;}
    public bool Active {get{return starting!=null||stopping!=null||server!=null;}}
    public bool CanStop {get{return Active&&State!=ServerHostState.Stopping;}}
    public ServerHostSession():this((p,c,t)=>new ManagedHostedServer(ManagedServer.Start(p,c,t))){}
    public ServerHostSession(Func<SessionProfile,LocalContent,CancellationToken,IHostedServer> factory){start=factory;State=ServerHostState.Stopped;Message="服务器尚未启动。";}
    public void Start(SessionProfile profile,LocalContent content){
        if(Active)throw new InvalidOperationException("服务器正在运行或正在处理启动／停止，请稍候。");
        Profile=profile.Clone();generation++;cancellation=new CancellationTokenSource();stopRequested=false;exitProblem=null;Sample=null;QueryError=null;QueryFailures=0;
        StartedAt=DateTime.UtcNow;State=ServerHostState.Starting;Message="正在准备资源并启动服务端，首次启动可能需要几分钟。";
        var token=cancellation.Token;var snapshot=Profile.Clone();starting=Task.Factory.StartNew(()=>start(snapshot,content,token));
    }
    public void Stop(){
        if(!Active)return;stopRequested=true;State=ServerHostState.Stopping;Message="正在停止服务器并清理本次配置…";
        if(starting!=null)cancellation.Cancel();else BeginStop();
    }
    private void BeginStop(){if(stopping==null&&server!=null){var owned=server;stopping=Task.Factory.StartNew(()=>owned.Stop());}}
    private static Exception Failure(Task task){return task.Exception==null?new OperationCanceledException():task.Exception.Flatten().InnerExceptions[0];}
    private void Finish(string problem){
        server=null;starting=null;stopping=null;if(cancellation!=null){cancellation.Dispose();cancellation=null;}
        State=problem==null?ServerHostState.Stopped:ServerHostState.Faulted;Message=problem??"服务器已停止。";CompletedRuns++;
    }
    public void Refresh(){nextProbe=DateTime.MinValue;}
    public void Tick(DateTime now){
        // Drain the old probe even after a stop. Do not apply its result to a new room.
        if(probing!=null&&probing.IsCompleted){
            var done=probing;probing=null;
            if(done.IsFaulted){var error=Failure(done);if(State==ServerHostState.Running&&probeGeneration==generation){QueryError=error.Message;QueryFailures++;}}
            else if(!done.IsCanceled&&State==ServerHostState.Running&&probeGeneration==generation&&done.Result.At>=StartedAt){Sample=done.Result;QueryError=null;QueryFailures=0;}
        }
        if(starting!=null&&starting.IsCompleted){
            var done=starting;starting=null;
            if(done.IsFaulted||done.IsCanceled){var error=Failure(done);Finish(error is OperationCanceledException?null:"服务器启动失败："+error.Message);return;}
            server=done.Result;
            if(stopRequested){BeginStop();}else{State=ServerHostState.Running;Message="服务器运行中。";nextProbe=DateTime.MinValue;}
        }
        if(stopping!=null&&stopping.IsCompleted){
            var done=stopping;stopping=null;
            if(done.IsFaulted||done.IsCanceled){State=ServerHostState.Faulted;Message="停止或清理未完成，请重试停止："+Failure(done).Message;return;}
            Finish(exitProblem);return;
        }
        if(server==null||State==ServerHostState.Stopping||State==ServerHostState.Faulted)return;
        if(server.HasExited){exitProblem="服务端意外退出，退出码："+server.ExitCode;State=ServerHostState.Stopping;Message=exitProblem;BeginStop();return;}
        if(State==ServerHostState.Running&&probing==null&&now>=nextProbe){var owned=server;nextProbe=now.AddSeconds(5);probeGeneration=generation;probing=Task.Factory.StartNew(()=>owned.ReadSample());}
    }
}
