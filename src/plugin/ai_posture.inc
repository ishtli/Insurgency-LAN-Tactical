// Apply to enhanced bots on both teams, never to human input. Engine stance
// transitions remain responsible for collision and animation (0 stand, 1 duck,
// 2 prone); do not teleport the camera or force the current stance property.
float aiDuckUntil[MAXPLAYERS+1],aiPostureNext[MAXPLAYERS+1];bool aiLowCeiling[MAXPLAYERS+1];
int aiPostureChanges;
int AiStance(int bot,bool desired=false){
    int offset=GetEntSendPropOffs(bot,desired?"m_iDesiredStance":"m_iCurrentStance",true);
    return offset>0?GetEntData(bot,offset,4):-99;
}
bool AiSetDesiredStance(int bot,int stance){
    int offset=GetEntSendPropOffs(bot,"m_iDesiredStance",true),current=GetEntSendPropOffs(bot,"m_iCurrentStance",true),last=GetEntSendPropOffs(bot,"m_iLastStance",true);
    // The network field has only 3 bits, but the server stores a signed 32-bit
    // enum (-1 = no request), with neighbouring enums 4 bytes apart. A byte
    // SetEntProp write would turn -1 into -256 instead of setting stand (0).
    if(offset<=0||current-offset!=4||last-current!=4||stance<0||stance>2)return false;
    SetEntData(bot,offset,stance,4,true);return true;
}
void AiPostureReset(int bot){aiDuckUntil[bot]=0.0;aiPostureNext[bot]=0.0;aiLowCeiling[bot]=false;}
bool AiPostureCommand(int bot,int &buttons){
    if(GetEntityMoveType(bot)!=MOVETYPE_WALK||(GetEntityFlags(bot)&FL_ONGROUND)==0)return false;
    float now=GetGameTime(),feet[3];GetClientAbsOrigin(bot,feet);
    if(now>=aiPostureNext[bot]){
        aiPostureNext[bot]=now+0.20;float pos[3],mins[3]={-17.0,-17.0,0.0},maxs[3]={17.0,17.0,75.0};pos=feet;pos[2]+=1.0;
        Handle ceiling=TR_TraceHullFilterEx(pos,pos,mins,maxs,MASK_PLAYERSOLID,AiSoundTrace);aiLowCeiling[bot]=TR_StartSolid(ceiling)||TR_AllSolid(ceiling);delete ceiling;
    }
    bool cover=aiCoverDuck[bot]&&(aiCoverState[bot]==2||(aiCoverState[bot]==1&&AiCoverRange(feet,aiCoverHome[bot])<48.0));
    if(AiBuddy(bot)&&buddyRegrouping[bot])cover=false;
    if(cover)aiDuckUntil[bot]=now+0.30;
    bool duck=aiLowCeiling[bot]||cover||(now<aiDuckUntil[bot]&&aiCoverState[bot]!=3);
    int before=buttons;if(duck)buttons|=IN_DUCK;else buttons&=~IN_DUCK;
    int desired=duck?1:0;bool changed=before!=buttons;
    if(HasEntProp(bot,Prop_Send,"m_iDesiredStance")){
        int pending=AiStance(bot,true),current=AiStance(bot);
        if(current>=0&&current<=2&&pending>=-1&&pending<=2&&(pending==2||current!=desired||pending>=0&&pending!=desired)&&AiSetDesiredStance(bot,desired)){aiPostureChanges++;changed=true;}
    }
    return changed;
}
