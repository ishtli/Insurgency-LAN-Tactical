using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

public static class UiTextTests {
    private static IEnumerable<Control> Walk(Control root){yield return root;foreach(Control child in root.Controls)foreach(var item in Walk(child))yield return item;}
    public static void Run(string target,List<string> log){
        var untranslated=new HashSet<string>();
        Action<string> inspect=text=>{if(!String.IsNullOrEmpty(text)&&Regex.IsMatch(text,@"[\u4e00-\u9fff]"))untranslated.Add(text);};
        try {
            UiText.Select("zh-CN",false);
            var original=SessionProfile.CreateMain(true);original.Name="我的预设 · User name";original.Difficulty=7;original.TacticalDifficulty=10;original.FriendlyBots=2;original.Module("stage").Options["carryFixed"]="0";
            using(var form=new LanForm(new GameInstall(),new LocalContent(),Path.Combine(target,"language-presets"),original)){
                var languageHint=Walk(form).OfType<Label>().Single(c=>c.Name=="uiLanguageHint");
                var languageChoice=Walk(form).OfType<ComboBox>().Single(c=>c.Name=="uiLanguage");
                if(languageHint.Text!="Language:"||languageHint.Right>languageChoice.Left)throw new Exception("Chinese UI must expose a visible English language-selector hint");
                string before=ProfileStore.Encode(form.Snapshot()),rules=ProfileStore.Rules(form.Snapshot());
                form.SwitchLanguage("en");
                if(languageHint.Text!="语言：")throw new Exception("English UI must expose a Chinese language-selector hint");
                if(ProfileStore.Encode(form.Snapshot())!=before||ProfileStore.Rules(form.Snapshot())!=rules)throw new Exception("Switching UI language changed gameplay settings");
                CheckHostTab(form);
                form.ShowInTaskbar=false;form.Opacity=0;form.Show();Application.DoEvents();
                var installButton=Walk(form).OfType<Button>().Single(c=>c.Name=="openInstallation");
                var tabControl=Walk(form).OfType<TabControl>().Single();
                if(installButton.Bottom>languageChoice.Top||installButton.Left<languageChoice.Left-100)throw new Exception("Install button must remain above the language selector");
                installButton.PerformClick();Application.DoEvents();
                if(tabControl.SelectedTab!=Walk(form).OfType<Button>().Single(c=>c.Name=="checkInstallation").Parent)throw new Exception("Install entry did not open the installation tab");
                for(int tab=0;tab<6;tab++)form.Render(Path.Combine(target,"english-"+tab+".png"),tab);
                foreach(var control in Walk(form)){
                    if(control.Name=="uiLanguageHint")continue;
                    if(control is Label||control is ButtonBase||control is GroupBox||control is TabPage||control is Form||control.Name=="roomInstructions"||control.Name=="replaySummary"||control.Name=="serverDetails")inspect(control.Name=="serverPresetSummary"?control.Text.Replace(original.Name,"USER_PRESET"):control.Text);
                    var combo=control as ComboBox;
                    if(combo!=null&&combo.Name!="savedPreset"&&combo.Name!="gameplayPreset"&&combo.Name!="shareAddress"&&combo.Name!="uiLanguage"){inspect(combo.Text);foreach(var item in combo.Items)inspect(combo.GetItemText(item));}
                    var list=control as ListView;
                    if(list!=null){foreach(ColumnHeader column in list.Columns)inspect(column.Text);foreach(ListViewItem row in list.Items)foreach(ListViewItem.ListViewSubItem item in row.SubItems)inspect(item.Text);}
                }
                form.SwitchLanguage("zh-CN");
                if(languageHint.Text!="Language:")throw new Exception("Language-selector hint did not switch back to English");
                if(ProfileStore.Encode(form.Snapshot())!=before||ProfileStore.Rules(form.Snapshot())!=rules){File.WriteAllText(Path.Combine(target,"language-before.json"),before);File.WriteAllText(Path.Combine(target,"language-after.json"),ProfileStore.Encode(form.Snapshot()));throw new Exception("Switching back to Chinese changed a preset or AI config");}
                if(!Walk(form).OfType<TabPage>().Any(tab=>tab.Text=="开局与预设"))throw new Exception("Chinese UI was not restored");
                if(form.Snapshot().Name!=original.Name)throw new Exception("User preset name was translated");
                foreach(var combo in Walk(form).OfType<LocalizedComboBox>().Where(c=>c.Name!="uiLanguage"&&c.SelectedItem!=null))if(combo.Text!=combo.GetItemText(combo.SelectedItem))throw new Exception("Native combo text stayed in the old language: "+combo.Name);
                form.Render(Path.Combine(target,"language-switch-back.png"),0);
                form.Render(Path.Combine(target,"chinese-network.png"),3);
                form.Render(Path.Combine(target,"chinese-installer.png"),5);
                var overall=Walk(form).OfType<ComboBox>().Single(c=>c.Name=="aiDifficulty");var tactics=Walk(form).OfType<ComboBox>().Single(c=>c.Name=="aiTactics");
                int priorTactics=form.Snapshot().EffectiveTacticalDifficulty;overall.SelectedIndex=4;
                if(form.Snapshot().EffectiveTacticalDifficulty!=priorTactics||!tactics.Items.Cast<int>().SequenceEqual(Enumerable.Range(4,7)))throw new Exception("Shooting selection changed independent tactics");
                tactics.SelectedItem=10;
                if(form.Snapshot().Difficulty!=4||form.Snapshot().EffectiveTacticalDifficulty!=10)throw new Exception("Raising tactics changed shooting difficulty");
                overall.SelectedIndex=6;
                if(form.Snapshot().EffectiveTacticalDifficulty!=10)throw new Exception("Shooting selection overwrote tactics");
                overall.SelectedIndex=1;
                if(form.Snapshot().EffectiveTacticalDifficulty!=10||!tactics.Items.Cast<int>().SequenceEqual(Enumerable.Range(4,7)))throw new Exception("Independent tactical choices are invalid");
                overall.SelectedIndex=10;tactics.SelectedItem=4;if(tactics.Items.Count!=7||form.Snapshot().EffectiveTacticalDifficulty!=4||!tactics.Text.StartsWith("0"))throw new Exception("Minimum tactics cannot be chosen independently of maximum shooting");
            }
            UiText.Select("en",false);
            inspect(ReplayAnalysis.Text(new ReplayReview()));
            var filled=new ReplayReview();filled.Weapons.Add(new ReplayWeaponStats{Weapon="weapon_akm",Range="10-50 m",Events=2,HpLoss=50,RawDamage=50});filled.Lives.Add(new ReplayLifeStats{UserId=1,Life=1,Events=2,HpLoss=50,FirstHit=1,Death=2});inspect(ReplayAnalysis.Text(filled));
            inspect(UiText.T("缺少本地服务端或插件文件：自爆兵 · SuicideBomber"));
            foreach(string message in new[]{"安装检查未通过：配套文件需要更新：tactical_assist.smx；Checkpoint 地图轮换列表","下载或校验 Valve 服务端（1/3）","安装或修复运行时：sourcemod","工坊文件正在更新，请等待 Steam 下载结束后重试。","服务端已准备好。工坊资源由 Steam 订阅与下载。"})inspect(UiText.T(message));
            if(UiText.T("TacticalRehearsal-Main")!="TacticalRehearsal-Main")throw new Exception("Stable preset identity was localized");
            if(untranslated.Count>0){File.WriteAllLines(Path.Combine(target,"untranslated-ui.txt"),untranslated.OrderBy(x=>x),new UTF8Encoding(false));throw new Exception("Untranslated English UI text; see untranslated-ui.txt ("+untranslated.Count+")");}
            log.Add("PASS: all six English tabs, standalone-host controls, visible settings, dependency status, selectors and empty replay summary; switching both ways preserves exact preset JSON, user names and generated AI rules");
            log.Add("PASS: shooting 0-10 and tactics 0-6 are independent; bilingual switching preserves mixed tiers and refreshes disabled combo text");
            log.Add("PASS: the language-selector hint uses English in the Chinese UI and Chinese in the English UI, without overlapping the selector");
            log.Add("PASS: prominent install button is above the language selector and opens the installation tab; installer and resource status messages are localized");
        } finally { UiText.Select("zh-CN",false); }
    }
    private static void CheckHostTab(LanForm form){
        var pages=Walk(form).OfType<TabPage>().ToArray();if(pages.Length!=6)throw new Exception("Standalone host page missing");
        var start=Walk(form).OfType<Button>().Single(b=>b.Name=="startServerOnly");
        var stop=Walk(form).OfType<Button>().Single(b=>b.Name=="stopServer");
        var join=Walk(form).OfType<Button>().Single(b=>b.Name=="joinOwnedServer");
        if(start.Parent!=pages[2]||stop.Parent!=pages[2]||join.Parent!=pages[2]||!start.Enabled||stop.Enabled||join.Enabled)throw new Exception("Standalone host controls are misplaced or unsafe while stopped");
        if(start.Right>join.Left||join.Right>stop.Left)throw new Exception("Standalone host buttons overlap");
    }
}
