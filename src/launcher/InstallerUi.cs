using System;
using System.Collections.Concurrent;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

public sealed partial class LanForm {
    private TabPage installerPage;
    private TextBox installRoot,installLog;
    private Label installState;
    private ProgressBar installProgress;
    private Button installEntry,installCheck,installRepair,installCancel,installBrowse;
    private CheckBox installValidateValve;
    private Task<string> installation;
    private CancellationTokenSource installCancellation;
    private readonly ConcurrentQueue<string> installMessages=new ConcurrentQueue<string>();
    private string installationRoot;
    private bool installationWrites;
    private bool InstallationBusy {get{return installation!=null;}}
    private void BuildInstallerPage(Control page){
        L(page,"服务端安装与修复",18,14,898,34).Font=new Font(Font.FontFamily,14,FontStyle.Bold);
        L(page,"首次使用先检查环境，再安装服务端。修复会复用已有下载，保留预设和服务端配置。\r\n工坊资源通过 Steam 订阅；服务端和游戏可以放在不同磁盘。",18,54,898,52).ForeColor=Muted;
        L(page,"服务端目录",18,120,124,28);installRoot=new TextBox{Left=144,Top=117,Width=598,ReadOnly=true,Text=ManagedServer.Root,Name="installationRoot"};page.Controls.Add(installRoot);
        installBrowse=B(page,"选择目录…",758,115,158,32,SelectInstallationDirectory);installBrowse.Name="browseInstallation";
        L(page,"游戏资源目录",18,158,124,28);var gamePath=new TextBox{Left=144,Top=155,Width=772,ReadOnly=true,Text=rootBox.Text,Name="installationGameRoot"};page.Controls.Add(gamePath);
        rootBox.TextChanged+=(s,e)=>gamePath.Text=rootBox.Text;
        installValidateValve=new CheckBox{Text="同时校验 Valve 服务端文件（修复损坏或缺失文件）",Left=18,Top=198,Width=898,Height=30,Checked=true,Name="validateValveFiles"};page.Controls.Add(installValidateValve);
        installCheck=B(page,"检查环境",18,242,180,40,()=>BeginInstallation(false));installCheck.Name="checkInstallation";
        installRepair=B(page,"一键安装 / 修复",212,242,260,40,()=>BeginInstallation(true));installRepair.Name="repairInstallation";installRepair.BackColor=Accent;installRepair.ForeColor=Color.White;installRepair.UseVisualStyleBackColor=false;
        installCancel=B(page,"取消",486,242,130,40,CancelInstallation);installCancel.Name="cancelInstallation";
        B(page,"打开服务端目录",630,242,286,40,()=>{if(!Directory.Exists(installRoot.Text))throw new IOException("服务端目录尚未创建。");Process.Start(new ProcessStartInfo(installRoot.Text){UseShellExecute=true});});
        installState=L(page,"点击“检查环境”查看安装状态。",18,296,898,34);installState.Name="installationState";
        installProgress=new ProgressBar{Left=18,Top=336,Width=898,Height=18,Name="installationProgress"};page.Controls.Add(installProgress);
        installLog=new TextBox{Left=18,Top=366,Width=898,Height=230,Multiline=true,ReadOnly=true,ScrollBars=ScrollBars.Vertical,BackColor=Color.White,Name="installationLog"};page.Controls.Add(installLog);
        RefreshInstallationUi();
    }
    private void SelectInstallationDirectory(){
        EnsureIdle();if(InstallationBusy)return;using(var dialog=new FolderBrowserDialog{Description=UiText.T("选择独立的服务端安装目录"),SelectedPath=installRoot.Text,ShowNewFolderButton=true})if(dialog.ShowDialog()==DialogResult.OK){string root=ServerInstaller.ValidateTarget(dialog.SelectedPath,AppDomain.CurrentDomain.BaseDirectory,rootBox.Text);ServerInstaller.RequireStopped(root);ServerLocation.Save(AppDomain.CurrentDomain.BaseDirectory,root);ManagedServer.UseRoot(root);installRoot.Text=root;RefreshModuleRows();UpdateStatus();installState.Text="服务端目录已更新，请检查环境。";}
    }
    private void BeginInstallation(bool repair){
        EnsureIdle();if(InstallationBusy)throw new IOException("正在检查或维护服务端，请等待完成。");
        string bundle=AppDomain.CurrentDomain.BaseDirectory,game=rootBox.Text;installationRoot=ServerInstaller.ValidateTarget(installRoot.Text,bundle,game);
        ServerInstaller.RequireStopped(installationRoot);installationWrites=repair;installLog.Clear();installState.Text=repair?"正在安装或修复…":"正在检查…";
        installCancellation=new CancellationTokenSource();var token=installCancellation.Token;bool validate=installValidateValve.Checked;string root=installationRoot;
        installation=Task.Factory.StartNew(()=>{
            Action<string> report=line=>installMessages.Enqueue(line);token.ThrowIfCancellationRequested();
            if(repair)ServerInstaller.Install(root,bundle,game,Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"InsurgencyLAN","downloads"),validate,token,report);
            var check=ServerInstaller.Check(root,bundle);if(check.Ready)return "检查通过，服务端已准备好。";
            foreach(string missing in check.Missing)report("需要安装或修复："+missing);return "检测到缺失或待更新文件，请点击“一键安装 / 修复”。";
        });
        SetSessionUi(false);RefreshInstallationUi();
    }
    private void CancelInstallation(){if(installation!=null&&installCancellation!=null){installCancellation.Cancel();installState.Text="正在取消，请稍候…";installCancel.Enabled=false;}}
    private void TickInstallation(){
        string line;int count=0;while(count++<200&&installMessages.TryDequeue(out line)){if(installLog.TextLength>100000)installLog.Text=installLog.Text.Substring(50000);installLog.AppendText(UiText.T(line)+Environment.NewLine);}
        if(installation!=null&&installation.IsCompleted){
            var task=installation;installation=null;installCancellation.Dispose();installCancellation=null;
            if(task.IsCanceled||(task.IsFaulted&&task.Exception.GetBaseException() is OperationCanceledException))installState.Text="已取消，已有下载进度已保留。";
            else if(task.IsFaulted){installState.Text="安装或检查失败。请查看下方记录。";installLog.AppendText(UiText.T(task.Exception.GetBaseException().Message)+Environment.NewLine);}
            else{
                installState.Text=task.Result;
                if(installationWrites){try{ServerLocation.Save(AppDomain.CurrentDomain.BaseDirectory,installationRoot);ManagedServer.UseRoot(installationRoot);RefreshModuleRows();}catch(Exception ex){installState.Text="服务端已安装，但目录设置保存失败。";installLog.AppendText(ex.Message+Environment.NewLine);}}
            }
            SetSessionUi(!sessionActive);UpdateStatus();RefreshInstallationUi();
        }
    }
    private void RefreshInstallationUi(){
        if(installCheck==null)return;bool busy=InstallationBusy;
        installCheck.Enabled=installRepair.Enabled=!busy&&!sessionActive;
        installBrowse.Enabled=!busy&&!sessionActive&&String.IsNullOrWhiteSpace(Environment.GetEnvironmentVariable("INSURGENCY_LAN_SERVER_ROOT"));
        installValidateValve.Enabled=!busy&&!sessionActive;installCancel.Enabled=busy&&installCancellation!=null&&!installCancellation.IsCancellationRequested;
        installProgress.Style=busy?ProgressBarStyle.Marquee:ProgressBarStyle.Blocks;
    }
}
