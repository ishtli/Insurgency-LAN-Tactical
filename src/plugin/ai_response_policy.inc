// Detection/response cadence only. Recoil, damage, aim noise and turn-rate caps
// stay independent; this never acquires a target or injects a fire command.
// 0.9.3: enhanced levels share tier-10 tactics; only gun handling is graded.
// At 10 both strengths are exactly the previous 0.9.2 maximum.
float AiBaseTier(int level){if(level<=4)return 0.0;if(level>=10)return 1.0;return float(level-4)/6.0;}
float AiEliteTier(int level){return AiBaseTier(level);}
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
float AiAimReaction(float metres,float tier){float peak=metres<=10.0?0.08:(metres<=50.0?0.14:0.22);return peak*(1.6-0.6*tier);}
float AiHitDeadline(float metres,int level){float elite=AiEliteTier(level);return metres<=10.0?1.20-0.85*elite:(metres<=50.0?2.0-1.35*elite:0.0);}
float AiEliteReaction(float metres,float baseline,float elite){float peak=AiAimReaction(metres,baseline)*0.65;float relaxed=metres<=10.0?0.40:(metres<=50.0?0.55:0.75);return relaxed+(peak-relaxed)*elite;}
float AiEliteTurnRate(float metres,float baseline,float elite){return AiAimTurnRate(metres,baseline)*(1.0+0.40*elite);}
float AiEliteBrake(float elite){return 1.0-0.80*elite;}
float AiEliteBurst(float metres,float elite){float baseline=metres>50.0?0.55:0.35;float peak=metres>50.0?0.22:(metres>25.0?0.25:0.55);return baseline+(peak-baseline)*elite;}
float AiEliteBurstGap(float baseline,float elite){return (0.14+0.18*(1.0-baseline))*(1.0-0.55*elite);}
float AiRangeBurstGap(float metres,float baseline,float elite){float peak=metres<=25.0?AiEliteBurstGap(baseline,1.0):(metres>50.0?0.20:0.18);float relaxed=metres<=25.0?0.46:(metres>50.0?0.70:0.58);return relaxed+(peak-relaxed)*elite;}
float AiHorizontalBiasScale(float metres,float elite){float soft=1.0-elite;return (1.0-0.60*elite)*(1.0+soft*(4.0+0.10*metres));}
float AiAimTolerance(float metres,float elite){float old=metres<=10.0?2.0:(metres<=50.0?0.7:1.5);float accurate=6.0*57.29578/(52.5*(metres<1.0?1.0:metres));if(accurate<0.05)accurate=0.05;if(accurate>1.2)accurate=1.2;return old*(1.0-elite)+accurate*elite;}
float AiMemoryDuration(float baseline,float elite,float desired){if(desired<baseline)desired=baseline;return baseline+(desired-baseline)*elite;}
float AiFootstepRange(float baseline,float elite,float metres,float volume){float desired=metres*52.5;if(desired<baseline)desired=baseline;return (baseline+(desired-baseline)*elite)*volume;}
float AiSoundOcclusion(float elite){return 0.30+0.15*elite;}
float AiNearMoveScale(float elapsed,float elite){return elapsed<0.30+0.15*elite?0.0:0.55-0.20*elite;}
float AiNearPlanSeconds(float elite){return 0.8+0.4*elite;}

