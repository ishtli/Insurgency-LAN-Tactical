// Plan a ground bounce using only map geometry and the last contact snapshot.
// The projectile itself keeps native speed, damage, collision and fuse behavior.
float AiGroundRange(float height,float speed,float gravity,float elevation,float fuse){
    float vx=speed*Cosine(elevation),vz=speed*Sine(elevation),distance;
    if(height<0.0)return -1.0;
    for(int bounce=0;bounce<6&&fuse>0.0;bounce++){
        float hit=(vz+SquareRoot(vz*vz+2.0*gravity*height))/gravity;
        if(hit>=fuse){distance+=vx*fuse;return distance;}
        distance+=vx*hit;fuse-=hit;vz=(gravity*hit-vz)*0.45;vx*=0.45;height=0.0;
        if(vz<12.0){distance+=vx*fuse;return distance;}
    }return distance;
}
bool AiGroundPath(const float start[3],float yaw,float elevation,float speed,float gravity,float fuse,float end[3]){
    float velocity[3],next[3],normal[3],mins[3]={-2.0,-2.0,-2.0},maxs[3]={2.0,2.0,2.0};end=start;
    velocity[0]=speed*Cosine(elevation)*Cosine(yaw);velocity[1]=speed*Cosine(elevation)*Sine(yaw);velocity[2]=speed*Sine(elevation);
    int steps=RoundToCeil(fuse/0.06);float dt=fuse/float(steps);
    for(int step=0;step<steps;step++){
        next=end;for(int a=0;a<3;a++)next[a]+=velocity[a]*dt;next[2]-=0.5*gravity*dt*dt;
        Handle ray=TR_TraceHullFilterEx(end,next,mins,maxs,MASK_SOLID,AiSoundTrace);bool hit=TR_DidHit(ray),solid=TR_StartSolid(ray);float fraction=TR_GetFraction(ray);
        if(hit){TR_GetEndPosition(next,ray);TR_GetPlaneNormal(ray,normal);}delete ray;if(solid)return false;
        if(hit){
            // Do not invent bank shots around walls or through door frames.
            if(normal[2]<0.65)return false;velocity[2]-=gravity*dt*fraction;
            float dot=GetVectorDotProduct(velocity,normal);for(int a=0;a<3;a++){velocity[a]=(velocity[a]-2.0*dot*normal[a])*0.45;next[a]+=normal[a]*1.0;}
            if(GetVectorLength(velocity)<35.0){end=next;return true;}
        }else velocity[2]-=gravity*dt;
        end=next;
    }return true;
}
bool AiPlanGroundThrow(int bot,const float target[3],float speed,float gravity,float aim[3]){
    float eyes[3],top[3],bottom[3],floor[3];GetClientEyePosition(bot,eyes);top=target;bottom=target;top[2]+=8.0;bottom[2]-=160.0;
    Handle ray=TR_TraceRayFilterEx(top,bottom,MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool ground=TR_DidHit(ray);if(ground)TR_GetEndPosition(floor,ray);delete ray;if(!ground)return false;floor[2]+=3.0;
    float dx=target[0]-eyes[0],dy=target[1]-eyes[1],flat=SquareRoot(dx*dx+dy*dy),yaw=ArcTangent2(dy,dx),height=eyes[2]-floor[2];if(height<4.0)return false;
    int grenade=EntRefToEntIndex(aiThrowRef[bot]);if(aiThrowState[bot]==0||!AiThrowable(grenade))grenade=AiFindGrenade(bot,flat);if(grenade<=MaxClients)return false;
    char kind[64];GetEntityClassname(grenade,kind,sizeof(kind));float fuse=StrEqual(kind,"weapon_m84")?1.6:3.6;
    float bestError=99999.0,bestElevation;
    for(int degree=-60;degree<=55;degree+=2){float elevation=DegToRad(float(degree)),error=FloatAbs(AiGroundRange(height,speed,gravity,elevation,fuse)-flat);if(error<bestError){bestError=error;bestElevation=elevation;}}
    if(bestError>100.0)return false;
    bestError=160.0;bool found;
    for(int offset=-2;offset<=2;offset++){
        float elevation=bestElevation+DegToRad(float(offset)*2.0),end[3];if(!AiGroundPath(eyes,yaw,elevation,speed,gravity,fuse,end))continue;
        float error=GetVectorDistance(end,floor);if(error>=bestError||AiAllyNear(bot,end))continue;bestError=error;aim[0]=-RadToDeg(elevation);aim[1]=RadToDeg(yaw);aim[2]=0.0;found=true;
    }return found;
}
