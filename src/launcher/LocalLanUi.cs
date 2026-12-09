using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;

public sealed class LanForm : Form {
    private readonly GameInstall install;
    private LocalContent content;
    private SessionProfile profile;
    private readonly string dataDir;
    private TextBox rootBox, profileName, instructions, optionNotes;
    private ComboBox mapBox, playerBox, difficultyBox, savedBox, enemyCount,shareAddress;
    private NumericUpDown friendlyCount, maxRounds;
    private CheckBox friendlyFire, virtualLan, moduleEnabled;
    private ListView moduleList;
    private Panel optionPanel;
    private Label status, moduleTitle, moduleStatus, selectionSummary, presetStatus;
    private Button startButton, clientButton, restoreButton;
    private TabControl tabs;
    private Panel hostContent;
    private GroupBox stageSection;
    private TableLayoutPanel stageTable;
    private CheckBox stageCarryMax;
    private static readonly string[] HomeStageKeys={"lives","retryBonus","carryFixed","carryLives"};
    private readonly Dictionary<string,Control> stageEditors=new Dictionary<string,Control>();
    private ListBox replayList;
    private TextBox replaySummary;
    private bool binding, settingQuick, sessionActive, seenGame, hiddenAfterClose;
    private string activeRoot;
    private DateTime launchTime;
    private Process server;
    private readonly Timer timer=new Timer();
    private static readonly Color Ink=Color.FromArgb(27,45,49),Muted=Color.FromArgb(84,105,108),Accent=Color.FromArgb(0,103,94);
    public LanForm(GameInstall gameInstall,LocalContent scanned,string storage=null,SessionProfile initialProfile=null) {
        install=gameInstall;content=scanned;dataDir=storage??Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"presets");
        bool assistReady=ModuleSpec.All.Where(s=>s.ServerPlugin).All(s=>ManagedServer.Installed(s.Id));profile=initialProfile==null?SessionProfile.Create("35ABMAIN",assistReady):initialProfile.Clone();
        string mainPreset=Path.Combine(dataDir,ProfileStore.FileName("35ABMAIN"));if(File.Exists(mainPreset))profile=ProfileStore.Load(mainPreset);
        Text="Insurgency LAN Tactical 1.0.1 · 叛乱局域网战术版 · AI 0–10";ClientSize=new Size(1000,810);
        FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;
        Font=new Font("Microsoft YaHei UI",9.5F);ForeColor=Ink;BackColor=Color.FromArgb(244,247,246);
        AutoScaleMode=AutoScaleMode.Dpi;AutoScaleDimensions=new SizeF(96,96);
        L(this,"选好模组，保存你的战术预设。",22,14,950,38).Font=new Font(Font.FontFamily,20,FontStyle.Bold);
        L(this,"Insurgency 2014  /  单人优先 · 1–4 人局域网  /  35AB 公开版 + 辅助模块",24,57,950,26).ForeColor=Muted;
        tabs=new TabControl {Left=16,Top=96,Width=968,Height=650};Controls.Add(tabs);
        var host=new TabPage("开局与预设"){BackColor=BackColor};var mods=new TabPage("订阅 / 模组设置"){BackColor=BackColor};var join=new TabPage("地图与房间分享"){BackColor=BackColor};var replay=new TabPage("日志 / 复盘"){BackColor=BackColor};
        tabs.TabPages.AddRange(new[]{host,mods,join,replay});BuildHost(host);BuildMods(mods);BuildJoin(join);BuildReplay(replay);
        status=L(this,"",24,759,770,44);status.ForeColor=Muted;
        restoreButton=B(this,"清理临时配置",814,758,164,34,()=>{EnsureIdle();LanSession.Cleanup(rootBox.Text);status.Text="本启动器的临时配置已清理。";});
        BindProfile();RefreshSaved();
        timer.Interval=1500;timer.Tick+=TickSession;timer.Start();FormClosing+=OnClosing;
    }
    private static Label L(Control p,string t,int x,int y,int w,int h){var c=new Label{Text=t,Left=x,Top=y,Width=w,Height=h};p.Controls.Add(c);return c;}
    private static Button B(Control p,string t,int x,int y,int w,int h,Action a){var c=new Button{Text=t,Left=x,Top=y,Width=w,Height=h,UseVisualStyleBackColor=true};c.Click+=(s,e)=>{try{a();}catch(Exception ex){MessageBox.Show(ex.Message,"本地战术启动器",MessageBoxButtons.OK,MessageBoxIcon.Information);}};p.Controls.Add(c);return c;}
    private static ComboBox C(Control p,int x,int y,int w,string name){var c=new ComboBox{Left=x,Top=y,Width=w,DropDownStyle=ComboBoxStyle.DropDownList,Name=name};p.Controls.Add(c);return c;}
    private static NumericUpDown N(Control p,int x,int y,int w,int min,int max,string name){var c=new NumericUpDown{Left=x,Top=y,Width=w,Minimum=min,Maximum=max,Name=name};p.Controls.Add(c);return c;}
    private sealed class ReplayItem{public string Path;public override string ToString(){return System.IO.Path.GetFileName(Path);}}
    private void BuildReplay(Control p){
        L(p,"每张地图自动记录；退出游戏后自动生成复盘摘要。",18,15,890,28);
        L(p,"原始 JSONL + 摘要都保存在本地。之后直接读取文件，无需实时观察游戏。",18,46,890,25).ForeColor=Muted;
        replayList=new ListBox{Left=18,Top=87,Width=320,Height=430,HorizontalScrollbar=true,Name="replayFiles"};p.Controls.Add(replayList);
        replaySummary=new TextBox{Left=356,Top=87,Width=560,Height=518,Multiline=true,ReadOnly=true,ScrollBars=ScrollBars.Both,WordWrap=false,BackColor=Color.White,Name="replaySummary"};p.Controls.Add(replaySummary);
        B(p,"刷新列表",18,532,98,32,RefreshReplayFiles);B(p,"生成复盘摘要",126,532,212,32,AnalyzeSelectedReplay);
        B(p,"读取其他日志…",18,574,150,32,()=>{using(var d=new OpenFileDialog{Filter="结构化复盘 (*.jsonl)|*.jsonl",Title="读取离线复盘日志"})if(d.ShowDialog()==DialogResult.OK)ShowReplay(d.FileName);});
        B(p,"日志文件夹",178,574,160,32,()=>{Directory.CreateDirectory(ReplayAnalysis.LogDirectory);Process.Start(new ProcessStartInfo(ReplayAnalysis.LogDirectory){UseShellExecute=true});});
        replayList.SelectedIndexChanged+=(s,e)=>{var selected=replayList.SelectedItem as ReplayItem;if(selected==null)return;string report=selected.Path+".review.txt";if(File.Exists(report)&&new FileInfo(report).Length<8388608)replaySummary.Text=File.ReadAllText(report,Encoding.UTF8);else replaySummary.Text="选中："+selected+"\r\n\r\n点击“生成复盘摘要”。受击完整记录，AI 出枪轮流采样；仍在写入的文件可读取当前已完成部分。";};RefreshReplayFiles();
    }
    private void RefreshReplayFiles(){string selected=(replayList.SelectedItem as ReplayItem??new ReplayItem()).Path;replayList.Items.Clear();foreach(string path in ReplayAnalysis.Files().Take(500))replayList.Items.Add(new ReplayItem{Path=path});int index=-1;for(int i=0;i<replayList.Items.Count;i++)if(((ReplayItem)replayList.Items[i]).Path==selected)index=i;if(index<0&&replayList.Items.Count>0)index=0;replayList.SelectedIndex=index;if(index<0)replaySummary.Text="暂时没有结构化日志。\r\n\r\n启用“日志 / 离线复盘”模块后正常开局，每张地图会自动保存独立文件；关闭房间后自动生成 .review.txt 与 .review.json。\r\n\r\n这里也能读取其他电脑带回的日志。";}
    private void AnalyzeSelectedReplay(){var selected=replayList.SelectedItem as ReplayItem;if(selected==null)throw new IOException("请先选择一份日志。");ShowReplay(selected.Path);}
    private void ShowReplay(string path){UseWaitCursor=true;try{var report=ReplayAnalysis.Analyze(path);replaySummary.Text=ReplayAnalysis.Text(report);status.Text="已生成离线复盘："+Path.GetFileName(report.TextPath);}finally{UseWaitCursor=false;}}
    private void BuildHost(Control page){
        var frame=new TableLayoutPanel{Dock=DockStyle.Fill,ColumnCount=1,RowCount=2,Margin=Padding.Empty,Padding=Padding.Empty};frame.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));frame.RowStyles.Add(new RowStyle(SizeType.Percent,100));frame.RowStyles.Add(new RowStyle(SizeType.Absolute,136));page.Controls.Add(frame);
        hostContent=new Panel{Dock=DockStyle.Fill,AutoScroll=true,Margin=Padding.Empty,Name="hostSettingsScroll"};var footer=new Panel{Dock=DockStyle.Fill,Margin=Padding.Empty,Name="hostActions"};frame.Controls.Add(hostContent,0,0);frame.Controls.Add(footer,0,1);Control p=hostContent;
        L(p,"保存的整套预设",18,15,180,25);savedBox=C(p,18,42,314,"savedPreset");
        B(p,"加载",345,40,75,32,LoadPreset);B(p,"保存当前",430,40,100,32,SavePreset);B(p,"导入…",540,40,90,32,ImportPreset);B(p,"导出…",640,40,90,32,ExportPreset);B(p,"预设文件夹",740,40,176,32,()=>{Directory.CreateDirectory(dataDir);Process.Start(new ProcessStartInfo(dataDir){UseShellExecute=true});});
        L(p,"预设名称",18,85,95,25);profileName=new TextBox{Left=118,Top=82,Width=400,MaxLength=60,Name="profileName"};p.Controls.Add(profileName);
        presetStatus=L(p,"预设会保存开局设置、所有模组开关和对应选项。",535,85,381,43);presetStatus.ForeColor=Muted;
        L(p,"游戏目录",18,134,110,24);rootBox=new TextBox{Left=118,Top=130,Width=628,ReadOnly=true,Text=install.Root??""};p.Controls.Add(rootBox);
        B(p,"选择目录…",758,128,158,32,()=>{EnsureIdle();using(var d=new FolderBrowserDialog{SelectedPath=rootBox.Text,Description="选择 insurgency2 游戏目录"})if(d.ShowDialog()==DialogResult.OK){if(!GameInstall.IsGameRoot(d.SelectedPath))throw new IOException("不是 Insurgency 2014 游戏目录。");rootBox.Text=d.SelectedPath;RefreshContent();}});
        L(p,"Checkpoint 地图",18,178,700,24);mapBox=C(p,18,205,728,"map");B(p,"刷新下载",758,203,158,32,RefreshContent);
        L(p,"人数快速配置",18,250,260,24);playerBox=C(p,18,277,280,"playerPreset");playerBox.Items.Add("自定义（保持当前人数）");playerBox.Items.AddRange(PlayPreset.All);
        L(p,"敌方 bot",316,250,115,24);enemyCount=C(p,316,277,115,"enemyCount");foreach(int n in SessionProfile.EnemyChoices)enemyCount.Items.Add(n);
        L(p,"AI 难度（0–10）",449,250,160,24);difficultyBox=C(p,449,277,160,"aiDifficulty");difficultyBox.DropDownWidth=245;difficultyBox.Items.AddRange(AiEnhancements.Names);
        L(p,"友方 AI",628,250,115,24);friendlyCount=N(p,628,277,115,0,3,"friendlyBots");
        L(p,"整图最多轮数",762,250,154,24);maxRounds=N(p,762,277,154,1,100,"attemptRounds");
        BuildStageSection(p);
        friendlyFire=new CheckBox{Text="友军伤害",Left=18,Top=4,Width=160,Height=28};footer.Controls.Add(friendlyFire);
        virtualLan=new CheckBox{Text="虚拟局域网兼容（Tailscale 等）",Left=190,Top=4,Width=530,Height=28,Name="virtualLan"};footer.Controls.Add(virtualLan);virtualLan.CheckedChanged+=(s,e)=>{UpdateStatus();RefreshSharing();};
        selectionSummary=L(footer,"",18,32,722,39);selectionSummary.ForeColor=Muted;
        B(footer,"调整其他模组",758,30,158,39,()=>tabs.SelectedIndex=1);
        startButton=B(footer,"开始本地游戏 / 开局域网房",18,80,400,44,()=>LaunchGame(true));startButton.BackColor=Accent;startButton.ForeColor=Color.White;startButton.UseVisualStyleBackColor=false;
        clientButton=B(footer,"仅加载资源 / 进入主菜单",434,80,285,44,()=>LaunchGame(false));
        B(footer,"导出本次配置",735,80,181,44,ExportConfig);
        instructions=new TextBox{Left=18,Top=stageSection.Bottom+12,Width=898,Height=68,Multiline=true,ReadOnly=true,ScrollBars=ScrollBars.Vertical,BackColor=Color.White};p.Controls.Add(instructions);LayoutStageSection();
        playerBox.SelectedIndexChanged+=(s,e)=>{if(binding)return;var q=playerBox.SelectedItem as PlayPreset;if(q==null)return;settingQuick=true;try{enemyCount.SelectedItem=q.Enemies;friendlyCount.Value=q.FriendlyBots;}finally{settingQuick=false;}};
        enemyCount.SelectedIndexChanged+=(s,e)=>{if(!binding&&!settingQuick)playerBox.SelectedIndex=0;UpdateStatus();};friendlyCount.ValueChanged+=(s,e)=>{if(!binding&&!settingQuick)playerBox.SelectedIndex=0;};
        mapBox.SelectedIndexChanged+=(s,e)=>UpdateStatus();
        foreach(var c in new Control[]{friendlyCount,maxRounds})((NumericUpDown)c).ValueChanged+=(s,e)=>UpdateStatus();
        difficultyBox.SelectedIndexChanged+=(s,e)=>UpdateStatus();friendlyFire.CheckedChanged+=(s,e)=>UpdateStatus();
    }
    private void BuildStageSection(Control parent){
        stageSection=new GroupBox{Text="复活点与重试设置",Name="stageSettings",Left=18,Top=312,Width=898,Height=100,Padding=new Padding(12,0,12,8),Anchor=AnchorStyles.Left|AnchorStyles.Top|AnchorStyles.Right};parent.Controls.Add(stageSection);
        stageTable=new TableLayoutPanel{Dock=DockStyle.Top,AutoSize=true,AutoSizeMode=AutoSizeMode.GrowAndShrink,ColumnCount=2,Margin=Padding.Empty,Padding=Padding.Empty};stageTable.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,50));stageTable.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,50));stageSection.Controls.Add(stageTable);
        var spec=ModuleSpec.Find("stage");int row=0;
        AddStagePair(spec,row++,"lives","开局额外复活次数","首次部署免费；0 表示没有额外复活。","retryBonus","每次失败重试增加","重试时增加并补满每人额度。");
        var mode=new TableLayoutPanel{AutoSize=true,Dock=DockStyle.Fill,ColumnCount=3,Margin=new Padding(8,4,8,4)};mode.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,42));mode.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,112));mode.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,58));
        var fixedBox=new CheckBox{Text="固定每阶段兜底次数",Name="stage_carryFixed",AutoSize=true,Anchor=AnchorStyles.Left,Margin=new Padding(0,4,8,4)};stageEditors["carryFixed"]=fixedBox;mode.Controls.Add(fixedBox,0,0);
        var fixedSpec=spec.Settings.Single(s=>s.Key=="carryLives");var count=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Name="stage_carryLives",Width=104,Anchor=AnchorStyles.Top|AnchorStyles.Right,Margin=new Padding(4)};count.Items.AddRange(fixedSpec.Captions);stageEditors["carryLives"]=count;mode.Controls.Add(count,1,0);
        stageCarryMax=new CheckBox{Text="沿用先前最大复活次数",Name="stage_carryMax",AutoSize=true,Anchor=AnchorStyles.Left,Margin=new Padding(20,4,0,4)};mode.Controls.Add(stageCarryMax,2,0);
        var modeNote=StageNote("新目标补满固定次数，或沿用本图曾分配过的最高额度（含重试增加）；攻转守不补满。",820);mode.Controls.Add(modeNote,0,1);mode.SetColumnSpan(modeNote,3);stageTable.RowStyles.Add(new RowStyle(SizeType.AutoSize));stageTable.Controls.Add(mode,0,row++);stageTable.SetColumnSpan(mode,2);
        fixedBox.CheckedChanged+=(s,e)=>{if(!binding)SetStageMode(fixedBox.Checked);};stageCarryMax.CheckedChanged+=(s,e)=>{if(!binding)SetStageMode(!stageCarryMax.Checked);};count.SelectedIndexChanged+=(s,e)=>{if(!binding&&count.SelectedIndex>=0){profile.Module("stage").Options["carryLives"]=fixedSpec.Values[count.SelectedIndex];UpdateStatus();}};
        stageTable.SizeChanged+=(s,e)=>LayoutStageSection();stageSection.SizeChanged+=(s,e)=>LayoutStageSection();
    }
    private Label StageNote(string text,int width){return new Label{Text=text,AutoSize=true,Dock=DockStyle.Fill,MaximumSize=new Size(width,0),ForeColor=Muted,Margin=new Padding(0,3,0,2)};}
    private void AddStagePair(ModuleSpec spec,int row,string left,string leftLabel,string leftNote,string right,string rightLabel,string rightNote){stageTable.RowStyles.Add(new RowStyle(SizeType.AutoSize));stageTable.Controls.Add(StageField(spec.Settings.Single(s=>s.Key==left),leftLabel,leftNote),0,row);stageTable.Controls.Add(StageField(spec.Settings.Single(s=>s.Key==right),rightLabel,rightNote),1,row);}
    private Control StageField(SettingSpec setting,string label,string note){
        var field=new TableLayoutPanel{AutoSize=true,Dock=DockStyle.Fill,ColumnCount=2,Margin=new Padding(8,4,8,4),Name="stageField_"+setting.Key};field.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));field.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,112));
        var caption=new Label{Text=label,AutoSize=true,MaximumSize=new Size(260,0),Anchor=AnchorStyles.Left,Margin=new Padding(0,4,6,4),Name="stageLabel_"+setting.Key};field.Controls.Add(caption,0,0);Control editor;
        if(setting.Kind=="toggle"){var toggle=new CheckBox{Text="开启",AutoSize=true,Anchor=AnchorStyles.Right,Margin=new Padding(4)};toggle.CheckedChanged+=(s,e)=>{if(!binding){profile.Module("stage").Options[setting.Key]=toggle.Checked?"1":"0";UpdateStatus();}};editor=toggle;}
        else if(setting.Kind=="number"){var number=new NumericUpDown{Width=104,Minimum=setting.Min,Maximum=setting.Max,Anchor=AnchorStyles.Top|AnchorStyles.Right,Margin=new Padding(4)};number.ValueChanged+=(s,e)=>{if(!binding){profile.Module("stage").Options[setting.Key]=((int)number.Value).ToString();UpdateStatus();}};editor=number;}
        else{var choice=new ComboBox{Width=104,DropDownStyle=ComboBoxStyle.DropDownList,Anchor=AnchorStyles.Top|AnchorStyles.Right,Margin=new Padding(4)};choice.Items.AddRange(setting.Captions);choice.SelectedIndexChanged+=(s,e)=>{if(!binding&&choice.SelectedIndex>=0){profile.Module("stage").Options[setting.Key]=setting.Values[choice.SelectedIndex];UpdateStatus();}};editor=choice;}
        editor.Name="stage_"+setting.Key;stageEditors[setting.Key]=editor;field.Controls.Add(editor,1,0);var description=StageNote(note,400);field.Controls.Add(description,0,1);field.SetColumnSpan(description,2);return field;
    }
    private void LayoutStageSection(){if(stageSection==null||stageTable==null)return;int height=stageTable.Bottom+12;if(stageSection.Height!=height)stageSection.Height=height;if(instructions!=null)instructions.Top=stageSection.Bottom+12;}
    private void BindStageOptions(){bool previous=binding;binding=true;try{foreach(var setting in ModuleSpec.Find("stage").Settings.Where(s=>HomeStageKeys.Contains(s.Key))){Control editor=stageEditors[setting.Key];string value=profile.Value("stage",setting.Key);if(editor is CheckBox)((CheckBox)editor).Checked=value=="1";else if(editor is NumericUpDown)((NumericUpDown)editor).Value=Int32.Parse(value);else ((ComboBox)editor).SelectedIndex=Array.IndexOf(setting.Values,value);}stageCarryMax.Checked=!profile.Toggle("stage","carryFixed");}finally{binding=previous;}UpdateStageAvailability();}
    private void SetStageMode(bool fixedMode){bool previous=binding;binding=true;try{((CheckBox)stageEditors["carryFixed"]).Checked=fixedMode;stageCarryMax.Checked=!fixedMode;profile.Module("stage").Options["carryFixed"]=fixedMode?"1":"0";}finally{binding=previous;}UpdateStageAvailability();UpdateStatus();}
    private void UpdateStageAvailability(){if(stageSection==null)return;stageSection.Enabled=profile.Enabled("stage")&&!sessionActive;bool fixedMode=profile.Toggle("stage","carryFixed");stageEditors["carryLives"].Enabled=fixedMode;stageCarryMax.Enabled=!fixedMode;}
    private void FocusStageSettings(){tabs.SelectedIndex=0;int logicalTop=stageSection.Top-hostContent.AutoScrollPosition.Y;hostContent.AutoScrollPosition=new Point(0,Math.Max(0,logicalTop-12));}
    private void BuildMods(Control p){
        L(p,"固定模组清单",18,14,300,29).Font=new Font(Font,FontStyle.Bold);
        L(p,"勾选控制本次玩法 / 插件；选中可调整设置。Steam 的订阅关系由 Steam 管理。",18,49,898,30).ForeColor=Muted;
        moduleList=new ListView{Left=18,Top=86,Width=324,Height=438,View=View.Details,FullRowSelect=true,HideSelection=false,MultiSelect=false,CheckBoxes=true,Name="modules"};
        moduleList.Columns.Add("模组",195);moduleList.Columns.Add("状态",103);p.Controls.Add(moduleList);
        foreach(var spec in ModuleSpec.All){var row=new ListViewItem(spec.Name){Tag=spec.Id};row.SubItems.Add("");moduleList.Items.Add(row);}
        moduleList.SelectedIndexChanged+=(s,e)=>ShowModule();
        moduleList.ItemCheck+=(s,e)=>{if(binding)return;string id=(string)moduleList.Items[e.Index].Tag;bool enable=e.NewValue==CheckState.Checked;profile.Module(id).Enabled=enable;
            if(id=="armory35"&&!enable){profile.Module("healthkit").Enabled=false;profile.Module("bomber").Enabled=false;}
            if(enable&&(id=="healthkit"||id=="bomber"))profile.Module("armory35").Enabled=true;
            BeginInvoke((Action)(()=>{RefreshModuleRows();BindStageOptions();ShowModule();UpdateStatus();}));};
        moduleTitle=L(p,"",365,86,551,30);moduleTitle.Font=new Font(Font.FontFamily,13,FontStyle.Bold);
        moduleEnabled=new CheckBox{Text="本次启用这个模组",Left=365,Top=123,Width=280,Height=28,Name="moduleEnabled"};p.Controls.Add(moduleEnabled);
        moduleEnabled.CheckedChanged+=(s,e)=>{if(binding||moduleList.SelectedItems.Count!=1)return;moduleList.SelectedItems[0].Checked=moduleEnabled.Checked;};
        B(p,"来源 / 订阅页面",744,121,172,32,()=>{if(moduleList.SelectedItems.Count!=1)return;var spec=ModuleSpec.Find((string)moduleList.SelectedItems[0].Tag);if(spec.Source.Length>0)OpenUrl(spec.Source);else MessageBox.Show("本模块为本地功能补充；源代码随启动器提供，尚未发布到工坊。","来源");});
        moduleStatus=L(p,"",365,163,551,48);moduleStatus.ForeColor=Muted;
        optionPanel=new Panel{Left=365,Top=218,Width=551,Height=306,AutoScroll=true,Name="moduleOptions"};p.Controls.Add(optionPanel);
        optionNotes=new TextBox{Left=18,Top=540,Width=898,Height=67,ReadOnly=true,Multiline=true,ScrollBars=ScrollBars.Vertical,BackColor=Color.White};p.Controls.Add(optionNotes);
    }
    private void BuildJoin(Control p){
        L(p,"工坊订阅列表",18,20,898,30).Font=new Font(Font.FontFamily,13,FontStyle.Bold);
        L(p,"必需玩法包：35AB 公开版 859127166。启动器检查下载文件；实际订阅状态由 Steam 管理。",18,60,715,48);
        B(p,"35AB 订阅页",758,58,158,35,()=>OpenUrl(ModuleSpec.Find("armory35").Source));
        var y=126;foreach(var map in MapSpec.Create(new LocalContent()).Where(m=>!String.IsNullOrEmpty(m.Id))){var selected=map;L(p,selected.Name+" · "+selected.Id,18,y,710,30);B(p,"地图订阅页",758,y-4,158,32,()=>OpenUrl("https://steamcommunity.com/sharedfiles/filedetails/?id="+selected.Id));y+=47;}
        L(p,"把你的房间分享给朋友",18,290,898,30).Font=new Font(Font.FontFamily,13,FontStyle.Bold);
        L(p,"自己开服不用填写朋友地址。真实局域网从游戏 LAN 列表加入；Tailscale 把下方地址或链接发给朋友。\r\n朋友只需游戏，不需要这个启动器；所需工坊资源由游戏处理下载。",18,332,898,55).ForeColor=Muted;
        L(p,"本机分享地址（自动检测网卡，无需填写主机 IP）",18,397,898,25).ForeColor=Muted;
        shareAddress=C(p,18,427,500,"shareAddress");B(p,"刷新网卡",528,425,92,34,RefreshSharing);
        var copyAddress=B(p,"复制地址",630,425,130,34,()=>CopyRoom(false));copyAddress.Name="copyRoomAddress";
        var copyLink=B(p,"复制加入链接",770,425,146,34,()=>CopyRoom(true));copyLink.Name="copyJoinLink";
        L(p,"选择朋友能访问的网卡；Tailscale 优先列出 100.x 地址。复制结果包含端口，可直接分享。",18,470,898,35).ForeColor=Muted;
        tabs.SelectedIndexChanged+=(s,e)=>{if(tabs.SelectedIndex==2)RefreshSharing();};RefreshSharing();
    }
    private void RefreshSharing(){if(shareAddress==null)return;shareAddress.Items.Clear();foreach(var entry in LanSession.ShareEndpoints(virtualLan!=null&&virtualLan.Checked))shareAddress.Items.Add(entry);if(shareAddress.Items.Count>0)shareAddress.SelectedIndex=0;}
    private void CopyRoom(bool link){ReadControls();var entry=shareAddress.SelectedItem as ShareEndpoint;if(entry==null)throw new IOException("未检测到可分享的网卡地址，请连接局域网或 Tailscale 后刷新网卡。");int port=profile.NeedsServer?ManagedServer.GamePort:27015;string text=link?LanSession.JoinUrl(entry.Address,port):entry.Address+":"+port;Clipboard.SetText(text);status.Text="已复制"+(link?"加入链接":"房间地址")+"："+text;}
    private void ReadControls(){if(binding)return;profile.Name=profileName.Text.Trim();var map=mapBox.SelectedItem as MapSpec;if(map!=null)profile.Map=map.Token;if(enemyCount.SelectedItem!=null)profile.Enemies=(int)enemyCount.SelectedItem;profile.FriendlyBots=(int)friendlyCount.Value;profile.Difficulty=difficultyBox.SelectedIndex;profile.MaxRounds=(int)maxRounds.Value;profile.FriendlyFire=friendlyFire.Checked;profile.VirtualLan=virtualLan.Checked;}
    private void BindProfile(){
        binding=true;try{profileName.Text=profile.Name;mapBox.Items.Clear();foreach(var m in MapSpec.Create(content))mapBox.Items.Add(m);int selected=0;for(int i=0;i<mapBox.Items.Count;i++)if(((MapSpec)mapBox.Items[i]).Token==profile.Map)selected=i;
            if(!mapBox.Items.Cast<MapSpec>().Any(m=>m.Token==profile.Map)){mapBox.Items.Add(new MapSpec{Name=profile.Map+" · 预设地图",Token=profile.Map});selected=mapBox.Items.Count-1;}mapBox.SelectedIndex=selected;
            enemyCount.Items.Clear();foreach(int n in SessionProfile.EnemyChoices)enemyCount.Items.Add(n);if(!enemyCount.Items.Contains(profile.Enemies))enemyCount.Items.Add(profile.Enemies);enemyCount.SelectedItem=profile.Enemies;friendlyCount.Value=profile.FriendlyBots;difficultyBox.SelectedIndex=profile.Difficulty;maxRounds.Value=profile.MaxRounds;friendlyFire.Checked=profile.FriendlyFire;virtualLan.Checked=profile.VirtualLan;
            playerBox.SelectedIndex=0;BindStageOptions();RefreshModuleRows();if(moduleList.SelectedItems.Count==0)moduleList.Items[0].Selected=true;
        }finally{binding=false;}ShowModule();UpdateStatus();
    }
    private string ModuleReadiness(ModuleSpec spec){
        if(spec.Id=="armory35")return content.WorkshopIds.Contains("859127166")?"资源已下载":"需订阅下载";
        if(AiEnhancements.Ids.Contains(spec.Id)&&!content.WorkshopIds.Contains(spec.WorkshopId))return "等待工坊下载";
        if(spec.Id=="feedback"&&!profile.RequiresPlugin("feedback"))return "原生播报就绪";
        if(spec.Id=="br1loadout")return "本地适配已集成";
        if(!spec.ServerPlugin)return "游戏自带";
        return ManagedServer.Installed(spec.Id)?"已安装":"待安装";
    }
    private void RefreshModuleRows(){bool previous=binding;binding=true;try{foreach(ListViewItem row in moduleList.Items){string id=(string)row.Tag;row.Checked=profile.Enabled(id);row.SubItems[1].Text=ModuleReadiness(ModuleSpec.Find(id));}}finally{binding=previous;}}
    private void ShowModule(){if(moduleList.SelectedItems.Count!=1)return;var spec=ModuleSpec.Find((string)moduleList.SelectedItems[0].Tag);var state=profile.Module(spec.Id);bool previous=binding;binding=true;
        try{moduleTitle.Text=spec.Name;moduleEnabled.Checked=state.Enabled;moduleStatus.Text=spec.Version+"  /  "+ModuleReadiness(spec);optionNotes.Text=spec.Description+"\r\n"+spec.Evidence;
            while(optionPanel.Controls.Count>0)optionPanel.Controls[0].Dispose();int y=4;
            if(spec.Id=="stage"){L(optionPanel,"复活次数与额度分配在开局页；其余选项在下面调整。本模块关闭时，首页设置会变灰。",0,4,513,44).ForeColor=Muted;var jump=B(optionPanel,"前往首页复活设置",0,55,260,32,FocusStageSettings);jump.Name="openStageSettings";y=104;}
            foreach(var setting in spec.Settings){var s=setting;
                if(spec.Id=="stage"&&HomeStageKeys.Contains(s.Key))continue;
                L(optionPanel,s.Label,0,y,s.Kind=="choice"?270:328,25);Control editor;
                if(s.Kind=="toggle"){var c=new CheckBox{Left=345,Top=y,Width=170,Height=25,Text="开启",Checked=state.Options[s.Key]=="1"};c.CheckedChanged+=(o,e)=>{state.Options[s.Key]=c.Checked?"1":"0";UpdateStatus();};editor=c;}
                else if(s.Kind=="number"){var c=new NumericUpDown{Left=345,Top=y,Width=170,Minimum=s.Min,Maximum=s.Max,Value=Int32.Parse(state.Options[s.Key])};c.ValueChanged+=(o,e)=>{state.Options[s.Key]=((int)c.Value).ToString();UpdateStatus();};editor=c;}
                else{var c=new ComboBox{Left=285,Top=y,Width=230,DropDownStyle=ComboBoxStyle.DropDownList};c.Items.AddRange(s.Captions);c.SelectedIndex=Array.IndexOf(s.Values,state.Options[s.Key]);c.SelectedIndexChanged+=(o,e)=>{if(c.SelectedIndex>=0){state.Options[s.Key]=s.Values[c.SelectedIndex];UpdateStatus();}};editor=c;}
                editor.Name=spec.Id+"_"+s.Key;editor.Enabled=state.Enabled&&!sessionActive;optionPanel.Controls.Add(editor);L(optionPanel,s.Description,0,y+30,513,41).ForeColor=Muted;y+=80;
            }
            optionPanel.AutoScrollPosition=Point.Empty;moduleEnabled.Enabled=!sessionActive;
        }finally{binding=previous;}
    }
    private void UpdateStatus(){if(binding||status==null)return;ReadControls();int enabled=ModuleSpec.All.Count(s=>profile.Enabled(s.Id));selectionSummary.Text=(enabled==0?"本次使用原版规则。":"本次启用 "+enabled+" 个模块，可在“订阅 / 模组设置”逐项调整。")+"\r\n"+(profile.Enabled("stage")?"开局每人 "+profile.Value("stage","lives")+" 次；新目标"+(profile.Toggle("stage","carryFixed")?"固定 "+profile.Value("stage","carryLives")+" 次":"沿用本图历史最大额度")+"；失败重试 +"+profile.Value("stage","retryBonus")+" 次；"+(profile.Value("stage","retryLimit")=="0"?"重试不限次数。":"每点最多重试 "+profile.Value("stage","retryLimit")+" 次。" ):"个人复活 / 阶段重试未启用。")+" 命中提示关闭。";
        var issues=new List<string>();if(!GameInstall.IsGameRoot(rootBox.Text))issues.Add("选择有效游戏目录");if(!profile.Theater().Ready(content))issues.Add("订阅并下载 35AB 公开包");if(!content.Maps.Contains(profile.Map))issues.Add("下载所选地图");if(profile.NeedsServer&&!LanSession.MapReady(ManagedServer.Root,profile.Map,content))issues.Add("准备所选地图的完整地图包及导航");if(profile.NeedsServer&&!ManagedServer.ProfileReady(profile))issues.Add(ManagedServer.ReadinessMessage(profile));
        string bundleIssue=ManagedServer.BundleIssue(profile,AppDomain.CurrentDomain.BaseDirectory);if(bundleIssue!=null)issues.Add(bundleIssue);
        string[] missingSources=AiWorkshopSources.Missing(profile,content);if(missingSources.Length>0)issues.Add("等待工坊来源下载："+String.Join("、",missingSources));
        startButton.Enabled=!sessionActive;clientButton.Enabled=!sessionActive;restoreButton.Enabled=!sessionActive;
        if(!sessionActive)status.Text=issues.Count==0?"已准备好。可直接开始。":"开始前需要："+String.Join("；",issues)+"。";
        instructions.Text=(profile.VirtualLan?"虚拟局域网兼容已启用；Tailscale 使用 IP / 域名加入，房间不列入公开匹配列表。\r\n":"普通局域网模式；使用 Tailscale 等软件时请勾选虚拟局域网兼容。\r\n")+(profile.NeedsServer?"本机地址自动选择，无需填写主机 IP；分享地址见“地图与房间分享”。\r\nEsc 投票面板可修改 AI 难度、数量和 AI 队友；进攻或守点失败均重新进攻该点。":"本模式使用游戏自带本地房间；由游戏处理服务器工坊下载。退出后清理临时配置。");
    }
    private void RefreshContent(){EnsureIdle();ReadControls();UseWaitCursor=true;try{content=LocalContent.Scan(install,rootBox.Text);BindProfile();}finally{UseWaitCursor=false;}}
    private sealed class PresetItem{public string Name,File;public override string ToString(){return Name;}}
    private void RefreshSaved(){savedBox.Items.Clear();
        if(Directory.Exists(dataDir))foreach(string file in Directory.GetFiles(dataDir,"preset-*.json")){try{var q=ProfileStore.Load(file);savedBox.Items.Add(new PresetItem{Name=q.Name,File=file});}catch{}}
        savedBox.SelectedIndex=-1;for(int i=0;i<savedBox.Items.Count;i++)if(String.Equals(((PresetItem)savedBox.Items[i]).Name,profile.Name,StringComparison.OrdinalIgnoreCase)){savedBox.SelectedIndex=i;break;}
    }
    private void LoadPreset(){EnsureIdle();var item=savedBox.SelectedItem as PresetItem;if(item==null)return;profile=ProfileStore.Load(item.File);BindProfile();presetStatus.Text="已加载："+profile.Name;}
    private void SavePreset(){ReadControls();profile.Validate();string path=Path.Combine(dataDir,ProfileStore.FileName(profile.Name));ProfileStore.Save(path,profile);RefreshSaved();for(int i=0;i<savedBox.Items.Count;i++)if(((PresetItem)savedBox.Items[i]).File==path)savedBox.SelectedIndex=i;presetStatus.Text="已保存全部设置："+profile.Name;}
    private void ImportPreset(){EnsureIdle();using(var d=new OpenFileDialog{Filter="战术预设 (*.json)|*.json",Title="导入启动器预设"})if(d.ShowDialog()==DialogResult.OK){var q=ProfileStore.Load(d.FileName);ProfileStore.Save(Path.Combine(dataDir,ProfileStore.FileName(q.Name)),q);profile=q;RefreshSaved();BindProfile();presetStatus.Text="已导入："+profile.Name;}}
    private void ExportPreset(){ReadControls();profile.Validate();using(var d=new SaveFileDialog{Filter="战术预设 (*.json)|*.json",FileName="Insurgency-预设.json"})if(d.ShowDialog()==DialogResult.OK)ProfileStore.Save(d.FileName,profile);}
    private void ExportConfig(){ReadControls();profile.Validate();using(var d=new SaveFileDialog{Filter="服务端配置 (*.cfg)|*.cfg",FileName="tactical-session.cfg"})if(d.ShowDialog()==DialogResult.OK)File.WriteAllText(d.FileName,ProfileStore.Rules(profile),new UTF8Encoding(false));}
    private void EnsureIdle(){if(sessionActive||LanSession.GameRunning())throw new InvalidOperationException("请先退出本次游戏，再更换配置。");}
    private void LaunchGame(bool host){
        EnsureIdle();ReadControls();profile.Validate();if(!GameInstall.IsGameRoot(rootBox.Text))throw new IOException("请选择正确游戏目录。");if(!File.Exists(install.SteamExe))throw new IOException("未找到 Steam。");if(!profile.Theater().Ready(content))throw new IOException("35AB 公开工坊包尚未下载完成，请到订阅列表打开条目并等待 Steam 下载。");if(host&&!content.Maps.Contains(profile.Map))throw new IOException("所选地图尚未下载完成。");
        string[] sourceMissing=AiWorkshopSources.Missing(profile,content);if(sourceMissing.Length>0)throw new IOException("请等待 Steam 完成这些工坊来源下载，再点击刷新下载："+String.Join("、",sourceMissing));
        if(host&&profile.NeedsServer&&!ManagedServer.ProfileReady(profile))throw new IOException(ManagedServer.ReadinessMessage(profile)+"。");
        if(host)ManagedServer.AssertBundle(profile,AppDomain.CurrentDomain.BaseDirectory);
        if(host&&profile.NeedsServer&&!LanSession.MapReady(ManagedServer.Root,profile.Map,content))throw new IOException("本地服务端没有所选地图的完整地图包与导航资源。请先准备完整工坊地图下载。");
        string root=rootBox.Text;try{
            LanSession.Install(root,profile.Map,profile.Theater(),new PlayPreset{FriendlyBots=profile.FriendlyBots},profile.Enemies,Math.Min(profile.Difficulty,3),profile.MaxRounds,profile.FriendlyFire);LanSession.Mount(root,profile.Theater(),content);AiEnhancements.Install(root,profile,content);ClientUi.Install(root,profile.Enabled("botvote"));
            if(host&&!profile.NeedsServer)File.WriteAllText(Path.Combine(LanSession.SessionDir(root),@"cfg\codex_lan_rules.cfg"),ProfileStore.Rules(profile),Encoding.ASCII);
            activeRoot=root;sessionActive=true;seenGame=false;launchTime=DateTime.UtcNow;
            string args=host&&!profile.NeedsServer?LanSession.Arguments(profile.VirtualLan):LanSession.ClientArguments(host?LanSession.LocalAddress():null,ManagedServer.GamePort);
            Process.Start(new ProcessStartInfo(install.SteamExe,args){UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(install.SteamExe)});
            SetSessionUi(false);status.Text="已交给 Steam 启动，本次使用："+profile.Name;
            if(host&&profile.NeedsServer){
                status.Text="正在启动游戏，随后启动本地服务端…";UseWaitCursor=true;
                try{var deadline=DateTime.UtcNow.AddSeconds(45);while(!LanSession.GameRunning()&&DateTime.UtcNow<deadline){System.Threading.Thread.Sleep(250);Application.DoEvents();}if(!LanSession.GameRunning())throw new IOException("Steam 尚未启动游戏，请检查 Steam 是否等待操作。");seenGame=true;server=ManagedServer.Start(profile,content);status.Text="本地服务端已就绪，游戏正在按启动参数自动连接。";}finally{UseWaitCursor=false;}
            }
        }catch{sessionActive=false;try{ManagedServer.Stop(server);server=null;LanSession.Cleanup(root);}finally{SetSessionUi(true);UpdateStatus();}throw;}
    }
    private void SetSessionUi(bool enabled){foreach(TabPage tab in tabs.TabPages)tab.Enabled=enabled||tab==tabs.TabPages[2]||tab==tabs.TabPages[3];restoreButton.Enabled=enabled;startButton.Enabled=clientButton.Enabled=enabled;UpdateStageAvailability();}
    private void TickSession(object sender,EventArgs e){if(!sessionActive)return;bool running=LanSession.GameRunning();if(running)seenGame=true;if(running||(!seenGame&&(DateTime.UtcNow-launchTime).TotalSeconds<180))return;
        try{ManagedServer.Stop(server);server=null;LanSession.Cleanup(activeRoot);sessionActive=false;SetSessionUi(true);UpdateStatus();int reports=ReplayAnalysis.AnalyzeRecent(launchTime.AddSeconds(-5));RefreshReplayFiles();status.Text=seenGame?"游戏已退出，临时配置已清理；新生成 "+reports+" 份离线复盘。":"未检测到游戏启动，请检查 Steam；已清理本次配置。";if(hiddenAfterClose){timer.Stop();Application.Exit();}}
        catch(Exception ex){sessionActive=false;SetSessionUi(true);status.Text="清理未完成："+ex.Message;Show();hiddenAfterClose=false;}
    }
    private void OnClosing(object sender,FormClosingEventArgs e){if(sessionActive){e.Cancel=true;hiddenAfterClose=true;Hide();}}
    private static void OpenUrl(string url){Process.Start(new ProcessStartInfo(url){UseShellExecute=true});}
    public SessionProfile Snapshot(){ReadControls();return profile.Clone();}
    public void Apply(SessionProfile p){p.Validate();profile=p.Clone();BindProfile();}
    public void SelectModule(string id){tabs.SelectedIndex=1;var handle=moduleList.Handle;foreach(ListViewItem row in moduleList.Items)row.Selected=(string)row.Tag==id;ShowModule();}
    public void SelectStageSettings(){FocusStageSettings();}
    public void Render(string file,int tab=0){tabs.SelectedIndex=tab;ShowInTaskbar=false;var handle=Handle;CreateChildren(this);RefreshSharing();PerformLayout();using(var bitmap=new Bitmap(Width,Height)){DrawToBitmap(bitmap,new Rectangle(0,0,Width,Height));bitmap.Save(file,ImageFormat.Png);}}
    private static void CreateChildren(Control c){foreach(Control child in c.Controls){var handle=child.Handle;CreateChildren(child);}}
    protected override void Dispose(bool disposing){if(disposing){timer.Stop();timer.Dispose();}base.Dispose(disposing);}
}

