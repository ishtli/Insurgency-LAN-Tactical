// Pure dead reckoning of already-reported snapshots. Never resolves a target
// handle or reads an enemy's current position, velocity, health or input.
bool AiVelocityEstimate(const float previous[3],const float report[3],float dt,float velocity[3],bool established){
    if(dt<0.04||dt>0.6)return false;
    float dx=report[0]-previous[0],dy=report[1]-previous[1];
    float speed=SquareRoot(dx*dx+dy*dy)/dt;
    if(speed>600.0){velocity[0]=0.0;velocity[1]=0.0;velocity[2]=0.0;return false;}
    float scale=speed>360.0?360.0/speed:1.0;
    float weight=established?0.55:1.0;
    velocity[0]=velocity[0]*(1.0-weight)+(dx/dt)*scale*weight;
    velocity[1]=velocity[1]*(1.0-weight)+(dy/dt)*scale*weight;velocity[2]=0.0;return true;
}
void AiPredictionPoint(const float report[3],const float velocity[3],float age,float elite,float limit,float point[3]){
    point=report;if(elite<=0.0||age<0.0)return;
    float window=0.12+0.23*elite;if(window>limit)window=limit;
    float time=age+0.025;if(time>window)time=window;
    float dx=velocity[0]*time*elite,dy=velocity[1]*time*elite;
    float length=SquareRoot(dx*dx+dy*dy),cap=52.5+52.5*elite;
    if(length>cap){dx*=cap/length;dy*=cap/length;}
    point[0]+=dx;point[1]+=dy;
}
void AiCompensatePunch(float aim[3],const float punch[3],float elite){
    // VectorAngles represents upward pitch as 270..360 degrees. Convert that
    // wrap to signed pitch before clamping, otherwise 356 (-4 up) becomes 89 down.
    aim[0]=AiYawDelta(aim[0],0.0);aim[1]=AiYawDelta(aim[1],0.0);
    // Measured FireBullets direction uses eye + aim punch. Tier 10 compensates
    // that punch (bounded to five degrees); real spread/recoil remain enabled.
    for(int axis=0;axis<2;axis++){float delta=punch[axis]*(0.45+0.55*elite)*elite;if(delta>5.0)delta=5.0;if(delta< -5.0)delta=-5.0;aim[axis]-=delta;}
    if(aim[0]>89.0)aim[0]=89.0;if(aim[0]< -89.0)aim[0]=-89.0;
    aim[1]=AiYawDelta(aim[1],0.0);
}
