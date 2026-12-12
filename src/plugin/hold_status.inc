// Use the same occupancy and native clock as the gameplay logic. These are two
// independent countdowns: Security success versus enemy-exclusive occupation.
void HoldAppendStatus(char[] text,int size,bool compact=false){
    bool valid=HoldZonesValid(),defenders=HoldDefendersPresent();
    bool retry=holdFailureLock||waitingRetry||recovering;
    bool known=holdNativeReady&&!holdClockFault&&holdClockPoint==holdPoint&&holdControlSeconds>0.0;
    char reason[96];
    if(retry)strcopy(reason,sizeof(reason),"[暂停:重试]");
    else if(!valid)strcopy(reason,sizeof(reason),"[暂停:未识别]");
    else if(!known)strcopy(reason,sizeof(reason),holdClockFault||!holdNativeReady?"[暂停:异常]":"[暂停:准备]");
    else if(!defenders)strcopy(reason,sizeof(reason),"[暂停:无人]");
    else if(holdEnemyPresent)strcopy(reason,sizeof(reason),"[暂停:争夺]");
    else strcopy(reason,sizeof(reason),"[计时]");
    if(compact&&!StrEqual(reason,"[计时]"))strcopy(reason,sizeof(reason),"[暂停]");
    if(known){int remaining=RoundToCeil(holdControlSeconds-holdControlElapsed);if(remaining<0)remaining=0;Format(text,size,compact?"%s\n守点成功 %d 秒%s":"%s\n守点成功剩余 %d 秒%s",text,remaining,reason);}
    else Format(text,size,compact?"%s\n守点成功 -- 秒%s":"%s\n守点成功剩余 -- 秒%s",text,reason);

    if(retry)strcopy(reason,sizeof(reason),"[暂停:重试]");
    else if(!valid)strcopy(reason,sizeof(reason),"[暂停:未识别]");
    else if(defenders)strcopy(reason,sizeof(reason),holdEnemyPresent?"[暂停:争夺]":"[暂停:我方]");
    else if(!holdEnemyPresent)strcopy(reason,sizeof(reason),"[暂停:无敌军]");
    else strcopy(reason,sizeof(reason),"[计时]");
    if(compact&&!StrEqual(reason,"[计时]"))strcopy(reason,sizeof(reason),"[暂停]");
    int remaining=RoundToCeil(enemyHoldSeconds.FloatValue-holdElapsed);if(remaining<0)remaining=0;
    Format(text,size,compact?"%s\n敌方控点 %d 秒%s":"%s\n敌方控点倒计时 %d 秒%s",text,remaining,reason);
}
