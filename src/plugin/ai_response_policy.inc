// Detection/response cadence only. Recoil, damage, aim noise and turn-rate caps
// stay independent; this never acquires a target or injects a fire command.
// Shared perception/teamwork; graded execution, not hidden knowledge.
// Reaction starts at a confirmed report, not at the beginning of exposure.
// Accuracy alone is remapped: the former level 4 is now level 6.
// Tactical execution (grenades, post-blast movement, reports) retains its scale.
float AiBaseTier(int level){if(level<=7)return 0.0;if(level>=10)return 1.0;return float(level-7)/3.0;}
float AiEliteTier(int level){if(level<=4)return 0.0;if(level>=10)return 1.0;return float(level-4)/6.0;}
float AiGunSoftness(int level){if(level>=7)return 0.0;if(level<=4)return 1.0;return float(7-level)/3.0;}
int AiBuddyTier(int enemy){if(enemy<4)return enemy;if(enemy<=6)return 4;return enemy-2;}
// Original 0-3 has one native difficulty knob. Independent tactical execution
// starts at 4; negative/default values follow the overall shooting tier.
int AiResolveTactics(int overall,int tactical){if(tactical<4)return overall;return tactical>10?10:tactical;}
// One roll per enemy life/release, reused during planning. Repeated arc checks
// cannot change the selected type. 0 = none, 1 = frag, 2 = flash.
int AiEnemyGrenadeKind(bool frag,bool flash,float distance,float roll,int fragWeight,int flashWeight){
    if(distance>1350.0)return 0;
    frag=frag&&distance>=450.0;flash=flash&&distance>=260.0;
    if(frag&&flash){int total=fragWeight+flashWeight;if(total<=0)return roll<0.5?1:2;return roll*float(total)<float(fragWeight)?1:2;}
    if(frag)return 1;if(flash)return 2;return 0;
}
float AiDamageScale(bool enemySource,int victimTeam,bool bullet,bool frag,float bulletScale,float fragScale){if(!enemySource||victimTeam!=2)return 1.0;if(frag)return fragScale;if(bullet)return bulletScale;return 1.0;}
float AiTacticsTier(int level){return level>=4?1.0:0.0;}
float AiResponseScan(float tier){return 0.25-0.20*tier;}
float AiResponseFuzzy(float tier){return 0.60-0.48*tier;}
float AiResponseDark(float tier){return 3.0-2.5*tier;}
float AiResponseTracking(float tier){return 0.40-0.16*tier;}
float AiResponseShotBase(float tier,float source){float peak=source<0.35?source:0.35;return 0.65+(peak-0.65)*tier;}
bool AiNativePriority(int throwState,bool firing,bool focus){return throwState==0&&(firing||focus);}
float AiIntelRadius(float tier,float metres){return (20.0+(metres-20.0)*tier)*52.5;}
float AiShotRadius(float metres,float volume,int level,bool silenced,bool blocked){
    if(volume<=0.0)return 0.0;if(level<=50)level=140;float strength=float(level-50)/90.0;if(strength>1.0)strength=1.0;if(strength<0.1)strength=0.1;
    if(silenced&&strength>0.22)strength=0.22;float range=metres*52.5*volume*strength;return blocked?range*0.45:range;
}
float AiAimTurnRate(float metres,float tier){float peak=metres<=10.0?720.0:(metres<=50.0?540.0:360.0);return peak*(0.70+0.30*tier);}
float AiAimReaction(float metres,float tier){float peak=metres<=10.0?0.18:(metres<=50.0?0.20:0.24);return peak+0.27*(1.0-tier);}
float AiHitDeadline(float metres,int level){float elite=AiBaseTier(level),soft=AiGunSoftness(level);return metres<=10.0?1.5-1.0*elite+1.5*soft:(metres<=50.0?2.4-1.4*elite+2.0*soft:0.0);}
float AiEliteReaction(float metres,float baseline,float elite){return AiAimReaction(metres,(baseline+elite)*0.5);}
float AiEliteTurnRate(float metres,float baseline,float elite){return AiAimTurnRate(metres,baseline)*(1.0+0.40*elite);}
float AiEliteBrake(float elite){return 1.0-0.80*elite;}
float AiEliteBurst(float metres,float elite){float baseline=metres>50.0?0.55:0.35;float peak=metres>50.0?0.22:(metres>25.0?0.25:0.55);return baseline+(peak-baseline)*elite;}
float AiEliteBurstGap(float baseline,float elite){return (0.14+0.18*(1.0-baseline))*(1.0-0.55*elite);}
float AiRangeBurstGap(float metres,float baseline,float elite){float peak=metres<=25.0?AiEliteBurstGap(baseline,1.0):(metres>50.0?0.20:0.18);return peak+(metres>50.0?0.14:0.12)*(1.0-elite);}
float AiHorizontalBiasScale(float metres,float elite){float soft=1.0-elite;return (1.0-0.60*elite)*(1.0+soft*(4.0+0.10*metres));}
// Low tiers initially miss quick peeks, but sustained fresh sight lets them
// correct a bad aim offset. Stale/heard-only reports never gain this benefit.
float AiSettleProgress(float seconds){float progress=(seconds-0.45)/1.15;if(progress<0.0)progress=0.0;if(progress>1.0)progress=1.0;return progress;}
float AiTrackingBiasScale(float metres,float elite,float seconds){float initial=AiHorizontalBiasScale(metres,elite),settled=0.4+1.0*(1.0-elite);return initial+(settled-initial)*AiSettleProgress(seconds);}
float AiVerticalBiasScale(float elite,float seconds){return 0.4+(1.0-elite)*(0.6-0.35*AiSettleProgress(seconds));}
float AiGunReaction(float metres,int level){float tier=AiBaseTier(level),soft=AiGunSoftness(level);if(soft>0.666667)soft=0.666667;return AiEliteReaction(metres,tier,tier)+0.30*soft;}
// Only accuracy moves up two grades. Reaction, burst cadence, turn speed and
// tactical behavior keep their existing scales; grade 10 remains unchanged.
float AiAccuracyTier(int level){return level>=10?1.0:0.0;}
float AiAccuracySoftness(int level){if(level>=9)return 0.0;if(level<=4)return 1.666667;return float(9-level)/3.0;}
float AiAccuracyRangeSoftness(int level,float metres){float soft=AiAccuracySoftness(level);if(level<4||level>5)return soft;float range=(metres-10.0)/40.0;if(range<0.0)range=0.0;if(range>1.0)range=1.0;float near=level==4?1.10:1.05;return near+(soft-near)*range;}
float AiGunSightTime(float seconds,int level){float soft=AiAccuracySoftness(level);float adjusted=(seconds-0.50*soft)/(1.0+1.20*soft);return adjusted>0.0?adjusted:0.0;}
float AiGunHorizontalError(float metres,int level,float seconds){float soft=AiAccuracyRangeSoftness(level,metres);float adjusted=(seconds-0.50*soft)/(1.0+1.20*soft);if(adjusted<0.0)adjusted=0.0;float late=AiSettleProgress((seconds-3.0)*0.5);return AiTrackingBiasScale(metres,AiAccuracyTier(level),adjusted)*(1.0+soft*(1.60-1.25*late));}
float AiGunVerticalError(int level,float seconds){return AiVerticalBiasScale(AiAccuracyTier(level),AiGunSightTime(seconds,level))*(1.0+0.80*AiAccuracySoftness(level));}
float AiGunBurstGap(float metres,int level){float tier=AiBaseTier(level);return AiRangeBurstGap(metres,tier,tier)+0.14*AiGunSoftness(level);}
float AiThrowErrorUnits(float metres,float elite){return (16.0+metres*4.0)*(1.0-elite)+8.0;}
float AiRushDelay(float elite){return 0.12+0.73*(1.0-elite);}
float AiAimTolerance(float metres,float elite){float old=metres<=10.0?2.0:(metres<=50.0?0.7:1.5);float accurate=6.0*57.29578/(52.5*(metres<1.0?1.0:metres));if(accurate<0.05)accurate=0.05;if(accurate>1.2)accurate=1.2;return old*(1.0-elite)+accurate*elite;}
float AiMemoryDuration(float baseline,float elite,float desired){if(desired<baseline)desired=baseline;return baseline+(desired-baseline)*elite;}
float AiFootstepRange(float baseline,float elite,float metres,float volume){float desired=metres*52.5;if(desired<baseline)desired=baseline;return (baseline+(desired-baseline)*elite)*volume;}
float AiSoundOcclusion(float elite){return 0.30+0.15*elite;}
float AiNearMoveScale(float elapsed,float elite){return elapsed<0.30+0.15*elite?0.0:0.55-0.20*elite;}
float AiNearPlanSeconds(float elite){return 0.8+0.4*elite;}

