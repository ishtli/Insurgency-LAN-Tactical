using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using System.Windows.Forms;

// Display-only localization. Profile keys, names, cvars and gameplay rules never
// pass through this layer. Original control text is retained for live switching.
public static class UiText {
    private static string languageCode="zh-CN";
    public static string Language { get { return languageCode; } }
    public static bool English { get { return Language == "en"; } }
    private static Dictionary<string,string> english;
    private static Regex fragments;
    private static string SettingsPath { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "InsurgencyLAN", "ui-language.txt"); } }
    public static void Initialize(string requested = null) {
        if(requested == null && File.Exists(SettingsPath)) {
            try { if(new FileInfo(SettingsPath).Length < 32) requested = File.ReadAllText(SettingsPath).Trim(); } catch(IOException) {} catch(UnauthorizedAccessException) {}
        }
        if(requested != "en" && requested != "zh-CN") requested = CultureInfo.CurrentUICulture.Name.StartsWith("zh",StringComparison.OrdinalIgnoreCase) ? "zh-CN" : "en";
        Select(requested,false);
    }
    public static void Select(string language,bool persist) {
        if(language != "en" && language != "zh-CN") throw new ArgumentException("Supported UI languages: en, zh-CN");
        if(persist) {
            Directory.CreateDirectory(Path.GetDirectoryName(SettingsPath));
            File.WriteAllText(SettingsPath,language,new UTF8Encoding(false));
        }
        languageCode=language;
    }
    private static void Load() {
        if(english != null) return;
        using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("LauncherEnglish.json")) {
            if(stream == null) throw new InvalidDataException("English UI resource is missing from this launcher build.");
            using(var reader=new StreamReader(stream,Encoding.UTF8)) english=new JavaScriptSerializer().Deserialize<Dictionary<string,string>>(reader.ReadToEnd());
        }
        fragments=new Regex(String.Join("|",english.Keys.Where(k=>k.Length>=2).OrderByDescending(k=>k.Length).Select(Regex.Escape)),RegexOptions.CultureInvariant);
    }
    public static string T(string text) {
        if(!English || String.IsNullOrEmpty(text)) return text;
        Load(); string value;
        if(english.TryGetValue(text,out value)) return value;
        // Dynamic status/errors are composed by existing code. Translate their
        // known fragments in one pass; never translate the replacement again.
        return fragments.Replace(text,m=>english[m.Value]).Replace("；","; ").Replace("。",".").Replace("、",", ");
    }
}

public sealed class LocalizedComboBox : ComboBox {
    // Refresh() repaints the native control but leaves cached display strings.
    public void RefreshDisplayText() { RefreshItems(); }
}

public sealed class UiTextBinder {
    private readonly Dictionary<Control,string> source=new Dictionary<Control,string>();
    private readonly Dictionary<ColumnHeader,string> columns=new Dictionary<ColumnHeader,string>();
    private readonly List<ComboBox> choices=new List<ComboBox>();
    private bool applying;
    public UiTextBinder(Control root) { Attach(root); Refresh(); }
    private void Attach(Control control) {
        var combo=control as ComboBox;
        if(combo!=null && combo.Name!="savedPreset" && combo.Name!="gameplayPreset" && combo.Name!="uiLanguage") {
            choices.Add(combo); combo.FormattingEnabled=true;
            combo.Format+=(sender,e)=>{if(e.Value!=null)e.Value=UiText.T(e.Value.ToString());};
        }
        var list=control as ListView;
        if(list!=null)foreach(ColumnHeader column in list.Columns)columns[column]=column.Text;
        // Editable controls and file paths/user preset names retain their exact bytes.
        bool display=control is Label || control is ButtonBase || control is GroupBox || control is TabPage || control is Form || control.Name=="roomInstructions";
        // Keep the language selector's hint in the other language so users can
        // find it even when they cannot read the currently selected UI language.
        if(display && control.Name!="uiLanguageHint") {
            if(control is Label)((Label)control).UseMnemonic=false;
            if(control is ButtonBase)((ButtonBase)control).UseMnemonic=false;
            source[control]=control.Text;
            control.TextChanged+=(sender,e)=>{if(applying)return;source[control]=control.Text;Apply(control);};
        }
        foreach(Control child in control.Controls)Attach(child);
    }
    private void Apply(Control control) {
        applying=true;
        try { string text=UiText.T(source[control]);control.Text=control is GroupBox?text.Replace("&","&&"):text; } finally { applying=false; }
    }
    public void Refresh() {
        foreach(var pair in source.ToArray()) if(!pair.Key.IsDisposed) Apply(pair.Key);
        foreach(var pair in columns) pair.Key.Text=UiText.T(pair.Value);
        foreach(var combo in choices){var localized=combo as LocalizedComboBox;if(localized!=null)localized.RefreshDisplayText();else combo.Refresh();}
    }
}