public static class Launcher {
    [STAThread]public static int Main(string[] args){try{
        if(args.Length==2&&args[0]=="--analyze-log"){ReplayAnalysis.Analyze(args[1]);return 0;}
        if(args.Length==2&&(args[0]=="--seed-presets"||args[0]=="--seed-public-presets")){
            if(!Directory.Exists(args[1])||Directory.GetFiles(args[1],"preset-*.json").Length==0){var main=SessionProfile.Create("35ABMAIN",true);if(args[0]=="--seed-public-presets")main.Module("healthkit").Enabled=false;ProfileStore.Save(Path.Combine(args[1],ProfileStore.FileName(main.Name)),main);}return 0;
        }
        if(args.Length==2&&args[0]=="--self-test"){LanTests.Run(args[1]);return 0;}
        Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);var install=GameInstall.Discover();var content=String.IsNullOrEmpty(install.Root)?new LocalContent():LocalContent.Scan(install,install.Root);
        bool review=(args.Length==1&&args[0]=="--review")||(args.Length==2&&args[0]=="--preview-all")||File.Exists(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"review-mode.txt"));
        using(var form=new LanForm(install,content,null,review?SessionProfile.Create("35ABMAIN",true):null)){
            if(args.Length==2&&args[0]=="--preview-all"){Directory.CreateDirectory(args[1]);for(int i=0;i<4;i++)form.Render(Path.Combine(args[1],"preview-"+i+".png"),i);foreach(var mod in ModuleSpec.All){form.SelectModule(mod.Id);form.Render(Path.Combine(args[1],"module-"+mod.Id+".png"),1);}return 0;}
            Application.Run(form);
        }return 0;
    }catch(Exception ex){if(args.Length==2&&args[0]=="--self-test"){Directory.CreateDirectory(args[1]);File.WriteAllText(Path.Combine(args[1],"FAILED.txt"),ex.ToString());return 1;}MessageBox.Show(ex.Message,"Insurgency 本地战术启动器");return 1;}}
}


