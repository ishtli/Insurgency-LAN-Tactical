using System;
using System.IO;

// SPDX-License-Identifier: GPL-3.0-or-later
public static class ServerLocation {
    public static void Save(string bundleRoot,string root){
        string path=Path.Combine(Path.GetFullPath(bundleRoot),"server-path.txt");ResourceMount.NoLinks(path);
        string temp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        try{File.WriteAllText(temp,Path.GetFullPath(root),new System.Text.UTF8Encoding(false));if(File.Exists(path))File.Replace(temp,path,null);else File.Move(temp,path);}finally{if(File.Exists(temp))File.Delete(temp);}
    }
    public static string Resolve(string bundleRoot,string localData,string environmentRoot,string legacyRoot){
        string bundle=Path.GetFullPath(bundleRoot);
        if(!String.IsNullOrWhiteSpace(environmentRoot))return Absolute(environmentRoot,bundle);
        string file=Path.Combine(bundle,"server-path.txt");
        if(File.Exists(file)){
            if(new FileInfo(file).Length>4096)throw new InvalidDataException("server-path.txt 过大；只需填写一行服务端目录。");
            string value=File.ReadAllText(file).Trim();
            if(value.Length==0||value.IndexOfAny(new[]{'\r','\n','\0'})>=0)throw new InvalidDataException("server-path.txt 必须只包含一行服务端目录。");
            return Absolute(value,bundle);
        }
        if(!String.IsNullOrEmpty(legacyRoot)&&File.Exists(Path.Combine(legacyRoot,"srcds.exe")))return Path.GetFullPath(legacyRoot);
        return Path.GetFullPath(Path.Combine(localData,"InsurgencyLAN","server"));
    }
    private static string Absolute(string value,string bundle){return Path.GetFullPath(Path.IsPathRooted(value)?value:Path.Combine(bundle,value));}
}
