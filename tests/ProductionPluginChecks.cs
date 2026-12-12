using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Text;
class ProductionPluginChecks {
    static int Main(string[] args){try{
        byte[] bytes=File.ReadAllBytes(args[0]);
        if(bytes.Length<24||BitConverter.ToUInt32(bytes,0)!=0x53504646)throw new Exception("Invalid SMX header");
        int start=BitConverter.ToInt32(bytes,20),size=BitConverter.ToInt32(bytes,11);byte[] expanded;
        if(bytes[6]==0)expanded=bytes;
        else if(bytes[6]==1){
            using(var input=new MemoryStream(bytes,start+2,bytes.Length-start-6))
            using(var unpack=new DeflateStream(input,CompressionMode.Decompress))
            using(var output=new MemoryStream()){output.Write(bytes,0,start);unpack.CopyTo(output);expanded=output.ToArray();}
        }else throw new Exception("Unsupported SMX compression");
        if(expanded.Length!=size)throw new Exception("SMX decompression length mismatch");
        string text=Encoding.UTF8.GetString(expanded);
        foreach(string forbidden in new[]{"sm_tactical_test_","QA_TARGET_START","QA_NATIVE_STATE","CHECKPOINT_QA","Tactical_ConsumeRevive","TestWipe","TestFixture","TestNativeEnd","TestHumanDeath","TestAttackAnchor"})
            if(text.Contains(forbidden))throw new Exception("Test or retired medical entry point in production: "+forbidden);
        foreach(string required in new[]{"HOLD_NATIVE ready", "HOLD_BUDDY_PRESENCE", "守点成功剩余", "敌方控点倒计时", "ENEMY_STAGE_DEPLOY", "minimum_lead_ms=100 committed=1"})
            if(!text.Contains(required))throw new Exception("Required production path missing: "+required);
        Console.WriteLine("PASS: production SMX excludes QA commands and retired medical API; required hold/redeploy/committed-warning paths present");return 0;
    }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
