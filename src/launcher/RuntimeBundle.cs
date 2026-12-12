using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

public sealed class RuntimeDependencyException : IOException {
    public RuntimeDependencyException(string message):base(message){}
}

internal static class RuntimeBundle {
    internal static readonly string[] RequiredKeys={"ForceRespawn","Tactical_MyNextBotPointer","Tactical_GetLocomotion","Tactical_AddMovementRequest","Tactical_ClearMovementRequests","Tactical_ResetIdleStatus","Tactical_BumpWeapon","Tactical_WeaponSlot","Tactical_SetCurrentStance","Tactical_ResetStance","Tactical_CheckpointThink","Tactical_CounterWaveFinished","Tactical_CounterEndTime"};
    internal static string DataPath(string bundleRoot){return Path.Combine(Path.GetFullPath(bundleRoot),@"server-plugins\gamedata\insurgency.games.txt");}
    internal static string GamedataIssue(string bundleRoot){
        try{
            string path=DataPath(bundleRoot);
            if(!File.Exists(path))return "启动器缺少配套接口配置。请完整解压本版本，保留 server-plugins/gamedata 文件夹。";
            string text=File.ReadAllText(path);
            if(!text.Contains("\"Games\"")||RequiredKeys.Any(key=>!text.Contains("\""+key+"\"")))return "配套接口配置不完整或来自旧版本，请完整解压本版本。";
            return null;
        }catch(IOException){return "配套接口配置暂时无法读取。";}catch(UnauthorizedAccessException){return "配套接口配置没有读取权限。";}
    }
    private sealed class Update {
        internal string Target,Backup;
        internal byte[] Bytes,Previous;
    }
    internal static void Sync(string serverRoot,string bundleRoot){
        string root=Path.GetFullPath(serverRoot),bundle=Path.GetFullPath(bundleRoot);
        string plugins=Path.Combine(root,@"insurgency\addons\sourcemod\plugins"),data=Path.Combine(root,@"insurgency\addons\sourcemod\gamedata"),backups=Path.Combine(root,"launcher-backups");
        if(!File.Exists(Path.Combine(root,"srcds.exe"))||!Directory.Exists(plugins))throw new IOException("本地服务端目录不完整。");
        string plugin=Path.Combine(bundle,@"server-plugins\tactical_assist.smx");
        if(!File.Exists(plugin)||new FileInfo(plugin).Length<64)throw new IOException("启动器缺少生产插件，请保留同目录 server-plugins 文件夹。");
        byte[] core=File.ReadAllBytes(plugin);
        if(BitConverter.ToUInt32(core,0)!=0x53504646)throw new IOException("配套生产插件不是有效的 SMX 文件。");
        string issue=GamedataIssue(bundle);if(issue!=null)throw new IOException(issue);
        var updates=new[]{new Update{Target=Path.Combine(data,"insurgency.games.txt"),Bytes=File.ReadAllBytes(DataPath(bundle))},new Update{Target=Path.Combine(plugins,"tactical_assist.smx"),Bytes=core}};
        foreach(string path in new[]{root,plugins,data,backups,bundle,Path.Combine(bundle,"server-plugins"),Path.GetDirectoryName(DataPath(bundle)),plugin,DataPath(bundle)}.Concat(updates.Select(u=>u.Target)))
            if((File.Exists(path)||Directory.Exists(path))&&(File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)throw new IOException("插件同步路径不能是链接。");
        var changed=new List<Update>();
        foreach(var update in updates){update.Previous=File.Exists(update.Target)?File.ReadAllBytes(update.Target):null;if(update.Previous==null||!update.Previous.SequenceEqual(update.Bytes))changed.Add(update);}
        if(changed.Count==0)return;
        Directory.CreateDirectory(data);Directory.CreateDirectory(backups);var applied=new List<Update>();
        try{
            foreach(var update in changed){update.Backup=update.Previous==null?null:Path.Combine(backups,Path.GetFileName(update.Target)+"-"+Guid.NewGuid().ToString("N")+".bak");Replace(update.Target,update.Bytes,update.Backup);applied.Add(update);}
        }catch(Exception failure){
            try{for(int i=applied.Count-1;i>=0;i--){var update=applied[i];if(update.Previous==null)File.Delete(update.Target);else Replace(update.Target,update.Previous,null);}}
            catch(Exception rollback){throw new IOException("更新未完成且自动恢复失败。请检查 launcher-backups 后重试；本次不会开服。",new AggregateException(failure,rollback));}
            throw new IOException("配套插件与接口配置更新失败，已恢复原文件；本次不会开服。",failure);
        }
    }
    private static void Replace(string target,byte[] bytes,string backup){
        string temp=Path.Combine(Path.GetDirectoryName(target),".codex-bundle-"+Guid.NewGuid().ToString("N")+".tmp");
        try{File.WriteAllBytes(temp,bytes);if(File.Exists(target))File.Replace(temp,target,backup);else File.Move(temp,target);}finally{if(File.Exists(temp))File.Delete(temp);}
    }
}
