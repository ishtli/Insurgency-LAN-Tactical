using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;

public sealed class ReplayWeaponStats {
    public string Weapon,Range;public int Events,HeadEvents,AmbiguousTraces;public double RawDamage,HpLoss,MaxHpLoss;
}
public sealed class ReplayLifeStats {
    public int UserId,Life,Events;public double HpLoss,FirstHit=-1,LastHit=-1,Death=-1;
    public double FirstHitToDeath {get{return Death<0||FirstHit<0?-1:Math.Max(0,Death-FirstHit);}}
}
public sealed class ReplayReview {
    public int Schema=1;[ScriptIgnore]public string SourceFile;public string Map,Build,EndReason;
    public string LogFile {get{return Path.GetFileName(SourceFile);}}
    public string Session;public int Part,ActorSnapshots,HumanShots,GrenadesThrown,GrenadeDetonations,ObserverAnomalies;
    public int FriendlyWarnings,FriendlyReleases,FriendlyWarningLate;
    public Dictionary<string,int> Decisions=new Dictionary<string,int>();
    public long StartedUnix;public bool Closed,Testing;public double StartTime,EndTime;
    public int Lines,InvalidLines,Events,DamageEvents,HumanDeaths,Kills,PersonalRespawns,StageRetries,ShotSamples,FloorSamples,VisibleFloorAnomalies,AimMismatches,UnknownEvents;
    public int TimelineOmitted,ConfigChangesOmitted;public Dictionary<string,int> EventCounts=new Dictionary<string,int>();
    public Dictionary<string,string> Configuration=new Dictionary<string,string>();
    public List<string> ConfigurationChanges=new List<string>(),Timeline=new List<string>(),Warnings=new List<string>();
    public List<ReplayWeaponStats> Weapons=new List<ReplayWeaponStats>();public List<ReplayLifeStats> Lives=new List<ReplayLifeStats>();
    public Dictionary<string,double> Counters=new Dictionary<string,double>();
    [ScriptIgnore]public string TextPath {get{return SourceFile+".review.txt";}}[ScriptIgnore]public string JsonPath {get{return SourceFile+".review.json";}}
}

