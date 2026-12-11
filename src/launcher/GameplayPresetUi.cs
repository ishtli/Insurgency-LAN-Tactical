using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Windows.Forms;

public sealed partial class LanForm {
    private ComboBox gameplaySaved;
    private TextBox gameplayName;
    private Label gameplayStatus;
    private Button gameplaySave,gameplayDelete;
    private string currentGameplay=GameplayPresetStore.DefaultName;
    private string GameplayDirectory {get{return Path.Combine(dataDir,"gameplay");}}
    private bool GameplayLocked {get{return GameplayPresetStore.IsDefault(currentGameplay);}}
    private void BuildGameplayPresets(Control page){
        L(page,"玩法配置（仅第二页）",18,12,500,24);
        B(page,"玩法配置文件夹",738,8,178,26,()=>{Directory.CreateDirectory(GameplayDirectory);Process.Start(new ProcessStartInfo(GameplayDirectory){UseShellExecute=true});});
        gameplaySaved=C(page,18,40,300,"gameplayPreset");
        B(page,"加载",328,38,65,32,LoadGameplay);
        gameplaySave=B(page,"保存当前",403,38,85,32,SaveGameplay);gameplaySave.Name="saveGameplay";
        B(page,"新建副本",498,38,105,32,NewGameplay).Name="newGameplay";
        gameplayDelete=B(page,"删除",613,38,85,32,DeleteGameplay);gameplayDelete.Name="deleteGameplay";
        B(page,"导入…",708,38,90,32,ImportGameplay);B(page,"导出…",808,38,108,32,ExportGameplay);
        L(page,"配置名称",18,84,94,25);gameplayName=new TextBox{Left=118,Top=81,Width=385,MaxLength=60,Name="gameplayName"};page.Controls.Add(gameplayName);
        gameplayStatus=L(page,"",520,81,396,42);gameplayStatus.ForeColor=Muted;
        gameplaySaved.SelectedIndexChanged+=(s,e)=>UpdateGameplayLock();
    }
    private void InitializeGameplay(SessionProfile legacy){
        // Preserve old second-page customizations as a separate file on upgrade.
        var captured=GameplayPreset.Capture(legacy,"迁移的玩法配置");
        if(!GameplayPresetStore.MatchesDefault(captured)){
            currentGameplay=captured.Name;
            string file=Path.Combine(GameplayDirectory,ProfileStore.FileName(currentGameplay));
            if(!File.Exists(file))GameplayPresetStore.Save(file,captured);
        }
        string state=Path.Combine(GameplayDirectory,"selected.txt");
        if(File.Exists(state)){
            string name=File.ReadAllText(state).Trim();
            if(GameplayPresetStore.IsDefault(name)){GameplayPresetStore.Default().Apply(profile);currentGameplay=GameplayPresetStore.DefaultName;}
            else try{var saved=GameplayPresetStore.Load(Path.Combine(GameplayDirectory,ProfileStore.FileName(name)));saved.Apply(profile);currentGameplay=saved.Name;}catch(IOException){}catch(ArgumentException){}
        }
        RefreshGameplay();
    }
    private void RefreshGameplay(){
        gameplaySaved.Items.Clear();gameplaySaved.Items.Add(new PresetItem{Name=GameplayPresetStore.DefaultName,File=""});
        if(Directory.Exists(GameplayDirectory))foreach(string path in Directory.GetFiles(GameplayDirectory,"preset-*.json")){try{var saved=GameplayPresetStore.Load(path);if(!GameplayPresetStore.IsDefault(saved.Name))gameplaySaved.Items.Add(new PresetItem{Name=saved.Name,File=path});}catch(IOException){}catch(ArgumentException){}}
        gameplaySaved.SelectedIndex=-1;for(int i=0;i<gameplaySaved.Items.Count;i++)if(((PresetItem)gameplaySaved.Items[i]).Name==currentGameplay){gameplaySaved.SelectedIndex=i;break;}
        gameplayName.Text=currentGameplay;UpdateGameplayLock();
    }
    private void UpdateGameplayLock(){
        if(gameplayName==null)return;gameplayName.ReadOnly=GameplayLocked;
        gameplaySave.Enabled=!sessionActive&&!GameplayLocked;
        var selected=gameplaySaved.SelectedItem as PresetItem;gameplayDelete.Enabled=!sessionActive&&selected!=null&&!GameplayPresetStore.IsDefault(selected.Name);
        gameplayStatus.Text=UiText.T(GameplayLocked?"Default 为只读基准；点“新建副本”后修改。":"只保存本页玩法设置，不覆盖首页。 ");
    }
    private void PersistGameplaySelection(){PresetScopes.Write(Path.Combine(GameplayDirectory,"selected.txt"),currentGameplay);}
    private void LoadGameplay(){EnsureIdle();var selected=gameplaySaved.SelectedItem as PresetItem;if(selected==null)return;var saved=GameplayPresetStore.IsDefault(selected.Name)?GameplayPresetStore.Default():GameplayPresetStore.Load(selected.File);saved.Apply(profile);currentGameplay=saved.Name;RefreshGameplay();BindProfile();PersistGameplaySelection();}
    private void NewGameplay(){EnsureIdle();string name="自定义玩法";int suffix=1;while(File.Exists(Path.Combine(GameplayDirectory,ProfileStore.FileName(name))))name="自定义玩法 "+(++suffix);currentGameplay=name;RefreshGameplay();ShowModule();gameplayName.Focus();gameplayName.SelectAll();}
    private void SaveGameplay(){EnsureIdle();if(GameplayLocked)throw new InvalidDataException("Default 是内置只读配置，请先新建副本。");string name=gameplayName.Text.Trim();var saved=GameplayPreset.Capture(profile,name);GameplayPresetStore.Save(Path.Combine(GameplayDirectory,ProfileStore.FileName(name)),saved);currentGameplay=name;RefreshGameplay();PersistGameplaySelection();gameplayStatus.Text=UiText.T("已保存玩法配置：")+name;}
    private void DeleteGameplay(){EnsureIdle();var selected=gameplaySaved.SelectedItem as PresetItem;if(selected==null||GameplayPresetStore.IsDefault(selected.Name))return;if(MessageBox.Show(UiText.T("删除玩法配置“")+selected.Name+UiText.T("”？当前设置仍可使用。"),UiText.T("删除"),MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return;File.Delete(selected.File);RefreshGameplay();}
    private void ImportGameplay(){EnsureIdle();using(var dialog=new OpenFileDialog{Filter=UiText.T("玩法配置 (*.json)|*.json")})if(dialog.ShowDialog()==DialogResult.OK){var saved=GameplayPresetStore.Load(dialog.FileName);if(!GameplayPresetStore.IsDefault(saved.Name))GameplayPresetStore.Save(Path.Combine(GameplayDirectory,ProfileStore.FileName(saved.Name)),saved);saved.Apply(profile);currentGameplay=saved.Name;RefreshGameplay();BindProfile();PersistGameplaySelection();}}
    private void ExportGameplay(){var saved=GameplayLocked?GameplayPresetStore.Default():GameplayPreset.Capture(profile,gameplayName.Text.Trim());saved.Validate();using(var dialog=new SaveFileDialog{Filter=UiText.T("玩法配置 (*.json)|*.json"),FileName=ProfileStore.FileName(saved.Name)})if(dialog.ShowDialog()==DialogResult.OK)PresetScopes.Write(dialog.FileName,GameplayPresetStore.Encode(saved));}
}
