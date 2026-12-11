ConVar enemyBulletDamage,enemyGrenadeDamage;
void EnemyDamageInit(){
    enemyBulletDamage=CreateConVar("sm_tactical_enemy_bullet_damage","1.0","Enemy bot bullets against security only; no effect on aim/ROF",0,true,0.0,true,1.0);
    enemyGrenadeDamage=CreateConVar("sm_tactical_enemy_grenade_damage","0.5","Enemy M67/F1 blast against security only; flash/rockets/bombers unchanged",0,true,0.0,true,1.0);
}
float EnemyDamageMultiplier(int victim,int attacker,int inflictor,int type){
    bool frag=false;if((type&DMG_BLAST)!=0&&inflictor>MaxClients&&IsValidEntity(inflictor)){char name[64];GetEntityClassname(inflictor,name,sizeof(name));frag=StrEqual(name,"grenade_m67")||StrEqual(name,"grenade_f1");}
    return AiDamageScale(AiEnemySource(attacker)||AiEnemySource(inflictor),GetClientTeam(victim),(type&(DMG_BULLET|DMG_BUCKSHOT))!=0,frag,enemyBulletDamage.FloatValue,enemyGrenadeDamage.FloatValue);
}
