// Preserve a human's selected firearms when looting the ground. Intercept
// BumpWeapon before it drops the current slot; WeaponEquip is already too late.
#include <dhooks>
DynamicHook pickupHook;
Handle pickupSlotCall;
float pickupInventoryUntil[MAXPLAYERS+1];
int pickupKeepGun[MAXPLAYERS+1],pickupIncoming[MAXPLAYERS+1],pickupBlocked,pickupKept;
void PickupInit(){
    GameData data=new GameData("insurgency.games");if(data==null)return;
    int offset=data.GetOffset("Tactical_BumpWeapon");
    StartPrepSDKCall(SDKCall_Entity);
    bool found=PrepSDKCall_SetFromConf(data,SDKConf_Virtual,"Tactical_WeaponSlot");
    PrepSDKCall_SetReturnInfo(SDKType_PlainOldData,SDKPass_Plain);pickupSlotCall=EndPrepSDKCall();delete data;
    if(offset<0||!found||pickupSlotCall==null){delete pickupSlotCall;LogError("PICKUP_GUARD unavailable: required weapon gamedata missing");return;}
    pickupHook=new DynamicHook(offset,HookType_Entity,ReturnType_Bool,ThisPointer_CBaseEntity);
    pickupHook.AddParam(HookParamType_CBaseEntity);
    AddCommandListener(PickupInventory,"inventory_confirm");
    LogMessage("PICKUP_GUARD ready: human ground loot keeps existing primary/secondary, grenades remain native");
}
void PickupClient(int client){
    pickupInventoryUntil[client]=GetGameTime()+2.0;pickupKeepGun[client]=INVALID_ENT_REFERENCE;pickupIncoming[client]=INVALID_ENT_REFERENCE;
    if(pickupHook!=null){pickupHook.HookEntity(Hook_Pre,client,PickupBefore);pickupHook.HookEntity(Hook_Post,client,PickupAfter);}
}
public Action PickupInventory(int client,const char[] command,int argc){if(client>0&&client<=MaxClients)pickupInventoryUntil[client]=GetGameTime()+2.0;return Plugin_Continue;}
public MRESReturn PickupBefore(int client,DHookReturn result,DHookParam params){
    pickupKeepGun[client]=INVALID_ENT_REFERENCE;pickupIncoming[client]=INVALID_ENT_REFERENCE;
    if(!Human(client)||!IsPlayerAlive(client)||GetGameTime()<pickupInventoryUntil[client])return MRES_Ignored;
    int item=params.Get(1);if(item<=MaxClients||!IsValidEntity(item))return MRES_Ignored;
    if(HasEntProp(item,Prop_Send,"m_hOwnerEntity")&&GetEntPropEnt(item,Prop_Send,"m_hOwnerEntity")==client)return MRES_Ignored;
    int slot=SDKCall(pickupSlotCall,item);
    if(slot>=0&&slot<=1){
        int current=GetPlayerWeaponSlot(client,slot);
        if(current>MaxClients&&IsValidEntity(current)&&current!=item){pickupBlocked++;ReplayEvent("pickup_firearm_preserved",client);result.Value=false;return MRES_Supercede;}
    }
    if(AiThrowable(item)){
        int held=GetEntPropEnt(client,Prop_Send,"m_hActiveWeapon");
        if(held>MaxClients&&(held==GetPlayerWeaponSlot(client,0)||held==GetPlayerWeaponSlot(client,1))){pickupKeepGun[client]=EntIndexToEntRef(held);pickupIncoming[client]=EntIndexToEntRef(item);}
    }
    return MRES_Ignored;
}
public MRESReturn PickupAfter(int client,DHookReturn result,DHookParam params){
    if(pickupKeepGun[client]==INVALID_ENT_REFERENCE)return MRES_Ignored;
    if(result.Value){DataPack data=new DataPack();data.WriteCell(GetClientUserId(client));data.WriteCell(pickupKeepGun[client]);data.WriteCell(pickupIncoming[client]);RequestFrame(PickupKeepActive,data);}
    pickupKeepGun[client]=INVALID_ENT_REFERENCE;pickupIncoming[client]=INVALID_ENT_REFERENCE;return MRES_Ignored;
}
public void PickupKeepActive(any value){
    DataPack data=view_as<DataPack>(value);data.Reset();int client=GetClientOfUserId(data.ReadCell()),gun=EntRefToEntIndex(data.ReadCell()),item=EntRefToEntIndex(data.ReadCell());delete data;
    if(!Human(client)||!IsPlayerAlive(client)||gun<=MaxClients||!IsValidEntity(gun))return;
    if(GetPlayerWeaponSlot(client,0)!=gun&&GetPlayerWeaponSlot(client,1)!=gun)return;
    int held=GetEntPropEnt(client,Prop_Send,"m_hActiveWeapon");
    if(held==item&&AiThrowable(held)){EquipPlayerWeapon(client,gun);pickupKept++;ReplayEvent("pickup_grenade_keep_gun",client);}
}
#if defined LOCAL_LAN_TESTING
void PickupQa(){
    int human,enemy,failed;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){if(Human(i))human=i;else if(AiEnemy(i)&&GetPlayerWeaponSlot(i,0)>MaxClients&&AiFindGrenade(i,700.0)>MaxClients)enemy=i;}
    if(human==0||enemy==0||pickupHook==null){PrintToServer("PICKUP_QA missing fixture");return;}
    int current=GetPlayerWeaponSlot(human,0),item=GetPlayerWeaponSlot(enemy,0);
    if(current<=MaxClients||item<=MaxClients){PrintToServer("PICKUP_QA missing rifles");return;}
    GameData data=new GameData("insurgency.games");StartPrepSDKCall(SDKCall_Player);PrepSDKCall_SetFromConf(data,SDKConf_Virtual,"Tactical_BumpWeapon");PrepSDKCall_AddParameter(SDKType_CBaseEntity,SDKPass_Pointer);PrepSDKCall_SetReturnInfo(SDKType_Bool,SDKPass_Plain);Handle bump=EndPrepSDKCall();delete data;
    AiQaCheck(SDKCall(pickupSlotCall,current)==0&&SDKCall(pickupSlotCall,item)==0,"native weapon slot identifies rifles",failed);
    SDKHooks_DropWeapon(enemy,item);pickupInventoryUntil[human]=0.0;int before=pickupBlocked;
    bool taken=SDKCall(bump,human,item);
    AiQaCheck(!taken&&pickupBlocked==before+1&&GetPlayerWeaponSlot(human,0)==current&&IsValidEntity(current),"ground rifle cannot drop or replace the player's rifle",failed);
    int grenade=AiFindGrenade(enemy,700.0);
    if(grenade>MaxClients){
        int slot=SDKCall(pickupSlotCall,grenade);AiQaCheck(slot>1,"grenade remains outside protected firearm slots",failed);
        int ammo=GetEntProp(grenade,Prop_Send,"m_iPrimaryAmmoType");
        SetEntProp(human,Prop_Send,"m_iAmmo",0,4,ammo);
        SDKHooks_DropWeapon(enemy,grenade);before=pickupBlocked;bool grenadeTaken=SDKCall(bump,human,grenade);
        AiQaCheck(grenadeTaken&&GetEntProp(human,Prop_Send,"m_iAmmo",4,ammo)>0&&pickupBlocked==before&&GetPlayerWeaponSlot(human,0)==current,"native grenade pickup increases actual inventory and preserves the firearm",failed);
    }else AiQaCheck(false,"fixture has a grenade",failed);
    pickupInventoryUntil[human]=GetGameTime()+2.0;before=pickupBlocked;SDKCall(bump,human,item);
    AiQaCheck(pickupBlocked==before,"inventory-confirm allowance does not block intentional re-equipping",failed);
    delete bump;PrintToServer("PICKUP_QA_RESULT failed=%d blocked=%d kept=%d",failed,pickupBlocked,pickupKept);
}
#endif
