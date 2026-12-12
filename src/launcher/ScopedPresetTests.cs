using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Windows.Forms;

public static class ScopedPresetTests {
    private static void Check(bool ok,string message){if(!ok)throw new Exception(message);}
    private static void Reject(Action action,string message){try{action();}catch(InvalidDataException){return;}throw new Exception(message);}
    public static void Run(string target,List<string> log){
        foreach(string mix in new[]{"1:1","3:4","4:3","1:2","2:1","1:3","3:1"})foreach(int total in new[]{1,2,3,4,5,6}){var gear=AiEnhancements.Grenades("template_coop_rifleman",total,mix).ToArray();string[] parts=mix.Split(':');int flash=Int32.Parse(parts[0]),frag=Int32.Parse(parts[1]);int wanted=(int)Math.Round(total*(double)flash/(flash+frag),MidpointRounding.AwayFromZero);if(total>=2)wanted=Math.Max(1,Math.Min(total-1,wanted));Check(gear.Length==total&&gear.Count(n=>n=="weapon_m84")==wanted,"Loadout weights do not match the normalized selection ratio");Check(total<2||gear.Take(2).Distinct().Count()==2,"Loadout order starves the second grenade type");}Check(!AiEnhancements.Grenades("template_coop_bomber",4,"1:2").Any(),"Bomber received normal grenades");
        var p=SessionProfile.CreateMain(true);p.Module("armory35").Options["supply"]="40";p.Module("br1loadout").Options["bulletDamage"]="65";p.Module("br1loadout").Options["grenadeDamage"]="25";p.Module("br1loadout").Options["grenadeMix"]="1:2";p.Module("stage").Options["respawnDelay"]="9";p.Module("hud").Enabled=false;
        var gameplay=GameplayPreset.Capture(p,"Custom gameplay");string gameplayText=GameplayPresetStore.Encode(gameplay),gameplayBefore=gameplayText;
        var opening=SessionProfile.CreateMain(true);opening.Name="Opening only";opening.Map="ministry_coop";opening.Enemies=35;opening.Difficulty=6;opening.TacticalDifficulty=10;opening.Module("stage").Options["lives"]="2";opening.Module("replay").Enabled=false;
        string homeText=OpeningPresetStore.Encode(OpeningPreset.Capture(opening));OpeningPresetStore.Decode(homeText).Apply(p);
        Check(GameplayPresetStore.Encode(GameplayPreset.Capture(p,gameplay.Name))==gameplayBefore,"Opening load overwrote gameplay");
        Check(!homeText.Contains("Modules")&&!homeText.Contains("bulletDamage")&&!homeText.Contains("respawnDelay")&&!gameplayText.Contains("TacticalDifficulty")&&!gameplayText.Contains("carryFixed"),"Preset files contain the other page's data");
        string openingBefore=OpeningPresetStore.Encode(OpeningPreset.Capture(p));GameplayPresetStore.Default().Apply(p);
        Check(OpeningPresetStore.Encode(OpeningPreset.Capture(p))==openingBefore,"Gameplay load overwrote opening choices/log toggle");
        Check(p.Number("br1loadout","bulletDamage")==100&&p.Number("br1loadout","grenadeDamage")==50&&p.Value("br1loadout","grenadeMix")=="1:2","Default combat values are incorrect");
        Check(p.Number("armory35","supply")==25&&p.Number("br1loadout","supply")==32,"Default supply changed");
        GameplayPresetStore.Decode(gameplayText).Apply(p);PlayerOptions.Normalize(p);
        Check(p.Number("armory35","supply")==40&&p.Number("br1loadout","bulletDamage")==65,"Normalization discarded player combat settings");
        string rules=ProfileStore.Rules(p);Check(rules.Contains("sm_tactical_enemy_bullet_damage 0.65")&&rules.Contains("sm_tactical_enemy_grenade_damage 0.25")&&rules.Contains("sm_tactical_ai_flash_weight 1")&&rules.Contains("sm_tactical_ai_frag_weight 2")&&rules.Contains("sm_tactical_ai_supply_player 40"),"Combat fields are not wired to runtime");
        Reject(()=>GameplayPresetStore.Save(Path.Combine(target,"bad-default.json"),GameplayPresetStore.Default()),"Built-in Default can be overwritten");
        var tampered=GameplayPresetStore.Decode(gameplayText);tampered.Name="default";Reject(()=>GameplayPresetStore.Decode(GameplayPresetStore.Encode(tampered)),"Case-insensitive Default bypass");
        foreach(string key in new[]{"bulletDamage","grenadeDamage"})foreach(string bad in new[]{"101","-1","0.5","1;quit"}){var invalid=p.Clone();invalid.Module("br1loadout").Options[key]=bad;Reject(()=>invalid.Validate(),"Invalid damage percentage accepted");}
        string legacy=ProfileStore.Encode(p);OpeningPresetStore.Decode(legacy).Apply(opening);Check(opening.Number("br1loadout","grenadeDamage")==50,"Legacy opening import leaked second-page settings");
        var malicious=GameplayPresetStore.Decode(gameplayText);malicious.Modules.Single(m=>m.Id=="br1loadout").Options["flashes"]="3";Reject(()=>malicious.Validate(),"Gameplay imported a hidden loadout knob");
        Reject(()=>OpeningPresetStore.Decode(gameplayText),"Wrong preset scope accepted on opening page");Reject(()=>GameplayPresetStore.Decode(homeText),"Wrong preset scope accepted on gameplay page");
        string path=Path.Combine(target,"scoped-presets",ProfileStore.FileName(opening.Name));OpeningPresetStore.Save(path,OpeningPreset.Capture(opening));Check(OpeningPresetStore.Load(path).Name==opening.Name,"Opening file roundtrip failed");
        using(var form=new LanForm(new GameInstall(),new LocalContent(),Path.Combine(target,"default-ui"))){
            form.ShowInTaskbar=false;form.Opacity=0;form.Show();Application.DoEvents();
            var bullet=(NumericUpDown)form.Controls.Find("br1loadout_bulletDamage",true).Single();var frag=(NumericUpDown)form.Controls.Find("br1loadout_grenadeDamage",true).Single();
            Check(!bullet.Enabled&&!frag.Enabled&&bullet.Value==100&&frag.Value==50&&bullet.Maximum==100&&frag.Maximum==100,"Default not locked or percentage UI bounds incorrect");
            var mix=(ComboBox)form.Controls.Find("br1loadout_grenadeMix",true).Single();Check(mix.Items.Count==7&&mix.SelectedIndex==3,"Grenade mix choices/default order incorrect");
            var tabs=form.Controls.OfType<TabControl>().Single();tabs.SelectedIndex=1;
            form.Render(Path.Combine(target,"gameplay-default.png"),1);
            typeof(LanForm).GetMethod("NewGameplay",System.Reflection.BindingFlags.NonPublic|System.Reflection.BindingFlags.Instance).Invoke(form,null);
            Check(bullet.Enabled&&frag.Enabled,"Creating a custom copy did not unlock gameplay fields");bullet.Value=0;frag.Value=75;
            Check(form.Snapshot().Number("br1loadout","bulletDamage")==0&&form.Snapshot().Number("br1loadout","grenadeDamage")==75,"Typed percentages not stored");
            form.Render(Path.Combine(target,"gameplay-custom.png"),1);
        }
        log.Add("PASS: opening/gameplay files are disjoint, including legacy imports; immutable Default; 0-100 integer damage input; seven normalized flash/frag presets; custom supply survives normalization and generates runtime cvars");
    }
}