public static class ReplayAnalysis {
    public static string LogDirectory {get{return Path.Combine(ManagedServer.Root,@"insurgency\addons\sourcemod\data\lan-replays");}}
    private static string S(Dictionary<string,object> row,string key,string fallback=""){object value;return row.TryGetValue(key,out value)&&value!=null?Clean(Convert.ToString(value,CultureInfo.InvariantCulture),512):fallback;}
    private static double D(Dictionary<string,object> row,string key,double fallback=0){double value;return Double.TryParse(S(row,key),NumberStyles.Float,CultureInfo.InvariantCulture,out value)&&!Double.IsNaN(value)&&!Double.IsInfinity(value)?value:fallback;}
    private static int I(Dictionary<string,object> row,string key,int fallback=0){double n=D(row,key,fallback);return n>=Int32.MinValue&&n<=Int32.MaxValue?(int)n:fallback;}
    private static string Clean(string value,int limit){return new string(value.Take(limit).Select(ch=>Char.IsControl(ch)?' ':ch).ToArray());}
    private static string Time(double seconds){return TimeSpan.FromSeconds(Math.Max(0,Math.Min(seconds,31536000))).ToString(@"hh\:mm\:ss",CultureInfo.InvariantCulture);}
    // Discard an overlong line while streaming; never allocate its full contents.
    private static string ReadBoundedLine(StreamReader reader,out bool tooLong){var line=new StringBuilder(1024);tooLong=false;bool any=false;int ch;while((ch=reader.Read())!=-1){any=true;if(ch=='\n')break;if(line.Length<8192)line.Append((char)ch);else tooLong=true;}return any?line.ToString().TrimEnd('\r'):null;}
    private static void AddTimeline(ReplayReview r,string value){if(r.Timeline.Count<3000)r.Timeline.Add(value);else r.TimelineOmitted++;}
    private static bool ConfigAllowed(string name){string lower=name.ToLowerInvariant();if(new[]{"steamid","host_ip","password","secret"}.Any(lower.Contains))return false;return name.StartsWith("sm_tactical_",StringComparison.Ordinal)||name.StartsWith("bot_",StringComparison.Ordinal)||name.StartsWith("ins_bot_",StringComparison.Ordinal)||new[]{"ins_cache_health","mp_checkpoint_counterattack_disable","mp_checkpoint_disable_victory","sv_cheats","mp_theater_override"}.Contains(name);}
    private static string Stage(Dictionary<string,object> row){int stage=I(row,"stage",-1);return stage>=0&&stage<26?((char)('A'+stage)).ToString():"?";}
    public static ReplayReview Read(string path){
        path=Path.GetFullPath(path);var file=new FileInfo(path);if(!file.Exists)throw new FileNotFoundException(UiText.T("未找到复盘日志。"),path);if(file.Length>268435456)throw new InvalidDataException(UiText.T("单个复盘日志不能超过 256 MiB。"));
        var r=new ReplayReview{SourceFile=path};var json=new JavaScriptSerializer{MaxJsonLength=8192,RecursionLimit=12};var weapons=new Dictionary<string,ReplayWeaponStats>();var lives=new Dictionary<string,ReplayLifeStats>();bool header=false;int stateViolations=0;double previousHold=-1;int previousStage=-2;bool previousDefender=false;
        using(var stream=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete))using(var reader=new StreamReader(stream,new UTF8Encoding(false,true),true,65536)){
            bool longLine;string line;while((line=ReadBoundedLine(reader,out longLine))!=null){r.Lines++;if(r.Lines>1500000)throw new InvalidDataException(UiText.T("日志超过 150 万条记录，请拆分后读取。"));if(longLine){r.InvalidLines++;continue;}if(String.IsNullOrWhiteSpace(line))continue;
                Dictionary<string,object> row;try{row=json.Deserialize<Dictionary<string,object>>(line);if(row==null||I(row,"schema")!=1){r.InvalidLines++;continue;}}catch(ArgumentException){r.InvalidLines++;continue;}catch(InvalidOperationException){r.InvalidLines++;continue;}
                string type=S(row,"event");if(!header){if(type!="session_start")throw new InvalidDataException(UiText.T("这不是本启动器的结构化复盘日志：缺少 session_start 文件头。"));header=true;r.Map=Clean(S(row,"map","unknown"),128);r.Build=Clean(S(row,"build","unknown"),32);r.Testing=I(row,"testing")==1;r.StartedUnix=(long)D(row,"wall_unix");r.StartTime=D(row,"time");}
                if(type=="session_start"){r.Session=S(row,"session");r.Part=I(row,"part",1);}
                r.Events++;int count;r.EventCounts.TryGetValue(type,out count);if(r.EventCounts.Count<100||r.EventCounts.ContainsKey(type))r.EventCounts[type]=count+1;r.EndTime=Math.Max(r.EndTime,D(row,"time",r.StartTime));double now=D(row,"time")-r.StartTime;string mark=Time(now)+"  "+Stage(row)+UiText.T(" 点  ");
                if(type=="config"){
                    string name=S(row,"name"),value=S(row,"value");if(!ConfigAllowed(name))continue;string prior;if(r.Configuration.TryGetValue(name,out prior)&&prior!=value){if(r.ConfigurationChanges.Count<1000)r.ConfigurationChanges.Add(Time(now)+"  "+name+": "+prior+" → "+value);else r.ConfigChangesOmitted++;}if(r.Configuration.Count<256||r.Configuration.ContainsKey(name))r.Configuration[name]=value;
                }else if(type=="damage"){
                    r.DamageEvents++;string weapon=Clean(S(row,"weapon","unknown"),64);double metres=D(row,"metres",-1);string range=metres<0?UiText.T("未知距离"):metres<=10?"≤10 m":metres<=50?"10–50 m":">50 m";string key=weapon+"|"+range;ReplayWeaponStats w;if(!weapons.TryGetValue(key,out w)){if(weapons.Count>=256)key=UiText.T("其他|其他");if(!weapons.TryGetValue(key,out w)){w=new ReplayWeaponStats{Weapon=weapons.Count>=256?UiText.T("其他"):weapon,Range=weapons.Count>=256?UiText.T("其他"):range};weapons[key]=w;}}
                    double loss=Math.Max(0,D(row,"hp_loss"));w.Events++;w.RawDamage+=Math.Max(0,D(row,"raw"));w.HpLoss+=loss;w.MaxHpLoss=Math.Max(w.MaxHpLoss,loss);if(I(row,"trace_group_last",-1)==1)w.HeadEvents++;if(I(row,"trace_count")>1)w.AmbiguousTraces++;
                    string lifeKey=I(row,"userid")+"/"+I(row,"life");ReplayLifeStats life;if(!lives.TryGetValue(lifeKey,out life)&&lives.Count<10000){life=new ReplayLifeStats{UserId=I(row,"userid"),Life=I(row,"life")};lives[lifeKey]=life;}if(life!=null){life.Events++;life.HpLoss+=loss;double at=D(row,"time");if(life.FirstHit<0||at<life.FirstHit)life.FirstHit=at;life.LastHit=Math.Max(life.LastHit,at);}
                }else if(type=="death"){
                    if(I(row,"human_victim")==1){r.HumanDeaths++;string key=I(row,"userid")+"/"+I(row,"life");ReplayLifeStats life;if(!lives.TryGetValue(key,out life)&&lives.Count<10000){life=new ReplayLifeStats{UserId=I(row,"userid"),Life=I(row,"life")};lives[key]=life;}if(life!=null)life.Death=D(row,"time");AddTimeline(r,mark+UiText.T("玩家 #")+I(row,"userid")+UiText.T(" 阵亡，已用 ")+I(row,"used")+" / "+I(row,"budget"));}else if(I(row,"human_attacker",1)==1)r.Kills++;
                }else if(type=="shot_sample"){
                    r.ShotSamples++;if(I(row,"floor_before_candidate")==1)r.FloorSamples++;if(I(row,"visible")==1&&I(row,"floor_before_candidate")==1&&D(row,"bullet_error")>20)r.VisibleFloorAnomalies++;if(I(row,"candidate")>0&&D(row,"command_error",180)>=0&&D(row,"command_error",180)<10&&D(row,"command_age",0)>=0&&D(row,"command_age",0)<=0.05&&(D(row,"eye_error")>30||D(row,"bullet_error")>30))r.AimMismatches++;
                }else if(type=="stage_failed"){r.StageRetries++;AddTimeline(r,mark+UiText.T("失败重试 #")+I(row,"retry")+UiText.T("，回到进攻，补满 ")+I(row,"budget")+UiText.T(" 次；来源=")+(I(row,"from_defense")==1?UiText.T("守点"):UiText.T("进攻"))+(I(row,"point_lost")==1?UiText.T(" / 据点丢失或独占超时"):UiText.T(" / 真人额度耗尽或回合失败")));}
                else if(type=="personal_respawn"){r.PersonalRespawns++;AddTimeline(r,mark+UiText.T("玩家 #")+I(row,"userid")+UiText.T(" 个人复活，已用 ")+I(row,"used")+" / "+I(row,"budget"));}
                else if(type=="stage_enter"||type=="defense_enter"||type=="stage_restored"||type=="round_end"||type=="stage_restart")AddTimeline(r,mark+(type=="stage_enter"?UiText.T("开始进攻，额度 ")+I(row,"budget"):type=="defense_enter"?UiText.T("转入守点，沿用剩余额度"):type=="stage_restored"?UiText.T("恢复进攻完成，额度 ")+I(row,"budget"):type=="stage_restart"?UiText.T("开始恢复当前目标"):UiText.T("原生回合结束，winner=")+I(row,"winner")+"，waiting="+I(row,"waiting")+"，restoring="+I(row,"restoring")));
                else if(type=="state"){
                    double hold=D(row,"hold_remaining");int at=I(row,"stage",-1);bool defender=I(row,"hold_defenders",I(row,"hold_human"))==1;if(I(row,"defense")==1&&previousStage==at&&previousDefender&&defender&&I(row,"waiting")==0&&I(row,"restoring")==0&&hold<previousHold-0.1)stateViolations++;previousHold=hold;previousStage=at;previousDefender=defender;
                }else if(type=="actor_state"){r.ActorSnapshots++;if(I(row,"human")==1&&I(row,"alive")==1&&I(row,"observer_mode")!=0)r.ObserverAnomalies++;}
                else if(type=="player_fire")r.HumanShots++;
                else if(type=="grenade_thrown")r.GrenadesThrown++;
                else if(type=="grenade_detonate")r.GrenadeDetonations++;
                else if(type=="buddy_grenade_warning"){r.FriendlyWarnings++;AddTimeline(r,mark+UiText.T("友军 #")+I(row,"userid")+UiText.T(" 投掷预警，接收者 ")+I(row,"listeners"));}
                else if(type=="buddy_grenade_release"){r.FriendlyReleases++;if(I(row,"warned")!=1||D(row,"lead_ms")<(ModernUi(r)?100:800))r.FriendlyWarningLate++;AddTimeline(r,mark+UiText.T("友军 #")+I(row,"userid")+UiText.T(" 投掷出手，提醒提前 ")+D(row,"lead_ms").ToString("0",CultureInfo.InvariantCulture)+" ms");}
                else if(type=="defense_control_clock"){r.Counters["defense_controlled_seconds"]=D(row,"controlled");r.Counters["defense_required_seconds"]=D(row,"required");r.Counters["defense_remaining_seconds"]=D(row,"remaining");}
                else if(type=="defense_control_complete")AddTimeline(r,mark+UiText.T("实际控制时间达标，守点完成"));
                else if(type=="enemy_stage_redeploy")AddTimeline(r,mark+UiText.T("敌军重新部署 #")+I(row,"userid"));
                else if(type=="squad_counters"){foreach(string key in new[]{"route_plans","route_blocked","side_lanes","backoffs","moving_fire_frames","rear_watch_frames","warning_late","posture_changes","yield_frames","separation_frames"})if(row.ContainsKey(key))r.Counters["squad_"+key]=D(row,key);}
                else if(type=="ai_decision"){string key=(I(row,"team")==2?UiText.T("友军 / "):UiText.T("敌军 / "))+S(row,"action");int prior;r.Decisions.TryGetValue(key,out prior);if(r.Decisions.Count<100||r.Decisions.ContainsKey(key))r.Decisions[key]=prior+1;}
                else if(type=="counters"){foreach(string key in new[]{"captured","replaced","sampled","rifle_pass","rifle_fail","far_aimed_shots","exact_hearing","team_reports","support_orders","support_plans","throws","throws_aborted","throw_no_ammo","throw_no_arc","throw_ally_blocked","throw_queued","throw_self_defense","throw_safety_recheck","aim_threats","move_recoveries","move_safe_steps","move_hold_frames","rush_plans","rush_aborts","buddy_warnings","human_sight_reports","human_sound_reports","decisions_recorded","grenade_events","human_shots"})if(row.ContainsKey(key))r.Counters[key]=D(row,key);}
                else if(type=="session_end"){r.Closed=true;r.EndReason=S(row,"reason");}
                else if(type=="record_limit")r.Warnings.Add(UiText.T("记录达到 256 MiB 上限，此后的内容未保存。"));
                else if(!new[]{"session_start","recording_started","configs_executed","player_spawn","life_used","round_start","respawn_placement","disconnect"}.Contains(type))r.UnknownEvents++;
            }
        }
        if(!header)throw new InvalidDataException(UiText.T("日志为空或没有有效文件头。"));r.Weapons=weapons.Values.OrderByDescending(w=>w.HpLoss).ToList();r.Lives=lives.Values.OrderBy(l=>l.UserId).ThenBy(l=>l.Life).ToList();
        if(!r.Closed)r.Warnings.Add(UiText.T("未发现正常关闭标记：文件可能仍在写入，或服务端异常退出。已读取完整有效行。"));if(r.InvalidLines>0)r.Warnings.Add(UiText.T("跳过 ")+r.InvalidLines+UiText.T(" 条损坏、过长或未写完的记录。"));if(r.VisibleFloorAnomalies>0)r.Warnings.Add(UiText.T("发现 ")+r.VisibleFloorAnomalies+UiText.T(" 个可见候选目标前的异常落地采样，需要结合对应射击记录检查。"));if(r.AimMismatches>0)r.Warnings.Add(UiText.T("发现 ")+r.AimMismatches+UiText.T(" 个指令方向与实际视角 / 出枪方向明显不一致的采样。"));if(stateViolations>0)r.Warnings.Add(UiText.T("发现 ")+stateViolations+UiText.T(" 个连续有我方在点时敌方控点倒计时仍减少的可疑区间（1 秒状态采样，只是排查线索）。"));return r;
    }
    private static bool ModernUi(ReplayReview r){Version version;return Version.TryParse((r.Build??"").Split('-')[0],out version)&&version.CompareTo(new Version(1,0,9))>=0;}
    private static string TacticsText(ReplayReview r,string gun){string raw;if(!r.Configuration.TryGetValue("sm_tactical_ai_tactics",out raw)||raw=="-1")raw=gun;int value;if(ModernUi(r)&&Int32.TryParse(raw,out value)&&value>=4&&value<=10)return (value-4).ToString(CultureInfo.InvariantCulture);return raw??UiText.T("未知");}
    public static string Text(ReplayReview r){
        var b=new StringBuilder();b.AppendLine(UiText.T("Insurgency 离线复盘  /  日志 schema 1"));if(r.Testing)b.AppendLine(UiText.T("测试模式记录：可能包含机器人替身，用于功能验证，不是玩家实战成绩。"));b.AppendLine(UiText.T("地图：")+r.Map+UiText.T("    插件：")+r.Build+UiText.T("    时长：")+Time(r.EndTime-r.StartTime));string level;r.Configuration.TryGetValue("sm_tactical_ai_preset",out level);b.AppendLine(UiText.T("最后难度：")+(level??UiText.T("未知"))+UiText.T("    战术难度：")+TacticsText(r,level)+UiText.T("    完整关闭：")+(r.Closed?UiText.T("是（")+r.EndReason+"）":UiText.T("否")));
        b.AppendLine(UiText.T("玩家阵亡 ")+r.HumanDeaths+UiText.T("；个人复活 ")+r.PersonalRespawns+UiText.T("；阶段失败重试 ")+r.StageRetries+UiText.T("；玩家击杀 ")+r.Kills+"。");b.AppendLine(UiText.T("玩家受击事件 ")+r.DamageEvents+UiText.T("；射击采样 ")+r.ShotSamples+UiText.T("；朝地异常线索 ")+r.VisibleFloorAnomalies+UiText.T("；指令 / 出枪偏差线索 ")+r.AimMismatches+"。");
        b.AppendLine();foreach(string warning in r.Warnings)b.AppendLine(UiText.T("注意：")+warning);
        b.AppendLine(UiText.T("受击开关开启期间记录全部实际扣血 / 扣甲事件；霰弹可一次产生多个事件，不能当成子弹数。原始伤害与实际扣血分开；致死扣血受剩余 HP 截断。护甲等级来自装备，m_ArmorValue 不是防护等级。"));
        b.AppendLine(UiText.T("射击按全服限速轮流抽样，不代表完整命中率。候选目标是开枪瞬间夹角最近的真人，未必是原生目标；世界射线是最多延后 0.25 秒的复查。可见 / 朝地告警只是线索，不直接证明 AI 故障。"));
        b.AppendLine();b.AppendLine(UiText.T("受击按武器 / 距离汇总（每条事件）"));foreach(var w in r.Weapons)b.AppendLine(String.Format(CultureInfo.InvariantCulture,UiText.T("{0} | {1} | {2} 事件 | 平均扣血 {3:0.0} | 平均原始伤害 {4:0.0} | 头部末次追踪 {5} | 多追踪事件 {6}"),w.Weapon,w.Range,w.Events,w.HpLoss/Math.Max(1,w.Events),w.RawDamage/Math.Max(1,w.Events),w.HeadEvents,w.AmbiguousTraces));
        b.AppendLine();b.AppendLine(UiText.T("个人生命记录（首次受击至死亡，不是暴露至命中时间）"));foreach(var l in r.Lives.Take(200))b.AppendLine(String.Format(CultureInfo.InvariantCulture,UiText.T("玩家 #{0} / 第 {1} 次出生：{2} 受击事件，扣血 {3:0.0}，首次受击至死亡 {4}"),l.UserId,l.Life,l.Events,l.HpLoss,l.FirstHitToDeath<0?UiText.T("未记录死亡"):l.FirstHitToDeath.ToString("0.000",CultureInfo.InvariantCulture)+UiText.T(" 秒")));if(r.Lives.Count>200)b.AppendLine(UiText.T("其余生命记录见 review.json。"));
        b.AppendLine();b.AppendLine(UiText.T("游玩过程：真人开火 ")+r.HumanShots+UiText.T("；角色快照 ")+r.ActorSnapshots+UiText.T("；投掷出手 / 爆炸事件 ")+r.GrenadesThrown+" / "+r.GrenadeDetonations+UiText.T("；存活角色仍处于观察模式的快照 ")+r.ObserverAnomalies+"。");
        b.AppendLine(UiText.T("友军投掷：预警 ")+r.FriendlyWarnings+UiText.T("；出手 ")+r.FriendlyReleases+UiText.T("；提醒不足 ")+(ModernUi(r)?100:800)+UiText.T(" ms 或缺失 ")+r.FriendlyWarningLate+UiText.T("。服务端下发记录不代表实际听感。"));
        b.AppendLine(UiText.T("真人状态每秒记录，双方 Bot 每 2 秒记录；快照不是逐帧录像。库存、位置、速度、视角、情报年龄和动作状态保存在原始 JSONL，可用于检查卡住、切枪与投掷冲突。观察模式计数也可能包含出生过渡，须结合时间线判断。"));
        b.AppendLine(UiText.T("本段 AI 决策事件"));foreach(var pair in r.Decisions.OrderBy(p=>p.Key))b.AppendLine(pair.Key+" = "+pair.Value);
        b.AppendLine();b.AppendLine(UiText.T("AI 诊断累计计数（可跨日志分段延续，不能当成真实命中率）"));foreach(var pair in r.Counters)b.AppendLine(pair.Key+" = "+pair.Value.ToString("0",CultureInfo.InvariantCulture));
        b.AppendLine();b.AppendLine(UiText.T("阶段 / 复活时间线"));foreach(string item in r.Timeline)b.AppendLine(item);if(r.TimelineOmitted>0)b.AppendLine(UiText.T("另有 ")+r.TimelineOmitted+UiText.T(" 条时间线事件，原始文件保留。"));
        b.AppendLine();b.AppendLine(UiText.T("配置变化（含原生参数复位、投票或阶段临时值）"));foreach(string item in r.ConfigurationChanges)b.AppendLine(item);if(r.ConfigChangesOmitted>0)b.AppendLine(UiText.T("其余变化见原始文件。"));
        b.AppendLine();b.AppendLine(UiText.T("最后实际配置"));foreach(var pair in r.Configuration.OrderBy(p=>p.Key))b.AppendLine(pair.Key+" = "+pair.Value);return b.ToString();
    }
    private static void WriteAtomic(string path,string value){string temp=path+"."+Guid.NewGuid().ToString("N")+".tmp";try{File.WriteAllText(temp,value,new UTF8Encoding(false));if(File.Exists(path))File.Replace(temp,path,null);else File.Move(temp,path);}finally{if(File.Exists(temp))File.Delete(temp);}}
    public static ReplayReview Analyze(string path){var result=Read(path);WriteAtomic(result.TextPath,Text(result));WriteAtomic(result.JsonPath,new JavaScriptSerializer{MaxJsonLength=8388608,RecursionLimit=20}.Serialize(result));return result;}
    public static string[] Files(){return Directory.Exists(LogDirectory)?Directory.GetFiles(LogDirectory,"*.jsonl").OrderByDescending(File.GetLastWriteTimeUtc).ToArray():new string[0];}
    public static int AnalyzeRecent(DateTime since){return AnalyzeFiles(Files(),since);}
    internal static int AnalyzeFiles(IEnumerable<string> paths,DateTime since){int count=0;foreach(string path in paths.Where(p=>File.Exists(p)&&File.GetLastWriteTimeUtc(p)>=since).Take(64)){try{if(File.Exists(path+".review.txt")&&File.Exists(path+".review.json")&&File.GetLastWriteTimeUtc(path+".review.txt")>=File.GetLastWriteTimeUtc(path)&&File.GetLastWriteTimeUtc(path+".review.json")>=File.GetLastWriteTimeUtc(path))continue;Analyze(path);count++;}catch(IOException){}catch(InvalidDataException){}catch(UnauthorizedAccessException){}catch(ArgumentException){}}return count;}
}
