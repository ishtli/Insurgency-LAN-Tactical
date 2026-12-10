// Shared by the runtime and offline policy checks. Metres use the existing
// tactical conversion (52.5 map units); these are tuning distances, not optics.
bool AiPronePolicy(bool friendly,bool stationary,bool visible,float nearestMetres,bool alreadyProne){
    return !friendly&&stationary&&visible&&nearestMetres>=(alreadyProne?30.0:40.0);
}
float AiPostureDelay(int from,int to){return from==2||to==2?0.45:0.25;}
float AiPostureHold(int stance){return stance==2?1.20:0.80;}
