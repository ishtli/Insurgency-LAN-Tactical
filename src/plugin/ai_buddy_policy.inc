// Pure squad decisions, also exercised by the offline contract tests.
bool AiBuddyRegroup(float distance,float gap,bool moving,bool lane){return lane||distance>380.0||(moving&&gap>70.0)||gap>110.0;}
float AiBuddySectorOffset(int slot,int count,bool covering){
    if(count<=1)return covering?0.0:180.0;
    if(slot>=count)return 180.0;
    if(covering)return slot==1?-25.0:25.0;
    return slot==1?-85.0:85.0;
}
bool AiBuddyThrowAllowed(bool gunInHands,bool leaderMoving,bool regroup,bool rearGuard,int count){return gunInHands&&!leaderMoving&&!regroup&&(!rearGuard||count<=1);}
bool AiBuddyWarningReady(float age,bool delivered){return delivered&&age>=0.10;}
int AiBuddyGrenadeKind(bool frag,bool flash,float distance){
    if(distance<260.0||distance>1350.0)return 0;
    if(frag&&distance>=450.0)return 1;
    return flash?2:0;
}
bool AiBuddyShouldBackoff(float stalled,bool cooledDown){return cooledDown&&stalled>=1.15;}
