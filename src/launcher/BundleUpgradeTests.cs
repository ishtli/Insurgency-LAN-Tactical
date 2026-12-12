using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

internal static class BundleUpgradeTests {
    private static void Check(bool good,string message){if(!good)throw new Exception(message);}
    internal static void Run(string target,List<string> log){
        string root=Path.Combine(target,"bundle-upgrade-server"),bundle=Path.Combine(target,"bundle-upgrade-source"),plugins=Path.Combine(root,@"insurgency\addons\sourcemod\plugins"),data=Path.Combine(root,@"insurgency\addons\sourcemod\gamedata");
        Directory.CreateDirectory(plugins);Directory.CreateDirectory(data);Directory.CreateDirectory(Path.Combine(bundle,@"server-plugins\gamedata"));
        File.WriteAllText(Path.Combine(root,"srcds.exe"),"fixture only, never run");
        string source=Path.Combine(bundle,@"server-plugins\tactical_assist.smx"),dest=Path.Combine(plugins,"tactical_assist.smx"),dataDest=Path.Combine(data,"insurgency.games.txt"),dataSource=RuntimeBundle.DataPath(bundle);
        byte[] core=new byte[192];core[0]=0x46;core[1]=0x46;core[2]=0x50;core[3]=0x53;
        byte[] old=Enumerable.Repeat((byte)1,128).ToArray();string goodData=File.ReadAllText(RuntimeBundle.DataPath(AppDomain.CurrentDomain.BaseDirectory));
        var profile=SessionProfile.Create("upgrade test",true);
        ManagedServer.AssertBundle(SessionProfile.Create("original",false),bundle);
        Check(ManagedServer.BundleIssue(profile,bundle)!=null,"Missing plugin accepted");File.WriteAllBytes(source,new byte[192]);Check(ManagedServer.BundleIssue(profile,bundle)!=null,"Invalid SMX accepted");
        File.WriteAllBytes(source,core);Check(ManagedServer.BundleIssue(profile,bundle)!=null,"Missing gamedata accepted");
        File.WriteAllText(dataSource,goodData.Replace("\"Tactical_MyNextBotPointer\"","\"RemovedOldInterface\""));Check(ManagedServer.BundleIssue(profile,bundle)!=null,"Legacy gamedata accepted");
        File.WriteAllText(dataSource,goodData);ManagedServer.AssertBundle(profile,bundle);Check(File.ReadAllBytes(source).SequenceEqual(core),"Preflight changed plugin");
        File.WriteAllBytes(dest,old);File.WriteAllText(dataDest,"old server gamedata");ManagedServer.SyncTacticalPlugin(root,bundle);
        Check(File.ReadAllBytes(dest).SequenceEqual(core)&&File.ReadAllText(dataDest)==goodData,"Plugin and gamedata did not upgrade together");
        var backups=Directory.GetFiles(Path.Combine(root,"launcher-backups"));Check(backups.Length==2,"Both replaced files need backups");
        Check(backups.Any(p=>File.ReadAllBytes(p).SequenceEqual(old))&&backups.Any(p=>File.ReadAllText(p)=="old server gamedata"),"Previous bundle not preserved");
        ManagedServer.SyncTacticalPlugin(root,bundle);Check(Directory.GetFiles(Path.Combine(root,"launcher-backups")).Length==2,"Unchanged bundle backed up repeatedly");
        File.Delete(dataSource);bool failed=false;try{ManagedServer.SyncTacticalPlugin(root,bundle);}catch(IOException){failed=true;}
        Check(failed&&File.ReadAllBytes(dest).SequenceEqual(core)&&File.ReadAllText(dataDest)==goodData,"Incomplete bundle changed live files");File.WriteAllText(dataSource,goodData);
        File.WriteAllBytes(dest,old);File.WriteAllText(dataDest,"rollback original");failed=false;
        using(var locked=File.Open(dest,FileMode.Open,FileAccess.Read,FileShare.Read)){try{ManagedServer.SyncTacticalPlugin(root,bundle);}catch(IOException){failed=true;}}
        Check(failed&&File.ReadAllBytes(dest).SequenceEqual(old)&&File.ReadAllText(dataDest)=="rollback original","Second-file failure left a mixed installation");
        string ready="TACTICAL_RUNTIME version=1.0.9 native_navigation=1 pickup_guard=1 posture_gate=1 split_difficulty=1 native_hold=1";ManagedServer.AssertRuntime(profile,ready);
        foreach(string bad in new[]{"Unknown command",ready.Replace("native_navigation=1","native_navigation=0"),ready.Replace("pickup_guard=1","pickup_guard=0"),ready.Replace("posture_gate=1","posture_gate=0"),ready.Replace("split_difficulty=1","split_difficulty=0"),ready.Replace("native_hold=1","native_hold=0")}){failed=false;try{ManagedServer.AssertRuntime(profile,bad);}catch(RuntimeDependencyException){failed=true;}Check(failed,"Unavailable runtime capability accepted");}
        log.Add("PASS: bundle preflight rejects missing/legacy gamedata; paired upgrade preserves both originals, is idempotent and rolls back a locked second file; runtime capability checks reject disabled navigation or pickup protection. No fixture server executable was run.");
    }
}
