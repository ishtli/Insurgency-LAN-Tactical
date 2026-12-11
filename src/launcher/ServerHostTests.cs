using System;
using System.Collections.Generic;
using System.IO;
using System.Threading;

public static class ServerHostTests {
    private sealed class FakeServer : IHostedServer {
        public bool Exited,FailQuery,FailStop;
        public int Stops;
        public bool HasExited {get{return Exited;}}
        public int ExitCode {get{return 23;}}
        public ServerHostSample ReadSample(){if(FailQuery)throw new IOException("test query timeout");return new ServerHostSample{Map="contact_coop",Players="0 humans, 5 bots (48 max)",At=DateTime.UtcNow};}
        public void Stop(){Stops++;if(FailStop)throw new IOException("test cleanup lock");Exited=true;}
    }
    private static void Check(bool value,string message){if(!value)throw new Exception(message);}
    private static void Until(ServerHostSession host,Func<bool> done){var until=DateTime.UtcNow.AddSeconds(5);while(!done()&&DateTime.UtcNow<until){host.Tick(DateTime.UtcNow);Thread.Sleep(5);}Check(done(),"Host lifecycle test timed out: "+host.Message);}
    public static void Run(List<string> log){
        var profile=SessionProfile.CreateMain(true);var content=new LocalContent();var fake=new FakeServer();
        var host=new ServerHostSession((p,c,t)=>{Check(p.Enemies==20,"Host did not snapshot the selected preset");return fake;});
        host.Start(profile,content);profile.Enemies=35;Until(host,()=>host.State==ServerHostState.Running);
        host.Tick(DateTime.UtcNow.AddMinutes(4));Check(host.Active&&fake.Stops==0,"Headless room expired without a local game client");
        bool duplicate=false;try{host.Start(profile,content);}catch(InvalidOperationException){duplicate=true;}Check(duplicate,"Duplicate server start accepted");
        fake.FailQuery=true;host.Refresh();Until(host,()=>host.QueryFailures>0);Check(host.State==ServerHostState.Running&&fake.Stops==0,"Query timeout stopped a running server");
        fake.FailQuery=false;host.Refresh();Until(host,()=>host.Sample!=null&&host.QueryFailures==0);
        host.Stop();Until(host,()=>!host.Active);Check(host.State==ServerHostState.Stopped&&fake.Stops==1,"Explicit stop did not clean up exactly once");

        var cancelled=new ServerHostSession((p,c,t)=>{t.WaitHandle.WaitOne();t.ThrowIfCancellationRequested();return new FakeServer();});
        cancelled.Start(profile,content);cancelled.Stop();Until(cancelled,()=>!cancelled.Active);Check(cancelled.State==ServerHostState.Stopped,"Startup cancellation reported as a crash");
        using(var gate=new ManualResetEventSlim(false)){
            var late=new FakeServer();var race=new ServerHostSession((p,c,t)=>{gate.Wait();return late;});race.Start(profile,content);race.Stop();gate.Set();Until(race,()=>!race.Active);Check(late.Stops==1,"A server that finished starting during cancellation was orphaned");
        }
        var failure=new ServerHostSession((p,c,t)=>{throw new IOException("test occupied port");});failure.Start(profile,content);Until(failure,()=>!failure.Active);Check(failure.State==ServerHostState.Faulted&&failure.Message.Contains("test occupied port"),"Startup failure lost its cause");
        var crashed=new FakeServer();var crashHost=new ServerHostSession((p,c,t)=>crashed);crashHost.Start(profile,content);Until(crashHost,()=>crashHost.State==ServerHostState.Running);crashed.Exited=true;Until(crashHost,()=>!crashHost.Active);Check(crashHost.State==ServerHostState.Faulted&&crashHost.Message.Contains("23")&&crashed.Stops==1,"Unexpected process exit was not detected/cleaned");
        var locked=new FakeServer{FailStop=true};var retry=new ServerHostSession((p,c,t)=>locked);retry.Start(profile,content);Until(retry,()=>retry.State==ServerHostState.Running);retry.Stop();Until(retry,()=>retry.State==ServerHostState.Faulted);Check(retry.Active&&retry.CanStop,"Failed stop lost the owned handle or retry action");retry.Tick(DateTime.UtcNow);Check(locked.Stops==1,"Failed stop entered an automatic retry loop");locked.FailStop=false;retry.Stop();Until(retry,()=>!retry.Active);Check(locked.Stops==2,"Explicit retry did not finish cleanup");
        var sample=ServerHostSample.Parse("hostname: Test\nmap : contact_coop at: 0 0 0\nplayers : 1 humans, 5 bots (48 max)\n# 2 player STEAM_PRIVATE 192.0.2.1\n","CPU In Out Uptime Users FPS Players\n2.0 0.0 0.0 3 1 64.0 6\n");
        Check(sample.Map=="contact_coop"&&sample.Players=="1 humans, 5 bots (48 max)"&&sample.Fps=="64.0"&&!sample.Players.Contains("PRIVATE"),"Aggregate server status parser failed");
        var emptyRoom=ServerHostSample.Parse("TACTICAL_ROOM map=district_coop humans=0 friendlies=0 enemies=5 capacity=4\n","");
        Check(emptyRoom.Map=="district_coop"&&emptyRoom.Humans==0&&emptyRoom.Enemies==5,"Empty server plugin status lost its map or population");
        log.Add("PASS: independent host survives no-client idle; immutable launch preset; duplicate rejection; query failure/recovery; cancelled/late startup; process exit; failed-stop retry; aggregate map/player/FPS parsing without player identifiers");
    }
}
